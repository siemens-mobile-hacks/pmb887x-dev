#include <pmb887x.h>

#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "test.h"

#define MEMORY_SIZE 2048U
#define LINE_OFFSET 64U
#define SOURCE 0U
#define PATTERN 0x380U
#define DESTINATION 0x400U
#define PATTERN_SIDE 8U
#define PATTERN_PIXELS (PATTERN_SIDE * PATTERN_SIDE)
#define FOREGROUND 0x5AC3U
#define BACKGROUND 0x3CA5U
#define OPERATION_TIMEOUT_MS 100U
#define TIME_TOLERANCE_PERCENT 5U

#define RECT 0
#define SRC_LINEAR S1D13732_BITBLT_CTRL_1_SRC_LINEAR
#define DST_LINEAR S1D13732_BITBLT_CTRL_1_DST_LINEAR
#define BPP16 S1D13732_BITBLT_CTRL_1_COLOR_FORMAT

enum rop {
	ROP_BLACK,
	ROP_NOT_S_AND_NOT_D,
	ROP_NOT_S_AND_D,
	ROP_NOT_S,
	ROP_S_AND_NOT_D,
	ROP_NOT_D,
	ROP_S_XOR_D,
	ROP_NOT_S_OR_NOT_D,
	ROP_S_AND_D,
	ROP_NOT_S_XOR_D,
	ROP_D,
	ROP_NOT_S_OR_D,
	ROP_S,
	ROP_S_OR_NOT_D,
	ROP_S_OR_D,
	ROP_WHITE,
	ROP_COUNT,
};

struct operation {
	const char *name;
	uint16_t command;
	uint16_t rop;
	uint16_t mode;
	uint16_t source;
	uint16_t destination;
	uint16_t width;
	uint16_t height;
};

static uint8_t expected_memory[MEMORY_SIZE] __attribute__((aligned(4)));
static uint8_t actual_memory[MEMORY_SIZE] __attribute__((aligned(4)));

static void prepare_memory(void) {
	uint32_t state = 0x1234567;
	for (uint32_t i = 0; i < MEMORY_SIZE; i++) {
		state = state * 1103515245 + 12345;
		expected_memory[i] = state >> 16;
	}
	for (uint32_t i = 0; i < 4; i++) {
		expected_memory[SOURCE + LINE_OFFSET + i * 6] = BACKGROUND & 0xFF;
		expected_memory[SOURCE + LINE_OFFSET + i * 6 + 1] = BACKGROUND >> 8;
		expected_memory[PATTERN + i * 10] = BACKGROUND & 0xFF;
		expected_memory[PATTERN + i * 10 + 1] = BACKGROUND >> 8;
	}
	s1d_memory_write(0, expected_memory, sizeof(expected_memory));
}

static uint16_t model_read(uint32_t address, uint32_t pixel_size) {
	return pixel_size == 2 ? expected_memory[address] | (expected_memory[address + 1] << 8) : expected_memory[address];
}

static void model_write(uint32_t address, uint32_t pixel_size, uint16_t value) {
	expected_memory[address] = value & 0xFF;
	if (pixel_size == 2)
		expected_memory[address + 1] = value >> 8;
}

static uint16_t model_combine(enum rop rop, uint16_t source, uint16_t destination) {
	uint16_t result = 0;
	if (rop & 1)
		result |= ~source & ~destination;
	if (rop & 2)
		result |= ~source & destination;
	if (rop & 4)
		result |= source & ~destination;
	if (rop & 8)
		result |= source & destination;
	return result;
}

static uint32_t align_line(uint32_t bytes) {
	return (bytes + 1) & ~1U;
}

static uint32_t model_source_offset(const struct operation *operation, uint32_t pixel_size, uint32_t x, uint32_t y) {
	uint32_t line_size = align_line(operation->width * pixel_size);
	return y * ((operation->mode & SRC_LINEAR) ? line_size : LINE_OFFSET) + x * pixel_size;
}

static uint32_t model_pattern_address(const struct operation *operation, uint32_t pixel_size, uint32_t x, uint32_t y) {
	uint32_t pixel = (operation->source % (PATTERN_PIXELS * pixel_size)) / pixel_size;
	uint32_t base = operation->source - pixel * pixel_size;
	uint32_t line = (pixel / PATTERN_SIDE + y) % PATTERN_SIDE;
	uint32_t column = (pixel + x) % PATTERN_SIDE;
	return base + (line * PATTERN_SIDE + column) * pixel_size;
}

static bool model_read_mask(const struct operation *operation, uint32_t x, uint32_t y) {
	uint32_t line_size = align_line((operation->width + 7) / 8);
	uint32_t line = operation->source + y * ((operation->mode & SRC_LINEAR) ? line_size : LINE_OFFSET);
	return expected_memory[line + x / 8] & (0x80 >> (x % 8));
}

