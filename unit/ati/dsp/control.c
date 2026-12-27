#include <pmb887x.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/control-code.inc"
#include "ati/dsp/memory-code.inc"

#define SEMAPHORE_COUNT 16U
#define MAILBOX_COUNT 8U
#define UNMAPPED_ADDRESS 0x9FFD0010U
#define SETTLE_US 10000U
#define DSP_PASSES 2000U
#define HOST_PASSES 200U
#define ALL_EVENTS \
	(W218X_DSP0_CTRL_INT_STATUS_UNMAPPED_ACCESS | W218X_DSP0_CTRL_INT_STATUS_MEMORY_READ | \
		W218X_DSP0_CTRL_INT_STATUS_MEMORY_WRITE | W218X_DSP0_CTRL_INT_STATUS_DOORBELL | \
		W218X_DSP0_CTRL_INT_STATUS_UNK1C_ZERO)

struct access_case {
	const char *name;
	const uint8_t *code;
	size_t size;
	uint32_t address;
	uint32_t events;
};

static uint32_t dsp_load(const struct dsp_core *core, uint32_t offset) {
	struct dsp_input input = { .ar[2] = DSP_OWN_REGISTER(offset) };
	struct dsp_output output = { 0 };
	test_check_invariant("the DSP load completes", dsp_execute(core, DSP_CODE(LOAD32), &input, &output));
	return output.ar[4];
}

static void dsp_store(const struct dsp_core *core, uint32_t offset, uint32_t value) {
	struct dsp_input input = { .ar[2] = DSP_OWN_REGISTER(offset), .ar[3] = value };
	struct dsp_output output = { 0 };
	test_check_invariant("the DSP store completes", dsp_execute(core, DSP_CODE(STORE32), &input, &output));
}

static void semaphores_release(void) {
	for (size_t core = 0; core < ARRAY_SIZE(DSP_CORES); core++) {
		for (uint32_t i = 0; i < SEMAPHORE_COUNT; i++)
			ati_mm_write(dsp_register(&DSP_CORES[core], W218X_DSP0_SEMAPHORE(i)), 0);
	}
}

static void test_semaphores(const struct dsp_core *core) {
	const struct dsp_core *other = dsp_core_get_other(core);
	uint32_t dsp_taken = 0;
	uint32_t host_locked = 0;
	uint32_t other_locked = 0;
	uint32_t dsp_retaken = 0;
	semaphores_release();
	for (uint32_t i = 0; i < SEMAPHORE_COUNT; i++) {
		uint32_t semaphore = dsp_register(core, W218X_DSP0_SEMAPHORE(i));
		if (dsp_load(core, semaphore) == 0)
			dsp_taken |= BIT(i);
		if (ati_mm_read(dsp_register(other, W218X_DSP0_SEMAPHORE(i))) != 0)
			other_locked |= BIT(i);
		if (ati_mm_read(semaphore) == W218X_DSP0_SEMAPHORE_LOCKED)
			host_locked |= BIT(i);
		ati_mm_write(semaphore, 0);
		if (dsp_load(core, semaphore) == 0)
			dsp_retaken |= BIT(i);
	}
	test_eq_u32("the DSP takes 16 free semaphores", 0xFFFF, dsp_taken);
	test_eq_u32("the host then finds them locked", 0xFFFF, host_locked);
	test_eq_u32("the semaphores of the other core stay free", 0, other_locked);
	test_eq_u32("a host release lets the DSP take them again", 0xFFFF, dsp_retaken);

	uint32_t first = dsp_register(core, W218X_DSP0_SEMAPHORE(0));
	dsp_store(core, first, W218X_DSP0_SEMAPHORE_LOCKED);
	test_eq_u32("a write with bit 0 set does not release", W218X_DSP0_SEMAPHORE_LOCKED, ati_mm_read(first));
	dsp_store(core, first, 0);
	test_eq_u32("a DSP release lets the host take it", 0, ati_mm_read(first));
	semaphores_release();
}

static bool semaphore_wait(uint32_t semaphore, uint32_t *refusals) {
	stopwatch_t started = stopwatch_get();
	while (ati_mm_read(semaphore) != 0) {
		(*refusals)++;
		if (stopwatch_elapsed_us(started) > SETTLE_US)
			return false;
	}
	return true;
}

