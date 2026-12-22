#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-board.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "test.h"

#define TEST_REG S1D13732_TRANSP_OVERLAY_KEY_COLOR_RED_DATA
#define OTHER_REG S1D13732_TRANSP_OVERLAY_KEY_COLOR_GREEN_DATA
#define CNF_PINS 0x03U
#define JPEG_QUALITY_DEFAULT 0x32U
#define GPIO_OUTPUTS (S1D13732_GPIO_CFG_0_GPIO0_CFG | S1D13732_GPIO_CFG_0_GPIO1_CFG)
#define LUT_VALUE 0x1234U
#define MEMORY_ADDRESS 0x100U

static void test_identification(void) {
	test_category("Identification");
	test_id_u32("product information", S1D13732_PRODUCT_ID, s1d13732_register_read(S1D13732_PRODUCT_INFO));
	test_eq_u32("configuration pins", CNF_PINS, s1d13732_register_read(S1D13732_CFG_PINS_STATUS));
}

static void test_hardware_reset(void) {
	test_category("Hardware reset");
	s1d13732_register_write(S1D13732_MEM_ADDR_1, 1);
	s1d13732_board_reset();
	test_eq_u32(
		"chip starts in power save",
		S1D13732_MISC_CFG_POWER_SAVE_MODE,
		s1d13732_register_read(S1D13732_MISC_CFG) & S1D13732_MISC_CFG_POWER_SAVE_MODE
	);
	test_eq_u32(
		"PLL starts disabled",
		S1D13732_PLL_2_DISABLE,
		s1d13732_register_read(S1D13732_PLL_2) & S1D13732_PLL_2_DISABLE
	);
	test_eq_u32("memory address is cleared", 0, s1d13732_register_read(S1D13732_MEM_ADDR_1));
}

static void test_soft_reset(void) {
	static const uint16_t PATTERN[] = { 0x1110, 0x2221, 0x3332, 0x4443 };
	static const uint16_t KEPT[] = {
		S1D13732_SD_IF_EN, S1D13732_PLL_CTRL, S1D13732_PLL_0, S1D13732_PLL_1, S1D13732_GPIO_CFG_0,
	};
	uint16_t before[ARRAY_SIZE(KEPT)], after[ARRAY_SIZE(KEPT)], memory[ARRAY_SIZE(PATTERN)];

	test_category("Software reset");
	s1d_memory_write(MEMORY_ADDRESS, PATTERN, sizeof(PATTERN));
	s1d13732_register_write(S1D13732_GPIO_CFG_0, GPIO_OUTPUTS);
	s1d13732_register_write(S1D13732_LUT1_DATA_0(0), LUT_VALUE);
	s1d13732_register_write(TEST_REG, 0x55);
	s1d13732_register_write(S1D13732_JPEG_ENCODE_QUALITY, 0x44);
	s1d13732_register_write(S1D13732_MEM_ADDR_1, 1);
	for (uint32_t i = 0; i < ARRAY_SIZE(KEPT); i++)
		before[i] = s1d13732_register_read(KEPT[i]);

	s1d13732_register_write(S1D13732_SW_RESET, 0);

	for (uint32_t i = 0; i < ARRAY_SIZE(KEPT); i++)
		after[i] = s1d13732_register_read(KEPT[i]);
	test_eq_memory("system and GPIO registers are kept", before, after, sizeof(before));
	test_eq_u32("GPIO configuration was set", GPIO_OUTPUTS, after[ARRAY_SIZE(KEPT) - 1]);
	test_eq_u32("LUT is kept", LUT_VALUE, s1d13732_register_read(S1D13732_LUT1_DATA_0(0)));
	test_eq_u32("display register is reset", 0, s1d13732_register_read(TEST_REG));
	test_eq_u32("JPEG quality is reset", JPEG_QUALITY_DEFAULT, s1d13732_register_read(S1D13732_JPEG_ENCODE_QUALITY));
	test_eq_u32("memory address is reset", 0, s1d13732_register_read(S1D13732_MEM_ADDR_1));
	s1d_memory_read(MEMORY_ADDRESS, memory, sizeof(memory));
	test_eq_memory("SRAM is kept", PATTERN, memory, sizeof(PATTERN));
	s1d13732_register_write(S1D13732_GPIO_CFG_0, 0);
}