static bool model_get_color(
	const struct operation *operation,
	uint32_t pixel_size,
	uint32_t x,
	uint32_t y,
	uint32_t destination_address,
	uint16_t *color
) {
	uint32_t color_mask = pixel_size == 2 ? 0xFFFF : 0xFF;
	uint32_t source_offset = model_source_offset(operation, pixel_size, x, y);
	uint32_t source_address = operation->source + source_offset;

	switch (operation->command) {
		case S1D13732_BITBLT_CMD_0_VALUE_SOLID_FILL:
			*color = FOREGROUND & color_mask;
			return true;
		case S1D13732_BITBLT_CMD_0_VALUE_MOVE_COLOR_EXPAND:
			*color = (model_read_mask(operation, x, y) ? FOREGROUND : BACKGROUND) & color_mask;
			return true;
		case S1D13732_BITBLT_CMD_0_VALUE_TRANSP_MOVE_COLOR_EXPAND:
			*color = FOREGROUND & color_mask;
			return model_read_mask(operation, x, y);
		case S1D13732_BITBLT_CMD_0_VALUE_MOVE_NEGATIVE:
			source_address = operation->source - source_offset;
			break;
		case S1D13732_BITBLT_CMD_0_VALUE_PATTERN_FILL:
		case S1D13732_BITBLT_CMD_0_VALUE_TRANSP_PATTERN_FILL:
			source_address = model_pattern_address(operation, pixel_size, x, y);
			break;
	}

	uint16_t source = model_read(source_address, pixel_size);
	bool is_transparent = operation->command == S1D13732_BITBLT_CMD_0_VALUE_TRANSP_MOVE ||
		operation->command == S1D13732_BITBLT_CMD_0_VALUE_TRANSP_PATTERN_FILL;
	if (is_transparent) {
		*color = source;
		return source != (BACKGROUND & color_mask);
	}
	*color = model_combine(operation->rop, source, model_read(destination_address, pixel_size));
	return true;
}

static void model_execute(const struct operation *operation) {
	uint32_t pixel_size = (operation->mode & BPP16) ? 2 : 1;
	uint32_t line_step = (operation->mode & DST_LINEAR) ? align_line(operation->width * pixel_size) : LINE_OFFSET;

	for (uint32_t y = 0; y < operation->height; y++) {
		for (uint32_t x = 0; x < operation->width; x++) {
			uint32_t offset = y * line_step + x * pixel_size;
			uint32_t address = operation->destination + offset;
			if (operation->command == S1D13732_BITBLT_CMD_0_VALUE_MOVE_NEGATIVE)
				address = operation->destination - offset;
			uint16_t color;
			if (model_get_color(operation, pixel_size, x, y, address, &color))
				model_write(address, pixel_size, color);
		}
	}
}

static bool bitblt_is_busy(void) {
	return s1d13732_register_read(S1D13732_BITBLT_STATUS_0) & S1D13732_BITBLT_STATUS_0_BUSY_STATUS;
}

static bool bitblt_wait(void) {
	stopwatch_t start = stopwatch_get();
	while (bitblt_is_busy()) {
		if (stopwatch_elapsed_ms(start) >= OPERATION_TIMEOUT_MS)
			return false;
	}
	return true;
}

static void bitblt_start(const struct operation *operation) {
	s1d13732_register_write(S1D13732_BITBLT_CTRL_1, operation->mode);
	s1d13732_register_write(S1D13732_BITBLT_CMD_0, operation->command);
	s1d13732_register_write(S1D13732_BITBLT_CMD_1, operation->rop);
	s1d13732_register_write(S1D13732_BITBLT_SRC_START_ADDR_0, operation->source);
	s1d13732_register_write(S1D13732_BITBLT_SRC_START_ADDR_1, 0);
	s1d13732_register_write(S1D13732_BITBLT_DST_START_ADDR_0, operation->destination);
	s1d13732_register_write(S1D13732_BITBLT_DST_START_ADDR_1, 0);
	s1d13732_register_write(S1D13732_BITBLT_MEM_ADDR_OFFSET, LINE_OFFSET / 2);
	s1d13732_register_write(S1D13732_BITBLT_WIDTH, operation->width - 1);
	s1d13732_register_write(S1D13732_BITBLT_HEIGHT, operation->height - 1);
	s1d13732_register_write(S1D13732_BITBLT_BG_COLOR, BACKGROUND);
	s1d13732_register_write(S1D13732_BITBLT_FG_COLOR, FOREGROUND);
	s1d13732_register_write(S1D13732_BITBLT_CTRL_0, S1D13732_BITBLT_CTRL_0_EN);
}

