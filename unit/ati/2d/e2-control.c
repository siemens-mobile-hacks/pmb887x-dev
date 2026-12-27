#include <pmb887x.h>
#include <string.h>

#include "ati/common/2d-engine.h"
#include "ati/common/ati.h"
#include "test.h"

#define DESTINATION 0x110000U
#define SOURCE1 0x111000U
#define SOURCE2 0x112000U
#define PITCH 64U
#define WIDTH 16U
#define ROWS 4U
#define UNTOUCHED 0x5B5B5B5BU
#define TIMEOUT_US 20000U
#define BYTE_VALUES 256U
#define UNITY_INCREMENT ((0x1000U << W218X_SRC_INC_SRC_XINC_SHIFT) | (0x1000U << W218X_SRC_INC_SRC_YINC_SHIFT))
#define OPERATION_ADD W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_ADD_SRC2
#define OPERATION_SUBTRACT W218X_E2_ARITHMETIC_CNTL_OPCODE_SRC1_SUB_SRC2
#define OPERATION_STRETCH W218X_E2_ARITHMETIC_CNTL_OPCODE_STRETCH_SRC2
#define OPERATION_FILTER W218X_E2_ARITHMETIC_CNTL_OPCODE_LF_SRC2
#define SHIFT_CODES 16U
#define SHIFTED_SOURCE2 0x35
#define SIGN_BIT 3U
#define PITCH_OFFSET_SHIFT 4U
#define FILTER_SETTINGS 8U

struct e2_size {
	uint32_t source_width;
	uint32_t source_height;
};

struct unused_bits_case {
	const char *name;
	uint32_t bits;
};

struct stretch_case {
	const char *name;
	struct e2_size size;
	bool is_finished;
};

static const struct e2_size SAME_SIZE = { WIDTH, ROWS };

static uint8_t source1[ROWS][WIDTH];
static uint8_t source2[ROWS][WIDTH];
static uint8_t result[ROWS][WIDTH];

static void write_rows(uint32_t address, uint8_t rows[ROWS][WIDTH]) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < WIDTH; x += sizeof(uint32_t)) {
			uint32_t word;
			memcpy(&word, &rows[y][x], sizeof(word));
			ati_write32(address + y * PITCH + x, word);
		}
	}
}

static void read_result(void) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < WIDTH; x += sizeof(uint32_t)) {
			uint32_t word = ati_read(DESTINATION + y * PITCH + x);
			memcpy(&result[y][x], &word, sizeof(word));
		}
	}
}

static void configure_e2(uint32_t arithmetic, const struct e2_size *size) {
	ati_mm_write(W218X_DEFAULT_SC_BOTTOM_RIGHT, DEFAULT_SC_BOTTOM_RIGHT_MAX);
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	ati_mm_write(W218X_DST_OFFSET, DESTINATION);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_SRC_OFFSET, SOURCE1);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_SRC2_OFFSET, SOURCE2);
	ati_mm_write(W218X_SRC2_PITCH, PITCH);
	uint32_t gmc = GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE;
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc | W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE_8BPP |
		W218X_DP_GUI_MASTER_CNTL_GMC_DP_OP);
	ati_mm_update(W218X_DP_DATATYPE, W218X_DP_DATATYPE_DP_SRC2_DATATYPE | W218X_DP_DATATYPE_DP_SRC_DATATYPE,
		W218X_DP_DATATYPE_DP_SRC2_TYPE | W218X_DP_DATATYPE_DP_SRC2_DATATYPE_COLOR_SAME_AS_DST |
			W218X_DP_DATATYPE_DP_SRC_DATATYPE_COLOR_SAME_AS_DST);
	ati_mm_write(W218X_DP_MIX, W218X_DP_MIX_DP_OP | (ROP3_SRCCOPY << W218X_DP_MIX_DP_ROP3_SHIFT) |
		W218X_DP_MIX_DP_SRC2_SOURCE_MEM_RECTANGULAR | W218X_DP_MIX_DP_SRC_SOURCE_MEM_RECTANGULAR);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_E2_ARITHMETIC_CNTL, arithmetic);
	ati_mm_write(W218X_SRC_WIDTH, size->source_width);
	ati_mm_write(W218X_SRC_HEIGHT, size->source_height);
	ati_mm_write(W218X_SRC2_WIDTH, size->source_width);
	ati_mm_write(W218X_SRC2_HEIGHT, size->source_height);
	ati_mm_write(W218X_SRC_INC, UNITY_INCREMENT);
	ati_mm_write(W218X_SRC2_INC, UNITY_INCREMENT);
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_SRC2_X_Y, 0);
	ati_mm_write(W218X_DST_X_Y, 0);
}

