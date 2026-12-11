#include "fullflash.h"

#include <pmb887x.h>
#include <string.h>

#include <common/md5/md5.h>

#define BOOTCORE_MAGIC_OFFSET		0x3C
#define BOOTCORE_MAGIC				0x544B4A43
#define BOOTCORE_INTERFACE_MAGIC	0x534C
#define FULLFLASH_MODEL_OFFSET		0x8FC70
#define FULLFLASH_VENDOR_OFFSET		0x8FC80
#define EEPROM_STEP					0x10000
#define EEPROM_PARTITION_SIZE		0x40000
#define EEPROM_HEADER_SIZE			32
#define EEPROM_ENTRY_SIZE			32
#define EEPROM_CHUNK_SIZE			0x10
#define EEPROM_EELITE_INLINE_MAX	0x10
#define EEPROM_EEFULL_INLINE_MAX	0x200
#define EEPROM_ENTRY_STATE_MASK		0xAAAAAAAA
#define EEPROM_ENTRY_STATE_VALID	0xAAAAAA80
#define EEPROM_EEFULL_ID_OFFSET		5000
#define IMEI_BLOCK_SIZE				10
#define EEPROM_BLOCK_MAX_SIZE		16
#define IMEI_OTP_END				0xFF

enum eeprom_partition_type {
	EEPROM_PARTITION_NONE,
	EEPROM_PARTITION_EELITE,
	EEPROM_PARTITION_EEFULL,
};

enum eeprom_block_id {
	EEPROM_BLOCK_BKEY = 52,
	EEPROM_BLOCK_IMEI = 76,
	EEPROM_BLOCK_BKEY_ALT = 320,
	EEPROM_BLOCK_IMEI_FULL = 5009,
	EEPROM_BLOCK_SKEY = 5122,
};

enum eeprom_request_index {
	EEPROM_REQUEST_IMEI,
	EEPROM_REQUEST_IMEI_FULL,
	EEPROM_REQUEST_BKEY,
	EEPROM_REQUEST_BKEY_ALT,
	EEPROM_REQUEST_SKEY,
	EEPROM_REQUEST_COUNT,
};

struct bootcore_layout {
	uint16_t version;
	uint32_t hash_offset;
	uint32_t imei_offset;
};

struct eeprom_block {
	uint32_t id;
	uint32_t size;
	uint8_t data[EEPROM_BLOCK_MAX_SIZE];
};

static const uint32_t BOOTCORE_INTERFACE_OFFSETS[] = { 0x200, 0x1200 };

static const struct bootcore_layout BOOTCORE_LAYOUTS[] = {
	{ 0x0200, 0x238, 0x65C },
	{ 0x0202, 0x23C, 0x660 },
	{ 0x0300, 0x3E400, 0x3E410 },
};

static const uint8_t IMEI_SBOX_HIGH[16] = {
	0x03, 0x0F, 0x01, 0x0D, 0x05, 0x0B, 0x0D, 0x09, 0x0D, 0x07, 0x06, 0x00, 0x0E, 0x06, 0x0B, 0x08,
};
static const uint8_t IMEI_SBOX_LOW[16] = {
	0x0A, 0x0E, 0x01, 0x05, 0x03, 0x06, 0x02, 0x0F, 0x0B, 0x0A, 0x03, 0x05, 0x06, 0x05, 0x04, 0x02,
};
static const uint8_t IMEI_ROUND_KEYS[8] = { 0xE3, 0xB7, 0x5C, 0x13, 0xB0, 0xD2, 0xC4, 0x19 };

static uint8_t eeprom_partition[EEPROM_PARTITION_SIZE] __attribute__((aligned(4)));

static bool fullflash_is_erased(const uint8_t *data, uint32_t size) {
	for (uint32_t i = 0; i < size; i++) {
		if (data[i] != 0xFF)
			return false;
	}
	return true;
}

static uint16_t get_u16(const uint8_t *data) {
	return data[0] | (data[1] << 8);
}

static uint32_t get_u32(const uint8_t *data) {
	return get_u16(data) | ((uint32_t) get_u16(data + 2) << 16);
}

static bool fullflash_read_u32(const fullflash_reader_t *reader, uint32_t offset, uint32_t *value) {
	uint8_t bytes[4];
	if (!reader->read(reader->context, offset, bytes, sizeof(bytes)))
		return false;
	*value = get_u32(bytes);
	return true;
}

static void fullflash_read_text(const fullflash_reader_t *reader, uint32_t offset, char *text) {
	memset(text, 0, FULLFLASH_TEXT_SIZE + 1);
	if (!reader->read(reader->context, offset, text, FULLFLASH_TEXT_SIZE))
		text[0] = 0;
	for (uint32_t i = 0; i < FULLFLASH_TEXT_SIZE && text[i] != 0; i++) {
		if (text[i] < 0x20 || text[i] > 0x7E)
			text[i] = '?';
	}
}

