#include <pmb887x.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/memory-code.inc"

#define TAGS_CHIP_ADDRESS DSP_SCRATCH_CHIP_ADDRESS
#define TAGS_BYTES 0x6000U
#define WINDOW_BYTES 0x1000U
#define ADDRESS_SPACE_BYTES 0x1000000U
#define DATA_CHIP_ADDRESS (TAGS_CHIP_ADDRESS + TAGS_BYTES)

struct address_case {
	uint32_t address;
	uint32_t chip_address;
};

static bool execute(
	const struct dsp_core *core,
	const uint8_t *code,
	size_t size,
	uint32_t address,
	uint32_t value,
	struct dsp_output *output
) {
	struct dsp_input input = { .ar[2] = address, .ar[3] = value };
	return dsp_execute(core, code, size, &input, output);
}

static uint32_t window_get_chip_address(enum dsp_window window) {
	return TAGS_CHIP_ADDRESS + window * WINDOW_BYTES;
}

static void tags_write(void) {
	for (uint32_t offset = 0; offset < TAGS_BYTES; offset += 4)
		ati_write32(TAGS_CHIP_ADDRESS + offset, TAGS_CHIP_ADDRESS + offset);
}

static void windows_configure(const struct dsp_core *core) {
	for (uint32_t window = DSP_WINDOW_CW2; window <= DSP_WINDOW_NCW2; window++)
		dsp_window_set(core, window, window_get_chip_address(window));
}

static void test_load(
	const struct dsp_core *core,
	const char *name,
	const uint8_t *code,
	size_t size,
	uint32_t address,
	uint32_t expected
) {
	struct dsp_output output = { 0 };
	bool completed = execute(core, code, size, address, 0, &output);
	if (test_check_invariant(name, completed && output.vector == DSP_VECTOR_NONE))
		test_eq_u32(name, expected, output.ar[4]);
}

static void test_address_decoder(const struct dsp_core *core) {
	const uint32_t CW2 = window_get_chip_address(DSP_WINDOW_CW2);
	const uint32_t CW3 = window_get_chip_address(DSP_WINDOW_CW3);
	const uint32_t CW4 = window_get_chip_address(DSP_WINDOW_CW4);
	const uint32_t NCW1 = window_get_chip_address(DSP_WINDOW_NCW1);
	const uint32_t NCW2 = window_get_chip_address(DSP_WINDOW_NCW2);
	const uint32_t CW1 = TAGS_CHIP_ADDRESS;
	const struct address_case cases[] = {
		{ 0x00000010, CW1 }, { 0x04000010, CW1 }, { 0x20000010, CW1 }, { 0x5C000010, CW1 }, { 0x7C000010, CW1 },
		{ 0x01000010, CW2 }, { 0x1D000010, CW2 }, { 0x21000010, CW2 }, { 0x41000010, CW2 }, { 0x5D000010, CW2 },
		{ 0x02000010, CW3 }, { 0x3E000010, CW3 }, { 0x42000010, CW3 }, { 0x03000010, CW4 }, { 0x5F000010, CW4 },
		{ 0x61000010, CW2 }, { 0x65000010, CW2 }, { 0x69000010, CW2 }, { 0x71000010, CW2 }, { 0x7D000010, CW2 },
		{ 0x62000010, CW3 }, { 0x66000010, CW3 }, { 0x6A000010, CW3 }, { 0x72000010, CW3 }, { 0x7E000010, CW3 },
		{ 0x63000010, CW4 }, { 0x67000010, CW4 }, { 0x6B000010, CW4 }, { 0x73000010, CW4 }, { 0x7F000010, CW4 },
		{ 0x80000010, NCW1 }, { 0x81000010, NCW1 }, { 0x90000010, NCW1 }, { 0x9F000010, NCW1 }, { 0xA0000010, NCW1 },
		{ 0xBF000010, NCW1 },
		{ 0xC0000010, NCW2 }, { 0xC1000010, NCW2 }, { 0xD0000010, NCW2 }, { 0xE0000010, NCW2 }, { 0xFF000010, NCW2 },
	};
	uint32_t errors = 0;
	for (size_t i = 0; i < ARRAY_SIZE(cases); i++) {
		struct dsp_output output = { 0 };
		uint32_t address = cases[i].address;
		if (cases[i].chip_address == CW1)
			address += TAGS_CHIP_ADDRESS - core->monitor_chip_address;
		bool completed = execute(core, DSP_CODE(LOAD32), address, 0, &output);
		uint32_t expected = cases[i].chip_address + 0x10;
		if (completed && output.vector == DSP_VECTOR_NONE && output.ar[4] == expected)
			continue;
		printf("# load %08lX: expected the word of %06lX, got %08lX, vector %lu\n", cases[i].address, expected,
			output.ar[4], output.vector);
		errors++;
	}
	test_eq_u32("bit 31 with bits 25:24 or bit 30 selects the window", 0, errors);
}