static void check_operation(const struct operation *operation) {
	prepare_memory();
	model_execute(operation);
	bitblt_start(operation);
	bool complete = bitblt_wait();
	s1d_memory_read(0, actual_memory, sizeof(actual_memory));
	uint32_t mismatches = 0;
	for (uint32_t i = 0; i < MEMORY_SIZE; i++) {
		if (actual_memory[i] == expected_memory[i])
			continue;
		if (mismatches++ < 6)
			printf("# address %03lX: expected %02X, actual %02X\n", i, expected_memory[i], actual_memory[i]);
	}
	test_check(operation->name, complete && mismatches == 0);
}

static void test_operations(void) {
	static const struct operation CASES[] = {
		{ "solid fill, 8 bpp", S1D13732_BITBLT_CMD_0_VALUE_SOLID_FILL, 0, RECT, SOURCE, DESTINATION + 5, 13, 6 },
		{ "solid fill, 16 bpp", S1D13732_BITBLT_CMD_0_VALUE_SOLID_FILL, 0, BPP16, SOURCE, DESTINATION + 6, 11, 6 },
		{ "solid fill, linear", S1D13732_BITBLT_CMD_0_VALUE_SOLID_FILL,
			0, BPP16 | DST_LINEAR, SOURCE, DESTINATION + 6, 11, 6 },
		{ "move, 8 bpp", S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE, ROP_S, RECT, SOURCE + 4, DESTINATION + 8, 13, 6 },
		{ "move, 8 bpp, odd source", S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE,
			ROP_S, RECT, SOURCE + 3, DESTINATION + 8, 13, 6 },
		{ "move, 8 bpp, odd destination", S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE,
			ROP_S, RECT, SOURCE + 4, DESTINATION + 9, 13, 6 },
		{ "move, 16 bpp", S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE, ROP_S, BPP16, SOURCE + 4, DESTINATION + 8, 13, 6 },
		{ "move, linear source", S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE,
			ROP_S, BPP16 | SRC_LINEAR, SOURCE + 4, DESTINATION + 8, 13, 6 },
		{ "move, linear destination", S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE,
			ROP_S, BPP16 | DST_LINEAR, SOURCE + 4, DESTINATION + 8, 13, 6 },
		{ "move, 8 bpp, both linear", S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE,
			ROP_S, SRC_LINEAR | DST_LINEAR, SOURCE + 4, DESTINATION + 8, 13, 6 },
		{ "move down over itself", S1D13732_BITBLT_CMD_0_VALUE_MOVE_NEGATIVE,
			ROP_S, BPP16, DESTINATION + 5 * LINE_OFFSET + 28, DESTINATION + 7 * LINE_OFFSET + 32, 13, 6 },
		{ "move up over itself", S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE,
			ROP_S, BPP16, DESTINATION + 2 * LINE_OFFSET + 4, DESTINATION, 13, 6 },
		{ "transparent move, 8 bpp", S1D13732_BITBLT_CMD_0_VALUE_TRANSP_MOVE, 0, RECT, SOURCE, DESTINATION + 8, 26, 6 },
		{ "transparent move, 16 bpp", S1D13732_BITBLT_CMD_0_VALUE_TRANSP_MOVE,
			0, BPP16, SOURCE, DESTINATION + 8, 13, 6 },
		{ "pattern fill, 8 bpp", S1D13732_BITBLT_CMD_0_VALUE_PATTERN_FILL,
			ROP_S, RECT, PATTERN, DESTINATION + 4, 19, 11 },
		{ "pattern fill, 16 bpp", S1D13732_BITBLT_CMD_0_VALUE_PATTERN_FILL,
			ROP_S, BPP16, PATTERN, DESTINATION + 4, 19, 11 },
		{ "transparent pattern fill", S1D13732_BITBLT_CMD_0_VALUE_TRANSP_PATTERN_FILL,
			0, BPP16, PATTERN, DESTINATION + 4, 19, 11 },
		{ "pattern fill from the middle", S1D13732_BITBLT_CMD_0_VALUE_PATTERN_FILL,
			ROP_S, BPP16, PATTERN + 2 * 16 + 3 * 2, DESTINATION + 4, 19, 11 },
		{ "color expansion, 8 bpp", S1D13732_BITBLT_CMD_0_VALUE_MOVE_COLOR_EXPAND,
			7, RECT, SOURCE + 1, DESTINATION + 3, 21, 6 },
		{ "color expansion, 16 bpp", S1D13732_BITBLT_CMD_0_VALUE_MOVE_COLOR_EXPAND,
			7, BPP16, SOURCE, DESTINATION + 4, 21, 6 },
		{ "color expansion, linear source", S1D13732_BITBLT_CMD_0_VALUE_MOVE_COLOR_EXPAND,
			7, BPP16 | SRC_LINEAR, SOURCE, DESTINATION + 4, 21, 6 },
		{ "color expansion ignores the start bit", S1D13732_BITBLT_CMD_0_VALUE_MOVE_COLOR_EXPAND,
			3, BPP16, SOURCE, DESTINATION + 4, 21, 6 },
		{ "transparent color expansion", S1D13732_BITBLT_CMD_0_VALUE_TRANSP_MOVE_COLOR_EXPAND,
			7, BPP16, SOURCE, DESTINATION + 4, 21, 6 },
	};

	test_category("Operations");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		check_operation(&CASES[i]);
}

