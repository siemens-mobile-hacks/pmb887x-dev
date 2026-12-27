#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/camera.h"
#include "camera/camera-sensor.h"
#include "test.h"

#define STATUS_MASK (W218X_I2C_CNTL_0_I2C_DONE | W218X_I2C_CNTL_0_I2C_NACK | W218X_I2C_CNTL_0_I2C_HALT)
#define ABSENT_ADDRESS 0x42U
#define PRESCALE(high, low) (((high) << 8) | (low))
#define BUS_PRESCALE_STEP 8U
#define BUS_PRESCALE PRESCALE(BUS_PRESCALE_STEP, BUS_PRESCALE_STEP)
#define LIMIT_PRESCALE PRESCALE(2U, 2U)
#define TIME_LIMIT 0x10U
#define FIFO_DATA_BYTES 15U
#define GIVE_UP_US 400000U
#define WATCHDOG_US 20000U
#define POLL_US 200U
#define ABORT_US 900U
#define LATE_STATUS_US 5000U
#define BYTE_BITS 9U
#define ENDLESS_US 60000U
#define RUNNING_US 200U
#define PAD_STRENGTH (W218X_I2C_PAD_I2C_SRN | W218X_I2C_PAD_I2C_SRP | W218X_I2C_PAD_I2C_SP | W218X_I2C_PAD_I2C_SN)

struct transfer {
	uint32_t prescale;
	uint32_t address;
	uint32_t address_count;
	uint32_t data_count;
	uint32_t time_limit;
	uint32_t options;
	uint32_t cleared_control;
	uint32_t abort_us;
	uint32_t give_up_us;
	bool is_receive;
};

struct transfer_result {
	bool is_ended;
	uint32_t status;
	uint32_t go_clear_us;
	uint32_t elapsed_us;
};

static struct transfer default_transfer = {
	.prescale = BUS_PRESCALE,
	.address_count = 1,
	.data_count = 1,
	.time_limit = TIME_LIMIT,
	.give_up_us = GIVE_UP_US,
};

static struct transfer_result run_transfer(const struct transfer *transfer) {
	uint32_t control = W218X_I2C_CNTL_0_I2C_DRIVE_EN | W218X_I2C_CNTL_0_I2C_DRIVE_SEL |
		(transfer->prescale << W218X_I2C_CNTL_0_I2C_PRESCALE_SHIFT);
	control &= ~transfer->cleared_control;
	ati_mm_write(W218X_I2C_CNTL_0, control | W218X_I2C_CNTL_0_I2C_SOFT_RST | STATUS_MASK);
	ati_mm_write(W218X_I2C_CNTL_0, control | STATUS_MASK);
	ati_mm_write(W218X_I2C_DATA, transfer->address);
	ati_mm_write(W218X_I2C_DATA, 0);
	ati_mm_write(W218X_I2C_CNTL_1, transfer->options | transfer->data_count |
		(transfer->address_count << W218X_I2C_CNTL_1_I2C_ADDR_COUNT_SHIFT) |
		(transfer->time_limit << W218X_I2C_CNTL_1_I2C_TIME_LIMIT_SHIFT));
	control |= W218X_I2C_CNTL_0_I2C_START | W218X_I2C_CNTL_0_I2C_STOP | W218X_I2C_CNTL_0_I2C_GO |
		(transfer->is_receive ? W218X_I2C_CNTL_0_I2C_RECEIVE : 0);

	struct transfer_result result = { 0 };
	uint32_t watchdog_us = WATCHDOG_US;
	uint32_t abort_us = transfer->abort_us;
	stopwatch_t started = stopwatch_get();
	ati_mm_write(W218X_I2C_CNTL_0, control);
	do {
		uint32_t status = ati_mm_read(W218X_I2C_CNTL_0);
		result.elapsed_us = stopwatch_elapsed_us(started);
		result.status = status & STATUS_MASK;
		bool is_go_clear = (status & W218X_I2C_CNTL_0_I2C_GO) == 0;
		if (is_go_clear && result.go_clear_us == 0)
			result.go_clear_us = result.elapsed_us;
		result.is_ended = is_go_clear && (transfer->abort_us == 0 || result.status != 0);
		if (abort_us != 0 && result.elapsed_us > abort_us) {
			ati_mm_write(W218X_I2C_CNTL_0, control | W218X_I2C_CNTL_0_I2C_ABORT);
			abort_us = 0;
		}
		if (result.elapsed_us > watchdog_us) {
			test_watchdog_serve();
			watchdog_us += WATCHDOG_US;
		}
	} while (!result.is_ended && result.elapsed_us < transfer->give_up_us);
	return result;
}

