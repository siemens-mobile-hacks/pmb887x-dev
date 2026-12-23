#include <pmb887x.h>

#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/cache-code.inc"

#define REGION_ADDRESS DSP_NCW2_BASE
#define DATA_CHIP_ADDRESS DSP_SCRATCH_CHIP_ADDRESS
#define CODE_OFFSET 0x400U
#define CACHE_LINE_BYTES 64U
#define ATTRIBUTE_COUNT 16U
#define ATTRIBUTE_MASK 0xFU
#define REGION_MASK 0xE0000000U
#define PROBE_HIT BIT(0)

struct cache_case {
	const char *name;
	const uint8_t *code;
	size_t size;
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

static void region_set(const struct dsp_core *core, uint32_t attribute) {
	struct dsp_output output = { 0 };
	test_check_invariant("the region attribute is set",
		execute(core, DSP_CODE(REGION_SET), REGION_ADDRESS, attribute, &output) &&
			(output.ar[4] & ATTRIBUTE_MASK) == attribute && (output.ar[5] & ATTRIBUTE_MASK) == attribute);
}

static void test_region_probe(const struct dsp_core *core) {
	struct dsp_output output = { 0 };
	region_set(core, DSP_REGION_WRITE_THROUGH);
	uint32_t address = REGION_ADDRESS + CACHE_LINE_BYTES;
	if (!test_check_invariant("the probes complete", execute(core, DSP_CODE(REGION_PROBE), address, 0, &output)))
		return;
	test_eq_u32("the probes raise nothing", DSP_VECTOR_NONE, output.vector);
	test_eq_u32("rdtlb0 reads 0", 0, output.ar[4]);
	test_eq_u32("ritlb0 reads 0", 0, output.ar[5]);
	test_eq_u32("pdtlb hits the region", REGION_ADDRESS | PROBE_HIT, output.ar[6] & (REGION_MASK | PROBE_HIT));
	test_eq_u32("pitlb hits the region", REGION_ADDRESS | PROBE_HIT, output.ar[7] & (REGION_MASK | PROBE_HIT));
	test_eq_u32("idtlb keeps the attribute", DSP_REGION_WRITE_THROUGH, output.ar[8] & ATTRIBUTE_MASK);
	test_eq_u32("iitlb keeps the attribute", DSP_REGION_WRITE_THROUGH, output.ar[9] & ATTRIBUTE_MASK);
}

static uint32_t function_get_word(const uint8_t *code) {
	return code[0] | ((uint32_t) code[1] << 8) | ((uint32_t) code[2] << 16) | ((uint32_t) code[3] << 24);
}

static bool access_is_blocked(const struct dsp_output *output, uint32_t cause, uint32_t address) {
	if (output->vector == DSP_VECTOR_NONE)
		return false;
	bool is_expected = output->vector == DSP_VECTOR_KERNEL && output->cause == cause && output->excvaddr == address;
	if (!test_check_invariant("a blocked access reports its cause and address", is_expected)) {
		printf("# %08lX: vector %lu, cause %lu, EXCVADDR %08lX\n", address, output->vector, output->cause,
			output->excvaddr);
	}
	return true;
}

/* The expected masks are Table 4-104 of the ISA manual with attribute 5 reserved. */
static void test_attributes(const struct dsp_core *core) {
	const uint32_t NO_FETCH = 0xFFE1;
	const uint32_t NO_DATA = 0xBFE8;
	uint32_t load_blocked = 0;
	uint32_t store_blocked = 0;
	uint32_t fetch_blocked = 0;
	for (uint32_t attribute = 0; attribute < ATTRIBUTE_COUNT; attribute++) {
		uint32_t data = REGION_ADDRESS + attribute * CACHE_LINE_BYTES;
		uint32_t code = data + CODE_OFFSET;
		struct dsp_output output = { 0 };
		uint32_t code_chip_address = DATA_CHIP_ADDRESS + attribute * CACHE_LINE_BYTES + CODE_OFFSET;
		ati_write32(code_chip_address, function_get_word(DSP_CODE_RETURN_5A));
		region_set(core, attribute);
		test_check_invariant("the load completes", execute(core, DSP_CODE(LOAD), data, 0, &output));
		if (access_is_blocked(&output, DSP_CAUSE_LOAD_PROHIBITED, data))
			load_blocked |= BIT(attribute);
		test_check_invariant("the store completes", execute(core, DSP_CODE(STORE), data, 0, &output));
		if (access_is_blocked(&output, DSP_CAUSE_STORE_PROHIBITED, data))
			store_blocked |= BIT(attribute);
		test_check_invariant("the call completes", execute(core, DSP_CODE(CALL), code, 0, &output));
		if (access_is_blocked(&output, DSP_CAUSE_FETCH_PROHIBITED, code)) {
			fetch_blocked |= BIT(attribute);
		} else {
			test_check_invariant("an allowed call runs the function", output.ar[4] == 0x5A);
		}
	}
	region_set(core, DSP_REGION_BYPASS);
	test_eq_u32("attributes that raise LoadProhibited", NO_DATA, load_blocked);
	test_eq_u32("attributes that raise StoreProhibited", NO_DATA, store_blocked);
	test_eq_u32("attributes that raise InstFetchProhibited", NO_FETCH, fetch_blocked);
}

static void test_data_coherency(const struct dsp_core *core, uint32_t attribute, uint32_t offset) {
	uint32_t address = REGION_ADDRESS + offset;
	uint32_t chip_address = DATA_CHIP_ADDRESS + offset;
	struct dsp_output output = { 0 };
	region_set(core, attribute);
	ati_write32(chip_address, 0);
	test_check_invariant("the store completes",
		execute(core, DSP_CODE(STORE_AND_WRITE_BACK), address, 0x11111111, &output));
	test_eq_u32("dhwb brings a cached store to memory", 0x11111111, ati_read(chip_address));
	ati_write32(chip_address, 0x22222222);
	test_check_invariant("the load completes", execute(core, DSP_CODE(INVALIDATE_AND_LOAD), address, 0, &output));
	test_eq_u32("dhi makes a load see a host write", 0x22222222, output.ar[4]);
	test_check_invariant("the store completes",
		execute(core, DSP_CODE(STORE_AND_WRITE_BACK_INDEX), address, 0x33333333, &output));
	test_eq_u32("diwb brings a cached store to memory", 0x33333333, ati_read(chip_address));
}

static void test_flush(const struct dsp_core *core, uint32_t attribute, uint32_t offset) {
	static const struct cache_case CASES[] = {
		{ "dhwbi", DSP_CODE(STORE_AND_FLUSH) },
		{ "diwbi", DSP_CODE(STORE_AND_FLUSH_INDEX) },
	};
	uint32_t address = REGION_ADDRESS + offset;
	uint32_t chip_address = DATA_CHIP_ADDRESS + offset;
	struct dsp_output output = { 0 };
	region_set(core, attribute);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct cache_case *test = &CASES[i];
		printf("# %s, attribute %lu\n", test->name, attribute);
		ati_write32(chip_address, 0);
		test_check_invariant("the store completes",
			execute(core, test->code, test->size, address, 0x44444444 + i, &output));
		test_eq_u32("the flush brings a cached store to memory", 0x44444444 + i, ati_read(chip_address));
		ati_write32(chip_address, 0x55555555 + i);
		test_check_invariant("the load completes", execute(core, DSP_CODE(LOAD), address, 0, &output));
		test_eq_u32("and makes a load see a host write", 0x55555555 + i, output.ar[4]);
	}
	ati_write32(chip_address, 0x66666666);
	test_check_invariant("the load completes",
		execute(core, DSP_CODE(INVALIDATE_INDEX_AND_LOAD), address, 0, &output));
	test_eq_u32("dii makes a load see a host write", 0x66666666, output.ar[4]);
}