static void test_window_base(const struct dsp_core *core) {
	const uint32_t NCW1 = window_get_chip_address(DSP_WINDOW_NCW1);
	dsp_window_set(core, DSP_WINDOW_NCW1, NCW1 + 0x800);
	test_load(core, "the base is added to the offset", DSP_CODE(LOAD32), DSP_NCW1_BASE + 0x40, NCW1 + 0x840);
	dsp_window_set(core, DSP_WINDOW_NCW1, NCW1 + 0x14);
	test_load(core, "base bits 2:0 are ignored", DSP_CODE(LOAD32), DSP_NCW1_BASE, NCW1 + 0x10);
	dsp_window_set(core, DSP_WINDOW_NCW1, ADDRESS_SPACE_BYTES - WINDOW_BYTES);
	test_load(core, "the sum wraps at 16 MiB", DSP_CODE(LOAD32), DSP_NCW1_BASE + WINDOW_BYTES + NCW1, NCW1);
	dsp_window_set(core, DSP_WINDOW_NCW1, NCW1);
	ati_mm_write(dsp_register(core, W218X_DSP0_PMB_NONCACHE_SIZE0), WINDOW_BYTES / 2);
	test_load(core, "the size does not limit accesses", DSP_CODE(LOAD32),
		DSP_NCW1_BASE + WINDOW_BYTES, NCW1 + WINDOW_BYTES);
	dsp_window_set(core, DSP_WINDOW_NCW1, NCW1);
}

static void test_store(
	const struct dsp_core *core,
	const char *name,
	const uint8_t *code,
	size_t size,
	uint32_t offset,
	uint32_t value,
	uint32_t expected
) {
	struct dsp_output output = { 0 };
	ati_write32(DATA_CHIP_ADDRESS, 0x11223344);
	bool completed = execute(core, code, size, DSP_NCW1_BASE + offset, value, &output);
	if (test_check_invariant(name, completed && output.vector == DSP_VECTOR_NONE))
		test_eq_u32(name, expected, ati_read(DATA_CHIP_ADDRESS));
}

static void test_access_widths(const struct dsp_core *core) {
	dsp_window_set(core, DSP_WINDOW_NCW1, DATA_CHIP_ADDRESS);
	ati_write32(DATA_CHIP_ADDRESS, 0x8899AABB);
	test_load(core, "l8ui reads byte 0 from bits 7:0", DSP_CODE(LOAD8), DSP_NCW1_BASE, 0xBB);
	test_load(core, "l8ui reads byte 3 from bits 31:24", DSP_CODE(LOAD8), DSP_NCW1_BASE + 3, 0x88);
	test_load(core, "l16ui reads the upper half", DSP_CODE(LOAD16), DSP_NCW1_BASE + 2, 0x8899);
	test_load(core, "l16si extends the sign", DSP_CODE(LOAD16_SIGNED), DSP_NCW1_BASE + 2, 0xFFFF8899);
	test_load(core, "l16ui ignores address bit 0", DSP_CODE(LOAD16), DSP_NCW1_BASE + 1, 0xAABB);
	test_load(core, "l32i ignores address bits 1:0", DSP_CODE(LOAD32), DSP_NCW1_BASE + 3, 0x8899AABB);
	test_store(core, "s8i writes one byte", DSP_CODE(STORE8), 1, 0xFFFFFFAA, 0x1122AA44);
	test_store(core, "s16i writes one half", DSP_CODE(STORE16), 2, 0xFFFFBBCC, 0xBBCC3344);
	test_store(core, "s16i ignores address bit 0", DSP_CODE(STORE16), 1, 0xDDEE, 0x1122DDEE);
	test_store(core, "s32i ignores address bits 1:0", DSP_CODE(STORE32), 2, 0x55667788, 0x55667788);
	dsp_window_set(core, DSP_WINDOW_NCW1, window_get_chip_address(DSP_WINDOW_NCW1));
}

