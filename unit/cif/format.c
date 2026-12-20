#include <pmb887x.h>
#include <string.h>

#include "camera.h"
#include "cif.h"
#include "test.h"

#define FILL				0x5A
#define OUT_WIDTH			64
#define OUT_HEIGHT			32
#define OUT_PIXELS			(OUT_WIDTH * OUT_HEIGHT)
#define PLANE_SIZE			0x4000
#define PAD_VALUE			0xAB
#define SCALED_WIDTH		128
#define SCALED_HEIGHT		64
#define BUF_SIZE_LIMIT		1024
#define MBL_LINES			16
#define OVERRUN_SHORTFALL	8
#define MBL420_PAIR_BYTES	(OUT_WIDTH * 3)
#define MBL420_LUMA_ONLY_BYTES	((OUT_HEIGHT / 2 - 1) * MBL420_PAIR_BYTES + OUT_WIDTH * 2)
#define MBL420_ONE			(CIF_CTRL_FORMAT_MBL420 | CIF_CTRL_PLANES_ONE)

enum plane {
	PLANE_Y,
	PLANE_CB,
	PLANE_CR,
	PLANE_COUNT,
};

static uint8_t buffer[PLANE_SIZE * PLANE_COUNT] __attribute__((aligned(32)));

static const struct format_case {
	const char *name;
	uint32_t ctrl;
	uint32_t y_bytes;
	uint32_t chroma_bytes;
	uint32_t lines_per_mbl;
} FORMAT_CASES[] = {
	{ "YCBYCR422", CIF_CTRL_FORMAT_YCBYCR422 | CIF_CTRL_PLANES_ONE, OUT_PIXELS * 2, 0, 16 },
	{ "YCBYCR420", CIF_CTRL_FORMAT_YCBYCR420 | CIF_CTRL_PLANES_ONE, OUT_PIXELS * 2, 0, 16 },
	{ "MBL420", MBL420_ONE, OUT_PIXELS * 3 / 2, 0, 16 },
	{ "MBL420 luma only", MBL420_ONE | CIF_CTRL_Y_ONLY, MBL420_LUMA_ONLY_BYTES, 0, 16 },
	{ "FORMAT 3", CIF_CTRL_FORMAT_UNK3 | CIF_CTRL_PLANES_ONE, OUT_PIXELS * 3 / 2, 0, 32 },
	{ "PLANAR420", CIF_CTRL_FORMAT_PLANAR420 | CIF_CTRL_PLANES_THREE, OUT_PIXELS, OUT_PIXELS / 4, 16 },
	{ "FORMAT 5", CIF_CTRL_FORMAT_UNK5 | CIF_CTRL_PLANES_THREE, OUT_PIXELS, OUT_PIXELS / 4, 32 },
	{ "YCBCR444", CIF_CTRL_FORMAT_YCBCR444 | CIF_CTRL_PLANES_ONE, OUT_PIXELS * 4, 0, 16 },
	{ "NONE", CIF_CTRL_FORMAT_NONE | CIF_CTRL_PLANES_ONE, 0, 0, 0 },
};

static uint32_t plane_extent(enum plane plane) {
	const uint8_t *data = &buffer[plane * PLANE_SIZE];
	for (uint32_t i = PLANE_SIZE; i > 0; i--) {
		if (data[i - 1] != FILL)
			return i;
	}
	return 0;
}

static bool capture(
	const struct cif_window *window,
	const struct cif_output *output,
	uint32_t size,
	struct cif_frame_events *events
) {
	cif_configure_output(window, output);
	memset(buffer, FILL, sizeof(buffer));
	uint32_t base = (uint32_t) buffer;
	cif_set_buffers(base, base + PLANE_SIZE, base + 2 * PLANE_SIZE, size);
	CIF_ERRIRQSC = CIF_ERRIRQSC_ALL;
	return cif_run_frame(CIF_CTRL_MODE_SINGLE, events);
}

static bool capture_small(const struct cif_window *window, uint32_t ctrl, struct cif_frame_events *events) {
	struct cif_output output = { .width = OUT_WIDTH, .height = OUT_HEIGHT, .ctrl = ctrl };
	return capture(window, &output, sizeof(buffer), events);
}

static void test_formats(const struct cif_window *window) {
	test_category("Output formats");
	CIF_PAD = PAD_VALUE << CIF_PAD_VALUE_SHIFT;
	for (uint32_t i = 0; i < ARRAY_SIZE(FORMAT_CASES); i++) {
		const struct format_case *format = &FORMAT_CASES[i];
		struct cif_frame_events events;
		if (!test_check(format->name, capture_small(window, format->ctrl, &events)))
			continue;
		uint32_t y_bytes = plane_extent(PLANE_Y);
		uint32_t cb_bytes = plane_extent(PLANE_CB);
		uint32_t cr_bytes = plane_extent(PLANE_CR);
		printf("# %s: Y %lu, Cb %lu, Cr %lu bytes, %lu MBL\n", format->name, y_bytes, cb_bytes, cr_bytes,
			events.mbl_count);
		test_eq_u32("luma plane size", format->y_bytes, y_bytes);
		test_eq_u32("Cb plane size", format->chroma_bytes, cb_bytes);
		test_eq_u32("Cr plane size", format->chroma_bytes, cr_bytes);
		uint32_t mbl_count = format->lines_per_mbl ? OUT_HEIGHT / format->lines_per_mbl : 0;
		test_eq_u32("MBL rate", mbl_count, events.mbl_count);
	}
}