static void test_unlock_and_prefetch(const struct dsp_core *core, uint32_t offset) {
	static const struct cache_case CASES[] = {
		{ "dhu, ihu, diu and iiu change no data", DSP_CODE(UNLOCK_AND_LOAD) },
		{ "dpfr loads the memory", DSP_CODE(DPFR_AND_LOAD) },
		{ "dpfw loads the memory", DSP_CODE(DPFW_AND_LOAD) },
		{ "dpfro loads the memory", DSP_CODE(DPFRO_AND_LOAD) },
		{ "dpfwo loads the memory", DSP_CODE(DPFWO_AND_LOAD) },
		{ "ipf changes no data", DSP_CODE(IPF_AND_LOAD) },
	};
	uint32_t address = REGION_ADDRESS + offset;
	struct dsp_output output = { 0 };
	region_set(core, DSP_REGION_WRITE_BACK);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct cache_case *test = &CASES[i];
		uint32_t line = i * CACHE_LINE_BYTES;
		ati_write32(DATA_CHIP_ADDRESS + offset + line, 0x77777700 + i);
		test_check_invariant("the load completes", execute(core, test->code, test->size, address + line, 0, &output));
		test_check_invariant("without an exception", output.vector == DSP_VECTOR_NONE);
		test_eq_u32(test->name, 0x77777700 + i, output.ar[4]);
	}
}

