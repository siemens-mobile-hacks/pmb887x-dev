#include <pmb887x.h>
#include <gen/dsp.h>

#include "dsp/dsp-hw.h"
#include "test.h"

#define READY_MARKER 0xA55A
#define OUTPUT_WORDS 64
#define SOFT_BYTES 192
#define COMBINED_WORDS 96
#define CHECKED_WORDS 8

#define REQUEST_INDEX 0x0001
#define FIRST_CONFIG_INDEX 0x0004
#define SECOND_CONFIG_INDEX 0x0005
#define SECOND_LAST_WORD_INDEX 0x0006
#define RESET_CONFIG_INDEX 0x0007
#define SOFT_INPUT_INDEX 0x0140
#define FIRST_OUTPUT_INDEX 0x0400
#define SECOND_OUTPUT_INDEX 0x0500

#define COMBINED_OUTPUT (TEAK_EQ_CONF2_HW_ENA_EQ | TEAK_EQ_CONF2_S_COMB | TEAK_EQ_CONF2_EQ_FLAG_RD)
#define EDGE_LEFT (COMBINED_OUTPUT | TEAK_EQ_CONF2_EQ_EDGE)
#define EDGE_RIGHT (EDGE_LEFT | TEAK_EQ_CONF2_EQ_RIGHT)
#define EDGE_LEFT_SEG (EDGE_LEFT | TEAK_EQ_CONF2_S_SEG)
#define EDGE_RIGHT_SEG (EDGE_RIGHT | TEAK_EQ_CONF2_S_SEG)
#define RESET_ALL (TEAK_EQ_CONF2_HW_ENA_EQ | TEAK_EQ_CONF2_RES_ALL)
#define NO_RESET TEAK_EQ_CONF2_HW_ENA_EQ

#ifdef PMB8875
#include "equalizer-output-runner-8875.inc"
#define DSP_EQUALIZER_OUTPUT_IMAGE DSP_EQUALIZER_OUTPUT_RUNNER_8875
#else
#include "equalizer-output-runner-8876.inc"
#define DSP_EQUALIZER_OUTPUT_IMAGE DSP_EQUALIZER_OUTPUT_RUNNER_8876
#endif

struct edge_case {
	const char *name;
	uint16_t reset;
	uint16_t first_config;
	uint16_t second_config;
	size_t second_words;
	uint16_t first_start[CHECKED_WORDS];
	uint16_t first_end[CHECKED_WORDS];
	uint16_t second_start[CHECKED_WORDS];
};

