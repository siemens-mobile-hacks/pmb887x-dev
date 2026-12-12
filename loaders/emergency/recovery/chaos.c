#include "chaos.h"

#include <pmb887x.h>
#include <string.h>
#include <usb-cdc-acm.h>

#include "usb-link.h"

#define CHAOS_FLASH_BASE 0xA0000000
#define CHAOS_BOOTCORE_MAGIC 0x534C
#define CHAOS_FRAME_MS 2000

enum bsl_state {
	BSL_WAIT_AT,
	BSL_WAIT_T,
	BSL_WAIT_START,
	BSL_LENGTH_LOW,
	BSL_LENGTH_HIGH,
	BSL_PAYLOAD,
	BSL_CHECKSUM,
	BSL_DONE,
};

struct chaos_region {
	uint16_t blocks_minus_one;
	uint16_t block_units;
};

struct chaos_info {
	char model[16];
	char manufacturer[16];
	uint8_t imei[16];
	uint8_t hash[16];
	uint32_t address;
	uint32_t phone_id;
	uint16_t boot_version;
	uint8_t reserved[6];
	uint16_t vendor;
	uint16_t device;
	uint8_t chips;
	uint8_t buffer_shift;
	uint8_t command_set_high;
	uint8_t regions;
	struct chaos_region region[10];
};

_Static_assert(sizeof(struct chaos_info) == 128, "Chaos info block");

static struct chaos_info info;
static uint8_t input[CDC_FIFO_SIZE] __attribute__((aligned(32)));
static uint32_t available;
static uint32_t cursor;
static uint8_t block[USB_DMA_CHUNK] __attribute__((aligned(32)));
static uint32_t crc_table[256];
static void (*report_progress)(void);
static struct flash_writer *writer;
static bool connected;
static bool speed_pending;
static bool previous_dtr;
static enum bsl_state bsl_state;
static uint8_t bsl_checksum;
static stopwatch_t bsl_received;
struct chaos_status chaos_progress;

static void chaos_identify(void) {
	info = (struct chaos_info) { .address = CHAOS_FLASH_BASE };
	if (!flash_get_chip_count())
		return;
	const flash_chip_t *first = flash_get_chip(0);
	uint32_t header = CHAOS_FLASH_BASE + 0x200;
	if (MMIO16(header + 2) != CHAOS_BOOTCORE_MAGIC)
		header = CHAOS_FLASH_BASE + 0x1200;
	if (MMIO16(header + 2) == CHAOS_BOOTCORE_MAGIC) {
		info.boot_version = MMIO16(header);
		uint32_t offset = info.boot_version & 2 ? 4 : 0;
		bool early = header == CHAOS_FLASH_BASE + 0x200;
		uint32_t names = early ? 0x210 : 0x3E000;
		flash_read(FLASH_SPACE_MAIN, CHAOS_FLASH_BASE + names, (uint8_t *) &info, 32);
		flash_read(FLASH_SPACE_MAIN, CHAOS_FLASH_BASE + (early ? 0x65C + offset : 0x3E410), info.imei, 16);
		flash_read(FLASH_SPACE_MAIN, CHAOS_FLASH_BASE + (early ? 0x238 + offset : 0x3E400), info.hash, 16);
	}
	info.vendor = first->vid;
	info.device = first->pid[0];
	info.chips = flash_get_chip_count();
	if (first->write_buffer_size)
		info.buffer_shift = __builtin_ctz(first->write_buffer_size);
	info.command_set_high = first->command_set >> 8;
	for (uint32_t i = 0; i < info.chips; i++) {
		const flash_chip_t *chip = flash_get_chip(i);
		for (uint32_t j = 0; j < chip->region_count && info.regions < ARRAY_SIZE(info.region); j++) {
			info.region[info.regions++] = (struct chaos_region) {
				.blocks_minus_one = chip->regions[j].block_count - 1,
				.block_units = chip->regions[j].block_size / 256,
			};
		}
	}
	uint32_t otp[64];
	uint32_t length = first->command_set == FLASH_COMMAND_SET_AMD ? sizeof(otp) : 16;
	uint32_t otp_address = first->address + (first->command_set == FLASH_COMMAND_SET_AMD ? 0 : 2);
	if (!flash_is_range_valid(FLASH_SPACE_OTP, otp_address, length))
		return;
	flash_read(FLASH_SPACE_OTP, otp_address, (uint8_t *) otp, length);
	info.phone_id = 0x03F7E532;
	for (uint32_t i = 0; i < length / 4 && otp[i] != 0xFFFFFFFF; i++)
		info.phone_id ^= otp[i];
}

