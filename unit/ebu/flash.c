#include <pmb887x.h>

#include "cfi/cfi.h"
#include "dma.h"
#include "test.h"

#define FLASH_ALIAS 0x90000000
#define WINDOW_MASK_32M 2
#define WINDOW_MASK_16M 3
#define READ_ARRAY 0xFF
#define SDRAM_MARKER 0xACED1234

static volatile uint32_t sdram_probe;

static void test_window(uint32_t cs, uint32_t base, uint32_t other_base) {
	uint32_t writable = EBU_BUSCON(cs);
	EBU_BUSCON(cs) = writable | EBU_BUSCON_WRITE;
	cfi_enter_query(base);
	bool blocked = !cfi_has_query_signature(other_base);

	EBU_BUSCON(cs) = writable;
	MMIO16(base) = READ_ARRAY;
	cfi_enter_query(base);
	bool entered = cfi_has_query_signature(other_base);

	EBU_BUSCON(cs) = writable | EBU_BUSCON_WRITE;
	MMIO16(base) = READ_ARRAY;
	bool retained = cfi_has_query_signature(base);

	EBU_BUSCON(cs) = writable;
	MMIO16(base) = READ_ARRAY;
	test_check("protected window blocks query entry", blocked);
	test_check("writable window enters query mode", entered);
	test_check("protected window reads QRY and blocks query exit", retained);
	test_check("clearing protection permits query exit", !cfi_has_query_signature(other_base));
}

static void test_dma(void) {
	uint32_t config = DMAC_CONFIG;
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	cfi_enter_query(FLASH_WINDOW_BASE);
	EBU_BUSCON(0) |= EBU_BUSCON_WRITE;
	bool protected_done = ebu_dma_write_halfword(FLASH_WINDOW_BASE, READ_ARRAY);
	bool retained = cfi_has_query_signature(FLASH_WINDOW_BASE);

	EBU_BUSCON(0) &= ~EBU_BUSCON_WRITE;
	bool writable_done = ebu_dma_write_halfword(FLASH_WINDOW_BASE, READ_ARRAY);
	bool exited = !cfi_has_query_signature(FLASH_WINDOW_BASE);
	MMIO16(FLASH_WINDOW_BASE) = READ_ARRAY;
	DMAC_CONFIG = config;

	test_check("protected DMA transfer completes", protected_done);
	test_check("protected window blocks DMA query exit", retained);
	test_check("writable DMA transfer completes", writable_done);
	test_check("writable window allows DMA query exit", exited);
}

static void test_overlap(void) {
	uint32_t base = FLASH_WINDOW_BASE;
	EBU_BUSCON(0) |= EBU_BUSCON_WRITE;
	EBU_BUSCON(4) |= EBU_BUSCON_WRITE;
	cfi_enter_query(base);
	bool blocked = !cfi_has_query_signature(base);

	EBU_BUSCON(4) &= ~EBU_BUSCON_WRITE;
	MMIO16(base) = READ_ARRAY;
	cfi_enter_query(base);
	bool entered = cfi_has_query_signature(base);

	EBU_BUSCON(4) |= EBU_BUSCON_WRITE;
	EBU_BUSCON(0) &= ~EBU_BUSCON_WRITE;
	MMIO16(base) = READ_ARRAY;
	test_check("two protected windows block query entry", blocked);
	test_check("writable CS4 permits query entry over protected CS0", entered);
	test_check("writable CS0 permits query exit over protected CS4", !cfi_has_query_signature(base));
}

static void test_partial_overlap(void) {
	uint32_t upper = FLASH_WINDOW_BASE + (16u << 20);
	cfi_map(4, FLASH_WINDOW_BASE, WINDOW_MASK_16M);
	EBU_BUSCON(0) |= EBU_BUSCON_WRITE;
	cfi_enter_query(FLASH_WINDOW_BASE);
	bool lower_entered = cfi_has_query_signature(FLASH_WINDOW_BASE);
	MMIO16(FLASH_WINDOW_BASE) = READ_ARRAY;
	cfi_enter_query(upper);
	bool upper_blocked = !cfi_has_query_signature(upper);

	EBU_BUSCON(0) &= ~EBU_BUSCON_WRITE;
	MMIO16(upper) = READ_ARRAY;
	cfi_enter_query(upper);
	bool upper_entered = cfi_has_query_signature(upper);
	MMIO16(upper) = READ_ARRAY;
	test_check("smaller writable CS4 permits query in lower half", lower_entered);
	test_check("CS0 remains protected outside CS4", upper_blocked);
	test_check("clearing CS0 protection permits query in upper half", upper_entered);
}

static __SRAM uint32_t read_sdram_under_flash_alias(void) {
	uint32_t addrsel = EBU_ADDRSEL(0);
	uint32_t probe = (uint32_t) &sdram_probe;
	uint32_t base = probe & ~((32u << 20) - 1);
	uint32_t other_half = base | (~probe & (16u << 20));

	EBU_ADDRSEL(4) = 0;
	EBU_BUSCON(0) |= EBU_BUSCON_WRITE;
	EBU_BUSCON(4) &= ~EBU_BUSCON_WRITE;
	EBU_ADDRSEL(0) = other_half | (WINDOW_MASK_16M << EBU_ADDRSEL_MASK_SHIFT) | EBU_ADDRSEL_REGENAB;
	EBU_ADDRSEL(4) = base | (WINDOW_MASK_32M << EBU_ADDRSEL_MASK_SHIFT) | EBU_ADDRSEL_REGENAB;
	uint32_t value = sdram_probe;
	EBU_ADDRSEL(4) = 0;
	EBU_ADDRSEL(0) = addrsel;
	return value;
}

int main(void) {
	test_start("EBU NOR write protection");
	EBU_CLC = 1 << MOD_CLC_RMC_SHIFT;
	uint32_t addrsel0 = EBU_ADDRSEL(0);
	uint32_t addrsel4 = EBU_ADDRSEL(4);
	uint32_t buscon0 = EBU_BUSCON(0);
	uint32_t buscon4 = EBU_BUSCON(4);

	EBU_ADDRSEL(4) = 0;
	cfi_map(0, FLASH_WINDOW_BASE, WINDOW_MASK_32M);
	MMIO16(FLASH_WINDOW_BASE) = READ_ARRAY;
	test_category("CS0 alone");
	test_window(0, FLASH_WINDOW_BASE, FLASH_WINDOW_BASE);

	test_category("DMA writes to CS0");
	test_dma();

	cfi_map(4, FLASH_ALIAS, WINDOW_MASK_32M);
	test_category("CS0 protected independently of CS4");
	test_window(0, FLASH_WINDOW_BASE, FLASH_ALIAS);
	test_category("CS4 protected independently of CS0");
	test_window(4, FLASH_ALIAS, FLASH_WINDOW_BASE);

	test_category("Overlapping CS0 and CS4");
	EBU_ADDRSEL(4) = EBU_ADDRSEL(0);
	test_overlap();
	test_category("CS4 covers half of CS0");
	test_partial_overlap();

	test_category("CS4 extends beyond CS0");
	sdram_probe = SDRAM_MARKER;
	uint32_t value = read_sdram_under_flash_alias();
	test_eq_u32("CS1 retains priority over CS4 outside CS0", SDRAM_MARKER, value);

	EBU_ADDRSEL(4) = 0;
	EBU_BUSCON(4) = buscon4;
	EBU_BUSCON(0) = buscon0;
	EBU_ADDRSEL(0) = addrsel0;
	EBU_ADDRSEL(4) = addrsel4;
	return test_finish();
}
