#include <pmb887x.h>
#include <string.h>

#include "ati/2d/2d.h"
#include "test.h"

uint16_t image[ROWS][PITCH];
uint16_t expected[ROWS][PITCH];

void surface_write(uint32_t base, uint16_t (*pixels)[PITCH]) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x += 2)
			ati_write32(base + (y * PITCH + x) * 2, pixels[y][x] | ((uint32_t) pixels[y][x + 1] << 16));
	}
}

void surface_read(uint32_t base, uint16_t (*pixels)[PITCH]) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x += 2) {
			uint32_t value = ati_read(base + (y * PITCH + x) * 2);
			pixels[y][x] = value;
			pixels[y][x + 1] = value >> 16;
		}
	}
}

void gradient_source_write(uint16_t (*source)[PITCH]) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x++)
			source[y][x] = (y << 8) | x;
	}
	surface_write(SOURCE, source);
}

void surface_fill(uint32_t base, uint16_t value) {
	for (uint32_t y = 0; y < ROWS; y++) {
		for (uint32_t x = 0; x < PITCH; x++)
			expected[y][x] = value;
	}
	surface_write(base, expected);
}

void expect_rect(uint32_t x0, uint32_t y0, uint32_t width, uint32_t height, uint16_t value) {
	for (uint32_t y = y0; y < y0 + height; y++) {
		for (uint32_t x = x0; x < x0 + width; x++)
			expected[y][x] = value;
	}
}

bool surface_check(const char *name) {
	surface_read(SURFACE, image);
	bool equal = memcmp(image, expected, sizeof(image)) == 0;
	if (!equal) {
		for (uint32_t y = 0; y < ROWS; y++) {
			printf("# row %lu:", y);
			for (uint32_t x = 0; x < PITCH; x++)
				printf(" %04X", image[y][x]);
			printf("\n");
		}
	}
	return test_check(name, equal);
}

void pm4_reg_write(uint32_t offset, uint32_t value) {
	cp_ring_put(cp_type0(offset, 1));
	cp_ring_put(value);
}

void configure_solid(uint32_t gmc, uint32_t color) {
	pm4_reg_write(W218X_DST_OFFSET, SURFACE);
	pm4_reg_write(W218X_DST_PITCH, PITCH);
	pm4_reg_write(W218X_DP_GUI_MASTER_CNTL, gmc);
	pm4_reg_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	pm4_reg_write(W218X_DP_BRUSH_FRGD_CLR, color);
	pm4_reg_write(W218X_DP_MIX, DP_MIX_PATCOPY);
}

void pm4_packet_put(enum pm4_opcode opcode, const uint32_t *body, uint32_t count) {
	cp_ring_put(cp_type3(opcode, count));
	for (uint32_t i = 0; i < count; i++)
		cp_ring_put(body[i]);
}

bool paint_multi(const uint32_t *rects, uint32_t count) {
	pm4_packet_put(PM4_PAINT_MULTI, rects, count * 2);
	return cp_ring_commit(TIMEOUT_US);
}

bool engine_wait_idle(void) {
	return ati_engine_wait_idle(stopwatch_get(), TIMEOUT_US);
}

void pixels_write(uint32_t base, const uint16_t *pixels, uint32_t count) {
	for (uint32_t i = 0; i < count; i += 2)
		ati_write32(base + i * 2, pixels[i] | ((uint32_t) pixels[i + 1] << 16));
}

int main(void) {
	test_start("ATI W218x 2D engine");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!cp_microcode_is_present()) {
		test_skip("CP microcode tests", "the board firmware has no CP microcode at the known address");
		return test_finish();
	}
	cp_load_microcode();
	cp_ring_init();
	test_default_scissor();
	test_solid_fill();
	test_rop_and_scissor();
	test_lines();
	test_rop3_table();
	test_write_mask();
	test_bitblt();
	test_source_clipping();
	test_rotation();
	test_e2_arithmetic();
	test_e2_conversions();
	test_e2_formats();
	test_scaling();
	test_mono_expansion();
	test_color_host_data();
	test_mask_blit();
	test_brush();
	test_brush_none();
	test_color_brush();
	test_pen();
	test_pen_lines();
	test_source_trajectories();
	test_source_datatypes();
	test_color_compare();
	test_color_compare_8bpp();
	test_hilite();
	test_alpha_plane();
	test_alpha_plane_memory_source();
	test_engine_queue();
	test_surplus_host_data();
	test_direction_registers();
	test_surface_addresses();
	test_scale_positions();
	test_pm4_paint();
	test_pm4_bitblt();
	test_pm4_smalltext();
	test_pm4_polyscanlines();
	test_pm4_hostdata_blt();
	test_pm4_next_char();
	test_pm4_trans_bitblt();
	test_pm4_set_scissors();
	test_pm4_bitblt_multi();
	test_pm4_mono_bitblt_multi();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
