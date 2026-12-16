#include <pmb887x.h>
#include <sio.h>
#include <usb.h>

#include "dma.h"
#include "test.h"

#define PROBE_CS 5
#define SDRAM_ALIAS 0x90000000
#define SELF_REFRESH_STATUS (EBU_SDRMREF_SELFRENST | EBU_SDRMREF_SELFREXST)
#define SELF_REFRESH_COMMANDS (EBU_SDRMREF_SELFREN | EBU_SDRMREF_SELFREX)
#define SELF_REFRESH_POLL_LIMIT 10000
#define SELF_REFRESH_SAMPLES 128
#define CONSOLE_USB_IN_ENDPOINT 3
#define CONSOLE_USB_IN_SLOT (CONSOLE_USB_IN_ENDPOINT + 1)
#define CONSOLE_TX_POLL_LIMIT 100000
#define SDRSTAT_STATUS_MASK (EBU_SDRSTAT_SDRM_BUSY | EBU_SDRSTAT_REFERR)
#define WRITE_PROBE_INITIAL 0x12345678
#define WRITE_PROBE_BLOCKED 0x89ABCDEF
#define WRITE_PROBE_ALLOWED 0x55AA33CC

enum refresh_series {
	REFRESH_IDLE,
	REFRESH_EXTRA_POLL,
	REFRESH_TRANSITIONS,
};

static __SRAM_NOINIT bool usb_console;
static volatile uint32_t write_probe;
static volatile uint16_t dma_probe;

typedef struct {
	uint32_t addrsel;
	uint32_t buscon;
	uint32_t busap;
} ebu_region_t;

typedef struct {
	uint32_t clc;
	uint32_t con;
	uint32_t bfcon;
	uint32_t sdrmref0;
	uint32_t sdrmcon0;
	uint32_t sdrmod0;
	uint32_t sdrstat0;
	ebu_region_t cs1;
} ebu_cs1_guard_t;

static ebu_region_t read_region(uint32_t chip_select) {
	return (ebu_region_t) {
		.addrsel = EBU_ADDRSEL(chip_select),
		.buscon = EBU_BUSCON(chip_select),
		.busap = EBU_BUSAP(chip_select),
	};
}

static ebu_cs1_guard_t read_cs1_guard(void) {
	return (ebu_cs1_guard_t) {
		.clc = EBU_CLC,
		.con = EBU_CON,
		.bfcon = EBU_BFCON,
		.sdrmref0 = EBU_SDRMREF(0),
		.sdrmcon0 = EBU_SDRMCON(0),
		.sdrmod0 = EBU_SDRMOD(0),
		.sdrstat0 = EBU_SDRSTAT(0),
		.cs1 = read_region(1),
	};
}

