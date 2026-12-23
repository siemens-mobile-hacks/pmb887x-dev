#include <pmb887x.h>

#include "ati/dsp/hifi-model.h"
#include "ati/dsp/monitor.h"
#include "test.h"

#include "ati/dsp/benchmark-code.inc"

#define BENCHMARK_RUNS 3U
#define COMPLETION_POLLS 40U
#define DATA_ADDRESS DSP_NCW1_BASE
#define STACK_ADDRESS (DSP_NCW1_BASE + 0x8000U)
#define CRC32_POLYNOMIAL 0xEDB88320U
#define HIFI_STATE_INDEX 10U
#define MAC_PASSES 250U
#define MAC_GROUPS 32U
#define MAC_ITEMS (MAC_GROUPS * 4U)

struct benchmark {
	const char *name;
	const uint8_t *code;
	size_t size;
	const uint32_t *data;
	size_t data_words;
	struct dsp_input input;
	bool use_hifi;
	uint32_t operations;
	uint32_t expected;
};

/* The CRC-32 check string "123456789"; the check value is 0xCBF43926. */
static const uint32_t CHECK_STRING[] = { 0x34333231, 0x38373635, 0x00000039 };
static uint32_t mac_data[MAC_ITEMS / 2];

/* D0 and D1 start at zero, so the last group of items is loaded but not added. */
static uint32_t mac_data_prepare(void) {
	uint32_t sum = 0;
	uint32_t last = 0;
	for (uint32_t i = 0; i < MAC_ITEMS; i++) {
		uint32_t value = (i * 37 + 11) & 0xFF;
		uint32_t product = value * (i % 4 + 1);
		mac_data[i / 2] |= value << (i % 2 * 16);
		sum += product;
		if (i >= MAC_ITEMS - 2)
			last += product;
	}
	return sum * MAC_PASSES - last;
}

static bool benchmark_wait(const struct dsp_core *core) {
	for (uint32_t i = 0; i < COMPLETION_POLLS; i++) {
		if (dsp_run_wait(core))
			return true;
	}
	return false;
}

static uint32_t benchmark_get_result(const struct benchmark *test, const struct dsp_output *output) {
	if (!test->use_hifi)
		return output->ar[4];
	return (output->hifi[HIFI_ACC_H] << 24) | output->hifi[HIFI_ACC_L];
}

static void test_benchmark(const struct dsp_core *core, const struct benchmark *test) {
	if (test->data_words != 0)
		ati_write_words(DSP_SCRATCH_CHIP_ADDRESS, test->data, test->data_words);
	dsp_code_write(core, test->code, test->size);
	for (uint32_t run = 0; run < BENCHMARK_RUNS; run++) {
		stopwatch_t started = stopwatch_get();
		dsp_run_start(core, &test->input, 1, test->use_hifi);
		bool completes = benchmark_wait(core);
		uint32_t elapsed_us = stopwatch_elapsed_us(started);
		if (!test_check(test->name, completes))
			return;
		struct dsp_output output;
		dsp_run_get_output(core, 0, &output);
		printf("# %s: %lu us, %lu cycles, %lu operations\n", test->name, elapsed_us, output.cycles, test->operations);
		test_eq_u32("the program raises nothing", DSP_VECTOR_NONE, output.vector);
		test_eq_u32("the result is correct", test->expected, benchmark_get_result(test, &output));
	}
}

int main(void) {
	uint32_t mac_sum = mac_data_prepare();
	const struct benchmark BENCHMARKS[] = {
		{
			.name = "CRC-32, passes over 9 bytes",
			.code = DSP_CODE_CRC32,
			.size = sizeof(DSP_CODE_CRC32),
			.data = CHECK_STRING,
			.data_words = ARRAY_SIZE(CHECK_STRING),
			.input = { .ar = {
				[2] = DSP_MONITOR_SLOT, [3] = 3000, [5] = DATA_ADDRESS, [6] = 9, [7] = CRC32_POLYNOMIAL
			} },
			.operations = 3000,
			.expected = 0xCBF43926,
		},
		{
			.name = "recursive Fibonacci with windowed calls",
			.code = DSP_CODE_FIBONACCI,
			.size = sizeof(DSP_CODE_FIBONACCI),
			.input = { .ar = { [1] = STACK_ADDRESS, [2] = DSP_MONITOR_SLOT, [3] = 21 } },
			.operations = 35421,
			.expected = 10946,
		},
		{
			.name = "HiFi multiply-accumulate with loads",
			.code = DSP_CODE_HIFI_MAC_SUM,
			.size = sizeof(DSP_CODE_HIFI_MAC_SUM),
			.data = mac_data,
			.data_words = ARRAY_SIZE(mac_data),
			.input = {
				.ar = { [2] = DSP_MONITOR_SLOT, [3] = MAC_PASSES, [5] = DATA_ADDRESS, [6] = MAC_GROUPS },
				.hifi = {
					[HIFI_C1_L] = 1, [HIFI_C1_H] = 2, [HIFI_C0_L] = 3, [HIFI_C0_H] = 4,
					[HIFI_STATE_INDEX] = HIFI_STATE_LOAD_16_BIT,
				},
			},
			.use_hifi = true,
			.operations = MAC_PASSES * MAC_ITEMS,
			.expected = mac_sum,
		},
	};

	test_start("ATI media DSP benchmark");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	for (size_t i = 0; i < ARRAY_SIZE(DSP_CORES); i++) {
		const struct dsp_core *core = &DSP_CORES[i];
		test_category(core->name);
		if (!test_check("the monitor starts", dsp_monitor_start(core)))
			continue;
		dsp_window_set(core, DSP_WINDOW_NCW1, DSP_SCRATCH_CHIP_ADDRESS);
		for (size_t number = 0; number < ARRAY_SIZE(BENCHMARKS); number++)
			test_benchmark(core, &BENCHMARKS[number]);
		dsp_reset_assert(core);
	}
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
