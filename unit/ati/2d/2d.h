#pragma once

#include <pmb887x.h>
#include <stdbool.h>
#include <stdint.h>

#include "ati/common/2d-engine.h"
#include "ati/common/ati.h"
#include "ati/common/cp.h"

#define SURFACE 0x110000U
#define SOURCE 0x112000U
#define PITCH 32U
#define ROWS 8U
#define TIMEOUT_US 20000U
#define BRUSH_FRGD 0xF00FU
#define BRUSH_BKGD 0x0AA0U
#define BRUSH_UNTOUCHED 0x1111U

extern uint16_t image[ROWS][PITCH];
extern uint16_t expected[ROWS][PITCH];

void surface_write(uint32_t base, uint16_t (*pixels)[PITCH]);
void surface_read(uint32_t base, uint16_t (*pixels)[PITCH]);
void gradient_source_write(uint16_t (*source)[PITCH]);
void surface_fill(uint32_t base, uint16_t value);
void expect_rect(uint32_t x0, uint32_t y0, uint32_t width, uint32_t height, uint16_t value);
bool surface_is_expected(void);
bool surface_check(const char *name);
void pm4_reg_write(uint32_t offset, uint32_t value);
void configure_solid(uint32_t gmc, uint32_t color);
void pm4_packet_put(enum pm4_opcode opcode, const uint32_t *body, uint32_t count);
bool paint_multi(const uint32_t *rects, uint32_t count);
bool engine_wait_idle(void);
void pixels_write(uint32_t base, const uint16_t *pixels, uint32_t count);

void test_default_scissor(void);
void test_solid_fill(void);
void test_rop_and_scissor(void);
void test_lines(void);
void test_rop3_table(void);
void test_write_mask(void);
void test_brush_none(void);
void test_color_brush(void);
void test_color_compare_8bpp(void);
void test_hilite(void);
void test_pen(void);
void test_pen_lines(void);
void test_source_trajectories(void);
void test_source_datatypes(void);
void test_color_compare(void);
void test_brush(void);
void test_pm4_trans_bitblt(void);
void test_bitblt(void);
void test_source_clipping(void);
void test_rotation(void);
void test_mono_expansion(void);
void test_color_host_data(void);
void test_mask_blit(void);
void test_e2_arithmetic(void);
void test_e2_conversions(void);
void test_e2_formats(void);
void test_scaling(void);
void test_engine_queue(void);
void test_surplus_host_data(void);
void test_direction_registers(void);
void test_surface_addresses(void);
void test_scale_positions(void);
void test_alpha_plane(void);
void test_alpha_plane_memory_source(void);
void test_pm4_next_char(void);
void test_pm4_hostdata_blt(void);
void test_pm4_set_scissors(void);
void test_pm4_paint(void);
void test_pm4_bitblt(void);
void test_pm4_smalltext(void);
void test_pm4_polyscanlines(void);
void test_pm4_bitblt_multi(void);
void test_pm4_mono_bitblt_multi(void);