static bool start_and_wait(void) {
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(WIDTH, ROWS));
	bool is_idle = ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US);
	read_result();
	return is_idle;
}

static void clear_destination(void) {
	for (uint32_t offset = 0; offset < ROWS * PITCH; offset += sizeof(uint32_t))
		ati_write32(DESTINATION + offset, UNTOUCHED);
}

static bool execute(uint32_t arithmetic) {
	clear_destination();
	configure_e2(arithmetic, &SAME_SIZE);
	return start_and_wait();
}

static void fill_byte_ramp(uint8_t rows[ROWS][WIDTH], uint32_t first) {
	for (uint32_t i = 0; i < ROWS * WIDTH; i++)
		rows[i / WIDTH][i % WIDTH] = first + i;
}

static uint8_t shift_result(int value, uint32_t code, bool is_left) {
	static const uint32_t SHIFTS[8][3] = { { 0 }, { 1, 1, 1 }, { 2, 2, 2 }, { 3, 3, 3 }, { 4, 4, 4 }, { 5, 5, 5 },
		{ 8, 8, 8 }, { 3, 5, 8 } };
	uint32_t joined = 0;
	for (uint32_t i = 0; i < 3; i++) {
		uint32_t shift = SHIFTS[code & 7][i];
		joined |= is_left ? (uint32_t) value << shift : (uint32_t) (value >> shift);
	}
	return joined;
}

static void test_shift(const char *name, uint32_t operation, bool is_left) {
	test_category(name);
	uint32_t errors = 0;
	uint32_t arithmetic = operation | (is_left ? W218X_E2_ARITHMETIC_CNTL_SHIFT_LEFT : 0);
	memset(source2, SHIFTED_SOURCE2, sizeof(source2));
	write_rows(SOURCE2, source2);
	for (uint32_t first = 0; first < BYTE_VALUES; first += ROWS * WIDTH) {
		fill_byte_ramp(source1, first);
		write_rows(SOURCE1, source1);
		for (uint32_t code = 0; code < SHIFT_CODES; code++) {
			bool is_idle = execute(arithmetic | (code << W218X_E2_ARITHMETIC_CNTL_SHIFTRIGHT_SHIFT));
			for (uint32_t i = 0; i < ROWS * WIDTH; i++) {
				int first_source = source1[i / WIDTH][i % WIDTH];
				int value = SHIFTED_SOURCE2 + (operation == OPERATION_ADD ? first_source : -first_source);
				uint8_t actual = result[i / WIDTH][i % WIDTH];
				if (is_idle && actual == shift_result(value, code, is_left))
					continue;
				if (errors++ == 0)
					printf("# SHIFTRIGHT %lu of %d: 0x%02X\n", code, value, actual);
			}
			test_watchdog_reset();
		}
	}
	test_eq_u32("codes 0 to 5 shift by the code, 6 by 8, 7 joins the shifts by 3, 5 and 8, bit 3 is ignored", 0,
		errors);
}

static void test_signed_source(uint32_t operation, const char *name) {
	static const uint8_t SOURCES[] = { 0x00, 0x35, 0x7F, 0x80, 0xB0, 0xFF };
	uint32_t errors = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(SOURCES); i++) {
		memset(source2, SOURCES[i], sizeof(source2));
		write_rows(SOURCE2, source2);
		for (uint32_t first = 0; first < BYTE_VALUES; first += ROWS * WIDTH) {
			fill_byte_ramp(source1, first);
			write_rows(SOURCE1, source1);
			bool is_idle = execute(operation | W218X_E2_ARITHMETIC_CNTL_DST_SIGNED);
			for (uint32_t pixel = 0; pixel < ROWS * WIDTH; pixel++) {
				int value = source1[pixel / WIDTH][pixel % WIDTH];
				int sum = SOURCES[i] + value - ((value & BIT(SIGN_BIT)) != 0 ? 0x100 : 0);
				uint8_t actual = result[pixel / WIDTH][pixel % WIDTH];
				if (is_idle && actual == MAX(0, MIN(sum, 0xFF)))
					continue;
				if (errors++ == 0)
					printf("# SRC2 0x%02X, SRC1 0x%02X: 0x%02X\n", SOURCES[i], value, actual);
			}
			test_watchdog_reset();
		}
	}
	test_eq_u32(name, 0, errors);
}

