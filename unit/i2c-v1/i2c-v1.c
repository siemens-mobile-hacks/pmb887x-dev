#include <pmb887x.h>

#include "test.h"

#ifdef PMB8875

#define I2C_WAIT_ITERATIONS 300000
#define I2C_MAX_IRQS 128
/* Six bytes: a transfer that never raises IRQD must not run on through the PMIC registers. */
#define I2C_STATUS_TIMEOUT_US 2200
#define I2C_MODULE_CLOCK (16 << MOD_CLC_RMC_SHIFT)
#define PMIC_I2C_ADDR 0x31
#define PMIC_LED_CONTROL_REG 0x14
/* Amplifier path 2 gain: holds any value and is harmless while the audio outputs are off. */
#define PMIC_SCRATCH_REG 0x44
#define PMIC_SCRATCH_VALUE 0x5A
#define PMIC_SCRATCH_MARKER 0xA5
/* Gain and route registers: they have no effect while the audio outputs are off. */
#define PMIC_AUDIO_BLOCK_REG 0x40
#define PMIC_AUDIO_BLOCK_SIZE 7
#define AUDIO_BLOCK_WRITE ((PMIC_I2C_ADDR << 1) | (PMIC_AUDIO_BLOCK_REG << 8) | (0x11 << 16) | (0x22 << 24))
#define MISSING_I2C_ADDR 0x7F
static const uint32_t I2C_BUS_CONFIG = I2C_BUSCON_SDAEN0 | I2C_BUSCON_SCLEN0 |
	(0x7E << I2C_BUSCON_BRP_SHIFT) | I2C_BUSCON_PREDIV_8 | I2C_BUSCON_BRPMOD_MODE1;
static const uint32_t I2C_CLEAR_STATE = I2C_WHBSYSCON_CLRAL | I2C_WHBSYSCON_CLRIRQD |
	I2C_WHBSYSCON_CLRIRQP | I2C_WHBSYSCON_CLRIRQE | I2C_WHBSYSCON_CLRRSC | I2C_WHBSYSCON_CLRBUM |
	I2C_WHBSYSCON_CLRACKDIS | I2C_WHBSYSCON_CLRTRX | I2C_WHBSYSCON_CLRSTP;

enum transfer_result {
	TRANSFER_PENDING,
	TRANSFER_DONE,
	TRANSFER_NACK,
	TRANSFER_TIMEOUT,
};

enum transfer_flags {
	TRANSFER_REPEATED_START = BIT(0),
	TRANSFER_LEAVE_FINAL_DATA_IRQ_PENDING = BIT(1),
};

static volatile struct transfer_state {
	const uint8_t *tx;
	uint8_t *rx;
	uint8_t address;
	uint32_t read_size;
	uint32_t remaining;
	uint32_t transferred;
	bool reading;
	bool address_sent;
	bool repeated_start;
	bool nack;
	bool end_before_data;
	bool leave_final_data_irq_pending;
	bool end_while_data_irq_pending;
	bool synthetic_irq;
	enum transfer_result result;
	uint32_t data_irqs;
	uint32_t protocol_irqs;
	uint32_t end_irqs;
	uint32_t total_irqs;
} transfer;

static void set_buffer_size(uint32_t size) {
	I2C_SYSCON = (I2C_SYSCON & ~I2C_SYSCON_CI) | ((size - 1) << I2C_SYSCON_CI_SHIFT);
}

static void write_buffer(uint32_t value, uint32_t offset) {
	uint32_t count = offset;

	while (count < sizeof(value) && transfer.remaining != 0) {
		value |= (uint32_t) *transfer.tx++ << (count * 8);
		transfer.remaining--;
		transfer.transferred++;
		count++;
	}
	set_buffer_size(count);
	I2C_RTB = value;
}

static void read_buffer(void) {
	uint32_t count = (I2C_SYSCON & I2C_SYSCON_CO) >> I2C_SYSCON_CO_SHIFT;
	uint32_t requested = ((I2C_SYSCON & I2C_SYSCON_CI) >> I2C_SYSCON_CI_SHIFT) + 1;

	if (count > requested)
		count = requested;
	if (count > transfer.remaining)
		count = transfer.remaining;

	I2C_SYSCON |= I2C_SYSCON_INT;
	uint32_t value = I2C_RTB;
	I2C_SYSCON &= ~I2C_SYSCON_INT;
	for (uint32_t i = 0; i < count; i++)
		*transfer.rx++ = value >> (i * 8);
	transfer.remaining -= count;
	transfer.transferred += count;
}

static void clear_service_requests(void) {
	I2C_DATA_SRC = MOD_SRC_CLRR;
	I2C_PROTO_SRC = MOD_SRC_CLRR;
	I2C_END_SRC = MOD_SRC_CLRR;
}

static void stop_transfer(void) {
	clear_service_requests();
	I2C_WHBSYSCON = I2C_CLEAR_STATE;
}

static void handle_data_irq(void) {
	transfer.data_irqs++;
	I2C_DATA_SRC |= MOD_SRC_CLRR;
	if (transfer.synthetic_irq) {
		I2C_WHBSYSCON = I2C_WHBSYSCON_CLRIRQD;
		return;
	}

	bool address_nack = (I2C_SYSCON & I2C_SYSCON_LRB) != 0 && (!transfer.reading || !transfer.address_sent);
	if (address_nack) {
		transfer.nack = true;
		I2C_WHBSYSCON = I2C_WHBSYSCON_CLRBUM | I2C_WHBSYSCON_CLRIRQD;
		return;
	}

	if (!transfer.reading) {
		if (transfer.remaining != 0) {
			write_buffer(0, 0);
			return;
		}
		if (transfer.rx != NULL) {
			transfer.reading = true;
			transfer.remaining = transfer.read_size;
			set_buffer_size(1);
			I2C_WHBSYSCON = I2C_WHBSYSCON_SETRSC;
			I2C_RTB = (transfer.address << 1) | 1;
			return;
		}
		if (transfer.repeated_start) {
			I2C_WHBSYSCON = I2C_WHBSYSCON_SETRSC;
			I2C_DATA_SRC = MOD_SRC_CLRR;
			I2C_PROTO_SRC = MOD_SRC_CLRR;
			I2C_END_SRC = MOD_SRC_CLRR;
			transfer.result = TRANSFER_DONE;
		} else {
			I2C_WHBSYSCON = I2C_WHBSYSCON_CLRBUM;
		}
		return;
	}

	if (transfer.address_sent) {
		read_buffer();
	} else {
		transfer.address_sent = true;
		I2C_WHBSYSCON = I2C_WHBSYSCON_CLRTRX;
	}
	if (transfer.remaining != 0) {
		uint32_t count = transfer.remaining < 4 ? transfer.remaining : 4;

		set_buffer_size(count);
		if (transfer.remaining <= 4)
			I2C_WHBSYSCON = I2C_WHBSYSCON_SETACKDIS | I2C_WHBSYSCON_SETSTP;
		(void) I2C_RTB;
	} else if (!transfer.leave_final_data_irq_pending) {
		(void) I2C_RTB;
	}
}