static uint32_t get_limit_unit_us(uint32_t prescale) {
	uint32_t high = prescale >> 8;
	uint32_t low = prescale & 0xFF;
	return 2048 * low * (3 * high + 2) / 3 * 1000 / ATI_BOARD_REFERENCE_KHZ;
}

static void check_time_limit(uint32_t prescale, uint32_t time_limit) {
	struct transfer transfer = default_transfer;
	transfer.prescale = prescale;
	transfer.time_limit = time_limit;
	struct transfer_result result = run_transfer(&transfer);
	uint32_t expected_us = (time_limit / 2 + 1) * get_limit_unit_us(prescale);
	printf("# prescale 0x%04lX, limit 0x%02lX: %lu us, expected %lu us\n", prescale, time_limit, result.elapsed_us,
		expected_us);
	test_check("the transfer ends after I2C_TIME_LIMIT / 2 + 1 units", result.is_ended &&
		test_u32_in_interval(result.elapsed_us, expected_us * 95 / 100, expected_us * 105 / 100 + POLL_US));
	stopwatch_usleep_wd(LATE_STATUS_US);
	test_eq_u32("without a status bit, also later", 0, ati_mm_read(W218X_I2C_CNTL_0) & STATUS_MASK);
}

static void test_time_limit(void) {
	test_category("I2C_TIME_LIMIT on a bus held low");
	static const uint32_t LIMITS[] = { 0, 1, 2, 7, 0x10, 0x80, 0xFD };
	for (uint32_t i = 0; i < ARRAY_SIZE(LIMITS); i++)
		check_time_limit(LIMIT_PRESCALE, LIMITS[i]);
	static const uint32_t PRESCALES[] = { PRESCALE(2U, 8U), PRESCALE(8U, 2U), PRESCALE(4U, 4U), PRESCALE(8U, 8U) };
	for (uint32_t i = 0; i < ARRAY_SIZE(PRESCALES); i++)
		check_time_limit(PRESCALES[i], 2);

	struct transfer transfer = default_transfer;
	transfer.prescale = LIMIT_PRESCALE;
	transfer.time_limit = 0xFF;
	test_check("0xFF does not end the transfer", !run_transfer(&transfer).is_ended);
}

static uint32_t check_done(const char *name, const struct transfer *transfer, uint32_t status) {
	struct transfer_result result = run_transfer(transfer);
	printf("# %lu us\n", result.elapsed_us);
	test_check(name, result.is_ended && result.status == status);
	return result.elapsed_us;
}

static void test_counts(void) {
	test_category("I2C_DATA_COUNT and I2C_ADDR_COUNT");
	const uint32_t byte_us = BYTE_BITS * 4 * BUS_PRESCALE_STEP * BUS_PRESCALE_STEP * 1000 / ATI_BOARD_REFERENCE_KHZ;
	struct transfer transfer = default_transfer;
	uint32_t one_us = check_done("one data byte", &transfer, W218X_I2C_CNTL_0_I2C_DONE);
	transfer.data_count = FIFO_DATA_BYTES;
	uint32_t full_us = check_done("15 data bytes", &transfer, W218X_I2C_CNTL_0_I2C_DONE);
	uint32_t expected_us = (FIFO_DATA_BYTES - 1) * byte_us;
	test_check("a byte takes 9 SCL periods",
		test_u32_in_interval(full_us - one_us, expected_us, expected_us * 11 / 10));
	transfer.data_count = FIFO_DATA_BYTES + 1;
	uint32_t over_us = check_done("16 data bytes", &transfer, W218X_I2C_CNTL_0_I2C_DONE);
	test_check("take as long as 15", test_u32_in_interval(over_us, full_us - POLL_US, full_us + POLL_US));

	transfer.data_count = 1;
	for (uint32_t count = 1; count < 4; count++) {
		transfer.address_count = count;
		uint32_t low_us = check_done("ADDR_COUNT 1 to 3", &transfer, W218X_I2C_CNTL_0_I2C_DONE);
		transfer.address_count = count + 4;
		uint32_t high_us = check_done("the same with bit 2 set", &transfer, W218X_I2C_CNTL_0_I2C_DONE);
		test_check("bit 2 changes nothing", test_u32_in_interval(high_us, low_us - POLL_US, low_us + POLL_US));
	}
}

