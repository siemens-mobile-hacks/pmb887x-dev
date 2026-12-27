#include <pmb887x.h>

#include "ati/common/ati.h"
#include "test.h"

#define TX_BUFFER 0x110000U
#define RX_BUFFER 0x112000U
#define BUFFER_WORDS 64U
#define BUFFER_BYTES (BUFFER_WORDS * 4)
#define TX_BUFFERS 8U
#define RX_BUFFERS 4U
#define FILL 0xA5A5A5A5U
#define PATTERN 0x9234A679U
#define BIT_CLOCK_DIVIDER 8U
#define SLOT_BITS 16U
#define SLOT_TICKS (SLOT_BITS * BIT_CLOCK_DIVIDER)
#define SAMPLE_STEP 0x00020002U
#define SETTLED_WORD 16U
#define FILL_TIMEOUT_US 40000U
#define STOPPED_US 8000U
#define RX_ENABLED (W218X_SSI_CNTL_SSI_EN | W218X_SSI_CNTL_RX_EN)
#define SLOTS(count) (((count) - 1) << W218X_SSI_CNTL_SLOTS_SHIFT)
#define TX_SLOT(slot) ((slot) << W218X_SSI_CNTL_TX_SLOT_SHIFT)
#define RX_SLOT(slot) ((slot) << W218X_SSI_CNTL_RX_SLOT_SHIFT)
#define ROUTE(route) ((route) << W218X_SSI_CNTL_ROUTE_SHIFT)
#define WORD_LENGTH(code) ((code) << W218X_SSI_CNTL_WORD_LEN_SHIFT)
#define PORT_SSI (W218X_AUDIO_ENABLE_SSI_SEL | W218X_AUDIO_ENABLE_SSI_EN)
#define PORT_ALL (PORT_SSI | W218X_AUDIO_ENABLE_I2S_EN | W218X_AUDIO_ENABLE_PORT2_EN)
#define CLOCKS_ON (W218X_AUDIO_CLK_CNTL_CLK_ON | (1U << W218X_AUDIO_CLK_CNTL_CLK0_ON_SHIFT))

struct slot_case {
	const char *name;
	uint32_t control;
	uint32_t mask;
	uint32_t shift_left;
	uint32_t shift_right;
};

struct word_case {
	const char *name;
	uint32_t control;
	uint32_t expected;
};

/* Word n is 0x8000 | 2n in its first slot and 0x4000 | (2n + 1) in the second one. */
static const struct slot_case SLOT_CASES[] = {
	{ "the receiver takes the slots of the transmitter", TX_SLOT(3) | RX_SLOT(3), 0xFFFFFFFF, 0, 0 },
	{ "a receiver one slot early sees an idle slot and the first half", TX_SLOT(3) | RX_SLOT(2), 0x0000FFFF, 0, 16 },
	{ "a receiver one slot late sees the second half and an idle slot", TX_SLOT(3) | RX_SLOT(4), 0xFFFF0000, 16, 0 },
	{ "a receiver two slots away sees idle slots", TX_SLOT(3) | RX_SLOT(5), 0, 0, 0 },
};

static const struct word_case WORD_CASES[] = {
	{ "16-bit words", WORD_LENGTH(0), 0x9234A679 },
	{ "8-bit words", WORD_LENGTH(1), 0x00340079 },
	{ "13-bit words", WORD_LENGTH(2), 0x12340679 },
	{ "14-bit words", WORD_LENGTH(3), 0x12342679 },
	{ "route 3 is a loop too", ROUTE(3), 0x9234A679 },
	{ "route 1 disconnects the receiver from the transmitter", ROUTE(1), 0 },
	{ "route 2 disconnects it too", ROUTE(2), 0 },
};

static uint32_t received[BUFFER_WORDS];

static void start_port(uint32_t control, uint32_t enable, uint32_t pattern) {
	ati_soft_reset();
	for (uint32_t i = 0; i < TX_BUFFERS * BUFFER_WORDS; i++) {
		uint32_t samples = ((0x8000 | (2 * i)) << 16) | 0x4000 | (2 * i + 1);
		ati_write32(TX_BUFFER + i * 4, pattern != 0 ? pattern : samples);
	}
	for (uint32_t i = 0; i < BUFFER_WORDS; i++)
		ati_write32(RX_BUFFER + i * 4, FILL);
	ati_mm_write(W218X_I2S_DAC_CNTL, (BIT_CLOCK_DIVIDER - 1) << W218X_I2S_DAC_CNTL_CLK0_DIV_SHIFT);
	ati_mm_write(W218X_AUDIO_CLK_CNTL, CLOCKS_ON);
	ati_mm_write(W218X_SSI_CNTL, control);
	ati_mm_write(W218X_AUDIO_ROUTE_CNTL, W218X_AUDIO_ROUTE_CNTL_ROUTE_EN);
	ati_mm_write(W218X_AUDIO_TX_BUF_SIZE, BUFFER_WORDS - 1);
	ati_mm_write(W218X_AUDIO_RX_BUF_SIZE,
		(BUFFER_WORDS - 1) | ((RX_BUFFERS - 1) << W218X_AUDIO_RX_BUF_SIZE_COUNT_SHIFT));
	ati_mm_write(W218X_AUDIO_RX_BUF_ADDR, RX_BUFFER);
	for (uint32_t i = 0; i < TX_BUFFERS; i++)
		ati_mm_write(W218X_AUDIO_TX_BUF_ADDR, TX_BUFFER + i * BUFFER_BYTES);
	ati_mm_write(W218X_AUDIO_ENABLE, enable);
}