static void handle_protocol_irq(void) {
	transfer.protocol_irqs++;
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRIRQP;
	I2C_PROTO_SRC |= MOD_SRC_CLRR;
}

static void handle_end_irq(void) {
	transfer.end_irqs++;
	transfer.end_before_data |= transfer.reading && transfer.remaining != 0;
	transfer.end_while_data_irq_pending |= (I2C_SYSCON & I2C_SYSCON_IRQD) != 0;
	I2C_END_SRC |= MOD_SRC_CLRR;
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRIRQE;
	if (!transfer.synthetic_irq) {
		transfer.result = transfer.nack ? TRANSFER_NACK : TRANSFER_DONE;
		stop_transfer();
	}
}

__IRQ void irq_handler(void) {
	uint32_t irq = VIC_IRQ_CURRENT;

	transfer.total_irqs++;
	if (irq == VIC_I2C_DATA_IRQ)
		handle_data_irq();
	else if (irq == VIC_I2C_PROTO_IRQ)
		handle_protocol_irq();
	else if (irq == VIC_I2C_END_IRQ)
		handle_end_irq();

	if (transfer.total_irqs > I2C_MAX_IRQS) {
		transfer.result = TRANSFER_TIMEOUT;
		stop_transfer();
	}
	VIC_IRQ_ACK = 1;
}

static bool wait_bus_release(void) {
	stopwatch_t start = stopwatch_get();

	while (stopwatch_elapsed_us(start) < I2C_STATUS_TIMEOUT_US) {
		if ((I2C_SYSCON & I2C_SYSCON_BB) == 0)
			return true;
	}
	return false;
}

static enum transfer_result transfer_bytes(
	uint8_t address,
	const uint8_t *tx,
	uint8_t *rx,
	uint32_t size,
	enum transfer_flags flags
) {
	cpu_enable_irq(false);
	bool register_read = tx != NULL && rx != NULL;

	transfer = (struct transfer_state) {
		.tx = tx,
		.rx = rx,
		.address = address,
		.read_size = size,
		.remaining = register_read ? 1 : size,
		.reading = rx != NULL && !register_read,
		.repeated_start = (flags & TRANSFER_REPEATED_START) != 0,
		.leave_final_data_irq_pending = (flags & TRANSFER_LEAVE_FINAL_DATA_IRQ_PENDING) != 0,
		.result = TRANSFER_PENDING,
	};
	if (tx != NULL) {
		I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
		write_buffer(address << 1, 1);
		transfer.address_sent = !register_read;
	} else {
		set_buffer_size(1);
		I2C_RTB = (address << 1) | 1;
	}
	I2C_DATA_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	I2C_PROTO_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	I2C_END_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETBUM;
	cpu_enable_irq(true);

	for (uint32_t i = 0; i < I2C_WAIT_ITERATIONS && transfer.result == TRANSFER_PENDING; i++)
		test_spin(1);
	if (transfer.result == TRANSFER_PENDING) {
		transfer.result = TRANSFER_TIMEOUT;
		stop_transfer();
	}

	/* A missing acknowledge raises the end interrupt before the STOP, which raises it again. */
	bool is_bus_kept = transfer.repeated_start && transfer.result == TRANSFER_DONE;
	if (!is_bus_kept && !wait_bus_release())
		transfer.result = TRANSFER_TIMEOUT;
	return transfer.result;
}

static enum transfer_result probe_write_address(uint8_t address) {
	uint8_t unused;

	return transfer_bytes(address, &unused, NULL, 0, 0);
}

static enum transfer_result probe_read_address(uint8_t address) {
	uint8_t unused;

	return transfer_bytes(address, NULL, &unused, 0, 0);
}

static enum transfer_result smbus_read(uint8_t reg, uint8_t *data, uint32_t size, bool repeated_start) {
	enum transfer_flags flags = repeated_start ? TRANSFER_REPEATED_START : 0;
	enum transfer_result result = transfer_bytes(PMIC_I2C_ADDR, &reg, NULL, 1, flags);

	if (result == TRANSFER_DONE)
		result = transfer_bytes(PMIC_I2C_ADDR, NULL, data, size, 0);
	return result;
}

static enum transfer_result smbus_read_with_pending_data_irq(uint8_t reg, uint8_t *data) {
	enum transfer_result result = transfer_bytes(PMIC_I2C_ADDR, &reg, NULL, 1, TRANSFER_REPEATED_START);

	if (result == TRANSFER_DONE)
		result = transfer_bytes(PMIC_I2C_ADDR, NULL, data, 1, TRANSFER_LEAVE_FINAL_DATA_IRQ_PENDING);
	return result;
}

static enum transfer_result smbus_write(uint8_t reg, uint8_t value) {
	uint8_t data[] = {reg, value};

	return transfer_bytes(PMIC_I2C_ADDR, data, NULL, sizeof(data), 0);
}

static void configure_i2c(void) {
	I2C_CLC = MOD_CLC_DISR;
	I2C_CLC = I2C_MODULE_CLOCK;
	I2C_BUSCON = I2C_BUS_CONFIG;
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	VIC_CON(VIC_I2C_DATA_IRQ) = 3;
	VIC_CON(VIC_I2C_PROTO_IRQ) = 2;
	VIC_CON(VIC_I2C_END_IRQ) = 1;
}

static void test_registers(void) {
	test_category("Registers");
	test_module_id("module ID", 0x00004600, I2C_ID);
	test_module_clock("module clock", I2C_CLC);

	I2C_PISEL = I2C_PISEL_SCL_IS0 | I2C_PISEL_SDA_IS1;
	test_eq_u32("input selection", I2C_PISEL_SCL_IS0 | I2C_PISEL_SDA_IS1, I2C_PISEL);
	I2C_PISEL = 0;
	I2C_BUSCON = I2C_BUS_CONFIG;
	test_eq_u32("bus configuration", I2C_BUS_CONFIG, I2C_BUSCON);
}

static void test_reset_values(void) {
	test_category("Reset values");
	test_eq_u32("CLC reset value", MOD_CLC_DISR | MOD_CLC_DISS, I2C_CLC);
	I2C_CLC = 1 << MOD_CLC_RMC_SHIFT;
	test_eq_u32("PISEL reset value", 0, I2C_PISEL);
	test_eq_u32("SYSCON reset value", 0, I2C_SYSCON);
	test_eq_u32("BUSCON reset value", 0, I2C_BUSCON);
	test_eq_u32("END SRC reset value", 0, I2C_END_SRC);
	test_eq_u32("protocol SRC reset value", 0, I2C_PROTO_SRC);
	test_eq_u32("data SRC reset value", 0, I2C_DATA_SRC);
}