static void test_acknowledge_wait(void) {
	test_category("I2C_ACK_WAIT and I2C_ACK_COUNT");
	const uint32_t count = W218X_I2C_CNTL_1_I2C_ACK_COUNT;
	struct transfer transfer = default_transfer;
	uint32_t plain_us = check_done("without them", &transfer, W218X_I2C_CNTL_0_I2C_DONE);
	transfer.options = W218X_I2C_CNTL_1_I2C_ACK_WAIT;
	uint32_t wait_us = check_done("ACK_WAIT with count 0", &transfer, W218X_I2C_CNTL_0_I2C_DONE);
	test_check("adds nothing", test_u32_in_interval(wait_us, plain_us - POLL_US, plain_us + POLL_US));
	transfer.options = W218X_I2C_CNTL_1_I2C_ACK_WAIT | count;
	uint32_t long_us = check_done("ACK_WAIT with the largest count", &transfer, W218X_I2C_CNTL_0_I2C_DONE);
	test_check("makes the transfer longer", long_us > plain_us + 2 * POLL_US);
	transfer.address = ABSENT_ADDRESS;
	check_done("an absent address still ends with NACK", &transfer, W218X_I2C_CNTL_0_I2C_NACK);

	transfer = default_transfer;
	transfer.time_limit = 1;
	transfer.options = count;
	check_done("a count without ACK_WAIT runs into the time limit", &transfer, 0);
	transfer = default_transfer;
	check_done("the next transfer works", &transfer, W218X_I2C_CNTL_0_I2C_DONE);
}

static void test_abort(void) {
	test_category("I2C_ABORT");
	struct transfer transfer = default_transfer;
	transfer.data_count = FIFO_DATA_BYTES;
	uint32_t write_us = check_done("a write without it", &transfer, W218X_I2C_CNTL_0_I2C_DONE);
	transfer.abort_us = ABORT_US;
	struct transfer_result result = run_transfer(&transfer);
	printf("# write: GO clears at %lu us, status %lu at %lu us\n", result.go_clear_us, result.status,
		result.elapsed_us);
	test_check("an aborted write clears GO at once", result.is_ended && result.go_clear_us < 2 * ABORT_US);
	test_eq_u32("and reports I2C_DONE", W218X_I2C_CNTL_0_I2C_DONE, result.status);
	test_check("only when the whole write would have ended",
		test_u32_in_interval(result.elapsed_us, write_us - POLL_US, write_us + POLL_US));

	transfer.address |= 1;
	transfer.is_receive = true;
	result = run_transfer(&transfer);
	printf("# read: GO clears at %lu us, status %lu at %lu us\n", result.go_clear_us, result.status, result.elapsed_us);
	test_check("an aborted read ends early", result.is_ended && result.elapsed_us < 2 * ABORT_US);
	test_eq_u32("with I2C_NACK", W218X_I2C_CNTL_0_I2C_NACK, result.status);
	check_done("the next transfer works", &default_transfer, W218X_I2C_CNTL_0_I2C_DONE);
}

static struct transfer_result run_prescaled(uint8_t high, uint8_t low) {
	struct transfer transfer = default_transfer;
	transfer.prescale = PRESCALE(high, low);
	transfer.time_limit = 0xFF;
	transfer.give_up_us = ENDLESS_US;
	test_watchdog_reset();
	return run_transfer(&transfer);
}

/* The cut transfer can leave the sensor in the middle of a byte, so the next address may get no acknowledge. */
static void test_prescale(void) {
	test_category("I2C_PRESCALE");
	static const uint8_t FACTORS[] = { 2, 4, 5, 0x10, 0x40 };
	uint32_t failed = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(FACTORS) * ARRAY_SIZE(FACTORS); i++) {
		uint8_t high = FACTORS[i / ARRAY_SIZE(FACTORS)];
		uint8_t low = FACTORS[i % ARRAY_SIZE(FACTORS)];
		struct transfer_result result = run_prescaled(high, low);
		if (result.status == W218X_I2C_CNTL_0_I2C_DONE)
			continue;
		printf("# high 0x%02X, low 0x%02X: status %lu after %lu us\n", high, low, result.status, result.elapsed_us);
		failed++;
	}
	test_eq_u32("factors from 2 on transfer", 0, failed);

	static const uint8_t ENDLESS[][2] = { { 0, 0 }, { 0, 0x40 }, { 0x40, 0 }, { 1, 1 }, { 1, 0x40 }, { 0x40, 1 } };
	for (uint32_t i = 0; i < ARRAY_SIZE(ENDLESS); i++) {
		struct transfer_result result = run_prescaled(ENDLESS[i][0], ENDLESS[i][1]);
		printf("# high 0x%02X, low 0x%02X\n", ENDLESS[i][0], ENDLESS[i][1]);
		test_check("a factor of 0 or 1 never ends the transfer", !result.is_ended);
		result = run_transfer(&default_transfer);
		test_check("the first transfer after I2C_SOFT_RST ends with a status", result.is_ended && result.status != 0);
		check_done("the second one works", &default_transfer, W218X_I2C_CNTL_0_I2C_DONE);
	}
}

