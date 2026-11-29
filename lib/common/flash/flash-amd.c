#include "flash-driver.h"

#define AMD_OTP_SIZE				0x200
#define AMD_STATUS_TOGGLE			(1 << 6)
#define AMD_STATUS_BUFFER_ABORT		(1 << 1)
#define AMD_STATUS_TIME_EXCEEDED	(1 << 5)
#define AMD_PROTECTION_CLEAR		(1 << 0)
#define AMD_AUTOSELECT_WORDS		16
#define AMD_CFI_DUMP_WORDS			256
#define AMD_PRI_PROTECTION_SCHEME	0x09
#define AMD_ADVANCED_PROTECTION		0x08
#define AMD_QUERY_PRIMARY_TABLE		0x15

enum amd_command {
	AMD_EXIT_CONFIRM = 0x00,
	AMD_DYB_CLEAR = 0x01,
	AMD_WRITE_BUFFER_LOAD = 0x25,
	AMD_WRITE_BUFFER_CONFIRM = 0x29,
	AMD_SECTOR_ERASE = 0x30,
	AMD_UNLOCK2 = 0x55,
	AMD_ERASE_SETUP = 0x80,
	AMD_SECSI_ENTRY = 0x88,
	AMD_AUTOSELECT = 0x90,
	AMD_EXIT = 0x90,
	AMD_DYB_MODIFY = 0xA0,
	AMD_UNLOCK1 = 0xAA,
	AMD_PPB_ENTRY = 0xC0,
	AMD_DYB_ENTRY = 0xE0,
	AMD_RESET = 0xF0,
};

enum amd_autoselect_word {
	AMD_AUTOSELECT_MANUFACTURER = 0x00,
	AMD_AUTOSELECT_DEVICE1 = 0x01,
	AMD_AUTOSELECT_DEVICE2 = 0x0E,
	AMD_AUTOSELECT_DEVICE3 = 0x0F,
};

enum amd_address {
	AMD_ADDRESS_UNLOCK2 = 0x2AA * sizeof(uint16_t),
	AMD_ADDRESS_COMMAND = 0x555 * sizeof(uint16_t),
};

static void amd_unlock(uint32_t bank_address) {
	flash_write_word(bank_address + AMD_ADDRESS_COMMAND, AMD_UNLOCK1);
	flash_write_word(bank_address + AMD_ADDRESS_UNLOCK2, AMD_UNLOCK2);
}

static void amd_write_command(uint32_t bank_address, enum amd_command command) {
	amd_unlock(bank_address);
	flash_write_word(bank_address + AMD_ADDRESS_COMMAND, command);
}

static void amd_exit_command_set(uint32_t address) {
	flash_write_word(address, AMD_EXIT);
	flash_write_word(address, AMD_EXIT_CONFIRM);
}

static void amd_space_enter(const flash_chip_t *chip, __attribute__((unused)) enum flash_space _space) {
	amd_write_command(chip->address, AMD_SECSI_ENTRY);
}

static void amd_space_leave(const flash_chip_t *chip, __attribute__((unused)) enum flash_space _space) {
	amd_write_command(chip->address, AMD_EXIT);
	flash_write_word(chip->address, AMD_EXIT_CONFIRM);
}

static void amd_dump_cfi(const flash_chip_t *chip, uint16_t *words) {
	amd_write_command(chip->address, AMD_AUTOSELECT);
	for (uint32_t i = 0; i < AMD_AUTOSELECT_WORDS; i++)
		words[i] = flash_read_word(chip->address + i * sizeof(uint16_t));
	flash_write_word(chip->address, AMD_RESET);

	flash_write_word(chip->address + AMD_ADDRESS_COMMAND, FLASH_READ_QUERY);
	for (uint32_t i = AMD_AUTOSELECT_WORDS; i < AMD_CFI_DUMP_WORDS; i++)
		words[i] = flash_read_word(chip->address + i * sizeof(uint16_t));
	flash_write_word(chip->address, AMD_RESET);
}