static bool fullflash_is_imei(const char *imei) {
	for (uint32_t i = 0; i < FULLFLASH_IMEI_LENGTH; i++) {
		if (imei[i] < '0' || imei[i] > '9')
			return false;
	}
	return true;
}

static const struct bootcore_layout *fullflash_find_bootcore_layout(const fullflash_reader_t *reader) {
	for (uint32_t i = 0; i < ARRAY_SIZE(BOOTCORE_INTERFACE_OFFSETS); i++) {
		uint32_t interface;
		if (!fullflash_read_u32(reader, BOOTCORE_INTERFACE_OFFSETS[i], &interface))
			return NULL;
		if ((interface >> 16) != BOOTCORE_INTERFACE_MAGIC)
			continue;

		uint16_t version = interface & 0xFFFF;
		for (uint32_t j = 0; j < ARRAY_SIZE(BOOTCORE_LAYOUTS); j++) {
			if (BOOTCORE_LAYOUTS[j].version == version)
				return &BOOTCORE_LAYOUTS[j];
		}
	}
	return NULL;
}

static void imei_cipher_decrypt(uint8_t *data, bool is_full_block) {
	for (int round = is_full_block ? 6 : 7; round >= 0; round -= 2) {
		uint8_t mask = 0;
		for (uint32_t i = 0; i < 5; i++) {
			uint8_t old_value = data[i + 5];
			uint8_t substituted = (IMEI_SBOX_HIGH[old_value >> 4] << 4) + IMEI_SBOX_LOW[old_value & 0xF];
			data[i + 5] = data[i] ^ substituted ^ IMEI_ROUND_KEYS[round] ^ mask;
			data[i] = old_value;
			mask ^= 0xFF;
		}
	}
}

static uint8_t imei_calculate_check_digit(const char *digits) {
	uint32_t sum = 0;
	for (uint32_t i = 0; i < FULLFLASH_IMEI_LENGTH - 1; i++) {
		uint32_t digit = digits[i] - '0';
		if ((i & 1) != 0) {
			digit *= 2;
			if (digit > 9)
				digit -= 9;
		}
		sum += digit;
	}
	return (10 - sum % 10) % 10;
}

static bool imei_decode_digits(const uint8_t *bcd, char *digits) {
	for (uint32_t i = 0; i < 7; i++) {
		uint8_t low = bcd[i] & 0xF;
		uint8_t high = bcd[i] >> 4;
		if (low > 9 || high > 9)
			return false;
		digits[i * 2] = '0' + low;
		digits[i * 2 + 1] = '0' + high;
	}
	return true;
}

bool fullflash_decode_otp_imei(const uint8_t *otp, char *imei) {
	char digits[FULLFLASH_IMEI_LENGTH + 1];
	if (otp[FULLFLASH_OTP_IMEI_SIZE - 1] != IMEI_OTP_END || !imei_decode_digits(otp, digits))
		return false;
	digits[FULLFLASH_IMEI_LENGTH - 1] = '0' + imei_calculate_check_digit(digits);
	digits[FULLFLASH_IMEI_LENGTH] = 0;
	memcpy(imei, digits, sizeof(digits));
	return true;
}

bool fullflash_decode_otp_esn(const uint8_t *otp, char *esn) {
	static const uint8_t ESN_KEY[FULLFLASH_OTP_ESN_SIZE] = { 0x32, 0xE5, 0xF7, 0x03 };
	if (fullflash_is_erased(otp, FULLFLASH_OTP_ESN_SIZE))
		return false;

	uint8_t value[FULLFLASH_OTP_ESN_SIZE];
	for (uint32_t i = 0; i < FULLFLASH_OTP_ESN_SIZE; i++)
		value[i] = otp[FULLFLASH_OTP_ESN_SIZE - 1 - i] ^ ESN_KEY[FULLFLASH_OTP_ESN_SIZE - 1 - i];
	snprintf(esn, FULLFLASH_ESN_LENGTH + 1, "%02X%02X%02X%02X", value[0], value[1], value[2], value[3]);
	return true;
}

static bool imei_decode_block(const uint8_t *encrypted, bool is_full_block, char *imei) {
	uint8_t data[IMEI_BLOCK_SIZE];
	memcpy(data, encrypted, sizeof(data));
	imei_cipher_decrypt(data, is_full_block);

	uint8_t xor_even = 0;
	uint8_t xor_odd = 0;
	for (uint32_t i = 0; i < 8; i++) {
		if ((i & 1) != 0) {
			xor_odd ^= data[i];
		} else {
			xor_even ^= data[i];
		}
	}
	if (data[8] != (is_full_block ? xor_odd : xor_even) || data[9] != (uint8_t) (xor_odd ^ xor_even ^ 0xFF))
		return false;

	char digits[FULLFLASH_IMEI_LENGTH + 1];
	if (!imei_decode_digits(data, digits))
		return false;
	uint8_t check_digit = data[7] >> 4;
	if ((data[7] & 0xF) != 0 || imei_calculate_check_digit(digits) != check_digit)
		return false;
	digits[FULLFLASH_IMEI_LENGTH - 1] = '0' + check_digit;
	digits[FULLFLASH_IMEI_LENGTH] = 0;
	memcpy(imei, digits, sizeof(digits));
	return true;
}