static bool chaos_fill(void) {
	uint32_t size;
	if (!usb_link_has_packet(&size))
		return false;
	if (size > sizeof(input) || !usb_link_receive(input, size))
		return false;
	cursor = 0;
	available = size;
	return size != 0;
}

static bool chaos_receive(uint8_t *dest, uint32_t size) {
	stopwatch_t start = stopwatch_get();
	while (size) {
		if (!available && !chaos_fill()) {
			if (stopwatch_elapsed_ms(start) >= CHAOS_FRAME_MS)
				return false;
			continue;
		}
		uint32_t part = MIN(available, size);
		memcpy(dest, input + cursor, part);
		cursor += part;
		available -= part;
		dest += part;
		size -= part;
	}
	return true;
}

static bool chaos_program(const flash_block_t *target, uint32_t address, uint32_t length) {
	static const uint8_t BEGIN[] = { 1, 1 };
	if (!usb_link_send(BEGIN, sizeof(BEGIN)))
		return false;
	if (writer->program(target, writer->data).status != FLASH_STATUS_DONE)
		return usb_link_send("\xEE\xEE", 2);

	uint16_t sum = 0;
	while (length) {
		uint32_t size = MIN(length, sizeof(block));
		flash_read(FLASH_SPACE_MAIN, address, block, size);
		for (uint32_t i = 0; i < size; i += 2)
			sum += block[i] | (block[i + 1] << 8);
		address += size;
		length -= size;
	}
	uint8_t result[] = { 2, 2, 3, 3, sum, sum >> 8, 'O', 'K' };
	return usb_link_send(result, sizeof(result));
}

static bool chaos_range(enum chaos_command command) {
	uint32_t fields[2];
	if (!chaos_receive((uint8_t *) fields, sizeof(fields)))
		return false;
	uint32_t address = __builtin_bswap32(fields[0]);
	uint32_t length = __builtin_bswap32(fields[1]);
	chaos_progress = (struct chaos_status) { .command = command, .address = address, .length = length };
	stopwatch_t start = stopwatch_get();
	bool writing = command == CHAOS_FLASH;
	if (writing && length > FLASH_MAX_BLOCK_SIZE)
		return false;
	bool valid = length && flash_is_range_valid(FLASH_SPACE_MAIN, address, length);
	if (!valid && !writing)
		return false;

	flash_block_t target;
	uint32_t start_offset = 0;
	if (writing && valid) {
		valid = !(length & 1) && flash_get_block(FLASH_SPACE_MAIN, address, &target);
		if (valid) {
			start_offset = address - target.address;
			valid = target.size <= FLASH_MAX_BLOCK_SIZE && length <= target.size - start_offset;
		}
		if (valid && writer)
			flash_read(FLASH_SPACE_MAIN, target.address, writer->data, target.size);
	}

	uint32_t crc = 0xFFFFFFFF;
	uint8_t checksum = 0;
	uint8_t blank = 0xFF;
	for (uint32_t offset = 0; offset < length;) {
		uint32_t size = MIN(length - offset, sizeof(block));
		if (writing) {
			if (!chaos_receive(block, size))
				return false;
			if (valid && writer)
				memcpy(writer->data + start_offset + offset, block, size);
		} else {
			flash_read(FLASH_SPACE_MAIN, address + offset, block, size);
		}

		if (command == CHAOS_CRC) {
			for (uint32_t i = 0; i < size; i++)
				crc = (crc >> 8) ^ crc_table[(crc ^ block[i]) & 0xFF];
		} else if (command == CHAOS_TEST) {
			for (uint32_t i = 0; i < size; i++)
				blank &= block[i];
		} else {
			for (uint32_t i = 0; i < size; i++)
				checksum ^= block[i];
			if (!writing && !usb_link_send(block, size))
				return false;
		}
		offset += size;
		chaos_progress.transferred = offset;
		chaos_progress.elapsed_ms = stopwatch_elapsed_ms(start);
		if (report_progress)
			report_progress();
	}

	if (command == CHAOS_CRC)
		return usb_link_send(&crc, sizeof(crc));
	if (command == CHAOS_TEST) {
		uint8_t result = blank == 0xFF ? 0xFF : 0;
		return usb_link_send(&result, 1);
	}
	if (writing) {
		uint8_t expected;
		if (!chaos_receive(&expected, 1))
			return false;
		if (expected != checksum)
			return usb_link_send("\xBB\xBB", 2);
		if (!valid)
			return usb_link_send("\xFF\xFF", 2);
		if (!writer)
			return usb_link_send("\xEE\xEE", 2);
		return chaos_program(&target, address, length);
	}
	uint8_t end[] = { 'O', 'K', checksum, 0 };
	return usb_link_send(end, sizeof(end));
}