static void write_distinct_sources(void) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < WIDTH; x++) {
			source1[y][x] = y * WIDTH + x;
			source2[y][x] = 0x80 + y * 5 + x * 3;
		}
	}
	write_rows(SOURCE1, source1);
	write_rows(SOURCE2, source2);
}

static void test_row_start_repeat(void) {
	test_category("AUTOINC");
	write_distinct_sources();
	uint32_t errors = 0;
	bool is_idle = execute(OPERATION_ADD | W218X_E2_ARITHMETIC_CNTL_AUTOINC);
	for (uint32_t i = 0; i < ROWS * WIDTH; i++)
		errors += result[i / WIDTH][i % WIDTH] != source2[i / WIDTH][0];
	test_check("the engine becomes idle", is_idle);
	test_eq_u32("every row repeats its first SRC2 pixel without SRC1", 0, errors);
}

static void test_unused_bits(void) {
	test_category("Bits without an effect");
	static const struct unused_bits_case CASES[] = {
		{ "ROUNDING", W218X_E2_ARITHMETIC_CNTL_ROUNDING },
		{ "FILTER_N", W218X_E2_ARITHMETIC_CNTL_FILTER_N },
		{ "MC_BLEND_ROUND_DISABLE", W218X_E2_ARITHMETIC_CNTL_MC_BLEND_ROUND_DISABLE },
	};
	write_distinct_sources();
	uint32_t arithmetic = OPERATION_ADD | (2U << W218X_E2_ARITHMETIC_CNTL_SHIFTRIGHT_SHIFT);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t errors = 0;
		bool is_idle = execute(arithmetic | CASES[i].bits);
		for (uint32_t pixel = 0; pixel < ROWS * WIDTH; pixel++) {
			int sum = source1[pixel / WIDTH][pixel % WIDTH] + source2[pixel / WIDTH][pixel % WIDTH];
			errors += result[pixel / WIDTH][pixel % WIDTH] != (uint8_t) (sum >> 2);
		}
		test_check(CASES[i].name, is_idle && errors == 0);
	}
}

static void test_filter(void) {
	test_category("LF_SRC2");
	write_distinct_sources();
	uint32_t errors = 0;
	for (uint32_t taps = 0; taps < FILTER_SETTINGS; taps++) {
		clear_destination();
		configure_e2(OPERATION_FILTER | (taps << W218X_E2_ARITHMETIC_CNTL_FILTER_N_SHIFT), &SAME_SIZE);
		ati_mm_write(W218X_FILTER_COEF, 0x01010101);
		ati_mm_write(W218X_MMREG_2218, 0x01010101);
		errors += start_and_wait() ? 0 : 1;
		for (uint32_t i = 0; i < ROWS * WIDTH; i++)
			errors += result[i / WIDTH][i % WIDTH] != 0;
	}
	test_eq_u32("the operation writes 0 with every FILTER_N and with FILTER_COEF and MMREG_2218 set", 0, errors);
}

static void test_forced_delta(void) {
	test_category("DEBUG1");
	write_distinct_sources();
	bool is_idle = execute(W218X_E2_ARITHMETIC_CNTL_OPCODE_DELTA);
	static uint8_t delta[ROWS][WIDTH];
	memcpy(delta, result, sizeof(delta));
	is_idle = execute(OPERATION_ADD) && is_idle;
	bool is_sum_different = memcmp(delta, result, sizeof(delta)) != 0;
	ati_mm_write(W218X_DEBUG1, W218X_DEBUG1_FORCE_DELTA);
	is_idle = execute(OPERATION_ADD) && is_idle;
	ati_mm_write(W218X_DEBUG1, 0);
	test_check("FORCE_DELTA turns SRC1_ADD_SRC2 into DELTA",
		is_idle && is_sum_different && memcmp(delta, result, sizeof(delta)) == 0);
}