static void test_lock(const struct dsp_core *core, uint32_t offset) {
	uint32_t address = REGION_ADDRESS + offset;
	uint32_t chip_address = DATA_CHIP_ADDRESS + offset;
	struct dsp_output output = { 0 };
	region_set(core, DSP_REGION_WRITE_BACK);
	ati_write32(chip_address, 0x13579BDF);
	test_check_invariant("the program completes",
		execute(core, DSP_CODE(LOCK_LOAD_AND_STORE), address, 0x2468ACE0, &output));
	test_eq_u32("dpfl raises nothing", DSP_VECTOR_NONE, output.vector);
	test_eq_u32("dpfl loads the memory", 0x13579BDF, output.ar[4]);
	test_eq_u32("dhwb brings a store in a locked line to memory", 0x2468ACE0, ati_read(chip_address));

	ati_write32(chip_address, function_get_word(DSP_CODE_RETURN_33));
	test_check_invariant("the call completes", execute(core, DSP_CODE(LOCK_UNLOCK_AND_CALL), address, 0, &output));
	test_eq_u32("ipfl raises nothing", DSP_VECTOR_NONE, output.vector);
	test_eq_u32("ihu and ihi drop the locked line, the call runs the code from memory", 0x33, output.ar[4]);
}

static void test_code_coherency(const struct dsp_core *core, uint32_t offset) {
	uint32_t address = REGION_ADDRESS + offset;
	uint32_t chip_address = DATA_CHIP_ADDRESS + offset;
	struct dsp_output output = { 0 };
	region_set(core, DSP_REGION_WRITE_BACK);
	ati_write32(chip_address, function_get_word(DSP_CODE_RETURN_5A));
	test_check_invariant("the call completes", execute(core, DSP_CODE(INVALIDATE_AND_CALL), address, 0, &output));
	test_eq_u32("cached code runs", 0x5A, output.ar[4]);
	ati_write32(chip_address, function_get_word(DSP_CODE_RETURN_33));
	test_check_invariant("the call completes", execute(core, DSP_CODE(INVALIDATE_AND_CALL), address, 0, &output));
	test_eq_u32("ihi makes a call see code written by the host", 0x33, output.ar[4]);
	test_check_invariant("the call completes",
		execute(core, DSP_CODE(STORE_CODE_AND_CALL), address, function_get_word(DSP_CODE_RETURN_5A), &output));
	test_eq_u32("and code written by the core", 0x5A, output.ar[4]);

	ati_write32(chip_address, function_get_word(DSP_CODE_RETURN_33));
	test_check_invariant("the call completes",
		execute(core, DSP_CODE(INVALIDATE_INDEX_AND_CALL), address, 0, &output));
	test_eq_u32("iii makes a call see code written by the host", 0x33, output.ar[4]);

	region_set(core, DSP_REGION_BYPASS);
	ati_write32(chip_address, function_get_word(DSP_CODE_RETURN_5A));
	test_check_invariant("the call completes", execute(core, DSP_CODE(CALL), address, 0, &output));
	test_eq_u32("uncached code needs no ihi", 0x5A, output.ar[4]);
}

static void test_code_from_other_core(void) {
	uint32_t address = REGION_ADDRESS + 0x1340;
	uint32_t chip_address = DATA_CHIP_ADDRESS + 0x1340;
	struct dsp_output output = { 0 };
	test_category("both cores");
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		if (!test_check("the monitor starts", dsp_monitor_start(&DSP_CORES[i])))
			return;
		dsp_window_set(&DSP_CORES[i], DSP_WINDOW_NCW2, DATA_CHIP_ADDRESS);
		region_set(&DSP_CORES[i], DSP_REGION_BYPASS);
	}
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *caller = &DSP_CORES[i];
		const struct dsp_core *writer = dsp_core_get_other(caller);
		ati_write32(chip_address, function_get_word(DSP_CODE_RETURN_33));
		test_check_invariant("the call completes", execute(caller, DSP_CODE(CALL), address, 0, &output));
		test_eq_u32("the first function runs", 0x33, output.ar[4]);
		test_check_invariant("the store completes",
			execute(writer, DSP_CODE(STORE), address, function_get_word(DSP_CODE_RETURN_5A), &output));
		test_check_invariant("the call completes", execute(caller, DSP_CODE(CALL), address, 0, &output));
		test_eq_u32("code written by the other core runs", 0x5A, output.ar[4]);
	}
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++)
		dsp_reset_assert(&DSP_CORES[i]);
}

int main(void) {
	test_start("ATI media DSP region attributes and code changes");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			continue;
		dsp_window_set(core, DSP_WINDOW_NCW2, DATA_CHIP_ADDRESS);
		test_data_coherency(core, DSP_REGION_WRITE_BACK, 0x1000);
		test_data_coherency(core, DSP_REGION_WRITE_THROUGH, 0x1040);
		test_flush(core, DSP_REGION_WRITE_BACK, 0x10C0);
		test_flush(core, DSP_REGION_WRITE_THROUGH, 0x1100);
		test_unlock_and_prefetch(core, 0x1140);
		test_lock(core, 0x1300);
		test_code_coherency(core, 0x1080);
		test_region_probe(core);
		test_attributes(core);
		dsp_reset_assert(core);
	}
	test_code_from_other_core();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