// The cases depend on each other: without RES_ALL the output continues.
static const struct edge_case EDGE_CASES[] = {
	{
		"left half", RESET_ALL, EDGE_LEFT, EDGE_LEFT, COMBINED_WORDS,
		{ 0x0000, 0x0000, 0x0000, 0x0000, 0x0101, 0x0101, 0x0101, 0x0000 },
		{ 0x2829, 0x2A2C, 0x2D2E, 0x0000, 0x3031, 0x3234, 0x3536, 0x0000 },
		{ 0x3839, 0x3A3C, 0x3D3E, 0x0000, 0x4041, 0x4244, 0x4546, 0x0000 },
	},
	{
		"right half", RESET_ALL, EDGE_RIGHT, EDGE_RIGHT, COMBINED_WORDS,
		{ 0x0000, 0x0000, 0x0000, 0x0000, 0x0101, 0x0101, 0x0101, 0x0000 },
		{ 0x292A, 0x2E28, 0x2C2D, 0x0000, 0x3132, 0x3630, 0x3435, 0x0000 },
		{ 0x393A, 0x3E38, 0x3C3D, 0x0000, 0x4142, 0x4640, 0x4445, 0x0000 },
	},
	{
		"left half with S_SEG", RESET_ALL, EDGE_LEFT_SEG, EDGE_LEFT_SEG, COMBINED_WORDS,
		{ 0x0000, 0x0000, 0x0000, 0x0001, 0x0101, 0x0000, 0x0101, 0x0101 },
		{ 0x292A, 0x0000, 0x2C2D, 0x2E30, 0x3132, 0x0000, 0x3435, 0x3638 },
		{ 0x393A, 0x0000, 0x3C3D, 0x3E40, 0x4142, 0x0000, 0x4445, 0x4648 },
	},
	{
		"right half with S_SEG", RESET_ALL, EDGE_RIGHT_SEG, EDGE_RIGHT_SEG, COMBINED_WORDS,
		{ 0x0000, 0x0000, 0x0000, 0x0100, 0x0101, 0x0000, 0x0101, 0x0101 },
		{ 0x2829, 0x0000, 0x2D2E, 0x322C, 0x3031, 0x0000, 0x3536, 0x3A34 },
		{ 0x3839, 0x0000, 0x3D3E, 0x423C, 0x4041, 0x0000, 0x4546, 0x4A44 },
	},
	{
		"right half after the left half", RESET_ALL, EDGE_LEFT, EDGE_RIGHT, COMBINED_WORDS,
		{ 0x0000, 0x0000, 0x0000, 0x0000, 0x0101, 0x0101, 0x0101, 0x0000 },
		{ 0x2829, 0x2A2C, 0x2D2E, 0x0000, 0x3031, 0x3234, 0x3536, 0x0000 },
		{ 0x0000, 0x0000, 0x0000, 0x0000, 0x0101, 0x0101, 0x0101, 0x0000 },
	},
	{
		"one more word without RES_ALL", NO_RESET, EDGE_LEFT, EDGE_LEFT, 1,
		{ 0x3839, 0x3A3C, 0x3D3E, 0x0000, 0x4041, 0x4244, 0x4546, 0x0000 },
		{ 0x2829, 0x2A2C, 0x2D2E, 0x0000, 0x3031, 0x3234, 0x3536, 0x0000 },
		{ 0x3839 },
	},
	{
		"after a read of one word", NO_RESET, EDGE_LEFT, EDGE_LEFT, CHECKED_WORDS,
		{ 0x3A3C, 0x3D3E, 0x3F40, 0x0000, 0x4243, 0x4446, 0x4748, 0x0000 },
		{ 0x2829, 0x2A2C, 0x2D2E, 0x0000, 0x3031, 0x3234, 0x3536, 0x0000 },
		{ 0x3839, 0x3A3C, 0x3D3E, 0x0000, 0x4041, 0x4244, 0x4546, 0x0000 },
	},
};

static uint16_t request_id;

static void clear_hard_outputs(void) {
	for (size_t i = 0; i < OUTPUT_WORDS; i++)
		dsp_hw_shared_memory[0x0100 + i] = 0;
}

static void load_soft_pattern(void) {
	static const uint8_t pattern[] = { 0xE0, 0x20, 0xFE, 0x00 };

	for (size_t i = 0; i < SOFT_BYTES; i++)
		dsp_hw_shared_memory[SOFT_INPUT_INDEX + i] = pattern[i % ARRAY_SIZE(pattern)];
}

static void load_edge_inputs(void) {
	for (size_t i = 0; i < SOFT_BYTES; i++)
		dsp_hw_shared_memory[SOFT_INPUT_INDEX + i] = (uint8_t) (i - SOFT_BYTES / 2);
}

static void set_reads(uint16_t reset, uint16_t first_config, uint16_t second_config, size_t second_words) {
	dsp_hw_shared_memory[RESET_CONFIG_INDEX] = reset;
	dsp_hw_shared_memory[FIRST_CONFIG_INDEX] = first_config;
	dsp_hw_shared_memory[SECOND_CONFIG_INDEX] = second_config;
	dsp_hw_shared_memory[SECOND_LAST_WORD_INDEX] = second_words - 1;
}

static bool run_vector(void) {
	request_id++;
	dsp_hw_shared_memory[0x0002] = 0;
	dsp_hw_shared_memory[REQUEST_INDEX] = request_id;
	return dsp_hw_wait_shared(0x0002, request_id, 100);
}