static bool wait_buffers(uint32_t count) {
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_AUDIO_RX_LEVEL) & W218X_AUDIO_RX_LEVEL_DONE) < count) {
		if (stopwatch_elapsed_us(started) > FILL_TIMEOUT_US)
			return false;
	}
	return true;
}

static uint32_t read_buffer_ticks(void) {
	uint32_t times[2];
	for (uint32_t i = 0; i < ARRAY_SIZE(times); i++) {
		times[i] = ati_mm_read(W218X_AUDIO_RX_DONE_TIME);
		ati_mm_read(W218X_AUDIO_RX_DONE_FIFO);
	}
	return times[1] - times[0];
}

static bool receive_buffer(void) {
	bool is_filled = wait_buffers(1);
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
	for (uint32_t i = 0; i < BUFFER_WORDS; i++)
		received[i] = ati_read(RX_BUFFER + i * 4);
	printf("# received 0x%08lX 0x%08lX\n", received[SETTLED_WORD], received[SETTLED_WORD + 1]);
	test_watchdog_serve();
	return is_filled;
}

static bool is_slot_view(const struct slot_case *slot, uint32_t lead) {
	for (uint32_t i = SETTLED_WORD; i < BUFFER_WORDS; i++) {
		uint32_t word = 0x80004001 + (i - lead) * SAMPLE_STEP;
		if (received[i] != (((word << slot->shift_left) >> slot->shift_right) & slot->mask))
			return false;
	}
	return true;
}

static bool find_slot_view(const struct slot_case *slot) {
	for (uint32_t lead = 0; lead < SETTLED_WORD; lead++) {
		if (is_slot_view(slot, lead))
			return true;
	}
	return false;
}

static void test_frame_lengths(void) {
	test_category("Slots per frame");
	for (uint32_t slots = 2; slots <= 8; slots++) {
		start_port(RX_ENABLED | SLOTS(slots), PORT_SSI, 0);
		bool is_filled = wait_buffers(2);
		uint32_t ticks = read_buffer_ticks();
		test_check("two buffers fill", is_filled);
		test_eq_u32("a frame carries one word", BUFFER_WORDS * slots * SLOT_TICKS, ticks);
	}
	start_port(RX_ENABLED | SLOTS(1), PORT_SSI, 0);
	stopwatch_usleep_wd(STOPPED_US);
	test_eq_u32("a frame of one slot fills no buffer", 0, ati_mm_read(W218X_AUDIO_RX_LEVEL));
}

static void test_slots(void) {
	test_category("First slots of the word");
	for (uint32_t i = 0; i < ARRAY_SIZE(SLOT_CASES); i++) {
		start_port(RX_ENABLED | SLOTS(8) | SLOT_CASES[i].control, PORT_SSI, 0);
		bool is_filled = receive_buffer();
		test_check(SLOT_CASES[i].name, is_filled && find_slot_view(&SLOT_CASES[i]));
	}
	start_port(RX_ENABLED | SLOTS(8) | TX_SLOT(7) | RX_SLOT(7), PORT_SSI, 0);
	stopwatch_usleep_wd(STOPPED_US);
	test_eq_u32("a receiver without a second slot fills no buffer", 0, ati_mm_read(W218X_AUDIO_RX_LEVEL));
}

static void test_words(void) {
	test_category("Word lengths and routes");
	for (uint32_t i = 0; i < ARRAY_SIZE(WORD_CASES); i++) {
		start_port(RX_ENABLED | SLOTS(2) | WORD_CASES[i].control, PORT_SSI, PATTERN);
		bool is_filled = receive_buffer();
		uint32_t errors = 0;
		for (uint32_t word = SETTLED_WORD; word < BUFFER_WORDS; word++)
			errors += received[word] != WORD_CASES[i].expected;
		test_check(WORD_CASES[i].name, is_filled && errors == 0);
	}
}

static void test_enables(void) {
	test_category("Enables");
	start_port((RX_ENABLED & ~W218X_SSI_CNTL_RX_EN) | SLOTS(2), PORT_SSI, 0);
	stopwatch_usleep_wd(STOPPED_US);
	test_eq_u32("no buffer fills without RX_EN", 0, ati_mm_read(W218X_AUDIO_RX_LEVEL));
	start_port(RX_ENABLED | SLOTS(8), PORT_ALL, 0);
	test_check("two buffers fill", wait_buffers(2));
	test_eq_u32("SSI_SEL gives the queues to the SSI port", BUFFER_WORDS * 8 * SLOT_TICKS, read_buffer_ticks());
}

int main(void) {
	test_start("ATI SSI loopback");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_frame_lengths();
	test_slots();
	test_words();
	test_enables();
	ati_soft_reset();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