static void chaos_reset(void) {
	available = 0;
	connected = false;
	speed_pending = false;
	bsl_state = BSL_WAIT_AT;
	chaos_progress = (struct chaos_status) { 0 };
}

static bool chaos_bsl_poll(void) {
	bsl_received = stopwatch_get();
	while (available) {
		uint8_t byte = input[cursor++];
		available--;
		switch (bsl_state) {
			case BSL_WAIT_AT:
				if (byte == 'A')
					bsl_state = BSL_WAIT_T;
				break;
			case BSL_WAIT_T:
				if (byte == 'T') {
					bsl_state = BSL_WAIT_START;
					chaos_progress = (struct chaos_status) { .command = CHAOS_BSL };
					return usb_link_send("\xC0", 1);
				}
				if (byte != 'A')
					bsl_state = BSL_WAIT_AT;
				break;
			case BSL_WAIT_START:
				if (byte == CHAOS_BSL) {
					bsl_state = BSL_LENGTH_LOW;
				} else if (byte == 'A') {
					bsl_state = BSL_WAIT_T;
				}
				break;
			case BSL_LENGTH_LOW:
				chaos_progress = (struct chaos_status) { .command = CHAOS_BSL, .length = byte };
				bsl_state = BSL_LENGTH_HIGH;
				break;
			case BSL_LENGTH_HIGH:
				chaos_progress.length |= (uint32_t) byte << 8;
				bsl_checksum = 0;
				bsl_state = chaos_progress.length ? BSL_PAYLOAD : BSL_CHECKSUM;
				break;
			case BSL_PAYLOAD:
				bsl_checksum ^= byte;
				chaos_progress.transferred++;
				if (chaos_progress.transferred == chaos_progress.length)
					bsl_state = BSL_CHECKSUM;
				break;
			case BSL_CHECKSUM:
				if (byte != bsl_checksum) {
					chaos_progress = (struct chaos_status) { .command = CHAOS_BSL };
					bsl_state = BSL_LENGTH_LOW;
					return usb_link_send("\x1C", 1);
				}
				bsl_state = BSL_DONE;
				chaos_progress.command = CHAOS_HELLO;
				return usb_link_send("\xC1\xA5", 2);
			case BSL_DONE:
				return false;
		}
	}
	return true;
}

void chaos_start(void (*report)(void), struct flash_writer *image) {
	writer = image;
	report_progress = report;
	chaos_reset();
	for (uint32_t i = 0; i < ARRAY_SIZE(crc_table); i++) {
		uint32_t value = i;
		for (uint32_t bit = 0; bit < 8; bit++)
			value = (value >> 1) ^ ((value & 1) ? 0xEDB88320 : 0);
		crc_table[i] = value;
	}
	chaos_identify();
}

bool chaos_poll(void) {
	bool dtr = usb_link_dtr;
	if (usb_link_poll_reset() || (bsl_state == BSL_DONE && previous_dtr && !dtr))
		chaos_reset();
	previous_dtr = dtr;
	if (!usb_link_configured)
		return true;
	if (bsl_state != BSL_WAIT_AT && bsl_state != BSL_DONE && stopwatch_elapsed_ms(bsl_received) >= CHAOS_FRAME_MS)
		chaos_reset();
	if (!available && !chaos_fill())
		return true;
	if (bsl_state != BSL_DONE)
		return chaos_bsl_poll();
	uint8_t command = input[cursor++];
	available--;
	if (command == CHAOS_PING) {
		connected = true;
		if (chaos_progress.command == CHAOS_HELLO)
			chaos_progress = (struct chaos_status) { .command = CHAOS_PING };
		bool ok = usb_link_send(speed_pending ? "H" : "R", 1);
		speed_pending = false;
		return ok;
	}
	if (!connected || speed_pending || command == CHAOS_KEEPALIVE)
		return true;
	switch (command) {
		case CHAOS_SET_SPEED: {
			uint8_t rate;
			speed_pending = true;
			return chaos_receive(&rate, 1) && usb_link_send("h", 1);
		}
		case CHAOS_INFO:
			chaos_progress = (struct chaos_status) { .command = CHAOS_INFO };
			return usb_link_send(&info, sizeof(info)) && usb_link_send(&info, 0);
		case CHAOS_QUIT:
			return false;
		case CHAOS_READ:
		case CHAOS_TEST:
		case CHAOS_CRC:
		case CHAOS_FLASH:
			if (!chaos_range(command))
				chaos_reset();
			return true;
	}
	return true;
}
