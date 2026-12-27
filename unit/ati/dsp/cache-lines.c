#include <pmb887x.h>
#include <string.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/cache-code.inc"

#define REGION_ADDRESS DSP_NCW2_BASE
#define CACHE_LINE_BYTES 64U
#define CACHE_WAY_BYTES 0x1000U
#define CODE_WAY_BYTES 0x800U
#define EVICTING_LINES 8U
#define LOCKABLE_WAYS 2U
#define LINE_OFFSET 0x40U
#define OLD_VALUE 0x11111111U
#define NEW_VALUE 0x22222222U
#define STORED_VALUE 0x33333333U
#define OLD_FUNCTION DSP_CODE_RETURN_33
#define OLD_RESULT 0x33U
#define NEW_FUNCTION DSP_CODE_RETURN_5A
#define NEW_RESULT 0x5AU

static uint32_t execute(
	const struct dsp_core *core,
	const uint8_t *code,
	size_t size,
	uint32_t offset,
	uint32_t value,
	uint32_t distance
) {
	struct dsp_input input = { .ar[2] = REGION_ADDRESS + offset, .ar[3] = value, .ar[5] = distance };
	struct dsp_output output = { 0 };
	test_check_invariant("the program completes",
		dsp_execute(core, code, size, &input, &output) && output.vector == DSP_VECTOR_NONE);
	return output.ar[4];
}

static uint32_t dsp_load(const struct dsp_core *core, uint32_t offset) {
	return execute(core, DSP_CODE(LOAD), offset, 0, 0);
}

static void line_invalidate(const struct dsp_core *core, uint32_t offset) {
	execute(core, DSP_CODE(INVALIDATE), offset, 0, 0);
}

static void line_make_stale(const struct dsp_core *core, uint32_t offset) {
	line_invalidate(core, offset);
	ati_write32(DSP_SCRATCH_CHIP_ADDRESS + offset, OLD_VALUE);
	test_check_invariant("a load after dhi reads the memory", dsp_load(core, offset) == OLD_VALUE);
	ati_write32(DSP_SCRATCH_CHIP_ADDRESS + offset, NEW_VALUE);
}

static void lines_load(const struct dsp_core *core, uint32_t offset) {
	for (uint32_t i = 1; i <= EVICTING_LINES; i++)
		line_invalidate(core, offset + i * CACHE_WAY_BYTES);
	execute(core, DSP_CODE(LOAD_LINES), offset + CACHE_WAY_BYTES, EVICTING_LINES, CACHE_WAY_BYTES);
}

static void test_line_size(const struct dsp_core *core) {
	uint32_t offset = LINE_OFFSET + CACHE_LINE_BYTES;
	uint32_t next = offset + CACHE_LINE_BYTES;
	uint32_t last = next - 4;
	line_invalidate(core, offset);
	line_invalidate(core, next);
	ati_write32(DSP_SCRATCH_CHIP_ADDRESS + last, OLD_VALUE);
	ati_write32(DSP_SCRATCH_CHIP_ADDRESS + next, OLD_VALUE);
	dsp_load(core, offset);
	ati_write32(DSP_SCRATCH_CHIP_ADDRESS + last, NEW_VALUE);
	ati_write32(DSP_SCRATCH_CHIP_ADDRESS + next, NEW_VALUE);
	test_eq_u32("a load fills the line to its last word", OLD_VALUE, dsp_load(core, last));
	test_eq_u32("but not the next line", NEW_VALUE, dsp_load(core, next));
}

static void test_eviction(const struct dsp_core *core) {
	line_make_stale(core, LINE_OFFSET);
	test_eq_u32("a host write does not reach a cached line", OLD_VALUE, dsp_load(core, LINE_OFFSET));
	lines_load(core, LINE_OFFSET + CACHE_LINE_BYTES);
	test_eq_u32("lines of the next set do not evict it", OLD_VALUE, dsp_load(core, LINE_OFFSET));
	lines_load(core, LINE_OFFSET);
	test_eq_u32("lines at the distance of a way evict it", NEW_VALUE, dsp_load(core, LINE_OFFSET));
}