static bool raw_output_matches_input(void) {
	for (size_t i = 0; i < SOFT_BYTES; i++) {
		uint16_t input = dsp_hw_shared_memory[SOFT_INPUT_INDEX + i] & 0x00FF;
		uint16_t expected = input & 0x0080 ? input | 0xFF00 : input;

		if (dsp_hw_shared_memory[0x0300 + i] != expected)
			return false;
	}
	return true;
}

static bool combined_output_matches_reset_state(size_t offset, bool segment) {
	for (size_t i = 0; i < COMBINED_WORDS; i++) {
		bool even_tail = i >= 4 && i % 2 == 0;
		bool odd_tail = i >= 3 && i % 2 != 0;
		bool one_word = segment ? i == 1 || i == 2 || even_tail : odd_tail;
		uint16_t expected = one_word ? 0x0101 : 0;

		if (dsp_hw_shared_memory[offset + i] != expected)
			return false;
	}
	return true;
}

static void check_words(const char *name, const uint16_t *expected, size_t index, size_t words) {
	bool is_equal = true;
	for (size_t i = 0; i < words; i++)
		is_equal = is_equal && dsp_hw_shared_memory[index + i] == expected[i];
	if (test_check(name, is_equal))
		return;
	for (size_t i = 0; i < words; i++)
		printf("# word %u: expected %04X, received %04X\n", (unsigned int) i, expected[i],
			dsp_hw_shared_memory[index + i]);
}

static void test_edge_output(void) {
	char name[64];

	test_category("Equalizer / combined output of EDGE");
	load_edge_inputs();
	for (size_t i = 0; i < ARRAY_SIZE(EDGE_CASES); i++) {
		const struct edge_case *test = &EDGE_CASES[i];

		set_reads(test->reset, test->first_config, test->second_config, test->second_words);
		if (!test_check(test->name, run_vector()))
			return;
		sprintf(name, "%s: first words", test->name);
		check_words(name, test->first_start, FIRST_OUTPUT_INDEX, CHECKED_WORDS);
		sprintf(name, "%s: last words", test->name);
		check_words(name, test->first_end, FIRST_OUTPUT_INDEX + COMBINED_WORDS - CHECKED_WORDS, CHECKED_WORDS);
		sprintf(name, "%s: the next read", test->name);
		check_words(name, test->second_start, SECOND_OUTPUT_INDEX, MIN(test->second_words, CHECKED_WORDS));
	}
}

int main(void) {
	test_start("DSP equalizer output combiner test");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;

	if (!test_check("Mask ROM boot dispatcher becomes ready", dsp_hw_reset()))
		return test_finish();
	DSP_COM_CLEAR = UINT16_MAX;
	if (!test_check("boot commands load equalizer output runner",
		dsp_hw_load_image(DSP_EQUALIZER_OUTPUT_IMAGE, sizeof(DSP_EQUALIZER_OUTPUT_IMAGE))))
		return test_finish();
	dsp_hw_shared_memory[REQUEST_INDEX] = 0;
	if (!test_check("BRANCH starts equalizer output runner", dsp_hw_branch(DSP_HW_STARTUP_ADDRESS)))
		return test_finish();
	if (!test_check("equalizer output runner becomes ready", dsp_hw_wait_shared(0x0000, READY_MARKER, 100)))
		return test_finish();

	test_category("Equalizer / hard-soft output combining and packing");
	clear_hard_outputs();
	load_soft_pattern();
	set_reads(RESET_ALL, COMBINED_OUTPUT, COMBINED_OUTPUT | TEAK_EQ_CONF2_S_SEG, COMBINED_WORDS);
	if (!test_check("baseline output vector completes", run_vector()))
		return test_finish();
	test_check("raw soft-output read preserves and sign-extends every byte", raw_output_matches_input());
	test_check("S_COMB packs the reset-state output into 16-bit words",
		combined_output_matches_reset_state(FIRST_OUTPUT_INDEX, false));
	test_check("S_SEG selects the training-sequence-adjacent packing layout",
		combined_output_matches_reset_state(SECOND_OUTPUT_INDEX, true));
	test_edge_output();

	DSP_COM_CLEAR = UINT16_MAX;
	(void) dsp_hw_reset();
	return test_finish();
}
