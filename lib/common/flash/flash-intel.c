#include "flash-driver.h"

#define INTEL_OTP_OFFSET			0x100
#define INTEL_OTP_SIZE				0x700
#define INTEL_CFI_DUMP_WORDS		384
#define INTEL_M18_EFA_SIZE			0x8000
#define INTEL_LOCK_STATUS_WORD		0x02
#define INTEL_LOCK_STATUS_LOCKED	BIT(0)
#define INTEL_STATUS_READY			BIT(7)
#define INTEL_STATUS_ERRORS			(BIT(1) | BIT(3) | BIT(4) | BIT(5) | BIT(8) | BIT(9))

enum intel_command {
	INTEL_ERASE_SETUP = 0x20,
	INTEL_CLEAR_STATUS = 0x50,
	INTEL_LOCK_SETUP = 0x60,
	INTEL_READ_ID = 0x90,
	INTEL_READ_EFA = 0x94,
	INTEL_CONFIRM = 0xD0,
	INTEL_BUFFERED_PROGRAM = 0xE8,
	INTEL_M18_BUFFERED_PROGRAM = 0xE9,
	INTEL_READ_ARRAY = 0xFF,
};

static void intel_space_enter(const flash_chip_t *chip, enum flash_space space) {
	MMIO16(chip->address) = space == FLASH_SPACE_EFA ? INTEL_READ_EFA : INTEL_READ_ID;
}

static void intel_space_leave(const flash_chip_t *chip, __attribute__((unused)) enum flash_space _space) {
	MMIO16(chip->address) = INTEL_READ_ARRAY;
}

static void intel_dump_cfi(const flash_chip_t *chip, uint16_t *words) {
	MMIO16(chip->address) = INTEL_READ_ID;
	for (uint32_t i = 0; i < INTEL_CFI_DUMP_WORDS; i++)
		words[i] = MMIO16(chip->address + i * sizeof(uint16_t));
	MMIO16(chip->address) = INTEL_READ_ARRAY;
}

static void intel_chip_init(flash_chip_t *chip) {
	MMIO16(chip->address) = INTEL_READ_ID;
	chip->vid = MMIO16(chip->address);
	chip->pid[0] = MMIO16(chip->address + sizeof(uint16_t));
	MMIO16(chip->address) = INTEL_READ_ARRAY;
	chip->efa_size = chip->command_set == FLASH_COMMAND_SET_INTEL_M18 ? INTEL_M18_EFA_SIZE : 0;
}

static flash_result_t intel_operation_wait(uint32_t address, uint32_t timeout_ms) {
	flash_result_t result = { .status = FLASH_STATUS_TIMEOUT, .address = address };
	stopwatch_t start = stopwatch_get();

	uint16_t status;
	do {
		flash_idle_handler();
		status = MMIO16(address);
	} while ((status & INTEL_STATUS_READY) == 0 && stopwatch_elapsed_ms(start) <= timeout_ms);

	MMIO16(address) = INTEL_CLEAR_STATUS;
	MMIO16(address) = INTEL_READ_ARRAY;
	if ((status & INTEL_STATUS_READY) == 0)
		return result;
	result.status = (status & INTEL_STATUS_ERRORS) == 0 ? FLASH_STATUS_DONE : FLASH_STATUS_FAILED;
	result.device_status = status;
	return result;
}

static bool intel_block_unlock(__attribute__((unused)) const flash_chip_t *_chip, uint32_t address) {
	MMIO16(address) = INTEL_LOCK_SETUP;
	MMIO16(address) = INTEL_CONFIRM;
	MMIO16(address) = INTEL_READ_ID;
	uint16_t lock_status = MMIO16(address + INTEL_LOCK_STATUS_WORD * sizeof(uint16_t));
	MMIO16(address) = INTEL_READ_ARRAY;
	return (lock_status & INTEL_LOCK_STATUS_LOCKED) == 0;
}

static flash_result_t intel_block_erase(const flash_chip_t *chip, uint32_t address) {
	MMIO16(address) = INTEL_CLEAR_STATUS;
	MMIO16(address) = INTEL_ERASE_SETUP;
	MMIO16(address) = INTEL_CONFIRM;
	return intel_operation_wait(address, chip->erase_timeout_ms);
}

static flash_result_t intel_buffer_program(
	const flash_chip_t *chip,
	uint32_t address,
	const uint8_t *data,
	uint32_t size
) {
	bool is_m18 = chip->command_set == FLASH_COMMAND_SET_INTEL_M18;

	MMIO16(address) = INTEL_CLEAR_STATUS;
	MMIO16(address) = is_m18 ? INTEL_M18_BUFFERED_PROGRAM : INTEL_BUFFERED_PROGRAM;
	stopwatch_t start = stopwatch_get();
	while ((MMIO16(address) & INTEL_STATUS_READY) == 0) {
		if (stopwatch_elapsed_ms(start) > chip->program_timeout_ms) {
			MMIO16(address) = INTEL_READ_ARRAY;
			return (flash_result_t) { .status = FLASH_STATUS_TIMEOUT, .address = address };
		}
	}

	MMIO16(address) = size / sizeof(uint16_t) - 1;
	for (uint32_t offset = 0; offset < size; offset += sizeof(uint16_t))
		MMIO16(address + offset) = data[offset] | (data[offset + 1] << 8);
	MMIO16(address) = INTEL_CONFIRM;
	return intel_operation_wait(address, chip->program_timeout_ms);
}

const flash_driver_t flash_intel_driver = {
	.otp_offset = INTEL_OTP_OFFSET,
	.otp_size = INTEL_OTP_SIZE,
	.cfi_dump_words = INTEL_CFI_DUMP_WORDS,
	.chip_init = intel_chip_init,
	.dump_cfi = intel_dump_cfi,
	.space_enter = intel_space_enter,
	.space_leave = intel_space_leave,
	.block_unlock = intel_block_unlock,
	.block_erase = intel_block_erase,
	.buffer_program = intel_buffer_program,
};