static void test_reset_values(const ebu_cs1_guard_t *guard) {
	test_module_id("module ID", 0x0014C000, EBU_ID);
	/* The test executes from CS1, so disabling and re-enabling the EBU here would stop instruction fetches. */
	test_eq_u32("clock control reset value", 0, guard->clc);
	test_eq_u32("SDRAM0 controller is idle", 0, guard->sdrstat0 & SDRSTAT_STATUS_MASK);
	test_eq_u32("SDRAM1 controller is idle", 0, EBU_SDRSTAT(1) & SDRSTAT_STATUS_MASK);
#ifdef PMB8876
	test_eq_u32("SDRAM0 undocumented status bit 8 reads as one", EBU_SDRSTAT_UNK8, guard->sdrstat0);
	test_eq_u32("SDRAM1 undocumented status bit 8 reads as one", EBU_SDRSTAT_UNK8, EBU_SDRSTAT(1));
#endif
	test_check("CS1 memory region is enabled", (guard->cs1.addrsel & EBU_ADDRSEL_REGENAB) != 0);
	test_eq_u32(
		"CS1 uses the SDRAM0 controller",
		3,
		(guard->cs1.buscon & EBU_BUSCON_AGEN) >> EBU_BUSCON_AGEN_SHIFT
	);
	test_eq_u32("CS5 is disabled before the probe", 0, EBU_ADDRSEL(PROBE_CS) & EBU_ADDRSEL_REGENAB);
	test_eq_u32("BFCON DBA1 layout", BIT(26), EBU_BFCON_DBA1);

	printf(
		"# EBU: CLC=%08X CON=%08X BFCON=%08X USERCON=%08X EMUAS=%08X EMUOVL=%08X\n",
		(unsigned int) guard->clc,
		(unsigned int) guard->con,
		(unsigned int) guard->bfcon,
		(unsigned int) EBU_USERCON,
		(unsigned int) EBU_EMUAS,
		(unsigned int) EBU_EMUOVL
	);
	for (uint32_t chip_select = 0; chip_select < 7; chip_select++) {
		ebu_region_t region = read_region(chip_select);
		printf(
			"# EBU CS%u: ADDRSEL=%08X BUSCON=%08X BUSAP=%08X\n",
			(unsigned int) chip_select,
			(unsigned int) region.addrsel,
			(unsigned int) region.buscon,
			(unsigned int) region.busap
		);
	}
	printf(
		"# EBU SDRAM0: REF=%08X CON=%08X MOD=%08X STAT=%08X\n",
		(unsigned int) guard->sdrmref0,
		(unsigned int) guard->sdrmcon0,
		(unsigned int) guard->sdrmod0,
		(unsigned int) guard->sdrstat0
	);
	printf(
		"# EBU SDRAM1: REF=%08X CON=%08X MOD=%08X STAT=%08X\n",
		(unsigned int) EBU_SDRMREF(1),
		(unsigned int) EBU_SDRMCON(1),
		(unsigned int) EBU_SDRMOD(1),
		(unsigned int) EBU_SDRSTAT(1)
	);
}

static void test_write_protection(const ebu_cs1_guard_t *guard) {
	uint32_t writable_buscon = guard->cs1.buscon & ~EBU_BUSCON_WRITE;

	EBU_BUSCON(1) = writable_buscon;
	write_probe = WRITE_PROBE_INITIAL;
	EBU_BUSCON(1) = writable_buscon | EBU_BUSCON_WRITE;
	write_probe = WRITE_PROBE_BLOCKED;
	uint32_t protected_value = write_probe;

	EBU_BUSCON(1) = writable_buscon;
	write_probe = WRITE_PROBE_ALLOWED;
	uint32_t writable_value = write_probe;
	EBU_BUSCON(1) = guard->cs1.buscon;

	test_eq_u32("write protection blocks an external-memory write", WRITE_PROBE_INITIAL, protected_value);
	test_eq_u32("clearing write protection enables external-memory writes", WRITE_PROBE_ALLOWED, writable_value);
}

static void test_sdram_overlap(const ebu_cs1_guard_t *guard) {
	ebu_region_t mirror = read_region(PROBE_CS);
	uint32_t writable = guard->cs1.buscon & ~EBU_BUSCON_WRITE;
	EBU_BUSCON(PROBE_CS) = writable;
	EBU_BUSAP(PROBE_CS) = guard->cs1.busap;
	EBU_ADDRSEL(PROBE_CS) = guard->cs1.addrsel;
	write_probe = WRITE_PROBE_INITIAL;
	EBU_BUSCON(1) = writable | EBU_BUSCON_WRITE;
	write_probe = WRITE_PROBE_ALLOWED;
	uint32_t value = write_probe;

	EBU_BUSCON(1) = guard->cs1.buscon;
	EBU_ADDRSEL(PROBE_CS) = mirror.addrsel;
	EBU_BUSCON(PROBE_CS) = mirror.buscon;
	EBU_BUSAP(PROBE_CS) = mirror.busap;
	test_eq_u32("writable CS5 permits writes over protected CS1", WRITE_PROBE_ALLOWED, value);
}