static void test_semaphore_exclusion(const struct dsp_core *core) {
	uint32_t semaphore = dsp_register(core, W218X_DSP0_SEMAPHORE(0));
	semaphores_release();
	dsp_window_set(core, DSP_WINDOW_NCW1, DSP_SCRATCH_CHIP_ADDRESS);
	ati_write32(DSP_SCRATCH_CHIP_ADDRESS, 0);
	struct dsp_input input = {
		.ar[2] = DSP_OWN_REGISTER(semaphore), .ar[3] = DSP_NCW1_BASE, .ar[5] = DSP_PASSES,
	};
	dsp_code_write(core, DSP_CODE(COUNT_LOCKED));
	dsp_run_start(core, &input, 1, false);

	uint32_t refusals = 0;
	uint32_t passes = 0;
	while (passes < HOST_PASSES && semaphore_wait(semaphore, &refusals)) {
		ati_write32(DSP_SCRATCH_CHIP_ADDRESS, ati_read(DSP_SCRATCH_CHIP_ADDRESS) + 1);
		ati_mm_write(semaphore, 0);
		passes++;
	}
	test_check("the DSP finishes its passes", dsp_run_wait(core));
	test_eq_u32("the host finishes its passes", HOST_PASSES, passes);
	test_check("the host found the semaphore taken", refusals != 0);
	test_eq_u32("no increment under the semaphore is lost", DSP_PASSES + HOST_PASSES,
		ati_read(DSP_SCRATCH_CHIP_ADDRESS));
	semaphores_release();
	test_watchdog_reset();
}

/* The last semaphore state stays on the read bus of its block and is ORed into reads of other MM registers. */
static void test_semaphore_read_bus(const struct dsp_core *core) {
	const struct dsp_core *other = dsp_core_get_other(core);
	uint32_t semaphore = dsp_register(core, W218X_DSP0_SEMAPHORE(0));
	uint32_t own_mailbox = dsp_register(core, W218X_DSP0_MAILBOX(0));
	uint32_t other_mailbox = dsp_register(other, W218X_DSP0_MAILBOX(0));
	semaphores_release();
	ati_mm_write(W218X_DSP_INT_MASK, 0);
	ati_mm_write(own_mailbox, 0x10);
	ati_mm_write(other_mailbox, 0x20);
	ati_write32(DSP_SCRATCH_CHIP_ADDRESS, 0x30);

	ati_mm_read(semaphore);
	test_eq_u32("taking a semaphore leaves other reads alone", 0x20, ati_mm_read(other_mailbox));
	ati_mm_read(semaphore);
	test_eq_u32("a locked result is ORed into a read of the other block", 0x21, ati_mm_read(other_mailbox));
	test_eq_u32("and into a register outside both blocks", 1, ati_mm_read(W218X_DSP_INT_MASK));
	test_eq_u32("but not into memory", 0x30, ati_read(DSP_SCRATCH_CHIP_ADDRESS));
	test_eq_u32("nor into the own block", 0x10, ati_mm_read(own_mailbox));
	test_eq_u32("whose read ends the effect", 0x20, ati_mm_read(other_mailbox));
	ati_mm_read(semaphore);
	ati_mm_write(own_mailbox, 0x10);
	test_eq_u32("a write to the own block ends it too", 0x20, ati_mm_read(other_mailbox));
	semaphores_release();
}

static void test_mailboxes(const struct dsp_core *core) {
	uint32_t host_to_dsp = 0;
	uint32_t dsp_to_host = 0;
	for (uint32_t i = 0; i < MAILBOX_COUNT; i++) {
		uint32_t mailbox = dsp_register(core, W218X_DSP0_MAILBOX(i));
		ati_mm_write(mailbox, 0xA5000000 | i);
		if (dsp_load(core, mailbox) == (0xA5000000 | i))
			host_to_dsp |= BIT(i);
		dsp_store(core, mailbox, 0x5A000000 | i);
		if (ati_mm_read(mailbox) == (0x5A000000 | i))
			dsp_to_host |= BIT(i);
	}
	test_eq_u32("the DSP reads eight host words", 0xFF, host_to_dsp);
	test_eq_u32("the host reads eight DSP words", 0xFF, dsp_to_host);
}

static bool host_interrupt_is_latched(const struct dsp_core *core) {
	return (ati_mm_read(W218X_GEN_INT_STATUS) & core->interrupt_status) != 0;
}

static bool status_is_set(const struct dsp_core *core, uint32_t mask) {
	return (ati_mm_read(dsp_register(core, W218X_DSP0_CTRL_INT_STATUS)) & mask) != 0;
}

static void events_clear(const struct dsp_core *core) {
	ati_mm_write(dsp_register(core, W218X_DSP0_CTRL_INT_STATUS), W218X_DSP0_CTRL_INT_STATUS_DOORBELL);
	ati_mm_write(W218X_GEN_INT_STATUS, core->interrupt_status);
}

