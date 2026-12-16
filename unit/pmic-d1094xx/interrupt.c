#include <pmb887x.h>
#include <pmic/D1094XX.h>

#include "i2c.h"
#include "test.h"

#define CHARGER_LINE "DTR"
#define STATUS_READ_US 5000
#define MAX_PENDING_EVENTS 8

#ifdef PMB8875
#define PM_INT_EDGE SCU_EXTI_EDGE_EXT5
#define PM_INT_EDGE_RISING SCU_EXTI_EDGE_EXT5_RISING
#define PM_INT_EDGE_FALLING SCU_EXTI_EDGE_EXT5_FALLING
#else
#define PM_INT_EDGE SCU_EXTI_EDGE_PM_INT
#define PM_INT_EDGE_RISING SCU_EXTI_EDGE_PM_INT_RISING
#define PM_INT_EDGE_FALLING SCU_EXTI_EDGE_PM_INT_FALLING
#endif

#define ALL_EDGES ( \
	SCU_EXTI_EDGE_EXT0 | SCU_EXTI_EDGE_EXT1 | SCU_EXTI_EDGE_EXT2 | SCU_EXTI_EDGE_EXT3 | SCU_EXTI_EDGE_EXT4 | \
	SCU_EXTI_EDGE_EXT5 | SCU_EXTI_EDGE_EXT6 | SCU_EXTI_EDGE_EXT7 | SCU_EXTI_EDGE_PM_INT \
)

struct edge_case {
	const char *name;
	uint32_t edge;
	uint8_t mask;
	uint32_t request_on_event;
	uint32_t request_on_status_read;
};

static const struct edge_case CASES[] = {
	{ "Rising PM_INT", PM_INT_EDGE_RISING, 0, MOD_SRC_SRR, 0 },
	{ "Falling PM_INT", PM_INT_EDGE_FALLING, 0, 0, MOD_SRC_SRR },
	{ "Every edge field except PM_INT", ALL_EDGES & ~PM_INT_EDGE, 0, 0, 0 },
	{ "Masked charger event", PM_INT_EDGE, D1094XX_IRQ_STATUS_1_CHARGER, 0, 0 },
};

static uint8_t read_reg(uint8_t reg) {
	uint8_t value = 0;
	if (!i2c_smbus_read_byte(D1094XX_I2C_ADDR, reg, &value))
		test_check("PMIC register read", false);
	return value;
}

static void write_reg(uint8_t reg, uint8_t value) {
	if (!i2c_smbus_write_byte(D1094XX_I2C_ADDR, reg, value))
		test_check("PMIC register write", false);
}

static uint8_t read_status(uint8_t reg) {
	uint8_t status = read_reg(reg);
	stopwatch_usleep_wd(STATUS_READ_US);
	return status;
}

static uint8_t read_irq_status(void) {
	uint8_t status = read_status(D1094XX_IRQ_STATUS_1);
	read_status(D1094XX_IRQ_STATUS_2);
	return status;
}

static uint32_t take_request(void) {
	uint32_t request = SCU_PM_INT_SRC & MOD_SRC_SRR;
	SCU_PM_INT_SRC = MOD_SRC_CLRR;
	return request;
}

static bool drain_pending_events(void) {
	SCU_EXTI_EDGE = PM_INT_EDGE_RISING;
	for (uint32_t i = 0; i < MAX_PENDING_EVENTS; i++) {
		take_request();
		read_irq_status();
		if (!take_request())
			return true;
	}
	return false;
}

static void test_charger_event(const struct edge_case *test_case, bool connected) {
	bool host_is_ready = test_set_host_line(CHARGER_LINE, connected);
	test_check(connected ? "host connects the charger" : "host disconnects the charger", host_is_ready);
	test_eq_u32("request on the charger event", test_case->request_on_event, take_request());
	uint8_t status = read_irq_status();
	test_eq_u32("request on the status read", test_case->request_on_status_read, take_request());
	if (test_case->mask == 0) {
		test_eq_u32(
			"IRQ_STATUS_1 reports the charger",
			connected ? D1094XX_IRQ_STATUS_1_CHARGER : 0,
			status & D1094XX_IRQ_STATUS_1_CHARGER
		);
	}
}