static void test_held_select(void) {
	test_category("Chip select held for the whole transaction");
	s1d13732_register_write(TEST_REG, 0);

	s1d13732_host_select(true);
	s1d13732_host_send_command(S1D13732_COMMAND_WRITE);
	s1d13732_host_send_data(TEST_REG);
	s1d13732_host_send_data(0x56);
	s1d13732_host_select(false);
	test_eq_u32("register write", 0x56, s1d13732_register_read(TEST_REG));

	s1d13732_host_select(true);
	s1d13732_host_send_command(S1D13732_COMMAND_READ);
	s1d13732_host_send_data(TEST_REG);
	s1d13732_host_send_data(0);
	uint16_t value = s1d13732_host_exchange_command(S1D13732_COMMAND_READ_LAST);
	s1d13732_host_select(false);
	test_eq_u32("register read ended by a command", 0x56, value);

	s1d13732_host_select(true);
	s1d13732_host_send_command(S1D13732_COMMAND_READ);
	s1d13732_host_send_data(TEST_REG);
	s1d13732_host_send_data(0);
	value = s1d13732_host_exchange_data(0);
	s1d13732_host_select(false);
	test_eq_u32("register read ended by a data word", 0x56, value);
	test_eq_u32("next read is not disturbed", S1D13732_PRODUCT_ID, s1d13732_register_read(S1D13732_PRODUCT_INFO));
}

static void test_register_burst(void) {
	static const uint16_t WRITTEN[] = { 0x01, 0x02, 0x03 };
	static const uint16_t EXPECTED[] = { 0x12, 0x12, 0x12 };
	uint16_t actual[ARRAY_SIZE(EXPECTED)];

	test_category("Burst on one register");
	s1d13732_register_write(OTHER_REG, 0x34);
	s1d13732_burst_write(TEST_REG, WRITTEN, ARRAY_SIZE(WRITTEN));
	test_eq_u32("last word stays in the register", 0x03, s1d13732_register_read(TEST_REG));
	test_eq_u32("next register is not written", 0x34, s1d13732_register_read(OTHER_REG));

	s1d13732_register_write(TEST_REG, 0x12);
	s1d13732_burst_read(TEST_REG, actual, ARRAY_SIZE(actual));
	test_eq_memory("read repeats the register", EXPECTED, actual, sizeof(EXPECTED));
}

static void test_interrupted_command(void) {
	test_category("Interrupted commands");
	s1d13732_register_write(TEST_REG, 0x11);
	s1d13732_register_write(OTHER_REG, 0);

	s1d13732_host_select(true);
	s1d13732_host_send_command(S1D13732_COMMAND_WRITE);
	s1d13732_host_send_data(TEST_REG);
	s1d13732_host_select(false);
	test_eq_u32("write without data changes nothing", 0x11, s1d13732_register_read(TEST_REG));

	s1d13732_host_select(true);
	s1d13732_host_send_command(S1D13732_COMMAND_WRITE);
	s1d13732_host_send_data(TEST_REG);
	s1d13732_host_send_command(S1D13732_COMMAND_WRITE);
	s1d13732_host_send_data(OTHER_REG);
	s1d13732_host_send_data(0x77);
	s1d13732_host_select(false);
	test_eq_u32("replaced command changes nothing", 0x11, s1d13732_register_read(TEST_REG));
	test_eq_u32("replacing command works", 0x77, s1d13732_register_read(OTHER_REG));

	s1d13732_host_send_command(S1D13732_COMMAND_WRITE);
	s1d13732_host_send_data(TEST_REG);
	s1d13732_host_send_data(0x99);
	test_eq_u32("words without chip select are ignored", 0x11, s1d13732_register_read(TEST_REG));
}

int main(void) {
	test_start("S1D13732 host interface");
	s1d_init();
	test_identification();
	test_hardware_reset();
	s1d_start();
	test_soft_reset();
	test_held_select();
	test_register_burst();
	test_interrupted_command();
	return test_finish();
}