static void test_layouts(const struct cif_window *window) {
	test_category("Layouts");
	struct cif_frame_events events;
	capture_small(window, CIF_CTRL_FORMAT_YCBYCR420 | CIF_CTRL_PLANES_ONE, &events);
	bool is_even_chroma_zero = true;
	for (uint32_t line = 0; line < OUT_HEIGHT; line += 2) {
		const uint8_t *data = &buffer[line * OUT_WIDTH * 2];
		for (uint32_t i = 1; i < OUT_WIDTH * 2; i += 2)
			is_even_chroma_zero = is_even_chroma_zero && data[i] == 0;
	}
	test_check("YCBYCR420 writes zero chroma on even lines", is_even_chroma_zero);

	capture_small(window, MBL420_ONE | CIF_CTRL_Y_ONLY, &events);
	bool is_chroma_skipped = true;
	for (uint32_t pair = 0; pair < OUT_HEIGHT / 2; pair++) {
		const uint8_t *chroma = &buffer[pair * MBL420_PAIR_BYTES + OUT_WIDTH * 2];
		for (uint32_t i = 0; i < OUT_WIDTH; i++)
			is_chroma_skipped = is_chroma_skipped && chroma[i] == FILL;
	}
	test_check("Y_ONLY keeps the MBL420 line-pair stride and skips the chroma bytes", is_chroma_skipped);

	capture_small(window, CIF_CTRL_FORMAT_YCBCR444 | CIF_CTRL_PLANES_ONE, &events);
	bool is_padded = true;
	for (uint32_t i = 3; i < OUT_PIXELS * 4; i += 4)
		is_padded = is_padded && buffer[i] == PAD_VALUE;
	test_check("YCBCR444 writes PAD as the fourth byte", is_padded);
	CIF_PAD = 0;
}

static void test_geometry(const struct cif_window *window) {
	test_category("Geometry");
	struct cif_frame_events events;
	struct cif_output scaled = { .width = SCALED_WIDTH, .height = SCALED_HEIGHT, .ctrl = MBL420_ONE };
	capture(window, &scaled, sizeof(buffer), &events);
	uint32_t scaled_bytes = SCALED_WIDTH * SCALED_HEIGHT * 3 / 2;
	test_eq_u32("the scaler output size sets the frame size", scaled_bytes, plane_extent(PLANE_Y));

	struct cif_output full = { .width = CIF_FRAME_WIDTH, .height = CIF_FRAME_HEIGHT, .ctrl = MBL420_ONE };
	capture(window, &full, BUF_SIZE_LIMIT, &events);
	test_eq_u32("writes stop at BUF_SIZE", BUF_SIZE_LIMIT, plane_extent(PLANE_Y));

	struct cif_output unwindowed = { .width = CIF_FRAME_WIDTH, .height = CIF_FRAME_HEIGHT, .ctrl = MBL420_ONE };
	cif_configure_output(window, &unwindowed);
	CIF_CTRL &= ~CIF_CTRL_WIN_EN;
	cif_run_frame(CIF_CTRL_MODE_SINGLE, &events);
	uint32_t sensor_height = window->height + 2 * window->y;
	uint32_t unwindowed_lines = sensor_height * CIF_FRAME_HEIGHT / window->height;
	test_eq_u32("WIN_EN = 0 scales the whole sensor frame", unwindowed_lines / MBL_LINES, events.mbl_count);
}

static void test_overrun(const struct cif_window *window) {
	test_category("Overrun");
	struct cif_frame_events events;
	struct cif_output full = { .width = CIF_FRAME_WIDTH, .height = CIF_FRAME_HEIGHT, .ctrl = MBL420_ONE };
	capture(window, &full, BUF_SIZE_LIMIT, &events);
	test_eq_u32("a matching OUT_WIDTH raises no OVERRUN", 0, CIF_ERRIRQSS & CIF_ERRIRQSS_OVERRUN);

	CIF_OUT_WIDTH0 = CIF_FRAME_WIDTH - OVERRUN_SHORTFALL;
	CIF_OUT_WIDTH1 = CIF_FRAME_WIDTH - OVERRUN_SHORTFALL;
	CIF_ERRIRQSC = CIF_ERRIRQSC_ALL;
	cif_run_frame(CIF_CTRL_MODE_SINGLE, &events);
	uint32_t overrun = CIF_ERRIRQSS & CIF_ERRIRQSS_OVERRUN;
	test_eq_u32("OUT_WIDTH below the scaled width raises OVERRUN", CIF_ERRIRQSS_OVERRUN, overrun);
	test_eq_u32("an unmasked OVERRUN raises ERR", CIF_RIS_ERR, events.ris & CIF_RIS_ERR);
	CIF_ERRIRQSC = CIF_ERRIRQSC_ALL;
}

int main(void) {
	test_start("CIF format test");
	test_category("Sensor");
	const struct camera_sensor *sensor = cif_camera_open();
	if (sensor == NULL)
		return test_finish();

	struct cif_window window;
	cif_camera_get_window(sensor, &window);
	test_formats(&window);
	test_layouts(&window);
	test_geometry(&window);
	test_overrun(&window);
	return test_finish();
}