static uint32_t eeprom_align_data_offset(uint32_t offset) {
	if ((offset & EEPROM_CHUNK_SIZE) == 0)
		return offset;
	uint32_t stride = EEPROM_CHUNK_SIZE * 2;
	return offset + stride - (offset & (stride - 1));
}

static uint32_t eeprom_get_byte_offset(uint32_t base, bool is_strided, uint32_t index) {
	if (!is_strided)
		return base + index;
	uint32_t chunk_offset = base & (EEPROM_CHUNK_SIZE - 1);
	return base + index + ((chunk_offset + index) / EEPROM_CHUNK_SIZE) * EEPROM_CHUNK_SIZE;
}

static enum eeprom_partition_type eeprom_read_partition_type(const fullflash_reader_t *reader, uint32_t step) {
	uint8_t header[EEPROM_HEADER_SIZE];
	if (!reader->read(reader->context, step + EEPROM_STEP - EEPROM_HEADER_SIZE, header, sizeof(header)))
		return EEPROM_PARTITION_NONE;

	enum eeprom_partition_type type;
	if (memcmp(header, "EELITE\0", 8) == 0) {
		type = EEPROM_PARTITION_EELITE;
	} else if (memcmp(header, "EEFULL\0", 8) == 0) {
		type = EEPROM_PARTITION_EEFULL;
	} else {
		return EEPROM_PARTITION_NONE;
	}
	if (header[10] != 0 || header[11] != 0 || header[12] != 0xF0)
		return EEPROM_PARTITION_NONE;
	for (uint32_t i = 13; i < EEPROM_HEADER_SIZE; i++) {
		if (header[i] != 0xFF)
			return EEPROM_PARTITION_NONE;
	}
	return type;
}

static void eeprom_find_blocks(enum eeprom_partition_type type, struct eeprom_block *blocks, uint32_t count) {
	bool is_eelite = type == EEPROM_PARTITION_EELITE;
	uint32_t inline_max = is_eelite ? EEPROM_EELITE_INLINE_MAX : EEPROM_EEFULL_INLINE_MAX;
	uint32_t id_offset = is_eelite ? 0 : EEPROM_EEFULL_ID_OFFSET;
	uint32_t entry_count = (EEPROM_PARTITION_SIZE - EEPROM_HEADER_SIZE) / EEPROM_ENTRY_SIZE;

	for (uint32_t index = 1; index <= entry_count; index++) {
		uint32_t entry_offset = EEPROM_PARTITION_SIZE - EEPROM_HEADER_SIZE - EEPROM_ENTRY_SIZE * index;
		const uint8_t *entry = eeprom_partition + entry_offset;
		if ((get_u32(entry) & EEPROM_ENTRY_STATE_MASK) != EEPROM_ENTRY_STATE_VALID)
			continue;

		uint32_t id = (is_eelite ? get_u16(entry + 4) : get_u32(entry + 4)) + id_offset;
		uint32_t size = is_eelite ? get_u16(entry + 8) : get_u32(entry + 8);
		struct eeprom_block *block = NULL;
		for (uint32_t i = 0; i < count && !block; i++) {
			if (blocks[i].id == id)
				block = &blocks[i];
		}
		if (!block || size == 0)
			continue;

		bool is_strided = size <= inline_max;
		uint32_t base;
		if (is_strided) {
			uint32_t reserved = EEPROM_CHUNK_SIZE + size + (size & ~(EEPROM_CHUNK_SIZE - 1));
			if (entry_offset < reserved)
				continue;
			base = eeprom_align_data_offset(entry_offset - reserved);
		} else {
			base = get_u32(entry + 12);
			if (base >= EEPROM_PARTITION_SIZE || size > EEPROM_PARTITION_SIZE - base)
				continue;
		}

		if (!is_eelite) {
			uint8_t version = eeprom_partition[eeprom_get_byte_offset(base, is_strided, 0)];
			uint32_t metadata_size = (version & 0x80) != 0 && version != 0xFF ? 6 : 1;
			if (size < metadata_size)
				continue;
			base = eeprom_get_byte_offset(base, is_strided, 1);
			size -= metadata_size;
		}

		block->size = MIN(size, EEPROM_BLOCK_MAX_SIZE);
		for (uint32_t i = 0; i < block->size; i++)
			block->data[i] = eeprom_partition[eeprom_get_byte_offset(base, is_strided, i)];
	}
}