static void test_doorbell(const struct dsp_core *core) {
	uint32_t enable = dsp_register(core, W218X_DSP0_CTRL_INT_ENABLE);
	uint32_t status = dsp_register(core, W218X_DSP0_CTRL_INT_STATUS);
	uint32_t doorbell = dsp_register(core, W218X_DSP0_CTRL_DOORBELL);
	const uint32_t EVENT = W218X_DSP0_CTRL_INT_STATUS_DOORBELL;

	ati_mm_write(enable, 0);
	events_clear(core);
	dsp_store(core, doorbell, 0x12345678);
	test_eq_u32("the doorbell word keeps the value", 0x12345678, ati_mm_read(doorbell));
	test_check("a DSP doorbell sets INT_STATUS", status_is_set(core, EVENT));
	test_check("without the enable there is no host interrupt", !host_interrupt_is_latched(core));
	ati_mm_write(enable, W218X_DSP0_CTRL_INT_ENABLE_DOORBELL);
	test_check("enabling a pending doorbell does not latch one", !host_interrupt_is_latched(core));

	events_clear(core);
	test_check("the host clears INT_STATUS by writing 1", !status_is_set(core, EVENT));
	dsp_store(core, doorbell, 0);
	test_check("a zero doorbell sets nothing", !status_is_set(core, EVENT) && !host_interrupt_is_latched(core));

	dsp_store(core, doorbell, 1);
	test_check("an enabled doorbell latches the host interrupt", host_interrupt_is_latched(core));
	dsp_store(core, status, EVENT);
	test_check("the DSP clears INT_STATUS by writing 1", !status_is_set(core, EVENT));
	test_check("the host interrupt stays latched", host_interrupt_is_latched(core));
	ati_mm_write(enable, 0);
	test_check("also after the enable is cleared", host_interrupt_is_latched(core));
	ati_mm_write(W218X_GEN_INT_STATUS, core->interrupt_status);
	test_check("GEN_INT_STATUS acknowledges it", !host_interrupt_is_latched(core));

	ati_mm_write(enable, W218X_DSP0_CTRL_INT_ENABLE_DOORBELL);
	ati_mm_write(doorbell, 1);
	test_check("a host write to the doorbell has the same effect",
		status_is_set(core, EVENT) && host_interrupt_is_latched(core));
	ati_mm_write(W218X_GEN_INT_STATUS, core->interrupt_status);
	test_check("the acknowledge leaves INT_STATUS set", status_is_set(core, EVENT));
	test_check("and a pending INT_STATUS does not latch again", !host_interrupt_is_latched(core));

	ati_mm_write(enable, 0);
	events_clear(core);
}