static void test_raster_operations(void) {
	static const char *const NAMES[ROP_COUNT] = {
		"0", "~S & ~D", "~S & D", "~S", "S & ~D", "~D", "S ^ D", "~S | ~D",
		"S & D", "~(S ^ D)", "D", "~S | D", "S", "S | ~D", "S | D", "1",
	};

	test_category("Raster operations");
	for (uint32_t rop = 0; rop < ROP_COUNT; rop++) {
		struct operation operation = {
			.name = NAMES[rop],
			.command = S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE,
			.rop = rop,
			.mode = BPP16,
			.source = SOURCE,
			.destination = DESTINATION,
			.width = 13,
			.height = 6,
		};
		check_operation(&operation);
	}
}

static void test_interrupt(void) {
	static const struct operation FILL = {
		.command = S1D13732_BITBLT_CMD_0_VALUE_SOLID_FILL,
		.mode = BPP16 | DST_LINEAR,
		.width = 320,
		.height = 240,
	};

	test_category("Status and interrupt");
	s1d13732_register_write(S1D13732_BITBLT_INT_STATUS, S1D13732_BITBLT_INT_STATUS_OP_COMPLETE);
	s1d13732_register_write(S1D13732_BITBLT_INT_CTRL, S1D13732_BITBLT_INT_CTRL_OP_COMPLETE_EN);
	s1d13732_register_write(S1D13732_INT_CTRL_0, S1D13732_INT_CTRL_0_BITBLT_INT_EN);
	test_check("line is idle", !gpio_get(GPIO_CIF_INT));
	bitblt_start(&FILL);
	stopwatch_t start = stopwatch_get();
	test_check("operation is busy", bitblt_is_busy());
	test_eq_u32("no interrupt while it runs", 0, s1d13732_register_read(S1D13732_INT_STATUS));
	while (!gpio_get(GPIO_CIF_INT) && stopwatch_elapsed_ms(start) < OPERATION_TIMEOUT_MS)
		;
	test_eq_u32(
		"end raises the interrupt",
		S1D13732_INT_STATUS_BITBLT_INT_STATUS,
		s1d13732_register_read(S1D13732_INT_STATUS)
	);
	test_check("operation is finished", !bitblt_is_busy());
	s1d13732_register_write(S1D13732_BITBLT_INT_STATUS, S1D13732_BITBLT_INT_STATUS_OP_COMPLETE);
	test_eq_u32("interrupt is cleared", 0, s1d13732_register_read(S1D13732_INT_STATUS));
	test_check("line is released", !gpio_get(GPIO_CIF_INT));
}

static void test_time(void) {
	static const struct {
		uint16_t time_us;
		struct operation operation;
	} CASES[] = {
		{ 1120,
			{ "fill", S1D13732_BITBLT_CMD_0_VALUE_SOLID_FILL, 0, BPP16, 0, 0, 160, 200 } },
		{ 2200,
			{ "move", S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE, ROP_S, BPP16, 0, 0, 160, 200 } },
		{ 3480,
			{ "XOR with the destination", S1D13732_BITBLT_CMD_0_VALUE_MOVE_POSITIVE,
				ROP_S_XOR_D, BPP16, 0, 0, 160, 200 } },
	};

	test_category("Time of 160x200 pixels, 16 bpp");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct operation *operation = &CASES[i].operation;
		uint32_t expected_us = CASES[i].time_us;
		uint32_t tolerance_us = expected_us * TIME_TOLERANCE_PERCENT / 100;
		bitblt_start(operation);
		stopwatch_t start = stopwatch_get();
		bool complete = bitblt_wait();
		uint32_t time_us = stopwatch_elapsed_us(start);
		printf("# %s: expected %lu us, actual %lu us\n", operation->name, expected_us, time_us);
		test_check(
			operation->name,
			complete && test_u32_in_interval(time_us, expected_us - tolerance_us, expected_us + tolerance_us)
		);
	}
}

int main(void) {
	test_start("S1D13732 BitBLT");
	s1d_init();
	gpio_init_input(GPIO_CIF_INT, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_NONE, GPIO_ENAQ_OFF);
	s1d_start();
	s1d13732_register_write(S1D13732_BITBLT_CTRL_0, S1D13732_BITBLT_CTRL_0_RESET);

	test_operations();
	test_raster_operations();
	test_interrupt();
	test_time();
	return test_finish();
}
