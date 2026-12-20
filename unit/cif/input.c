#include <pmb887x.h>
#include <string.h>

#include "camera.h"
#include "cif.h"
#include "test.h"

#define FILL				0x5A
#define BARS				8
#define BAR_WIDTH			(CIF_FRAME_WIDTH / BARS)
#define BAR_FIRST_PAIR		20
#define BAR_LAST_PAIR		100
#define PAIR_BYTES			(CIF_FRAME_WIDTH * 3)
#define MBL420_BLOCK_PIXELS	16
#define SETTLE_FRAMES		8
#define NO_FRAME_WAIT_US	250000
#define SAME_TOLERANCE		6
#define SWAP_TOLERANCE		12
#define CHANGED_MIN_DELTA	40
#define FILTER_MIN_DELTA	16
#define FILTER_CENTRE_TOLERANCE	3
#define INPUT_CONFIG_ORDER_3	(3 << CIF_INPUT_CONFIG_ORDER_SHIFT)
#define INPUT_CONFIG_MODE_3		(3 << CIF_INPUT_CONFIG_MODE_SHIFT)

struct bar_color {
	uint32_t y;
	uint32_t cb;
	uint32_t cr;
};

static uint8_t frame[CIF_FRAME_SIZE] __attribute__((aligned(32)));

static const struct camera_sensor_sync FIRMWARE_SYNC = { 0 };

static bool capture(uint32_t frames, struct cif_frame_events *events) {
	cif_set_frame_buffer(frame);
	bool is_captured = true;
	for (uint32_t i = 0; is_captured && i < frames; i++) {
		memset(frame, FILL, sizeof(frame));
		is_captured = cif_run_frame(CIF_CTRL_MODE_SINGLE, events);
	}
	return is_captured;
}

/* MBL420: per line pair the even luma line, then per 16 pixels 16 odd-line luma, 8 Cb and 8 Cr bytes. */
static uint8_t mbl420_chroma(const uint8_t *pair, uint32_t x, uint32_t plane) {
	const uint8_t *block = &pair[CIF_FRAME_WIDTH + (x / MBL420_BLOCK_PIXELS) * MBL420_BLOCK_PIXELS * 2];
	return block[MBL420_BLOCK_PIXELS + plane * MBL420_BLOCK_PIXELS / 2 + (x % MBL420_BLOCK_PIXELS) / 2];
}

static void measure_bars(struct bar_color *bars) {
	for (uint32_t bar = 0; bar < BARS; bar++) {
		struct bar_color sum = { 0, 0, 0 };
		uint32_t count = 0;
		for (uint32_t pair = BAR_FIRST_PAIR; pair < BAR_LAST_PAIR; pair++) {
			const uint8_t *data = &frame[pair * PAIR_BYTES];
			for (uint32_t x = bar * BAR_WIDTH + BAR_WIDTH / 4; x < bar * BAR_WIDTH + BAR_WIDTH * 3 / 4; x += 2) {
				sum.y += data[x];
				sum.cb += mbl420_chroma(data, x, 0);
				sum.cr += mbl420_chroma(data, x, 1);
				count++;
			}
		}
		bars[bar] = (struct bar_color) { sum.y / count, sum.cb / count, sum.cr / count };
	}
}

static void print_bars(const char *name, const struct bar_color *bars) {
	printf("# %s bars (Y/Cb/Cr):", name);
	for (uint32_t bar = 0; bar < BARS; bar++)
		printf(" %lu/%lu/%lu", bars[bar].y, bars[bar].cb, bars[bar].cr);
	printf("\n");
}

static bool is_near(uint32_t expected, uint32_t actual, uint32_t tolerance) {
	return test_u32_in_interval(actual, expected > tolerance ? expected - tolerance : 0, expected + tolerance);
}

static bool capture_bars(const char *name, struct bar_color *bars) {
	struct cif_frame_events events;
	if (!capture(SETTLE_FRAMES, &events))
		return false;
	measure_bars(bars);
	print_bars(name, bars);
	return true;
}

static bool bars_match(const struct bar_color *expected, const struct bar_color *actual, uint32_t tolerance) {
	bool is_match = true;
	for (uint32_t bar = 0; bar < BARS; bar++) {
		is_match = (
			is_match &&
			is_near(expected[bar].y, actual[bar].y, tolerance) &&
			is_near(expected[bar].cb, actual[bar].cb, tolerance) &&
			is_near(expected[bar].cr, actual[bar].cr, tolerance)
		);
	}
	return is_match;
}

