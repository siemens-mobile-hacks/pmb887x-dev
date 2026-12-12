#include "msc.h"

#include <string.h>

#include "usb-link.h"

#define CBW_SIGNATURE 0x43425355
#define CSW_SIGNATURE 0x53425355
#define MSC_IN 0x80
#define MSC_TRANSFER_BLOCKS (USB_DMA_CHUNK / MSC_SECTOR_SIZE)
#define MSC_MAX_LUNS 2
#define MSC_WRITE_SIZE (128 * 1024)

enum scsi_command {
	TEST_UNIT_READY = 0x00,
	REQUEST_SENSE = 0x03,
	INQUIRY = 0x12,
	MODE_SENSE_6 = 0x1A,
	START_STOP_UNIT = 0x1B,
	PREVENT_ALLOW_REMOVAL = 0x1E,
	READ_FORMAT_CAPACITIES = 0x23,
	READ_CAPACITY_10 = 0x25,
	READ_10 = 0x28,
	WRITE_10 = 0x2A,
	SYNCHRONIZE_CACHE = 0x35,
	MODE_SENSE_10 = 0x5A,
};

enum scsi_sense {
	NO_SENSE = 0,
	NO_MEDIUM = 0x023A00,
	READ_ERROR = 0x031100,
	WRITE_ERROR = 0x030C00,
	UNSUPPORTED_COMMAND = 0x052000,
	LBA_OUT_OF_RANGE = 0x052100,
	INVALID_FIELD = 0x052400,
	WRITE_PROTECTED = 0x072700,
};

enum csw_status {
	CSW_PASSED,
	CSW_FAILED,
	CSW_PHASE_ERROR,
};

struct msc_cbw {
	uint32_t signature;
	uint32_t tag;
	uint32_t size;
	uint8_t flags;
	uint8_t lun;
	uint8_t length;
	uint8_t command[16];
} __attribute__((packed));

struct msc_csw {
	uint32_t signature;
	uint32_t tag;
	uint32_t residue;
	uint8_t status;
} __attribute__((packed));

_Static_assert(sizeof(struct msc_cbw) == 31, "BOT command wrapper size");
_Static_assert(sizeof(struct msc_csw) == 13, "BOT status wrapper size");

struct msc_unit {
	const struct msc_disk *disk;
	enum scsi_sense sense;
	bool ejected;
};

static struct msc_unit units[MSC_MAX_LUNS];
static uint8_t unit_count;
static struct msc_cbw cbw __attribute__((aligned(32)));
static struct msc_csw csw;
static uint32_t received;
static uint8_t alternate[USB_DMA_CHUNK] __attribute__((aligned(32)));
static uint8_t buffer[MSC_WRITE_SIZE] __attribute__((aligned(32)));

static void put_be32(uint8_t *bytes, uint32_t value) {
	bytes[0] = value >> 24;
	bytes[1] = value >> 16;
	bytes[2] = value >> 8;
	bytes[3] = value;
}

static bool msc_reply(uint32_t size) {
	if (size > cbw.size) {
		size = cbw.size;
		csw.status = CSW_PHASE_ERROR;
	}
	if (cbw.size && cbw.flags != MSC_IN) {
		csw.status = CSW_PHASE_ERROR;
		return true;
	}
	csw.residue -= size;
	return !size || usb_link_send(buffer, size);
}

static bool msc_fail(struct msc_unit *unit, enum scsi_sense sense) {
	unit->sense = sense;
	csw.status = CSW_FAILED;
	return true;
}

static bool msc_transfer(struct msc_unit *unit, bool write) {
	const struct msc_disk *disk = unit->disk;
	const uint8_t *cdb = cbw.command;
	uint32_t sector = ((uint32_t) cdb[2] << 24) | (cdb[3] << 16) | (cdb[4] << 8) | cdb[5];
	uint32_t count = (cdb[7] << 8) | cdb[8];
	uint32_t size = count * MSC_SECTOR_SIZE;
	if (cbw.size < size || (size && (cbw.flags == MSC_IN) == write)) {
		csw.status = CSW_PHASE_ERROR;
		return true;
	}
	if (sector > disk->sectors || count > disk->sectors - sector)
		return msc_fail(unit, LBA_OUT_OF_RANGE);
	if (write && (!disk->write || (disk->can_write && !disk->can_write(sector, count))))
		return msc_fail(unit, WRITE_PROTECTED);

	bool sending = false;
	uint8_t *next = buffer;
	uint32_t limit = write ? sizeof(buffer) / MSC_SECTOR_SIZE : MSC_TRANSFER_BLOCKS;
	while (count) {
		uint32_t blocks = count < limit ? count : limit;
		uint32_t bytes = blocks * MSC_SECTOR_SIZE;
		if (write) {
			if (!usb_link_receive(buffer, bytes))
				return false;
			received += bytes;
			if (!disk->write(sector, blocks, buffer))
				return msc_fail(unit, WRITE_ERROR);
		} else {
			bool ready = disk->read(sector, blocks, next);
			if (sending && !usb_link_wait_send(!ready))
				return false;
			if (!ready)
				return msc_fail(unit, READ_ERROR);
			if (!usb_link_start_send(next, bytes))
				return false;
			sending = true;
			next = next == buffer ? alternate : buffer;
		}
		csw.residue -= bytes;
		sector += blocks;
		count -= blocks;
	}
	if (sending && !usb_link_wait_send(true))
		return false;
	if (write && (cdb[1] & 8) && disk->sync && !disk->sync())
		return msc_fail(unit, WRITE_ERROR);
	return true;
}