static void test_dirty_line(const struct dsp_core *core, uint32_t attribute) {
	uint32_t chip_address = DSP_SCRATCH_CHIP_ADDRESS + LINE_OFFSET;
	bool is_write_back = attribute == DSP_REGION_WRITE_BACK;
	line_invalidate(core, LINE_OFFSET);
	ati_write32(chip_address, OLD_VALUE);
	execute(core, DSP_CODE(STORE), LINE_OFFSET, STORED_VALUE, 0);
	test_eq_u32(is_write_back ? "a store that misses stays in the cache" : "a store that misses reaches the memory",
		is_write_back ? OLD_VALUE : STORED_VALUE, ati_read(chip_address));
	test_eq_u32("the core reads it back", STORED_VALUE, dsp_load(core, LINE_OFFSET));
	lines_load(core, LINE_OFFSET);
	test_eq_u32("the memory holds it after the eviction", STORED_VALUE, ati_read(chip_address));
}

static void test_locked_line(const struct dsp_core *core) {
	uint32_t chip_address = DSP_SCRATCH_CHIP_ADDRESS + LINE_OFFSET;
	line_invalidate(core, LINE_OFFSET);
	ati_write32(chip_address, OLD_VALUE);
	execute(core, DSP_CODE(PREFETCH_AND_LOCK), LINE_OFFSET, 0, 0);
	ati_write32(chip_address, NEW_VALUE);
	lines_load(core, LINE_OFFSET);
	test_eq_u32("a locked line is not evicted", OLD_VALUE, dsp_load(core, LINE_OFFSET));
	line_invalidate(core, LINE_OFFSET);
	test_eq_u32("nor dropped by dhi", OLD_VALUE, dsp_load(core, LINE_OFFSET));
	execute(core, DSP_CODE(UNLOCK), LINE_OFFSET, 0, 0);
	lines_load(core, LINE_OFFSET);
	test_eq_u32("dhu makes it evictable again", NEW_VALUE, dsp_load(core, LINE_OFFSET));
}

static void test_lock_limit(const struct dsp_core *core) {
	for (uint32_t i = 0; i < LOCKABLE_WAYS; i++)
		execute(core, DSP_CODE(PREFETCH_AND_LOCK), LINE_OFFSET + i * CACHE_WAY_BYTES, 0, 0);
	struct dsp_input input = { .ar[2] = REGION_ADDRESS + LINE_OFFSET + LOCKABLE_WAYS * CACHE_WAY_BYTES };
	struct dsp_output output = { 0 };
	test_check("the third lock in a set completes", dsp_execute(core, DSP_CODE(PREFETCH_AND_LOCK), &input, &output));
	test_eq_u32("with an exception", DSP_VECTOR_KERNEL, output.vector);
	test_eq_u32("LoadStoreError", DSP_CAUSE_LOAD_STORE_ERROR, output.cause);
	test_eq_u32("at the address of the line", input.ar[2], output.excvaddr);
	for (uint32_t i = 0; i < LOCKABLE_WAYS; i++)
		execute(core, DSP_CODE(UNLOCK), LINE_OFFSET + i * CACHE_WAY_BYTES, 0, 0);
}

static void test_other_core(const struct dsp_core *core) {
	const struct dsp_core *other = dsp_core_get_other(core);
	if (!test_check("the monitor of the other core starts", dsp_monitor_start(other)))
		return;
	dsp_window_set(other, DSP_WINDOW_NCW2, DSP_SCRATCH_CHIP_ADDRESS);
	line_invalidate(core, LINE_OFFSET);
	ati_write32(DSP_SCRATCH_CHIP_ADDRESS + LINE_OFFSET, OLD_VALUE);
	dsp_load(core, LINE_OFFSET);
	execute(other, DSP_CODE(REGION_SET), 0, DSP_REGION_BYPASS, 0);
	execute(other, DSP_CODE(STORE), LINE_OFFSET, NEW_VALUE, 0);
	test_eq_u32("a store of the other core does not reach a cached line", OLD_VALUE, dsp_load(core, LINE_OFFSET));
	line_invalidate(core, LINE_OFFSET);
	test_eq_u32("until dhi drops it", NEW_VALUE, dsp_load(core, LINE_OFFSET));
	dsp_reset_assert(other);
}

