#include <pmb887x.h>

#include "dma.h"
#include "test.h"

#define PROBE_CS 5
#define SDRAM_ALIAS 0x90000000
#define SDRSTAT_STATUS_MASK (EBU_SDRSTAT_SDRM_BUSY | EBU_SDRSTAT_REFERR)
#define WRITE_PROBE_INITIAL 0x12345678
#define WRITE_PROBE_BLOCKED 0x89ABCDEF
#define WRITE_PROBE_ALLOWED 0x55AA33CC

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

int main(void) {
	test_start("EBU peripheral test");
	ebu_cs1_guard_t cs1_guard = read_cs1_guard();

	test_category("Reset values");
	test_reset_values(&cs1_guard);
	test_category("Write protection");
	test_write_protection(&cs1_guard);
	test_sdram_overlap(&cs1_guard);
	test_sdram_dma(&cs1_guard);

	return test_finish();
}