static void test_sdram_dma(const ebu_cs1_guard_t *guard) {
	ebu_region_t mirror = read_region(PROBE_CS);
	uint32_t config = DMAC_CONFIG;
	uint32_t writable = guard->cs1.buscon & ~EBU_BUSCON_WRITE;
	uint32_t offset = (uint32_t) &dma_probe - (guard->cs1.addrsel & EBU_ADDRSEL_BASE);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	EBU_BUSAP(PROBE_CS) = guard->cs1.busap;
	EBU_BUSCON(PROBE_CS) = writable | EBU_BUSCON_WRITE;
	EBU_ADDRSEL(PROBE_CS) = SDRAM_ALIAS | (guard->cs1.addrsel & ~EBU_ADDRSEL_BASE);

	dma_probe = 0x1234;
	bool blocked_done = ebu_dma_write_halfword(SDRAM_ALIAS + offset, 0xABCD);
	uint16_t protected_value = dma_probe;
	EBU_BUSCON(PROBE_CS) = writable;
	bool writable_done = ebu_dma_write_halfword(SDRAM_ALIAS + offset, 0x55AA);
	uint16_t writable_value = dma_probe;

	EBU_ADDRSEL(PROBE_CS) = mirror.addrsel;
	EBU_BUSCON(PROBE_CS) = mirror.buscon;
	EBU_BUSAP(PROBE_CS) = mirror.busap;
	DMAC_CONFIG = config;
	test_check("protected SDRAM DMA completes without error", blocked_done);
	test_eq_u32("protected CS5 blocks DMA writes to SDRAM", 0x1234, protected_value);
	test_check("writable SDRAM DMA completes without error", writable_done);
	test_eq_u32("writable CS5 allows DMA writes to SDRAM", 0x55AA, writable_value);
}