static void test_registers(const struct dsp_core *core) {
	const struct dsp_core *other = dsp_core_get_other(core);
	uint32_t own = dsp_register(core, W218X_DSP0_MAILBOX(0));
	uint32_t foreign = dsp_register(other, W218X_DSP0_MAILBOX(0));
	struct dsp_output output = { 0 };
	ati_mm_write(own, 0x12345678);
	ati_mm_write(foreign, 0x9ABCDEF0);
	test_load(core, "the core sees its own block", DSP_CODE(LOAD32), DSP_OWN_REGISTER(own), 0x12345678);
	test_load(core, "and the same register in the MM area", DSP_CODE(LOAD32), DSP_MMREG_BASE + own, 0x12345678);
	test_load(core, "the block of the other core is reachable there", DSP_CODE(LOAD32),
		DSP_MMREG_BASE + foreign, 0x9ABCDEF0);
	test_load(core, "CHIP_ID reads 0 from the DSP", DSP_CODE(LOAD32), DSP_MMREG_BASE + W218X_CHIP_ID, 0);
	test_check("a store to the own block completes",
		execute(core, DSP_CODE(STORE32), DSP_OWN_REGISTER(own), 0xCAFE0001, &output));
	test_eq_u32("the host reads it", 0xCAFE0001, ati_mm_read(own));
	test_check("a byte store to the MM area completes",
		execute(core, DSP_CODE(STORE8), DSP_MMREG_BASE + foreign + 1, 0x5A, &output));
	test_eq_u32("it changes one byte lane", 0x9ABC5AF0, ati_mm_read(foreign));
}

static void test_register_store(
	const struct dsp_core *core,
	const char *name,
	const uint8_t *code,
	size_t size,
	uint32_t address,
	uint32_t offset,
	uint32_t expected
) {
	struct dsp_output output = { 0 };
	ati_mm_write(offset, 0x11223344);
	if (test_check_invariant(name, execute(core, code, size, address, 0xDDEEBBCC, &output)))
		test_eq_u32(name, expected, ati_mm_read(offset));
}

static void test_register_widths(const struct dsp_core *core) {
	uint32_t mailbox = dsp_register(core, W218X_DSP0_MAILBOX(0));
	const uint32_t addresses[] = { DSP_OWN_REGISTER(mailbox), DSP_MMREG_BASE + mailbox };
	for (size_t i = 0; i < ARRAY_SIZE(addresses); i++) {
		uint32_t address = addresses[i];
		printf("# mailbox at %08lX\n", address);
		ati_mm_write(mailbox, 0x8899AABB);
		test_load(core, "l8ui reads one byte of a DSP register", DSP_CODE(LOAD8), address + 1, 0xAA);
		test_load(core, "l16ui reads one half", DSP_CODE(LOAD16), address + 2, 0x8899);
		test_register_store(core, "s8i writes one byte", DSP_CODE(STORE8), address + 2, mailbox, 0x11CC3344);
		test_register_store(core, "s16i writes one half", DSP_CODE(STORE16), address + 2, mailbox, 0xBBCC3344);
	}

	const uint32_t scratch = DSP_MMREG_BASE + W218X_SCRATCH_REG0;
	ati_mm_write(W218X_SCRATCH_REG0, 0x8899AABB);
	test_load(core, "l8ui reads one byte of another register", DSP_CODE(LOAD8), scratch + 3, 0x88);
	test_register_store(core, "but s8i writes its value to all four bytes", DSP_CODE(STORE8), scratch + 1,
		W218X_SCRATCH_REG0, 0xCCCCCCCC);
	test_register_store(core, "and s16i to both halves", DSP_CODE(STORE16), scratch + 2,
		W218X_SCRATCH_REG0, 0xBBCCBBCC);
}

static void test_semaphore_widths(const struct dsp_core *core) {
	uint32_t semaphore = dsp_register(core, W218X_DSP0_SEMAPHORE(0));
	uint32_t untaken = 0;
	uint32_t unreleased = 0;
	struct dsp_output output = { 0 };
	for (uint32_t byte = 0; byte < 4; byte++) {
		uint32_t address = DSP_OWN_REGISTER(semaphore) + byte;
		ati_mm_write(semaphore, 0);
		test_check_invariant("the load completes", execute(core, DSP_CODE(LOAD8), address, 0, &output));
		if (ati_mm_read(semaphore) != W218X_DSP0_SEMAPHORE_LOCKED)
			untaken |= BIT(byte);
		test_check_invariant("the store completes", execute(core, DSP_CODE(STORE8), address, 0, &output));
		if (ati_mm_read(semaphore) != 0)
			unreleased |= BIT(byte);
	}
	ati_mm_write(semaphore, 0);
	test_eq_u32("a load of any byte takes a semaphore", 0, untaken);
	test_eq_u32("a zero stored to any byte releases it", 0, unreleased);
}