static void test_pads(void) {
	test_category("Pads");
	static const struct {
		const char *name;
		uint32_t offset;
		uint32_t bits;
		bool is_set;
		bool is_connected;
	} CASES[] = {
		{ "without I2C_SCHMEN the bus is dead", W218X_I2C_PAD, W218X_I2C_PAD_I2C_SCHMEN, false, false },
		{ "I2C_PAD.UNK11 kills it", W218X_I2C_PAD, W218X_I2C_PAD_UNK11, true, false },
		{ "CAMERA_CNTL.UNK2 kills it", W218X_CAMERA_CNTL, W218X_CAMERA_CNTL_UNK2, true, false },
		{ "it works with every drive strength bit set", W218X_I2C_PAD, PAD_STRENGTH, true, true },
		{ "it works with every drive strength bit clear", W218X_I2C_PAD, PAD_STRENGTH, false, true },
		{ "I2C_SEL changes nothing", W218X_I2C_CNTL_1, W218X_I2C_CNTL_1_I2C_SEL, true, true },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct transfer transfer = default_transfer;
		uint32_t value = ati_mm_read(CASES[i].offset);
		if (CASES[i].offset == W218X_I2C_CNTL_1) {
			transfer.options = CASES[i].bits;
		} else {
			ati_mm_write(CASES[i].offset, CASES[i].is_set ? value | CASES[i].bits : value & ~CASES[i].bits);
		}
		struct transfer_result result = run_transfer(&transfer);
		printf("# status %lu after %lu us\n", result.status, result.elapsed_us);
		test_eq_u32(CASES[i].name, CASES[i].is_connected ? W218X_I2C_CNTL_0_I2C_DONE : 0, result.status);
		ati_mm_write(CASES[i].offset, value);
		run_transfer(&default_transfer);
		check_done("the second transfer after it works", &default_transfer, W218X_I2C_CNTL_0_I2C_DONE);
	}
}

static void test_drive(void) {
	test_category("I2C_DRIVE_EN and I2C_DRIVE_SEL");
	static const struct {
		const char *name;
		uint32_t cleared;
	} CASES[] = {
		{ "without I2C_DRIVE_EN", W218X_I2C_CNTL_0_I2C_DRIVE_EN },
		{ "without I2C_DRIVE_SEL", W218X_I2C_CNTL_0_I2C_DRIVE_SEL },
		{ "without both", W218X_I2C_CNTL_0_I2C_DRIVE_EN | W218X_I2C_CNTL_0_I2C_DRIVE_SEL },
	};
	uint32_t driven_us = check_done("both set", &default_transfer, W218X_I2C_CNTL_0_I2C_DONE);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		struct transfer transfer = default_transfer;
		transfer.cleared_control = CASES[i].cleared;
		uint32_t elapsed_us = check_done(CASES[i].name, &transfer, W218X_I2C_CNTL_0_I2C_DONE);
		test_check("the transfer takes the same time",
			test_u32_in_interval(elapsed_us, driven_us - POLL_US, driven_us + POLL_US));
	}
}

static void check_running_flag(const char *name, uint32_t give_up_us) {
	struct transfer transfer = default_transfer;
	transfer.give_up_us = give_up_us;
	bool is_ended = run_transfer(&transfer).is_ended;
	uint32_t pad = ati_mm_read(W218X_I2C_PAD);
	test_check(name, !is_ended && (pad & W218X_I2C_PAD_UNK12) != 0);
}

static void test_running_flag(void) {
	test_category("I2C_PAD.UNK12");
	check_running_flag("is set during a transfer", RUNNING_US);
	stopwatch_usleep_wd(LATE_STATUS_US);
	test_eq_u32("clear after its end", 0, ati_mm_read(W218X_I2C_PAD) & W218X_I2C_PAD_UNK12);
	ati_mm_update(W218X_I2C_PAD, W218X_I2C_PAD_I2C_SCHMEN, 0);
	check_running_flag("set while a transfer waits for the time limit", LATE_STATUS_US);
	ati_mm_update(W218X_I2C_PAD, 0, W218X_I2C_PAD_I2C_SCHMEN);
}

int main(void) {
	test_start("ATI I2C limits");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_time_limit();

	uint32_t id = 0;
	ati_camera_start();
	const struct camera_sensor *sensor = camera_sensor_detect(&id);
	if (!test_check("a camera sensor answers", sensor != NULL)) {
		ati_camera_stop();
		return test_finish();
	}
	default_transfer.address = sensor->address << 1;
	test_counts();
	test_acknowledge_wait();
	test_abort();
	test_prescale();
	test_pads();
	test_drive();
	test_running_flag();
	ati_camera_stop();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
