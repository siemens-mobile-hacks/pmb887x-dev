#include <pmb887x.h>
#include <i2c.h>
#include <gen/peripheral/pmic/D1094XX.h>

#include "test.h"

#define READ_COUNT		500
#define BLOCK_SIZE_MAX	9

static uint32_t count_completed_reads(uint32_t size, uint8_t identification) {
	for (uint32_t i = 0; i < READ_COUNT; i++) {
		uint8_t reg = D1094XX_IDENTIFICATION;
		uint8_t data[BLOCK_SIZE_MAX] = { 0 };

		if (!i2c_write(D1094XX_I2C_ADDR, &reg, sizeof(reg)))
			return i;
		if (!i2c_read(D1094XX_I2C_ADDR, data, size))
			return i;
		if (data[0] != identification)
			return i;
	}
	return READ_COUNT;
}

int main(void) {
	test_start("I2Cv1 library reads");
	i2c_init();

	uint8_t identification = 0;
	test_check("PMIC identification read completes",
		i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_IDENTIFICATION, &identification));
	printf("# PMIC identification: %02X\n", identification);

	test_category("Every read in a series reports its end");
	static const uint32_t SIZES[] = { 1, 4, 5, BLOCK_SIZE_MAX };
	for (size_t i = 0; i < ARRAY_SIZE(SIZES); i++) {
		printf("# Block size: %lu bytes\n", SIZES[i]);
		test_eq_u32("completed reads", READ_COUNT, count_completed_reads(SIZES[i], identification));
	}

	return test_finish();
}