static bool msc_execute(struct msc_unit *unit) {
	const struct msc_disk *disk = unit->disk;
	const uint8_t *cdb = cbw.command;
	if (cbw.length < (cdb[0] < 0x20 ? 6 : 10))
		return msc_fail(unit, INVALID_FIELD);

	memset(buffer, 0, 64);
	switch (cdb[0]) {
		case INQUIRY: {
			if (cdb[1] & 1)
				return msc_fail(unit, INVALID_FIELD);
			buffer[1] = 0x80;
			buffer[2] = 4;
			buffer[3] = 2;
			buffer[4] = 31;
			memcpy(buffer + 8, "SIEMENS                 0001", 28);
			size_t length = strlen(disk->name);
			memcpy(buffer + 16, disk->name, length < 16 ? length : 16);
			return msc_reply(cdb[4] < 36 ? cdb[4] : 36);
		}
		case REQUEST_SENSE:
			buffer[0] = 0x70;
			buffer[2] = unit->sense >> 16;
			buffer[7] = 10;
			buffer[12] = unit->sense >> 8;
			buffer[13] = unit->sense;
			unit->sense = NO_SENSE;
			return msc_reply(cdb[4] < 18 ? cdb[4] : 18);
		case START_STOP_UNIT:
			if (cdb[4] & 1)
				unit->ejected = false;
			break;
	}
	if (!disk->sectors || unit->ejected)
		return msc_fail(unit, NO_MEDIUM);

	switch (cdb[0]) {
		case TEST_UNIT_READY:
		case PREVENT_ALLOW_REMOVAL:
			return true;
		case START_STOP_UNIT:
		case SYNCHRONIZE_CACHE:
			if (disk->sync && !disk->sync())
				return msc_fail(unit, WRITE_ERROR);
			if (cdb[0] == START_STOP_UNIT && (cdb[4] & 3) == 2)
				unit->ejected = true;
			return true;
		case MODE_SENSE_6:
			buffer[0] = 3;
			buffer[2] = disk->write ? 0 : 0x80;
			return msc_reply(cdb[4] < 4 ? cdb[4] : 4);
		case MODE_SENSE_10:
			buffer[1] = 6;
			buffer[3] = disk->write ? 0 : 0x80;
			return msc_reply(!cdb[7] && cdb[8] < 8 ? cdb[8] : 8);
		case READ_FORMAT_CAPACITIES:
			buffer[3] = 8;
			put_be32(buffer + 4, disk->sectors);
			put_be32(buffer + 8, MSC_SECTOR_SIZE);
			buffer[8] = 2;
			return msc_reply(!cdb[7] && cdb[8] < 12 ? cdb[8] : 12);
		case READ_CAPACITY_10:
			put_be32(buffer, disk->sectors - 1);
			put_be32(buffer + 4, MSC_SECTOR_SIZE);
			return msc_reply(8);
		case READ_10:
		case WRITE_10:
			return msc_transfer(unit, cdb[0] == WRITE_10);
		default:
			return msc_fail(unit, UNSUPPORTED_COMMAND);
	}
}

void msc_start(struct msc_disk *disks, uint8_t count) {
	if (count > MSC_MAX_LUNS)
		count = MSC_MAX_LUNS;
	unit_count = count;
	for (uint8_t i = 0; i < count; i++)
		units[i] = (struct msc_unit) { .disk = &disks[i] };
}

static bool msc_finish(void) {
	if (cbw.flags == MSC_IN) {
		if (csw.residue && (cbw.size - csw.residue) % 64 == 0 && !usb_link_send(buffer, 0))
			return false;
	} else {
		uint32_t pending = cbw.size - received;
		while (pending) {
			uint32_t size = pending < sizeof(buffer) ? pending : sizeof(buffer);
			if (!usb_link_receive(buffer, size))
				return false;
			pending -= size;
		}
	}
	return usb_link_send(&csw, sizeof(csw));
}

void msc_poll(void) {
	usb_link_poll_reset();
	uint32_t size;
	if (!usb_link_has_packet(&size))
		return;
	if (size != sizeof(cbw) || !usb_link_receive(&cbw, sizeof(cbw)) || cbw.signature != CBW_SIGNATURE) {
		usb_link_stall();
		return;
	}
	if (cbw.lun >= unit_count || (cbw.flags & ~MSC_IN) || !cbw.length || cbw.length > sizeof(cbw.command)) {
		usb_link_stall();
		return;
	}
	if (cbw.flags != MSC_IN && cbw.size > UINT16_MAX * MSC_SECTOR_SIZE) {
		usb_link_stall();
		return;
	}
	received = 0;
	csw = (struct msc_csw) { .signature = CSW_SIGNATURE, .tag = cbw.tag, .residue = cbw.size };
	if (!msc_execute(&units[cbw.lun]) || !msc_finish())
		usb_link_stall();
}