static void test_hardware_bits(void) {
	test_category("Hardware bits");
	I2C_SYSCON = I2C_SYSCON_MOD_DISABLED;
	I2C_WHBSYSCON = I2C_CLEAR_STATE;
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETAL | I2C_WHBSYSCON_SETRSC | I2C_WHBSYSCON_SETTRX |
		I2C_WHBSYSCON_SETSTP;
	test_eq_u32(
		"set commands",
		I2C_SYSCON_AL | I2C_SYSCON_RSC | I2C_SYSCON_TRX | I2C_SYSCON_STP,
		I2C_SYSCON & (I2C_SYSCON_AL | I2C_SYSCON_RSC | I2C_SYSCON_TRX | I2C_SYSCON_STP)
	);
	I2C_WHBSYSCON = I2C_CLEAR_STATE;
	test_eq_u32(
		"clear commands",
		0,
		I2C_SYSCON & (I2C_SYSCON_AL | I2C_SYSCON_RSC | I2C_SYSCON_TRX | I2C_SYSCON_STP)
	);
}

static void test_transmit_stop_with_pending_data_irq(void) {
	uint8_t value;

	test_category("Transmit STOP with pending data IRQ");
	bool complete = smbus_read(PMIC_LED_CONTROL_REG, &value, sizeof(value), false) == TRANSFER_DONE;
	if (complete) {
		uint8_t data[] = {PMIC_LED_CONTROL_REG, value};
		complete = transfer_bytes(PMIC_I2C_ADDR, data, NULL, sizeof(data),
			TRANSFER_LEAVE_FINAL_DATA_IRQ_PENDING) == TRANSFER_DONE;
	}
	test_check("transmit STOP completes with data IRQ pending", complete && transfer.end_while_data_irq_pending);
}

static void test_receive_stop_with_pending_data_irq(void) {
	uint8_t value;
	enum transfer_result result;

	test_category("Receive STOP with pending data IRQ");
	result = smbus_read_with_pending_data_irq(PMIC_LED_CONTROL_REG, &value);
	test_check("receive STOP completes with data IRQ pending",
		result == TRANSFER_DONE && transfer.end_while_data_irq_pending);
	cpu_enable_irq(false);
	stop_transfer();
	I2C_SYSCON = I2C_SYSCON_MOD_DISABLED;
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	cpu_enable_irq(true);
}

static bool wait_status(uint32_t flag) {
	stopwatch_t start = stopwatch_get();

	while (stopwatch_elapsed_us(start) < I2C_STATUS_TIMEOUT_US) {
		if ((I2C_SYSCON & flag) != 0)
			return true;
	}
	return false;
}

static bool pointer_write_with_marker(uint8_t reg, uint8_t marker, uint32_t stop_command) {
	cpu_enable_irq(false);
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	set_buffer_size(2);
	I2C_RTB = (PMIC_I2C_ADDR << 1) | (reg << 8) | (marker << 16) | (marker << 24);
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETBUM;
	bool sent = wait_status(I2C_SYSCON_IRQD);
	if (sent)
		I2C_WHBSYSCON = stop_command;
	bool stopped = sent && wait_status(I2C_SYSCON_IRQE);
	stop_transfer();
	cpu_enable_irq(true);
	return stopped;
}

static void test_stop_after_final_data_irq(void) {
	uint8_t original;
	uint8_t value;

	test_category("STOP after the final data IRQ");
	if (!test_eq_u32("PMIC register read completes", TRANSFER_DONE,
		smbus_read(PMIC_SCRATCH_REG, &original, sizeof(original), true))) {
		return;
	}

	smbus_write(PMIC_SCRATCH_REG, PMIC_SCRATCH_VALUE);
	test_check("register pointer write ends with BUM and IRQD cleared together",
		pointer_write_with_marker(PMIC_SCRATCH_REG, PMIC_SCRATCH_MARKER, I2C_WHBSYSCON_CLRBUM | I2C_WHBSYSCON_CLRIRQD));
	smbus_read(PMIC_SCRATCH_REG, &value, sizeof(value), true);
	test_eq_u32("clearing IRQD first transmits the next buffer byte", PMIC_SCRATCH_MARKER, value);

	smbus_write(PMIC_SCRATCH_REG, PMIC_SCRATCH_VALUE);
	test_check("register pointer write ends with BUM cleared alone",
		pointer_write_with_marker(PMIC_SCRATCH_REG, PMIC_SCRATCH_MARKER, I2C_WHBSYSCON_CLRBUM));
	smbus_read(PMIC_SCRATCH_REG, &value, sizeof(value), true);
	test_eq_u32("clearing BUM with IRQD pending stops before the next byte", PMIC_SCRATCH_VALUE, value);

	smbus_write(PMIC_SCRATCH_REG, original);
}

static uint32_t get_byte_count(void) {
	return (I2C_SYSCON & I2C_SYSCON_CO) >> I2C_SYSCON_CO_SHIFT;
}

/* Clearing IRQD together with BUM would send one more byte. */
static void stop_polled(void) {
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRBUM;
	stopwatch_msleep_wd(1);
	stop_transfer();
}

static bool start_polled(uint32_t value) {
	I2C_SYSCON = I2C_SYSCON_MOD_DISABLED;
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	I2C_RTB = value;
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETBUM;
	return wait_status(I2C_SYSCON_IRQD);
}

static uint32_t get_service_requests(void) {
	return (I2C_DATA_SRC | I2C_PROTO_SRC | I2C_END_SRC) & MOD_SRC_SRR;
}

static void test_direct_control_writes(void) {
	test_category("Direct control writes");
	cpu_enable_irq(false);
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	I2C_RTB = PMIC_I2C_ADDR << 1;
	/* RTB sets TRX with a delay, an earlier read-modify-write of SYSCON would clear it again. */
	stopwatch_usleep_wd(10);
	I2C_SYSCON |= I2C_SYSCON_BUM;
	test_check("setting BUM sends the address", wait_status(I2C_SYSCON_IRQD));
	test_eq_u32("the address is acknowledged", 0, I2C_SYSCON & I2C_SYSCON_LRB);

	I2C_SYSCON |= I2C_SYSCON_RSC;
	stopwatch_msleep_wd(1);
	test_eq_u32("RSC waits for the buffer", I2C_SYSCON_RSC, I2C_SYSCON & I2C_SYSCON_RSC);
	I2C_RTB = MISSING_I2C_ADDR << 1;
	test_check("the buffer write sends the repeated START", wait_status(I2C_SYSCON_IRQE));
	test_eq_u32("RSC is cleared by the repeated START", 0, I2C_SYSCON & I2C_SYSCON_RSC);
	test_eq_u32("the restart sends a new address", I2C_SYSCON_LRB, I2C_SYSCON & I2C_SYSCON_LRB);
	stop_polled();

	start_polled(PMIC_I2C_ADDR << 1);
	I2C_SYSCON &= ~I2C_SYSCON_BUM;
	test_check("clearing BUM ends the transfer", wait_status(I2C_SYSCON_IRQE));
	test_eq_u32("the bus is idle after the STOP", 0, I2C_SYSCON & I2C_SYSCON_BB);
	test_eq_u32("the byte count is cleared by the STOP", 0, get_byte_count());
	stop_transfer();
	cpu_enable_irq(true);
}