static void test_second_source_registers(void) {
	test_category("Second source registers");
	write_distinct_sources();
	configure_e2(W218X_E2_ARITHMETIC_CNTL_OPCODE_GLBALP_ADD_SRC2, &SAME_SIZE);
	ati_mm_write(W218X_GLOBAL_ALPHA, 0);
	ati_mm_write(W218X_SRC2_OFFSET, SOURCE1);
	ati_mm_write(W218X_SRC2_PITCH, PITCH * 2);
	ati_mm_write(W218X_SRC2_PITCH_OFFSET,
		((SOURCE2 >> PITCH_OFFSET_SHIFT) << W218X_SRC2_PITCH_OFFSET_SRC2_OFFSET_SHIFT) |
		((PITCH >> PITCH_OFFSET_SHIFT) << W218X_SRC2_PITCH_OFFSET_SRC2_PITCH_SHIFT));
	test_eq_u32("SRC2_PITCH_OFFSET reads 0", 0, ati_mm_read(W218X_SRC2_PITCH_OFFSET));
	ati_mm_write(W218X_SRC2_X, 5);
	ati_mm_write(W218X_SRC2_Y, 1);
	test_check("the engine becomes idle", start_and_wait());
	test_eq_u32("SRC2_PITCH_OFFSET, SRC2_X and SRC2_Y select the first pixel", source2[1][5], result[0][0]);
	test_eq_u32("and the pixel below it", source2[2][5], result[1][0]);
}

static void test_source_repeat(void) {
	test_category("Source size of SRC1_ADD_SRC2");
	static const struct e2_size SIZES[] = { { 5, 2 }, { 10, 2 }, { 15, 2 }, { 16, 1 }, { 16, 3 } };
	write_distinct_sources();
	for (uint32_t i = 0; i < ARRAY_SIZE(SIZES); i++) {
		const struct e2_size *size = &SIZES[i];
		configure_e2(OPERATION_ADD, size);
		bool is_idle = start_and_wait();
		uint32_t errors = 0;
		for (uint32_t pixel = 0; pixel < ROWS * WIDTH; pixel++) {
			uint32_t x = pixel % size->source_width;
			uint32_t y = pixel / size->source_width % size->source_height;
			errors += result[pixel / WIDTH][pixel % WIDTH] != (uint8_t) (source1[y][x] + source2[y][x]);
		}
		printf("# %lux%lu\n", size->source_width, size->source_height);
		test_check("the sources are a repeated stream of SRC_WIDTH * SRC_HEIGHT pixels", is_idle && errors == 0);
	}
}

static void test_stretch_size(void) {
	test_category("Source size of STRETCH_SRC2");
	static const struct stretch_case CASES[] = {
		{ "SRC_WIDTH one more than the destination ends", { WIDTH + 1, ROWS }, true },
		{ "an equal SRC_WIDTH leaves the engine busy", { WIDTH, ROWS }, false },
		{ "a larger SRC_WIDTH leaves the engine busy", { WIDTH + 2, ROWS }, false },
		{ "a smaller SRC_HEIGHT leaves the engine busy", { WIDTH + 1, ROWS - 1 }, false },
		{ "a larger SRC_HEIGHT leaves the engine busy", { WIDTH + 1, ROWS + 1 }, false },
	};
	write_distinct_sources();
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		configure_e2(OPERATION_STRETCH, &CASES[i].size);
		bool is_idle = start_and_wait();
		test_check(CASES[i].name, is_idle == CASES[i].is_finished);
		if (is_idle)
			continue;
		ati_2d_reset();
		test_check("SOFT_RESET_E2 ends it", ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US));
	}
	bool is_idle = execute(OPERATION_ADD);
	uint32_t errors = 0;
	for (uint32_t i = 0; i < ROWS * WIDTH; i++) {
		uint8_t sum = source1[i / WIDTH][i % WIDTH] + source2[i / WIDTH][i % WIDTH];
		errors += result[i / WIDTH][i % WIDTH] != sum;
	}
	test_check("the next operation works", is_idle && errors == 0);
}

int main(void) {
	test_start("ATI E2 control bits and source sizes");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_shift("Right shift of SRC1_ADD_SRC2", OPERATION_ADD, false);
	test_shift("Right shift of SRC1_SUB_SRC2", OPERATION_SUBTRACT, false);
	test_shift("Left shift of SRC1_ADD_SRC2", OPERATION_ADD, true);
	test_shift("Left shift of SRC1_SUB_SRC2", OPERATION_SUBTRACT, true);
	test_category("DST_SIGNED at 8 bpp");
	test_signed_source(OPERATION_ADD, "SRC1_ADD_SRC2 saturates, bit 3 of SRC1 makes it negative");
	test_signed_source(OPERATION_SUBTRACT, "SRC1_SUB_SRC2 gives the same sum");
	test_row_start_repeat();
	test_unused_bits();
	test_filter();
	test_forced_delta();
	test_second_source_registers();
	test_source_repeat();
	test_stretch_size();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