static void test_interrupt_pin(const struct dsp_core *core) {
	uint32_t enable = dsp_register(core, W218X_DSP0_CTRL_INT_ENABLE);
	gpio_init_input(GPIO_MM_INT0, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	ati_mm_update(W218X_CIF_CNTL, 0, W218X_CIF_CNTL_INTB_OE);
	ati_mm_update(W218X_CIF_IO, 0, W218X_CIF_IO_INTB_SRP);
	ati_mm_write(W218X_GEN_INT_CNTL, core->interrupt_status);
	ati_mm_write(enable, W218X_DSP0_CTRL_INT_ENABLE_DOORBELL);
	events_clear(core);

	ati_mm_write(W218X_DSP_INT_MASK, core->interrupt_mask);
	dsp_store(core, dsp_register(core, W218X_DSP0_CTRL_DOORBELL), 1);
	test_check("DSP_INT_MASK does not stop the latch", host_interrupt_is_latched(core));
	test_check("but keeps MM_INT0 released", !ati_int0_is_low());
	events_clear(core);
	ati_mm_write(W218X_DSP_INT_MASK, 0);
	dsp_store(core, dsp_register(core, W218X_DSP0_CTRL_DOORBELL), 1);
	test_check("an unmasked doorbell drives MM_INT0 low", ati_int0_is_low());

	events_clear(core);
	test_check("the acknowledge releases it", !ati_int0_is_low());
	ati_mm_write(enable, 0);
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
}

static void test_unk1c_event(const struct dsp_core *core) {
	uint32_t control = dsp_register(core, W218X_DSP0_CTRL_UNK1C);
	uint32_t status = dsp_register(core, W218X_DSP0_CTRL_INT_STATUS);
	const uint32_t EVENT = W218X_DSP0_CTRL_INT_STATUS_UNK1C_ZERO;
	uint32_t saved = ati_mm_read(control);
	test_check("UNK1C_ZERO is 0 at the reset value", !status_is_set(core, EVENT));
	ati_mm_write(dsp_register(core, W218X_DSP0_CTRL_INT_ENABLE), W218X_DSP0_CTRL_INT_ENABLE_UNK1C_ZERO);
	ati_mm_write(control, saved & ~W218X_DSP0_CTRL_UNK1C_UNK8);
	test_check("UNK1C.UNK8 = 0 sets UNK1C_ZERO", status_is_set(core, EVENT));
	test_check("and latches the host interrupt", host_interrupt_is_latched(core));
	ati_mm_write(status, EVENT);
	test_check("writing 1 does not clear it while the field is 0", status_is_set(core, EVENT));
	ati_mm_write(control, saved);
	test_check("it stays set when the field is restored", status_is_set(core, EVENT));
	ati_mm_write(status, EVENT);
	test_check("then writing 1 clears it", !status_is_set(core, EVENT));
	ati_mm_write(dsp_register(core, W218X_DSP0_CTRL_INT_ENABLE), 0);
	events_clear(core);
}

static void test_access_events(const struct dsp_core *core) {
	const uint32_t UNMAPPED = W218X_DSP0_CTRL_INT_STATUS_UNMAPPED_ACCESS;
	const uint32_t READ = W218X_DSP0_CTRL_INT_STATUS_MEMORY_READ;
	const uint32_t WRITE = W218X_DSP0_CTRL_INT_STATUS_MEMORY_WRITE;
	const uint32_t MAILBOX = DSP_OWN_REGISTER(W218X_DSP0_MAILBOX(0));
	const struct access_case cases[] = {
		{ "fetches set MEMORY_READ", DSP_CODE(JUMP_FOREVER), 0, READ },
		{ "register loads add nothing", DSP_CODE(LOAD_FOREVER), MAILBOX, READ },
		{ "register stores add nothing", DSP_CODE(STORE_FOREVER), MAILBOX, READ },
		{ "memory stores set MEMORY_WRITE", DSP_CODE(STORE_FOREVER), DSP_NCW1_BASE, READ | WRITE },
		{ "loads from nowhere set UNMAPPED_ACCESS", DSP_CODE(LOAD_FOREVER), UNMAPPED_ADDRESS, READ | UNMAPPED },
		{ "stores to nowhere set UNMAPPED_ACCESS", DSP_CODE(STORE_FOREVER), UNMAPPED_ADDRESS, READ | UNMAPPED },
	};
	uint32_t enable = dsp_register(core, W218X_DSP0_CTRL_INT_ENABLE);
	uint32_t status = dsp_register(core, W218X_DSP0_CTRL_INT_STATUS);
	for (size_t i = 0; i < ARRAY_SIZE(cases); i++) {
		if (!test_check_invariant(cases[i].name, dsp_monitor_start(core)))
			return;
		dsp_window_set(core, DSP_WINDOW_NCW1, DSP_SCRATCH_CHIP_ADDRESS);
		struct dsp_input input = { .ar[2] = cases[i].address };
		dsp_code_write(core, cases[i].code, cases[i].size);
		dsp_run_start(core, &input, 1, false);
		stopwatch_usleep_wd(SETTLE_US);
		ati_mm_write(status, ALL_EVENTS);
		stopwatch_usleep_wd(SETTLE_US);
		test_eq_u32(cases[i].name, cases[i].events, ati_mm_read(status));

		uint32_t latched = 0;
		for (uint32_t event = UNMAPPED; event <= WRITE; event <<= 1) {
			ati_mm_write(enable, 0);
			ati_mm_write(W218X_GEN_INT_STATUS, core->interrupt_status);
			ati_mm_write(status, ALL_EVENTS);
			ati_mm_write(enable, event);
			ati_mm_write(status, ALL_EVENTS);
			stopwatch_usleep_wd(SETTLE_US);
			if (host_interrupt_is_latched(core))
				latched |= event;
		}
		ati_mm_write(enable, 0);
		test_eq_u32("INT_ENABLE latches the host interrupt on the same events", cases[i].events, latched);
	}
	ati_mm_write(dsp_register(core, W218X_DSP0_CTRL_RUN), 0);
	ati_mm_write(status, ALL_EVENTS);
	test_eq_u32("a stopped core sets no event", 0, ati_mm_read(status));
	dsp_reset_assert(core);
	events_clear(core);
}

int main(void) {
	test_start("ATI media DSP control block");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			continue;
		test_mailboxes(core);
		test_semaphores(core);
		test_semaphore_exclusion(core);
		test_semaphore_read_bus(core);
		test_doorbell(core);
		test_interrupt_pin(core);
		test_unk1c_event(core);
		test_access_events(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