static bool bars_differ(const struct bar_color *expected, const struct bar_color *actual) {
	for (uint32_t bar = 0; bar < BARS; bar++) {
		if (!is_near(expected[bar].y, actual[bar].y, CHANGED_MIN_DELTA))
			return true;
	}
	return false;
}

static void test_order(const struct bar_color *reference) {
	test_category("Byte order");
	uint32_t input = CIF_INPUT_CONFIG;
	struct bar_color bars[BARS];

	CIF_INPUT_CONFIG = (input & ~CIF_INPUT_CONFIG_ORDER) | CIF_INPUT_CONFIG_ORDER_YCRYCB;
	if (test_check("YCRYCB capture", capture_bars("YCRYCB", bars))) {
		bool is_swapped = true;
		for (uint32_t bar = 0; bar < BARS; bar++) {
			is_swapped = (
				is_swapped &&
				is_near(reference[bar].y, bars[bar].y, SAME_TOLERANCE) &&
				is_near(reference[bar].cr, bars[bar].cb, SAME_TOLERANCE) &&
				is_near(reference[bar].cb, bars[bar].cr, SAME_TOLERANCE)
			);
		}
		test_check("ORDER YCRYCB swaps Cb and Cr", is_swapped);
	}

	struct bar_color shifted[BARS];
	CIF_INPUT_CONFIG = (input & ~CIF_INPUT_CONFIG_ORDER) | CIF_INPUT_CONFIG_ORDER_CBYCRY;
	if (test_check("CBYCRY capture", capture_bars("CBYCRY", shifted))) {
		bool is_shifted = true;
		for (uint32_t bar = 0; bar < BARS; bar++) {
			is_shifted = (
				is_shifted &&
				is_near(reference[bar].y, shifted[bar].cb, SWAP_TOLERANCE) &&
				is_near(reference[bar].y, shifted[bar].cr, SWAP_TOLERANCE)
			);
		}
		test_check("ORDER CBYCRY takes luma from the chroma byte positions", is_shifted);
	}

	CIF_INPUT_CONFIG = input | INPUT_CONFIG_ORDER_3;
	if (test_check("ORDER 3 capture", capture_bars("ORDER 3", bars)))
		test_check("ORDER 3 behaves as YCBYCR", bars_match(reference, bars, SAME_TOLERANCE));

	CIF_INPUT_CONFIG = input | CIF_INPUT_CONFIG_CBCR_FIRST;
	if (test_check("CBCR_FIRST capture", capture_bars("CBCR_FIRST", bars)))
		test_check("CBCR_FIRST shifts the byte phase like CBYCRY", bars_match(shifted, bars, SWAP_TOLERANCE));
	CIF_INPUT_CONFIG = input;
}

static void test_chroma_filter(void) {
	test_category("Chroma filter");
	uint32_t input = CIF_INPUT_CONFIG;
	static uint8_t plain[CIF_FRAME_WIDTH / 2];
	struct cif_frame_events events;
	CIF_INPUT_CONFIG = input & ~CIF_INPUT_CONFIG_CHROMA_FLT;
	capture(SETTLE_FRAMES, &events);
	for (uint32_t x = 0; x < CIF_FRAME_WIDTH; x += 2)
		plain[x / 2] = mbl420_chroma(&frame[BAR_FIRST_PAIR * PAIR_BYTES], x, 0);
	CIF_INPUT_CONFIG = input | CIF_INPUT_CONFIG_CHROMA_FLT;
	capture(SETTLE_FRAMES, &events);
	CIF_INPUT_CONFIG = input;

	uint32_t largest_delta = 0;
	bool is_centre_kept = true;
	for (uint32_t x = 0; x < CIF_FRAME_WIDTH; x += 2) {
		uint32_t filtered = mbl420_chroma(&frame[BAR_FIRST_PAIR * PAIR_BYTES], x, 0);
		uint32_t delta = filtered > plain[x / 2] ? filtered - plain[x / 2] : plain[x / 2] - filtered;
		largest_delta = MAX(largest_delta, delta);
		if (x % BAR_WIDTH == BAR_WIDTH / 2)
			is_centre_kept = is_centre_kept && delta <= FILTER_CENTRE_TOLERANCE;
	}
	printf("# largest Cb change %lu\n", largest_delta);
	test_check("CHROMA_FLT changes chroma at the bar edges", largest_delta >= FILTER_MIN_DELTA);
	test_check("CHROMA_FLT keeps chroma inside the bars", is_centre_kept);
}