static bool read_audio_block(uint8_t *data) {
	return test_eq_u32("PMIC block read completes", TRANSFER_DONE,
		smbus_read(PMIC_AUDIO_BLOCK_REG, data, PMIC_AUDIO_BLOCK_SIZE, true));
}

static void write_audio_block(const uint8_t *data) {
	for (uint32_t i = 0; i < PMIC_AUDIO_BLOCK_SIZE; i++)
		smbus_write(PMIC_AUDIO_BLOCK_REG + i, data[i]);
}

static void test_resume_without_buffer_access(void) {
	static const uint8_t EXPECTED[] = { 0x11, 0x22, 0x22, 0x00, 0x00, 0x00, PMIC_I2C_ADDR << 1 };
	uint8_t original[PMIC_AUDIO_BLOCK_SIZE];
	uint8_t received[PMIC_AUDIO_BLOCK_SIZE];

	test_category("Resume without a buffer access");
	if (!read_audio_block(original))
		return;

	cpu_enable_irq(false);
	start_polled(AUDIO_BLOCK_WRITE);
	stopwatch_t start = stopwatch_get();
	I2C_SYSCON &= ~I2C_SYSCON_IRQD;
	stopwatch_msleep_wd(1);
	uint32_t running = I2C_SYSCON;
	bool resumed = wait_status(I2C_SYSCON_IRQD);
	uint32_t elapsed_us = stopwatch_elapsed_us(start);
	uint32_t count = get_byte_count();
	stop_polled();
	cpu_enable_irq(true);

	test_eq_u32("IRQD stays clear while the count passes the buffer size", 0, running & I2C_SYSCON_IRQD);
	test_check("IRQD returns", resumed);
	test_eq_u32("the count wraps to the buffer size", 1, count);
	printf("# Resumed transfer: %lu us\n", elapsed_us);
	test_check("IRQD returns after eight bytes", test_u32_in_interval(elapsed_us, 2500, 3200));

	if (read_audio_block(received)) {
		for (uint32_t i = 0; i < ARRAY_SIZE(EXPECTED); i++)
			test_eq_u32("transmitted byte", EXPECTED[i], received[i]);
	}
	write_audio_block(original);
}

static void start_audio_block_write(uint32_t control) {
	I2C_SYSCON = I2C_SYSCON_MOD_DISABLED;
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	set_buffer_size(4);
	I2C_RTB = AUDIO_BLOCK_WRITE;
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETBUM | control;
}

static void test_stop_after_full_buffer(bool use_syscon) {
	uint8_t original[PMIC_AUDIO_BLOCK_SIZE];
	uint8_t received[PMIC_AUDIO_BLOCK_SIZE];

	test_category(use_syscon ? "STOP after a full buffer, SYSCON" : "STOP after a full buffer, WHBSYSCON");
	if (!read_audio_block(original))
		return;

	cpu_enable_irq(false);
	start_audio_block_write(0);
	test_check("the full buffer is sent", wait_status(I2C_SYSCON_IRQD));
	if (use_syscon) {
		I2C_SYSCON &= ~(I2C_SYSCON_BUM | I2C_SYSCON_IRQD);
	} else {
		I2C_WHBSYSCON = I2C_WHBSYSCON_CLRBUM | I2C_WHBSYSCON_CLRIRQD;
	}
	test_check("the STOP completes", wait_status(I2C_SYSCON_IRQE));
	stop_transfer();
	cpu_enable_irq(true);

	if (read_audio_block(received)) {
		test_eq_u32("first data byte", 0x11, received[0]);
		test_eq_u32("second data byte", 0x22, received[1]);
		test_eq_u32("clearing IRQD first repeats the last buffer byte", 0x22, received[2]);
		test_eq_u32("nothing follows the repeated byte", original[3], received[3]);
	}
	write_audio_block(original);
}

static void test_transmit_stop_bit(void) {
	uint8_t original[PMIC_AUDIO_BLOCK_SIZE];
	uint8_t received[PMIC_AUDIO_BLOCK_SIZE];

	test_category("STP while transmitting");
	if (!read_audio_block(original))
		return;

	cpu_enable_irq(false);
	start_audio_block_write(I2C_WHBSYSCON_SETSTP);
	test_check("the STOP completes", wait_status(I2C_SYSCON_IRQE));
	uint32_t status = I2C_SYSCON;
	stop_transfer();
	cpu_enable_irq(true);

	test_eq_u32("IRQD is set and the bus is released", I2C_SYSCON_IRQD,
		status & (I2C_SYSCON_IRQD | I2C_SYSCON_BB | I2C_SYSCON_BUM | I2C_SYSCON_STP | I2C_SYSCON_ACKDIS));
	if (read_audio_block(received)) {
		test_eq_u32("the whole buffer is sent", 0x22, received[1]);
		test_eq_u32("nothing follows the buffer", original[2], received[2]);
	}
	write_audio_block(original);
}

static void test_byte_progress(void) {
	uint8_t original[PMIC_AUDIO_BLOCK_SIZE];
	uint8_t received[PMIC_AUDIO_BLOCK_SIZE];

	test_category("Byte progress");
	if (!read_audio_block(original))
		return;

	cpu_enable_irq(false);
	start_audio_block_write(0);
	uint32_t seen_counts = 0;
	stopwatch_t start = stopwatch_get();
	while (stopwatch_elapsed_us(start) < I2C_STATUS_TIMEOUT_US && (I2C_SYSCON & I2C_SYSCON_IRQD) == 0)
		seen_counts |= BIT(get_byte_count());
	test_eq_u32("the count passes every value before IRQD", BIT(0) | BIT(1) | BIT(2) | BIT(3),
		seen_counts & (BIT(0) | BIT(1) | BIT(2) | BIT(3)));
	stop_polled();
	cpu_enable_irq(true);
	write_audio_block(original);

	cpu_enable_irq(false);
	start_audio_block_write(0);
	start = stopwatch_get();
	while (stopwatch_elapsed_us(start) < I2C_STATUS_TIMEOUT_US && get_byte_count() == 0)
		test_spin(1);
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRBUM;
	test_check("the STOP follows the current byte", wait_status(I2C_SYSCON_IRQE));
	test_eq_u32("an incomplete buffer sets no IRQD", 0, I2C_SYSCON & I2C_SYSCON_IRQD);
	stop_transfer();
	cpu_enable_irq(true);

	if (read_audio_block(received))
		test_eq_u32("the rest of the buffer is not sent", original[0], received[0]);
	write_audio_block(original);
}