static void prepare_charger_events(uint32_t edge) {
	write_reg(D1094XX_IRQ_MASK_1, 0);
	test_set_host_line(CHARGER_LINE, false);
	test_check("earlier events stop", drain_pending_events());
	SCU_EXTI_EDGE = edge;
	take_request();
}

static void test_status_acknowledge(void) {
	test_category("Status read that acknowledges the charger");
	prepare_charger_events(PM_INT_EDGE_FALLING);
	test_set_host_line(CHARGER_LINE, true);
	read_status(D1094XX_IRQ_STATUS_2);
	test_eq_u32("IRQ_STATUS_2 leaves PM_INT high", 0, take_request());
	read_status(D1094XX_IRQ_STATUS_1);
	test_eq_u32("IRQ_STATUS_1 lowers PM_INT", MOD_SRC_SRR, take_request());
}

static void test_second_event(void) {
	test_category("Second event before the status read");
	prepare_charger_events(PM_INT_EDGE_RISING);
	test_set_host_line(CHARGER_LINE, true);
	test_eq_u32("first event raises PM_INT", MOD_SRC_SRR, take_request());
	test_set_host_line(CHARGER_LINE, false);
	test_eq_u32("second event waits", 0, take_request());
	test_eq_u32("first read returns the first state", D1094XX_IRQ_STATUS_1_CHARGER, read_status(D1094XX_IRQ_STATUS_1));
	test_eq_u32("first read raises PM_INT again", MOD_SRC_SRR, take_request());
	test_eq_u32("second read returns the current state", 0, read_status(D1094XX_IRQ_STATUS_1));
	test_eq_u32("second read raises nothing", 0, take_request());

	test_category("State restored before the status read");
	test_set_host_line(CHARGER_LINE, true);
	test_set_host_line(CHARGER_LINE, false);
	test_set_host_line(CHARGER_LINE, true);
	take_request();
	test_eq_u32("read returns the restored state", D1094XX_IRQ_STATUS_1_CHARGER, read_status(D1094XX_IRQ_STATUS_1));
	test_eq_u32("restored state raises nothing", 0, take_request());
}

static void test_mask_pending(void) {
	test_category("Mask of a pending event");
	prepare_charger_events(PM_INT_EDGE);
	test_set_host_line(CHARGER_LINE, true);
	take_request();
	write_reg(D1094XX_IRQ_MASK_1, D1094XX_IRQ_STATUS_1_CHARGER);
	stopwatch_usleep_wd(STATUS_READ_US);
	test_eq_u32("mask lowers PM_INT", MOD_SRC_SRR, take_request());
	write_reg(D1094XX_IRQ_MASK_1, 0);
	stopwatch_usleep_wd(STATUS_READ_US);
	test_eq_u32("unmask does not raise PM_INT", 0, take_request());
}

int main(void) {
	test_start("D1094XX PM_INT interrupt");
	i2c_init();
	uint8_t initial_mask = read_reg(D1094XX_IRQ_MASK_1);
	SCU_EXTI_FILTER = 0;
	test_set_host_line(CHARGER_LINE, false);
	test_check("events from the boot stop", drain_pending_events());

	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		test_category(CASES[i].name);
		write_reg(D1094XX_IRQ_MASK_1, CASES[i].mask);
		read_irq_status();
		SCU_EXTI_EDGE = CASES[i].edge;
		take_request();
		test_charger_event(&CASES[i], true);
		test_charger_event(&CASES[i], false);
	}
	test_status_acknowledge();
	test_second_event();
	test_mask_pending();

	test_set_host_line(CHARGER_LINE, false);
	drain_pending_events();
	SCU_EXTI_EDGE = 0;
	write_reg(D1094XX_IRQ_MASK_1, initial_mask);
	take_request();
	return test_finish();
}