static __SRAM __attribute__((noreturn)) void self_refresh_timeout(void) {
	static const char MESSAGE[] __attribute__((section(".sram.rodata"))) =
		"Bail out! SELFREX/SELFREN timeout\n# result: FAIL (1 failed)\n";

	if (usb_console) {
		USB_EP_READY_INT_STATUS_LOW = BIT(CONSOLE_USB_IN_ENDPOINT);
		USB_EP_DONE_INT_STATUS_LOW = BIT(CONSOLE_USB_IN_ENDPOINT);
		USB_EP_CONTROL(CONSOLE_USB_IN_SLOT) &= ~USB_EP_CONTROL_COMMIT;
		for (size_t i = 0; i < sizeof(MESSAGE); i++)
			USB_EP_DATA(CONSOLE_USB_IN_SLOT) = MESSAGE[i];
		USB_EP_CONTROL(CONSOLE_USB_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
		USB_EP_CONFIG(CONSOLE_USB_IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	} else {
		size_t sent = 0;
		for (uint32_t i = 0; i < CONSOLE_TX_POLL_LIMIT && sent < sizeof(MESSAGE); i++) {
			if (!(USART_FSTAT(USART0) & USART_FSTAT_TXFFL))
				USART_TXB(USART0) = MESSAGE[sent++];
		}
	}
	while (true)
		;
}

static __SRAM uint32_t wait_for_refresh_status(uint32_t status) {
	for (uint32_t i = 0; i < SELF_REFRESH_POLL_LIMIT; i++) {
		uint32_t value = EBU_SDRMREF(0);
		if (value & status)
			return value;
	}
	self_refresh_timeout();
}

static __SRAM uint32_t measure_refresh_ticks(uint32_t config, enum refresh_series series) {
	bool enter = series == REFRESH_TRANSITIONS;
	uint32_t first_mask = series == REFRESH_EXTRA_POLL ? 0 : EBU_SDRMREF_SELFREXST;
	uint32_t entry_command = enter ? config | EBU_SDRMREF_SELFREN : config;
	uint32_t entry_status = enter ? EBU_SDRMREF_SELFRENST : EBU_SDRMREF_SELFREXST;
	uint32_t exit_command = enter ? config | EBU_SDRMREF_SELFREX : config;

	uint32_t start = STM_TIM0;
	for (uint32_t i = 0; i < SELF_REFRESH_SAMPLES; i++) {
		EBU_SDRMREF(0) = entry_command;
		wait_for_refresh_status(entry_status);
		EBU_SDRMREF(0) = config;

		uint32_t remaining = SELF_REFRESH_POLL_LIMIT;
		EBU_SDRMREF(0) = exit_command;
		bool done = (EBU_SDRMREF(0) & first_mask) != 0;
		while (!done) {
			if (--remaining == 0)
				self_refresh_timeout();
			done = (EBU_SDRMREF(0) & EBU_SDRMREF_SELFREXST) != 0;
		}
		EBU_SDRMREF(0) = config;
	}
	return STM_TIM0 - start;
}

static __SRAM void test_self_refresh(void) {
	uint32_t config = EBU_SDRMREF(0) & ~(SELF_REFRESH_COMMANDS | SELF_REFRESH_STATUS);
	bool irq_disabled = cpu_enable_irq(false);
	bool fiq_disabled = cpu_enable_fiq(false);
	__asm__ volatile("mcr p15, 0, %0, c7, c10, 4" : : "r" (0) : "memory");

	EBU_SDRMREF(0) = config | EBU_SDRMREF_SELFREN;
	uint32_t entry = wait_for_refresh_status(EBU_SDRMREF_SELFRENST);
	EBU_SDRMREF(0) = config;
	uint32_t active = EBU_SDRMREF(0);
	uint32_t other = EBU_SDRMREF(1);
	EBU_SDRMREF(0) = config | EBU_SDRMREF_SELFREX;
	uint32_t exit_status = wait_for_refresh_status(EBU_SDRMREF_SELFREXST);
	EBU_SDRMREF(0) = config;
	uint32_t idle = EBU_SDRMREF(0);

	measure_refresh_ticks(config, REFRESH_EXTRA_POLL);
	uint32_t idle_ticks = measure_refresh_ticks(config, REFRESH_IDLE);
	uint32_t extra_poll_ticks = measure_refresh_ticks(config, REFRESH_EXTRA_POLL);
	uint32_t transition_ticks = measure_refresh_ticks(config, REFRESH_TRANSITIONS);

	cpu_enable_fiq(!fiq_disabled);
	cpu_enable_irq(!irq_disabled);

	test_eq_u32("SELFREN replaces exit status", EBU_SDRMREF_SELFRENST, entry & SELF_REFRESH_STATUS);
	test_eq_u32("entry survives clearing SELFREN", EBU_SDRMREF_SELFRENST, active & SELF_REFRESH_STATUS);
	test_eq_u32("SDRMREF1 has no entry or exit status", 0, other & SELF_REFRESH_STATUS);
	test_eq_u32("SELFREX replaces entry status", EBU_SDRMREF_SELFREXST, exit_status & SELF_REFRESH_STATUS);
	test_eq_u32("exit survives clearing SELFREX", EBU_SDRMREF_SELFREXST, idle & SELF_REFRESH_STATUS);

	printf("# STM ticks for %u iterations at 26 MHz: idle=%lu, one extra poll=%lu, self-refresh=%lu\n",
		SELF_REFRESH_SAMPLES, idle_ticks, extra_poll_ticks, transition_ticks);
	if (!test_check("STM distinguishes one extra status poll", extra_poll_ticks > idle_ticks))
		return;

	uint32_t poll_ticks = extra_poll_ticks - idle_ticks;
	uint32_t tolerance = poll_ticks / 2;
	printf("# Extra STM ticks over idle: one poll=%lu, self-refresh=%ld, tolerance=%lu\n",
		poll_ticks, (int32_t) (transition_ticks - idle_ticks), tolerance);
	test_check("self-refresh adds about one status poll per exit",
		test_u32_in_interval(transition_ticks, extra_poll_ticks - tolerance, extra_poll_ticks + tolerance));
}

int main(void) {
	test_start("EBU peripheral test");
	ebu_cs1_guard_t cs1_guard = read_cs1_guard();

	test_category("Reset values");
	test_reset_values(&cs1_guard);
	test_category("Write protection");
	test_write_protection(&cs1_guard);
	test_sdram_overlap(&cs1_guard);
	test_sdram_dma(&cs1_guard);
	test_category("SDRAM self-refresh");
	usb_console = sio_is_usb();
	if (usb_console && !usb_flush()) {
		test_check("flush USB console before self-refresh", false);
	} else {
		test_self_refresh();
	}

	return test_finish();
}