static void fullflash_read_eeprom_blocks(
	const fullflash_reader_t *reader,
	struct eeprom_block *blocks,
	uint32_t count
) {
	for (uint32_t step = EEPROM_PARTITION_SIZE - EEPROM_STEP; step < reader->size; step += EEPROM_STEP) {
		enum eeprom_partition_type type = eeprom_read_partition_type(reader, step);
		if (type == EEPROM_PARTITION_NONE)
			continue;

		uint32_t partition = step - (EEPROM_PARTITION_SIZE - EEPROM_STEP);
		if (reader->read(reader->context, partition, eeprom_partition, sizeof(eeprom_partition)))
			eeprom_find_blocks(type, blocks, count);
	}
}


static bool fullflash_is_bkey(const struct eeprom_block *block, const fullflash_info_t *info) {
	if (block->size < FULLFLASH_KEY_SIZE || fullflash_is_erased(block->data, FULLFLASH_KEY_SIZE))
		return false;
	if (!info->has_hash)
		return true;

	md5_t md5;
	uint8_t digest[MD5_DIGEST_SIZE];
	md5_init(&md5);
	md5_update(&md5, block->data, FULLFLASH_KEY_SIZE);
	md5_finish(&md5, digest);
	return memcmp(digest, info->hash, sizeof(digest)) == 0;
}

static void fullflash_read_eeprom_info(const fullflash_reader_t *reader, fullflash_info_t *info) {
	struct eeprom_block blocks[EEPROM_REQUEST_COUNT] = {
		[EEPROM_REQUEST_IMEI] = { .id = EEPROM_BLOCK_IMEI },
		[EEPROM_REQUEST_IMEI_FULL] = { .id = EEPROM_BLOCK_IMEI_FULL },
		[EEPROM_REQUEST_BKEY] = { .id = EEPROM_BLOCK_BKEY },
		[EEPROM_REQUEST_BKEY_ALT] = { .id = EEPROM_BLOCK_BKEY_ALT },
		[EEPROM_REQUEST_SKEY] = { .id = EEPROM_BLOCK_SKEY },
	};
	fullflash_read_eeprom_blocks(reader, blocks, ARRAY_SIZE(blocks));

	const struct eeprom_block *imei = &blocks[EEPROM_REQUEST_IMEI];
	const struct eeprom_block *imei_full = &blocks[EEPROM_REQUEST_IMEI_FULL];
	if (info->imei[0] == 0 && imei->size == IMEI_BLOCK_SIZE)
		imei_decode_block(imei->data, false, info->imei);
	if (info->imei[0] == 0 && imei_full->size == IMEI_BLOCK_SIZE)
		imei_decode_block(imei_full->data, true, info->imei);

	for (uint32_t i = EEPROM_REQUEST_BKEY; i <= EEPROM_REQUEST_BKEY_ALT && !info->has_bkey; i++) {
		if (fullflash_is_bkey(&blocks[i], info)) {
			memcpy(info->bkey, blocks[i].data, FULLFLASH_KEY_SIZE);
			info->has_bkey = true;
		}
	}

	const struct eeprom_block *skey = &blocks[EEPROM_REQUEST_SKEY];
	if (skey->size >= FULLFLASH_SKEY_SIZE) {
		memcpy(info->skey, skey->data, FULLFLASH_SKEY_SIZE);
		info->has_skey = true;
	}
}

bool fullflash_read_info(const fullflash_reader_t *reader, bool with_keys, fullflash_info_t *info) {
	memset(info, 0, sizeof(*info));

	uint32_t magic;
	if (!fullflash_read_u32(reader, BOOTCORE_MAGIC_OFFSET, &magic))
		return false;

	const struct bootcore_layout *layout = magic == BOOTCORE_MAGIC ? fullflash_find_bootcore_layout(reader) : NULL;
	if (layout) {
		info->has_bootcore = true;
		info->bootcore_major = layout->version >> 8;
		info->bootcore_minor = layout->version & 0xFF;

		char imei[FULLFLASH_IMEI_LENGTH];
		if (reader->read(reader->context, layout->imei_offset, imei, sizeof(imei)) && fullflash_is_imei(imei))
			memcpy(info->imei, imei, sizeof(imei));

		bool has_hash = reader->read(reader->context, layout->hash_offset, info->hash, sizeof(info->hash));
		info->has_hash = has_hash && !fullflash_is_erased(info->hash, sizeof(info->hash));
	}

	fullflash_read_text(reader, FULLFLASH_MODEL_OFFSET, info->model);
	fullflash_read_text(reader, FULLFLASH_VENDOR_OFFSET, info->vendor);
	if (with_keys || info->imei[0] == 0)
		fullflash_read_eeprom_info(reader, info);
	return true;
}