static void test_receive_after_write_address(void) {
	uint8_t original;
	uint8_t value;

	test_category("Reception after a write address");
	if (!test_eq_u32("PMIC register read completes", TRANSFER_DONE,
		smbus_read(PMIC_SCRATCH_REG, &original, sizeof(original), true))) {
		return;
	}

	cpu_enable_irq(false);
	start_polled(PMIC_I2C_ADDR << 1);
	I2C_RTB = PMIC_SCRATCH_REG;
	stopwatch_usleep_wd(100);
	test_check("the register pointer is sent", wait_status(I2C_SYSCON_IRQD));
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRTRX;
	stopwatch_usleep_wd(10);
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRBUM | I2C_WHBSYSCON_CLRIRQD;
	test_check("the STOP completes", wait_status(I2C_SYSCON_IRQE));
	test_eq_u32("the byte count is kept while receiving", 2, get_byte_count());
	stop_transfer();
	cpu_enable_irq(true);

	smbus_read(PMIC_SCRATCH_REG, &value, sizeof(value), true);
	test_eq_u32("the released bus clocks all ones into the slave", 0xFF, value);
	smbus_write(PMIC_SCRATCH_REG, original);
}

static void test_transmit_after_receive(bool use_restart) {
	test_category(use_restart ? "Transmission after a reception, RSC" : "Transmission after a reception");
	cpu_enable_irq(false);
	start_polled((PMIC_I2C_ADDR << 1) | 1);
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRTRX | I2C_WHBSYSCON_SETACKDIS;
	stopwatch_usleep_wd(10);
	(void) I2C_RTB;
	stopwatch_usleep_wd(100);
	test_check("a byte is received", wait_status(I2C_SYSCON_IRQD));
	test_eq_u32("LRB shows the disabled acknowledge", I2C_SYSCON_LRB, I2C_SYSCON & I2C_SYSCON_LRB);

	if (use_restart)
		I2C_WHBSYSCON = I2C_WHBSYSCON_SETRSC;
	I2C_RTB = PMIC_I2C_ADDR << 1;
	stopwatch_usleep_wd(10);
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRIRQD | I2C_WHBSYSCON_CLRACKDIS;
	stopwatch_msleep_wd(1);
	uint32_t status = I2C_SYSCON;
	stop_polled();
	cpu_enable_irq(true);

	if (use_restart) {
		uint32_t expected = I2C_SYSCON_IRQD | (1 << I2C_SYSCON_CO_SHIFT);
		test_eq_u32("the START clears the count and the address sets IRQD", expected,
			status & (I2C_SYSCON_IRQD | I2C_SYSCON_CO));
	} else {
		test_eq_u32("no START: IRQD stays clear", 0, status & I2C_SYSCON_IRQD);
		test_check("no START: the count goes on", ((status & I2C_SYSCON_CO) >> I2C_SYSCON_CO_SHIFT) > 1);
	}
}

static void test_clock_hold(void) {
	test_category("Clock hold");
	cpu_enable_irq(false);
	start_polled((PMIC_I2C_ADDR << 1) | (PMIC_AUDIO_BLOCK_REG << 8));
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETIRQP;
	I2C_RTB = PMIC_AUDIO_BLOCK_REG;
	stopwatch_msleep_wd(1);
	test_eq_u32("IRQP holds the clock", I2C_SYSCON_IRQP, I2C_SYSCON & (I2C_SYSCON_IRQD | I2C_SYSCON_IRQP));
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRIRQP;
	test_check("clearing IRQP sends the byte", wait_status(I2C_SYSCON_IRQD));
	stop_polled();

	I2C_SYSCON = I2C_SYSCON_MOD_DISABLED;
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER | I2C_SYSCON_IGE;
	I2C_RTB = MISSING_I2C_ADDR << 1;
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETBUM;
	test_check("a missing acknowledge sets IRQE", wait_status(I2C_SYSCON_IRQE));
	I2C_RTB = MISSING_I2C_ADDR << 1;
	stopwatch_usleep_wd(100);
	test_check("IRQE does not hold the clock with IGE", wait_status(I2C_SYSCON_IRQD));
	stop_polled();

	start_polled(PMIC_I2C_ADDR << 1);
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRBUM;
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETBUM;
	stopwatch_msleep_wd(1);
	test_eq_u32("BUM set during the STOP starts a transfer", I2C_SYSCON_BB | I2C_SYSCON_BUM | I2C_SYSCON_IRQD,
		I2C_SYSCON & (I2C_SYSCON_BB | I2C_SYSCON_BUM | I2C_SYSCON_IRQD | I2C_SYSCON_IRQE));
	stop_polled();
	cpu_enable_irq(true);
}

static void test_buffer_direction(void) {
	test_category("Buffer access direction");
	cpu_enable_irq(false);
	start_polled(PMIC_I2C_ADDR << 1);
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRTRX;
	stopwatch_usleep_wd(10);
	I2C_RTB = PMIC_I2C_ADDR << 1;
	stopwatch_msleep_wd(1);
	test_eq_u32("a write while receiving sets TRX and keeps IRQD", I2C_SYSCON_TRX | I2C_SYSCON_IRQD,
		I2C_SYSCON & (I2C_SYSCON_TRX | I2C_SYSCON_IRQD));
	test_eq_u32("a write while receiving keeps the byte count", 1, get_byte_count());
	stop_polled();

	start_polled((PMIC_I2C_ADDR << 1) | 1);
	(void) I2C_RTB;
	test_eq_u32("a read while transmitting keeps IRQD", I2C_SYSCON_IRQD, I2C_SYSCON & I2C_SYSCON_IRQD);
	test_eq_u32("a read while transmitting keeps the byte count", 1, get_byte_count());

	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRTRX;
	(void) I2C_RTB;
	stopwatch_usleep_wd(100);
	test_check("a read while receiving starts the next byte", wait_status(I2C_SYSCON_IRQD));
	I2C_SYSCON |= I2C_SYSCON_INT;
	(void) I2C_RTB;
	test_eq_u32("a read with INT set keeps IRQD", I2C_SYSCON_IRQD, I2C_SYSCON & I2C_SYSCON_IRQD);
	test_eq_u32("a read with INT set clears the byte count", 0, get_byte_count());
	I2C_SYSCON &= ~I2C_SYSCON_INT;

	I2C_WHBSYSCON = I2C_WHBSYSCON_SETACKDIS | I2C_WHBSYSCON_SETSTP;
	(void) I2C_RTB;
	test_check("STP ends the reception", wait_status(I2C_SYSCON_IRQE));
	test_eq_u32("the byte count is kept after a reception", 1, get_byte_count());
	stop_transfer();
	cpu_enable_irq(true);
}