static void test_unmapped(const struct dsp_core *core) {
	static const uint32_t ADDRESSES[] = {
		0x9FFD0010, 0x9FFDFFFC, 0x9FFF0010, 0x9FFFFE20,
	};
	uint32_t errors = 0;
	for (size_t i = 0; i < ARRAY_SIZE(ADDRESSES); i++) {
		struct dsp_output output = { 0 };
		bool stored = execute(core, DSP_CODE(STORE32), ADDRESSES[i], 0x5A5A5A5A, &output);
		stored = stored && output.vector == DSP_VECTOR_NONE;
		bool loaded = execute(core, DSP_CODE(LOAD32), ADDRESSES[i], 0, &output);
		if (stored && loaded && output.vector == DSP_VECTOR_NONE && output.ar[4] == 0)
			continue;
		printf("# %08lX: store %u, load %u, value %08lX, vector %lu\n", ADDRESSES[i], stored, loaded, output.ar[4],
			output.vector);
		errors++;
	}
	test_eq_u32("unmapped addresses drop stores and read 0 without an exception", 0, errors);

	struct dsp_output output = { 0 };
	test_check("a call to an unmapped address completes", execute(core, DSP_CODE(CALL), 0x9FFD0000, 0, &output));
	test_eq_u32("with an exception on the kernel vector", DSP_VECTOR_KERNEL, output.vector);
	test_eq_u32("EXCCAUSE is a fetch error", DSP_CAUSE_FETCH_ERROR, output.cause);
	test_eq_u32("EPC1", 0x9FFD0000, output.epc1);
}

static void test_fetch(const struct dsp_core *core) {
	static const uint32_t BASES[] = { DSP_CW2_BASE, DSP_CW3_BASE, DSP_CW4_BASE, DSP_NCW1_BASE, DSP_NCW2_BASE };
	uint32_t function = 0;
	for (size_t i = 0; i < sizeof(DSP_CODE_RETURN_5A); i++)
		function |= (uint32_t) DSP_CODE_RETURN_5A[i] << (i * 8);
	ati_write32(DATA_CHIP_ADDRESS, function);
	uint32_t errors = 0;
	for (size_t i = 0; i < ARRAY_SIZE(BASES); i++) {
		struct dsp_output output = { 0 };
		dsp_window_set(core, DSP_WINDOW_CW2 + i, DATA_CHIP_ADDRESS);
		dsp_window_size_set(core, DSP_WINDOW_CW2 + i, 0);
		bool completed = execute(core, DSP_CODE(CALL), BASES[i], 0, &output);
		if (completed && output.vector == DSP_VECTOR_NONE && output.ar[4] == 0x5A)
			continue;
		printf("# call %08lX: completed %u, a4 %08lX, vector %lu\n", BASES[i], completed, output.ar[4], output.vector);
		errors++;
	}
	test_eq_u32("code runs through every window with size 0", 0, errors);
}

static void chip_code_write(uint32_t chip_address, const uint8_t *code, size_t size) {
	for (size_t i = 0; i < size; i++) {
		uint32_t word_address = (chip_address + i) & ~3U;
		uint32_t shift = ((chip_address + i) & 3) * 8;
		uint32_t word = ati_read(word_address) & ~(0xFFU << shift);
		ati_write32(word_address, word | ((uint32_t) code[i] << shift));
	}
}

static void test_fetch_across_pages(const struct dsp_core *core) {
	static const uint32_t BASE_OFFSETS[] = { 0, 8, 0x800 };
	const size_t size = sizeof(DSP_CODE_RETURN_5A_WIDE);
	uint32_t errors = 0;
	for (size_t i = 0; i < ARRAY_SIZE(BASE_OFFSETS); i++) {
		uint32_t base = TAGS_CHIP_ADDRESS + BASE_OFFSETS[i];
		dsp_window_set(core, DSP_WINDOW_NCW1, base);
		for (uint32_t before = 1; before <= size; before++) {
			struct dsp_output output = { 0 };
			uint32_t offset = WINDOW_BYTES - before;
			chip_code_write(base + offset, DSP_CODE_RETURN_5A_WIDE, size);
			bool completed = execute(core, DSP_CODE(CALL), DSP_NCW1_BASE + offset, 0, &output);
			if (completed && output.vector == DSP_VECTOR_NONE && output.ar[4] == 0x5A)
				continue;
			printf("# base +%03lX, %lu bytes before the boundary: completed %u, a4 %08lX, vector %lu\n",
				BASE_OFFSETS[i], before, completed, output.ar[4], output.vector);
			errors++;
		}
	}
	test_eq_u32("code crosses a 4 KiB boundary with any window base", 0, errors);
}

static void test_stall(const struct dsp_core *core) {
	struct dsp_output output = { 0 };
	test_check("a load from 0x9FFE0010 never completes", !execute(core, DSP_CODE(LOAD32), 0x9FFE0010, 0, &output));
	test_check("a reset recovers the core", dsp_monitor_start(core));
}

int main(void) {
	test_start("ATI media DSP memory map");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			continue;
		tags_write();
		windows_configure(core);
		test_address_decoder(core);
		test_window_base(core);
		test_access_widths(core);
		test_registers(core);
		test_register_widths(core);
		test_semaphore_widths(core);
		test_watchdog_reset();
		test_unmapped(core);
		test_fetch(core);
		test_fetch_across_pages(core);
		test_stall(core);
		dsp_reset_assert(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