static void function_write(uint32_t offset, const uint8_t *code) {
	uint32_t word;
	memcpy(&word, code, sizeof(word));
	ati_write32(DSP_SCRATCH_CHIP_ADDRESS + offset, word);
}

static uint32_t dsp_call(const struct dsp_core *core, uint32_t offset) {
	return execute(core, DSP_CODE(CALL), offset, 0, 0);
}

static void code_line_invalidate(const struct dsp_core *core, uint32_t offset) {
	execute(core, DSP_CODE(INVALIDATE_CODE), offset, 0, 0);
}

static void code_line_make_stale(const struct dsp_core *core, uint32_t offset) {
	code_line_invalidate(core, offset);
	function_write(offset, OLD_FUNCTION);
	test_check_invariant("a call after ihi runs the memory", dsp_call(core, offset) == OLD_RESULT);
	function_write(offset, NEW_FUNCTION);
}

static void code_lines_call(const struct dsp_core *core, uint32_t offset) {
	for (uint32_t i = 1; i <= EVICTING_LINES; i++) {
		function_write(offset + i * CODE_WAY_BYTES, OLD_FUNCTION);
		code_line_invalidate(core, offset + i * CODE_WAY_BYTES);
	}
	execute(core, DSP_CODE(CALL_LINES), offset + CODE_WAY_BYTES, EVICTING_LINES, CODE_WAY_BYTES);
}

static void test_code_line_size(const struct dsp_core *core) {
	uint32_t offset = LINE_OFFSET + CACHE_LINE_BYTES;
	uint32_t next = offset + CACHE_LINE_BYTES;
	uint32_t last = next - 4;
	code_line_invalidate(core, next);
	function_write(last, OLD_FUNCTION);
	function_write(next, OLD_FUNCTION);
	code_line_make_stale(core, offset);
	function_write(last, NEW_FUNCTION);
	function_write(next, NEW_FUNCTION);
	test_eq_u32("a call fills the code line to its last word", OLD_RESULT, dsp_call(core, last));
	test_eq_u32("but not the next code line", NEW_RESULT, dsp_call(core, next));
}

static void test_code_eviction(const struct dsp_core *core) {
	code_line_make_stale(core, LINE_OFFSET);
	test_eq_u32("a host write does not reach cached code", OLD_RESULT, dsp_call(core, LINE_OFFSET));
	code_lines_call(core, LINE_OFFSET + CACHE_LINE_BYTES);
	test_eq_u32("code of the next set does not evict it", OLD_RESULT, dsp_call(core, LINE_OFFSET));
	line_invalidate(core, LINE_OFFSET);
	test_eq_u32("dhi does not drop it", OLD_RESULT, dsp_call(core, LINE_OFFSET));
	code_lines_call(core, LINE_OFFSET);
	test_eq_u32("code at the distance of a way evicts it", NEW_RESULT, dsp_call(core, LINE_OFFSET));
}

static void test_core(const struct dsp_core *core) {
	static const uint32_t ATTRIBUTES[] = { DSP_REGION_WRITE_BACK, DSP_REGION_WRITE_THROUGH };
	for (size_t i = 0; i < ARRAY_SIZE(ATTRIBUTES); i++) {
		test_category(core->name);
		printf("# region attribute %lu\n", ATTRIBUTES[i]);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			return;
		dsp_window_set(core, DSP_WINDOW_NCW2, DSP_SCRATCH_CHIP_ADDRESS);
		execute(core, DSP_CODE(REGION_SET), 0, ATTRIBUTES[i], 0);
		test_line_size(core);
		test_eviction(core);
		test_dirty_line(core, ATTRIBUTES[i]);
		test_locked_line(core);
		test_lock_limit(core);
		test_code_line_size(core);
		test_code_eviction(core);
		test_other_core(core);
		dsp_reset_assert(core);
		test_watchdog_reset();
	}
}

int main(void) {
	test_start("ATI media DSP cache lines");
	if (test_is_qemu()) {
		test_skip("cache lines", "requires a model of the DSP caches");
		return test_finish();
	}
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++)
		test_core(&DSP_CORES[i]);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