static void test_missing_acknowledge(void) {
	static const uint32_t FLAGS = I2C_SYSCON_IRQD | I2C_SYSCON_IRQE;

	test_category("Missing acknowledge");
	cpu_enable_irq(false);
	start_polled(MISSING_I2C_ADDR << 1);
	stopwatch_usleep_wd(100);
	test_eq_u32("a missing acknowledge sets IRQD and IRQE", FLAGS, I2C_SYSCON & FLAGS);
	test_eq_u32("the bus stays claimed", I2C_SYSCON_BB | I2C_SYSCON_BUM, I2C_SYSCON & (I2C_SYSCON_BB | I2C_SYSCON_BUM));

	I2C_RTB = MISSING_I2C_ADDR << 1;
	stopwatch_msleep_wd(1);
	test_eq_u32("IRQE holds the bus after IRQD is cleared", I2C_SYSCON_IRQE, I2C_SYSCON & FLAGS);
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRIRQE;
	test_check("clearing IRQE sends the next byte", wait_status(I2C_SYSCON_IRQD));

	stopwatch_usleep_wd(100);
	clear_service_requests();
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRBUM;
	stopwatch_msleep_wd(1);
	test_eq_u32("a STOP with IRQE pending raises no request", 0, get_service_requests());
	stop_transfer();

	start_polled(MISSING_I2C_ADDR << 1);
	stopwatch_usleep_wd(100);
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRIRQE;
	clear_service_requests();
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRBUM;
	stopwatch_msleep_wd(1);
	test_eq_u32("a STOP with IRQE clear raises the end request", MOD_SRC_SRR, I2C_END_SRC & MOD_SRC_SRR);
	stop_transfer();
	cpu_enable_irq(true);
}

static void test_status_bits(void) {
	static const uint32_t STATUS = I2C_SYSCON_BB | I2C_SYSCON_LRB;

	test_category("Status bits");
	cpu_enable_irq(false);
	start_polled(MISSING_I2C_ADDR << 1);
	stopwatch_usleep_wd(100);
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER | I2C_SYSCON_BUM | I2C_SYSCON_TRX | I2C_SYSCON_IRQE;
	stopwatch_msleep_wd(1);
	test_eq_u32("SYSCON writes keep BB and LRB", STATUS, I2C_SYSCON & STATUS);
	test_eq_u32("IRQE still holds the bus", I2C_SYSCON_IRQE, I2C_SYSCON & (I2C_SYSCON_IRQD | I2C_SYSCON_IRQE));
	stop_polled();
	cpu_enable_irq(true);
}

static uint32_t send_address_with_pause(bool use_clc, uint32_t pause_at_us) {
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	I2C_RTB = PMIC_I2C_ADDR << 1;
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETBUM;
	stopwatch_t start = stopwatch_get();
	stopwatch_usleep_wd(pause_at_us);

	stopwatch_t pause_start = stopwatch_get();
	if (use_clc) {
		I2C_CLC = MOD_CLC_DISR;
	} else {
		I2C_BUSCON = I2C_BUS_CONFIG & ~I2C_BUSCON_BRP;
	}
	stopwatch_msleep_wd(1);
	uint32_t pause_us = stopwatch_elapsed_us(pause_start);
	if (use_clc) {
		I2C_CLC = I2C_MODULE_CLOCK;
	} else {
		I2C_BUSCON = I2C_BUS_CONFIG;
	}

	uint32_t paused_status = I2C_SYSCON;
	bool is_finished = wait_status(I2C_SYSCON_IRQD);
	uint32_t active_us = stopwatch_elapsed_us(start) - pause_us;
	test_eq_u32("the byte does not finish during the pause", 0, paused_status & I2C_SYSCON_IRQD);
	test_check("the byte finishes after the pause", is_finished);
	test_eq_u32("the address is acknowledged", 0, I2C_SYSCON & I2C_SYSCON_LRB);
	stop_polled();
	return active_us;
}

static void test_transfer_pause(bool use_clc) {
	static const uint16_t PAUSES_AT_US[] = { 60, 200, 300 };

	test_category(use_clc ? "Module clock stop" : "Stopped baud rate");
	cpu_enable_irq(false);
	for (uint32_t i = 0; i < ARRAY_SIZE(PAUSES_AT_US); i++) {
		uint32_t active_us = send_address_with_pause(use_clc, PAUSES_AT_US[i]);
		printf("# Pause at %u us: %lu us without the pause\n", PAUSES_AT_US[i], active_us);
		test_check("the byte continues where it stopped", test_u32_in_interval(active_us, 380, 470));
	}
	cpu_enable_irq(true);
}

static void test_stop_without_baud_rate(void) {
	test_category("STOP without a baud rate");
	cpu_enable_irq(false);
	start_polled(PMIC_I2C_ADDR << 1);
	I2C_BUSCON = I2C_BUS_CONFIG & ~I2C_BUSCON_BRP;
	I2C_WHBSYSCON = I2C_WHBSYSCON_CLRBUM;
	stopwatch_msleep_wd(1);
	test_eq_u32("the STOP waits for the baud rate", I2C_SYSCON_BB, I2C_SYSCON & (I2C_SYSCON_BB | I2C_SYSCON_IRQE));
	I2C_BUSCON = I2C_BUS_CONFIG;
	test_check("the STOP completes after BRP is restored", wait_status(I2C_SYSCON_IRQE));
	stop_transfer();
	cpu_enable_irq(true);
}

static void test_byte_count_lead(void) {
	test_category("Byte count lead");
	cpu_enable_irq(false);
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	I2C_RTB = PMIC_I2C_ADDR << 1;
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETBUM;
	stopwatch_t start = stopwatch_get();
	while (stopwatch_elapsed_us(start) < I2C_STATUS_TIMEOUT_US && get_byte_count() == 0)
		test_spin(1);
	stopwatch_t counted = stopwatch_get();
	uint32_t counted_status = I2C_SYSCON;
	wait_status(I2C_SYSCON_IRQD);
	uint32_t lead_us = stopwatch_elapsed_us(counted);
	test_eq_u32("the count changes before IRQD", 0, counted_status & I2C_SYSCON_IRQD);
	printf("# Byte count lead: %lu us\n", lead_us);
	test_check("the count changes two bits before IRQD", test_u32_in_interval(lead_us, 30, 120));
	stop_polled();
	cpu_enable_irq(true);
}