static void amd_chip_init(flash_chip_t *chip) {
	uint16_t words[AMD_CFI_DUMP_WORDS];
	amd_dump_cfi(chip, words);
	chip->vid = words[AMD_AUTOSELECT_MANUFACTURER];
	chip->pid[0] = words[AMD_AUTOSELECT_DEVICE1];
	chip->pid[1] = words[AMD_AUTOSELECT_DEVICE2];
	chip->pid[2] = words[AMD_AUTOSELECT_DEVICE3];

	uint32_t primary_table_low = words[AMD_QUERY_PRIMARY_TABLE] & 0xFF;
	uint32_t primary_table = primary_table_low | ((words[AMD_QUERY_PRIMARY_TABLE + 1] & 0xFF) << 8);
	bool has_primary_table = primary_table + AMD_PRI_PROTECTION_SCHEME < AMD_CFI_DUMP_WORDS &&
		(words[primary_table] & 0xFF) == 'P' && (words[primary_table + 1] & 0xFF) == 'R' &&
		(words[primary_table + 2] & 0xFF) == 'I';
	chip->has_dyb = has_primary_table &&
		(words[primary_table + AMD_PRI_PROTECTION_SCHEME] & 0xFF) == AMD_ADVANCED_PROTECTION;
}

static bool amd_is_toggling(uint32_t address, uint16_t *status) {
	uint16_t previous = flash_read_word(address);
	*status = flash_read_word(address);
	return ((previous ^ *status) & AMD_STATUS_TOGGLE) != 0;
}

static flash_result_t amd_operation_wait(
	uint32_t bank_address,
	uint32_t address,
	uint16_t error_mask,
	uint32_t timeout_ms
) {
	flash_result_t result = { .status = FLASH_STATUS_DONE, .address = address };
	uint32_t start_ms = flash_host.get_time_ms();

	do {
		uint16_t status;
		flash_host.idle();
		if (!amd_is_toggling(address, &status))
			return result;
		if ((status & error_mask) == 0)
			continue;
		if (!amd_is_toggling(address, &status))
			return result;

		amd_write_command(bank_address, AMD_RESET);
		flash_write_word(address, AMD_RESET);
		result.status = FLASH_STATUS_FAILED;
		result.device_status = status;
		return result;
	} while (flash_host.get_time_ms() - start_ms <= timeout_ms);

	flash_write_word(address, AMD_RESET);
	result.status = FLASH_STATUS_TIMEOUT;
	return result;
}

static bool amd_is_protection_clear(uint32_t sector_address, enum amd_command entry) {
	amd_write_command(sector_address, entry);
	uint16_t status = flash_read_word(sector_address);
	amd_exit_command_set(sector_address);
	return (status & AMD_PROTECTION_CLEAR) != 0;
}

static bool amd_block_unlock(const flash_block_t *block) {
	uint32_t address = block->address;
	if (!block->chip->has_dyb)
		return true;

	amd_write_command(address, AMD_DYB_ENTRY);
	flash_write_word(address, AMD_DYB_MODIFY);
	flash_write_word(address, AMD_DYB_CLEAR);
	amd_exit_command_set(address);
	return amd_is_protection_clear(address, AMD_DYB_ENTRY) && amd_is_protection_clear(address, AMD_PPB_ENTRY);
}

static flash_result_t amd_block_erase(const flash_block_t *block) {
	amd_write_command(block->address, AMD_ERASE_SETUP);
	amd_unlock(block->address);
	flash_write_word(block->address, AMD_SECTOR_ERASE);
	return amd_operation_wait(block->address, block->address, AMD_STATUS_TIME_EXCEEDED, block->chip->erase_timeout_ms);
}

static flash_result_t amd_block_program(
	const flash_block_t *block,
	uint32_t offset,
	const uint8_t *data,
	uint32_t size
) {
	uint32_t address = block->address + offset;

	amd_unlock(block->address);
	flash_write_word(address, AMD_WRITE_BUFFER_LOAD);
	flash_write_word(address, size / sizeof(uint16_t) - 1);
	for (uint32_t i = 0; i < size; i += sizeof(uint16_t))
		flash_write_word(address + i, data[i] | (data[i + 1] << 8));
	flash_write_word(address, AMD_WRITE_BUFFER_CONFIRM);

	uint32_t last_word_address = address + size - sizeof(uint16_t);
	uint16_t error_mask = AMD_STATUS_TIME_EXCEEDED | AMD_STATUS_BUFFER_ABORT;
	uint32_t timeout_ms = block->chip->program_timeout_ms;
	flash_result_t result = amd_operation_wait(block->address, last_word_address, error_mask, timeout_ms);
	result.address = address;
	return result;
}

const flash_driver_t flash_amd_driver = {
	.otp_offset = 0,
	.otp_size = AMD_OTP_SIZE,
	.cfi_dump_words = AMD_CFI_DUMP_WORDS,
	.chip_init = amd_chip_init,
	.dump_cfi = amd_dump_cfi,
	.space_enter = amd_space_enter,
	.space_leave = amd_space_leave,
	.block_unlock = amd_block_unlock,
	.block_erase = amd_block_erase,
	.block_program = amd_block_program,
};