static void test_sync(const struct camera_sensor *sensor, const struct bar_color *reference) {
	test_category("Sync polarity");
	uint32_t input = CIF_INPUT_CONFIG;
	struct camera_sensor_sync sync = FIRMWARE_SYNC;
	struct bar_color bars[BARS];
	struct cif_frame_events events;

	sync.is_href_low = true;
	sensor->set_sync(&sync);
	CIF_INPUT_CONFIG = (input & ~CIF_INPUT_CONFIG_HREF_POL) | CIF_INPUT_CONFIG_HREF_POL_LOW;
	if (test_check("HREF low capture", capture_bars("HREF low", bars)))
		test_check("HREF_POL LOW takes a low HREF", bars_match(reference, bars, SAME_TOLERANCE));
	CIF_INPUT_CONFIG = input;
	if (test_check("HREF mismatch capture", capture_bars("HREF mismatch", bars)))
		test_check("HREF_POL HIGH misreads a low HREF", bars_differ(reference, bars));

	sync = FIRMWARE_SYNC;
	sync.is_vsync_high = true;
	sensor->set_sync(&sync);
	cif_set_frame_buffer(frame);
	cif_start(CIF_CTRL_MODE_SINGLE);
	bool is_framed = cif_wait_raw_status(CIF_RIS_FRAME, NO_FRAME_WAIT_US);
	test_check("VSYNC_POL LOW gets no frame from a high VSYNC", !is_framed);
	cif_stop();
	CIF_INPUT_CONFIG = (input & ~CIF_INPUT_CONFIG_VSYNC_POL) | CIF_INPUT_CONFIG_VSYNC_POL_HIGH;
	test_check("VSYNC_POL HIGH takes a high VSYNC", capture(1, &events));
	CIF_INPUT_CONFIG = input;

	test_category("Sync sampling");
	sync = FIRMWARE_SYNC;
	sync.is_hsync = true;
	sync.is_pclk_gated = true;
	sensor->set_sync(&sync);
	CIF_INPUT_CONFIG = input & ~CIF_INPUT_CONFIG_SYNC_PCLK;
	test_check("SYNC_PCLK = 0 captures with PCLK gated in blanking", capture(1, &events));
	CIF_INPUT_CONFIG = input | CIF_INPUT_CONFIG_SYNC_PCLK;
	cif_set_frame_buffer(frame);
	cif_start(CIF_CTRL_MODE_SINGLE);
	cif_wait_raw_status(CIF_RIS_FRAME, NO_FRAME_WAIT_US);
	test_eq_u32("SYNC_PCLK = 1 sees no line with PCLK gated in blanking", 1, CIF_STAT & CIF_STAT_LINE);
	cif_stop();
	CIF_INPUT_CONFIG = input;
	sensor->set_sync(&FIRMWARE_SYNC);
}

static void test_mode(void) {
	test_category("Input mode");
	uint32_t input = CIF_INPUT_CONFIG;
	struct cif_frame_events events;
	CIF_INPUT_CONFIG = input | INPUT_CONFIG_MODE_3;
	test_check("MODE 3 still raises FRAME", capture(1, &events));
	test_eq_u32("MODE 3 raises no MBL", 0, events.mbl_count);
	uint32_t written = 0;
	for (uint32_t i = 0; i < sizeof(frame); i++)
		written += frame[i] != FILL;
	test_eq_u32("MODE 3 writes nothing", 0, written);

	CIF_INPUT_CONFIG = input & ~CIF_INPUT_CONFIG_MODE;
	capture(1, &events);
	test_eq_u32("MODE 0 raises no MBL", 0, events.mbl_count);
	test_eq_u32("MODE 0 counts no lines", 1, CIF_STAT & CIF_STAT_LINE);
	CIF_INPUT_CONFIG = input;
	CIF_ERRIRQSC = CIF_ERRIRQSC_ALL;
}

int main(void) {
	test_start("CIF input test");
	test_category("Sensor");
	const struct camera_sensor *sensor = cif_camera_open();
	if (sensor == NULL)
		return test_finish();
	if (!test_check("sensor shows its test pattern", sensor->set_test_pattern(true)))
		return test_finish();

	struct bar_color reference[BARS];
	if (!test_check("reference capture", capture_bars("reference", reference)))
		return test_finish();
	test_order(reference);
	test_chroma_filter();
	test_sync(sensor, reference);
	test_mode();
	return test_finish();
}