static void test_transmit_direction_delay(void) {
	test_category("Transmit direction delay");
	cpu_enable_irq(false);
	I2C_CLC = 64 << MOD_CLC_RMC_SHIFT;
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	stopwatch_usleep_wd(100);
	I2C_RTB = PMIC_I2C_ADDR << 1;
	uint32_t early = I2C_SYSCON;
	stopwatch_usleep_wd(100);
	test_eq_u32("TRX is clear right after the buffer write", 0, early & I2C_SYSCON_TRX);
	test_eq_u32("TRX is set later", I2C_SYSCON_TRX, I2C_SYSCON & I2C_SYSCON_TRX);

	I2C_CLC = 1 << MOD_CLC_RMC_SHIFT;
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	stopwatch_usleep_wd(100);
	I2C_RTB = PMIC_I2C_ADDR << 1;
	test_eq_u32("TRX is set at once with a fast clock", I2C_SYSCON_TRX, I2C_SYSCON & I2C_SYSCON_TRX);
	I2C_CLC = I2C_MODULE_CLOCK;
	stop_transfer();
	cpu_enable_irq(true);
}

static bool is_late_address_sent(uint32_t delay_us) {
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	I2C_RTB = MISSING_I2C_ADDR << 1;
	stopwatch_usleep_wd(10);
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETBUM;
	if (delay_us != 0)
		stopwatch_usleep_wd(delay_us);
	I2C_RTB = PMIC_I2C_ADDR << 1;
	wait_status(I2C_SYSCON_IRQD);
	stopwatch_usleep_wd(100);
	bool is_sent = (I2C_SYSCON & I2C_SYSCON_LRB) == 0;
	stop_polled();
	return is_sent;
}

static void test_buffer_write_during_start(void) {
	test_category("Buffer write during the START");
	cpu_enable_irq(false);
	test_check("a write before the first bit replaces the address", is_late_address_sent(0));
	test_check("a write after the first bit comes too late", !is_late_address_sent(80));
	cpu_enable_irq(true);
}

static void test_mode_disable(void) {
	test_category("Mode disable");
	cpu_enable_irq(false);
	start_polled(PMIC_I2C_ADDR << 1);
	I2C_SYSCON &= ~I2C_SYSCON_MOD;
	stopwatch_msleep_wd(1);
	test_eq_u32("disabling the mode releases the bus", 0, I2C_SYSCON & (I2C_SYSCON_BB | I2C_SYSCON_BUM));
	I2C_SYSCON |= I2C_SYSCON_MOD_MASTER;
	stopwatch_msleep_wd(1);
	test_eq_u32("the aborted transfer does not continue", 0, I2C_SYSCON & (I2C_SYSCON_BB | I2C_SYSCON_BUM));
	stop_transfer();

	start_polled(PMIC_I2C_ADDR << 1);
	clear_service_requests();
	I2C_SYSCON = I2C_SYSCON_MOD_DISABLED;
	stopwatch_msleep_wd(1);
	test_eq_u32("clearing SYSCON sets no interrupt flags", 0,
		I2C_SYSCON & (I2C_SYSCON_IRQD | I2C_SYSCON_IRQP | I2C_SYSCON_IRQE));
	test_eq_u32("clearing SYSCON raises no request", 0, get_service_requests());
	I2C_SYSCON = I2C_SYSCON_MOD_MASTER;
	cpu_enable_irq(true);
}

static void test_software_irqs(void) {
	test_category("Interrupts");
	transfer = (struct transfer_state) {.synthetic_irq = true};
	I2C_DATA_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	I2C_PROTO_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	I2C_END_SRC = MOD_SRC_CLRR | MOD_SRC_SRE;
	I2C_WHBSYSCON = I2C_WHBSYSCON_SETIRQD | I2C_WHBSYSCON_SETIRQP | I2C_WHBSYSCON_SETIRQE;
	test_spin(1000);
	test_eq_u32("data IRQ routed", 1, transfer.data_irqs);
	test_eq_u32("protocol IRQ routed", 1, transfer.protocol_irqs);
	test_eq_u32("end IRQ routed", 1, transfer.end_irqs);
	test_eq_u32("IRQ flags cleared", 0, I2C_SYSCON & (I2C_SYSCON_IRQD | I2C_SYSCON_IRQP | I2C_SYSCON_IRQE));
	stop_transfer();
}

static bool is_every_service_requested(void) {
	return (I2C_DATA_SRC & I2C_PROTO_SRC & I2C_END_SRC & MOD_SRC_SRR) != 0;
}

static void test_direct_flag_writes(uint32_t mode) {
	static const uint32_t FLAGS = I2C_SYSCON_IRQD | I2C_SYSCON_IRQP | I2C_SYSCON_IRQE;

	test_category(mode == I2C_SYSCON_MOD_MASTER ? "Direct flag writes, master" : "Direct flag writes, disabled");
	cpu_enable_irq(false);
	I2C_SYSCON = mode;
	stop_transfer();
	test_eq_u32("service requests start clear", 0, get_service_requests());

	I2C_SYSCON = mode | FLAGS;
	test_spin(100);
	test_eq_u32("writing one sets the flags", FLAGS, I2C_SYSCON & FLAGS);
	test_check("setting the flags raises every service request", is_every_service_requested());
	I2C_SYSCON = mode;
	test_spin(100);
	test_eq_u32("writing zero clears the flags", 0, I2C_SYSCON & FLAGS);
	test_check("clearing the flags in SYSCON keeps the service requests", is_every_service_requested());

	I2C_SYSCON = mode | FLAGS;
	I2C_WHBSYSCON = I2C_CLEAR_STATE;
	test_spin(100);
	test_eq_u32("WHBSYSCON clears the flags", 0, I2C_SYSCON & FLAGS);
	test_check("clearing the flags in WHBSYSCON keeps the service requests", is_every_service_requested());

	stop_transfer();
	cpu_enable_irq(true);
}

static void test_pmic(void) {
	uint8_t before;
	uint8_t after;

	test_category("PMIC SMBus");
	test_eq_u32(
		"PMIC register read completes",
		TRANSFER_DONE,
		smbus_read(PMIC_LED_CONTROL_REG, &before, sizeof(before), false)
	);
	test_eq_u32("PMIC register write completes", TRANSFER_DONE, smbus_write(PMIC_LED_CONTROL_REG, before));
	test_eq_u32("PMIC write byte count", 2, transfer.transferred);
	test_eq_u32(
		"PMIC register readback completes",
		TRANSFER_DONE,
		smbus_read(PMIC_LED_CONTROL_REG, &after, sizeof(after), false)
	);
	test_eq_u32("PMIC write preserves register value", before, after);
}

static void test_repeated_start(void) {
	uint8_t reg = PMIC_LED_CONTROL_REG;
	uint8_t expected;
	uint8_t actual;

	test_category("Repeated START");
	test_eq_u32(
		"STOP/START reference read completes",
		TRANSFER_DONE,
		smbus_read(PMIC_LED_CONTROL_REG, &expected, sizeof(expected), false)
	);
	test_eq_u32(
		"repeated START command completes",
		TRANSFER_DONE,
		transfer_bytes(PMIC_I2C_ADDR, &reg, NULL, sizeof(reg), TRANSFER_REPEATED_START)
	);
	test_check("bus is held before repeated START", (I2C_SYSCON & (I2C_SYSCON_BB | I2C_SYSCON_BUM)) != 0);
	test_eq_u32(
		"repeated START read completes",
		TRANSFER_DONE,
		transfer_bytes(PMIC_I2C_ADDR, NULL, &actual, sizeof(actual), 0)
	);
	test_eq_u32("repeated START data", expected, actual);

	actual = ~expected;
	test_eq_u32(
		"RSC and RTB start the read from the data IRQ handler without BUM",
		TRANSFER_DONE,
		transfer_bytes(PMIC_I2C_ADDR, &reg, &actual, sizeof(actual), 0)
	);
	test_eq_u32("RSC read data", expected, actual);
}

static void test_packet_sizes(void) {
	static const uint16_t sizes[] = {1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 255};
	uint8_t data[256];

	test_category("Packet sizes");
	for (uint32_t i = 0; i < ARRAY_SIZE(sizes); i++) {
		test_eq_u32("SMBus read completes", TRANSFER_DONE, smbus_read(0, data, sizes[i], true));
		test_eq_u32("received byte count", sizes[i], transfer.transferred);
		test_check("DATA IRQ precedes END IRQ", !transfer.end_before_data);
	}
}

static void test_register_dump(void) {
	uint8_t registers[256];

	test_category("PMIC register dump");
	test_eq_u32("all PMIC registers are readable", TRANSFER_DONE, smbus_read(0, registers, sizeof(registers), true));
	test_eq_u32("PMIC register byte count", sizeof(registers), transfer.transferred);
	for (uint32_t row = 0; row < sizeof(registers); row += 16) {
		printf("# %02X:", (unsigned int) row);
		for (uint32_t column = 0; column < 16; column++)
			printf(" %02X", registers[row + column]);
		printf("\n");
	}
}

static void test_scan(void) {
	bool complete = true;
	bool pmic_found = false;
	uint32_t devices = 0;

	test_category("Bus scan");
	for (uint8_t address = 0x03; address <= 0x77; address++) {
		enum transfer_result result = probe_write_address(address);

		if (result == TRANSFER_DONE) {
			printf("# found I2C device at 0x%02X\n", address);
			devices++;
			pmic_found |= address == PMIC_I2C_ADDR;
		} else if (result != TRANSFER_NACK) {
			printf("# I2C scan failed at 0x%02X: result=%u\n", address, result);
			complete = false;
		}
	}
	printf("# found %u I2C device(s)\n", (unsigned int) devices);
	test_check("I2C scan completes", complete);
	test_check("I2C scan finds PMIC at 0x31", pmic_found);
	test_eq_u32("no other address is acknowledged", 1, devices);
}

static void test_recovery(void) {
	uint8_t value;

	test_category("Recovery");
	test_eq_u32("missing slave write returns NACK", TRANSFER_NACK, probe_write_address(0x7F));
	test_eq_u32("missing slave read returns NACK", TRANSFER_NACK, probe_read_address(0x7F));
	test_eq_u32(
		"PMIC read recovers after NACK",
		TRANSFER_DONE,
		smbus_read(PMIC_LED_CONTROL_REG, &value, sizeof(value), true)
	);
	test_eq_u32("bus is released", 0, I2C_SYSCON & (I2C_SYSCON_BB | I2C_SYSCON_BUM));
}

static void test_public_polling_driver(void) {
	uint8_t before = 0;
	uint8_t after = 0;
	uint8_t unused = 0;

	i2c_init();
	test_check("public polling register read completes",
		i2c_smbus_read_byte(PMIC_I2C_ADDR, PMIC_LED_CONTROL_REG, &before));
	test_check("public polling register write completes",
		i2c_smbus_write_byte(PMIC_I2C_ADDR, PMIC_LED_CONTROL_REG, before));
	test_check("public polling register readback completes",
		i2c_smbus_read_byte(PMIC_I2C_ADDR, PMIC_LED_CONTROL_REG, &after));
	test_eq_u32("public polling write preserves register value", before, after);
	test_check("public polling reports a missing slave", !i2c_read(0x7F, &unused, sizeof(unused)));
	test_check("public polling recovers after NACK",
		i2c_smbus_read_byte(PMIC_I2C_ADDR, PMIC_LED_CONTROL_REG, &after));
	test_eq_u32("public polling recovery returns target data", before, after);
}

int i2c_v1_test(void) {
	test_start("I2Cv1");
	test_reset_values();
	GPIO_PIN(GPIO_I2C_SCL) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PPEN_OPENDRAIN | GPIO_PS_ALT | GPIO_DIR_IN;
	GPIO_PIN(GPIO_I2C_SDA) = GPIO_IS_ALT0 | GPIO_OS_ALT0 | GPIO_PPEN_OPENDRAIN | GPIO_PS_ALT | GPIO_DIR_IN;
	configure_i2c();
	cpu_enable_irq(true);

	test_registers();
	test_hardware_bits();
	test_transmit_stop_with_pending_data_irq();
	test_receive_stop_with_pending_data_irq();
	test_software_irqs();
	test_direct_flag_writes(I2C_SYSCON_MOD_DISABLED);
	test_direct_flag_writes(I2C_SYSCON_MOD_MASTER);
	configure_i2c();
	test_pmic();
	test_stop_after_final_data_irq();
	test_direct_control_writes();
	test_resume_without_buffer_access();
	test_stop_after_full_buffer(false);
	test_stop_after_full_buffer(true);
	test_transmit_stop_bit();
	test_byte_progress();
	test_buffer_direction();
	test_receive_after_write_address();
	test_transmit_after_receive(false);
	test_transmit_after_receive(true);
	test_clock_hold();
	test_missing_acknowledge();
	test_status_bits();
	test_transfer_pause(true);
	test_transfer_pause(false);
	test_stop_without_baud_rate();
	test_byte_count_lead();
	test_transmit_direction_delay();
	test_buffer_write_during_start();
	test_mode_disable();
	test_repeated_start();
	test_packet_sizes();
	test_register_dump();
	test_scan();
	test_recovery();
	test_category("Public polling driver");
	test_public_polling_driver();
	return test_finish();
}

#else

int i2c_v1_test(void) {
	test_start("I2Cv1");
	test_skip("I2Cv1", "unsupported");
	return test_finish();
}

#endif
