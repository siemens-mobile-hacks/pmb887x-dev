#include <pmb887x.h>
#include <stdlib.h>

#include "ati/common/ati.h"
#include "test.h"

#define TX_BUFFER 0x110000U
#define RX_BUFFER 0x112000U
#define BUFFER_WORDS 64U
#define BUFFER_BYTES (BUFFER_WORDS * 4)
#define TX_BUFFERS 8U
#define RX_BUFFERS 6U
#define FILL 0xA5A5A5A5U
#define CLOCKS_ON ( \
	W218X_AUDIO_CLK_CNTL_UNK3 | W218X_AUDIO_CLK_CNTL_CLK_ON | W218X_AUDIO_CLK_CNTL_UNK7 | \
	W218X_AUDIO_CLK_CNTL_CLK0_ON | (1U << W218X_AUDIO_CLK_CNTL_UNK10_SHIFT) | W218X_AUDIO_CLK_CNTL_UNK15 | \
	W218X_AUDIO_CLK_CNTL_UNK16 | (1U << W218X_AUDIO_CLK_CNTL_RX_DIV_SEL_SHIFT) | W218X_AUDIO_CLK_CNTL_CLK1_ON | \
	W218X_AUDIO_CLK_CNTL_CLK2_ON)
#define ROUTE_ALL ( \
	W218X_AUDIO_ROUTE_CNTL_ROUTE0 | W218X_AUDIO_ROUTE_CNTL_ROUTE4 | W218X_AUDIO_ROUTE_CNTL_ROUTE6 | \
	W218X_AUDIO_ROUTE_CNTL_ROUTE_EN)
#define TX_FORMAT (W218X_I2S_FORMAT_UNK16 | TX_MODE_DELAYED)
#define TX_MODE_DELAYED (1U << W218X_I2S_FORMAT_MODE_SHIFT)
#define TX_CLOCK (W218X_I2S_CLOCK_DIV_EN | (1U << W218X_I2S_CLOCK_DIV_SHIFT))
#define RX_FORMAT (1U << W218X_PORT2_FORMAT_MODE_SHIFT)
#define RX_CLOCK (1U << W218X_PORT2_CLOCK_DIV_SHIFT)
#define WORD_32_SLOT_32(port) ((4U << W218X_##port##_WORD_LEN_SHIFT) | (1U << W218X_##port##_SLOT_WIDTH_SHIFT))
#define FAST_DIVIDER 8U
#define SLOW_DIVIDER 16U
#define FIFO_DIVIDER 64U
#define RX_DIVIDER 4U
#define TX_FIFO_WORDS 16U
#define REWRITTEN 0x11112222U
#define PATTERN 0x9234A679U
#define LEADING_WORDS 8U
#define SETTLED_WORD 16U
#define FRAME_BITS 32U
#define TRANSFER_TIMEOUT_US 60000U
#define STOPPED_US 6000U
#define MUTE_DELAY_US 1000U
#define MUTE_WORD (2 * BUFFER_WORDS)
#define SHIFT_CHECK_WORDS 40U
#define SAMPLE_STEP 0x00020002U
#define CHANNEL_MASK 0xC000C000U
#define CHANNEL_BITS 0x80004000U
#define LIMIT_DIVIDER 4U
#define LIMIT_WINDOW_TICKS 40960U
/* Measured: 4 memory accesses come before the interval limits them, and one more can fall on the end of the window. */
#define LIMIT_EXTRA_ACCESSES 5U
#define STATUS_TX_EVENTS ( \
	W218X_AUDIO_STATUS_TX_DONE | W218X_AUDIO_STATUS_TX_UNDERRUN | W218X_AUDIO_STATUS_TX_STARTED)
#define STATUS_EVENTS (STATUS_TX_EVENTS | W218X_AUDIO_STATUS_RX_DONE | W218X_AUDIO_STATUS_RX_OVERRUN)
#define STATUS_BUFFER_EVENTS ( \
	W218X_AUDIO_STATUS_RX_DONE | W218X_AUDIO_STATUS_TX_DONE | W218X_AUDIO_STATUS_TX_STARTED)
#define STATUS_STOPPED (W218X_AUDIO_STATUS_RX_STOPPED | W218X_AUDIO_STATUS_TX_STOPPED)
#define AUDIO_CLOCK_PLL_32_I2S 3U
#define PLL_BASE_FB_DIV 316U
#define PLL_CNTL ( \
	(1U << W218X_PLL_32_I2S_CNTL_PCP_SHIFT) | (2U << W218X_PLL_32_I2S_CNTL_PDC_SHIFT) | \
	(4U << W218X_PLL_32_I2S_CNTL_PVG_SHIFT))
#define PLL_STEP_US 1000U
#define STATUS_EARLY_US 500U
#define STATUS_FULL_US 14000U
#define PLL_TOLERANCE_TICKS 4U

enum port_source {
	SOURCE_HOST,
	SOURCE_CHIP,
	SOURCE_TRANSMITTER,
	SOURCE_TRANSMITTER_DATA,
};

struct word_length {
	uint32_t code;
	uint32_t bits;
	uint32_t sent[2];
	uint32_t received;
};

struct stream {
	uint32_t clock_control;
	uint32_t tx_divider;
	uint32_t rx_divider;
	uint32_t rx_route;
	uint32_t tx_format;
	uint32_t tx_clock;
	uint32_t rx_format;
	uint32_t rx_clock;
	uint32_t pattern;
};

struct option_case {
	const char *name;
	uint32_t tx_format;
	uint32_t tx_clock;
	uint32_t rx_format;
	uint32_t rx_clock;
	uint32_t rx_route;
	uint32_t port_flags;
	uint32_t expected[3];
};

struct mute_case {
	const char *name;
	uint32_t from;
	uint32_t to;
	bool is_muted;
	bool is_next_buffer;
};

struct clock_case {
	const char *name;
	uint32_t clock_control;
	bool has_source_clock;
	uint32_t divider;
};

/* The words that a 32-bit receiver sees for each transmit length, and that each receive length keeps of a 32-bit
 * transmitter; PATTERN = 1001 0010 0011 0100 1010 0110 0111 1001. */
static const struct word_length WORD_LENGTHS[] = {
	{ 0, 16, { 0x92340000, 0xA6790000 }, 0x92349234 },
	{ 1, 18, { 0x299E4000, 0x299E4000 }, 0x000248D2 },
	{ 2, 20, { 0x4A679000, 0x4A679000 }, 0x0009234A },
	{ 3, 24, { 0x34A67900, 0x34A67900 }, 0x009234A6 },
	{ 4, 32, { 0x9234A679, 0x9234A679 }, 0x9234A679 },
	{ 5, 8, { 0x34000000, 0x79000000 }, 0x00000092 },
	{ 6, 13, { 0x91A00000, 0x33C80000 }, 0x00001246 },
	{ 7, 14, { 0x48D00000, 0x99E40000 }, 0x0000248D },
};

static const struct stream DEFAULT_STREAM = {
	.clock_control = CLOCKS_ON,
	.tx_divider = FAST_DIVIDER,
	.rx_divider = RX_DIVIDER,
	.rx_route = W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK | (SOURCE_TRANSMITTER << W218X_AUDIO_PORT2_ROUTE_SRC_SEL_SHIFT),
	.tx_format = TX_FORMAT,
	.tx_clock = TX_CLOCK,
	.rx_format = RX_FORMAT,
	.rx_clock = RX_CLOCK,
};

/* Sample n is 0x8000 | n in the left channel and 0x4000 | n in the right one. */
static const struct option_case OPTION_CASES[] = {
	{ .name = "the samples arrive in order", .expected = { 0x80004001, 0x80024003, 0x80044005 } },
	{ .name = "transmit MODE 0 is one bit clock early", .tx_format = TX_MODE_DELAYED,
		.expected = { 0x00000001, 0x00008003, 0x00048007 } },
	{ .name = "receive MODE 0 takes the bit before", .rx_format = RX_FORMAT,
		.expected = { 0x40002000, 0xC0012001, 0xC0022002 } },
	{ .name = "transmit MONO sends every sample twice", .tx_format = W218X_I2S_FORMAT_MONO,
		.expected = { 0x80008000, 0x40014001, 0x80028002 } },
	{ .name = "transmit SWAP_BYTES", .tx_clock = W218X_I2S_CLOCK_SWAP_BYTES,
		.expected = { 0x00800140, 0x02800340, 0x04800540 } },
	{ .name = "transmit SWAP_CHANNELS", .tx_clock = W218X_I2S_CLOCK_SWAP_CHANNELS,
		.expected = { 0x40018000, 0x40038002, 0x40058004 } },
	{ .name = "receive SWAP_BYTES", .rx_clock = W218X_PORT2_CLOCK_SWAP_BYTES,
		.expected = { 0x00800140, 0x02800340, 0x04800540 } },
	{ .name = "receive SWAP_CHANNELS", .rx_clock = W218X_PORT2_CLOCK_SWAP_CHANNELS,
		.expected = { 0x40018000, 0x40038002, 0x40058004 } },
	{ .name = "route FMT30 exchanges the channels of the word select", .rx_route = W218X_AUDIO_PORT2_ROUTE_FMT30,
		.expected = { 0x00008000, 0x40018002, 0x40038004 } },
	{ .name = "route FMT29 inverts the data", .rx_route = W218X_AUDIO_PORT2_ROUTE_FMT29,
		.expected = { 0x7FFFBFFE, 0x7FFDBFFC, 0x7FFBBFFA } },
	{ .name = "route FMT31 has no effect on the clock of the transmitter", .rx_route = W218X_AUDIO_PORT2_ROUTE_FMT31,
		.expected = { 0x80004001, 0x80024003, 0x80044005 } },
	{ .name = "the samples arrive in order on the own clock", .rx_route = W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK,
		.expected = { 0x80004001, 0x80024003, 0x80044005 } },
	{ .name = "route FMT31 on the own clock moves half a frame and one bit clock",
		.rx_route = W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK | W218X_AUDIO_PORT2_ROUTE_FMT31,
		.expected = { 0x2000C001, 0x2001C002, 0x2002C003 } },
	{ .name = "PORT2_FLAGS bit 0 on the own clock does the same", .rx_route = W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK,
		.port_flags = 1U << W218X_AUDIO_PORT_FLAGS_PORT2_FLAGS_SHIFT,
		.expected = { 0x2000C001, 0x2001C002, 0x2002C003 } },
	{ .name = "PORT2_FLAGS bit 1 on the own clock exchanges the channels",
		.rx_route = W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK,
		.port_flags = 2U << W218X_AUDIO_PORT_FLAGS_PORT2_FLAGS_SHIFT,
		.expected = { 0x40018002, 0x40038004, 0x40058006 } },
};

static const struct mute_case MUTE_CASES[] = {
	{ "ON silences the running stream at once",
		W218X_I2S_FORMAT_MUTE_OFF, W218X_I2S_FORMAT_MUTE_ON, true, false },
	{ "ON_NEXT_BUFFER silences it from the next buffer",
		W218X_I2S_FORMAT_MUTE_OFF, W218X_I2S_FORMAT_MUTE_ON_NEXT_BUFFER, true, true },
	{ "OFF lets a silent stream through at once",
		W218X_I2S_FORMAT_MUTE_ON, W218X_I2S_FORMAT_MUTE_OFF, false, false },
	{ "OFF_NEXT_BUFFER lets it through from the next buffer",
		W218X_I2S_FORMAT_MUTE_ON, W218X_I2S_FORMAT_MUTE_OFF_NEXT_BUFFER, false, true },
};

static const struct clock_case CLOCK_CASES[] = {
	{ "RX_DIV_SEL 0: CLK1_DIV", (CLOCKS_ON & ~W218X_AUDIO_CLK_CNTL_RX_DIV_SEL), false, RX_DIVIDER },
	{ "RX_DIV_SEL 1: CLK0_DIV", CLOCKS_ON, false, FAST_DIVIDER },
	{ "RX_DIV_SEL 2: CLK0_DIV",
		(CLOCKS_ON & ~W218X_AUDIO_CLK_CNTL_RX_DIV_SEL) | (2U << W218X_AUDIO_CLK_CNTL_RX_DIV_SEL_SHIFT), false,
		FAST_DIVIDER },
	{ "RX_DIV_SEL 3: CLK1_DIV", CLOCKS_ON | W218X_AUDIO_CLK_CNTL_RX_DIV_SEL, false, RX_DIVIDER },
	{ "RX_DIV_SEL 0 on the clock of the transmitter: CLK0_DIV", (CLOCKS_ON & ~W218X_AUDIO_CLK_CNTL_RX_DIV_SEL), true,
		FAST_DIVIDER },
	{ "no CLK_ON: no receive clock", CLOCKS_ON & ~W218X_AUDIO_CLK_CNTL_CLK_ON, false, 0 },
	{ "no CLK1_ON: no receive clock", CLOCKS_ON & ~W218X_AUDIO_CLK_CNTL_CLK1_ON, false, 0 },
	{ "no CLK1_ON: the clock of the transmitter still works", CLOCKS_ON & ~W218X_AUDIO_CLK_CNTL_CLK1_ON, true,
		FAST_DIVIDER },
	{ "no CLK0_ON: no transmit clock", CLOCKS_ON & ~W218X_AUDIO_CLK_CNTL_CLK0_ON, true, 0 },
	{ "no CLK0_ON: the receive clock still works", CLOCKS_ON & ~W218X_AUDIO_CLK_CNTL_CLK0_ON, false, FAST_DIVIDER },
};

struct limit_case {
	const char *name;
	uint32_t interval0;
	uint32_t interval1;
	uint32_t burst;
	uint32_t words;
};

struct pll_case {
	const char *name;
	uint32_t fb_div;
	uint32_t ref_div;
	uint32_t control;
	bool has_clock;
};

static const struct limit_case LIMIT_CASES[] = {
	{ "one word per 512 ticks", 512, 0, 0, LIMIT_WINDOW_TICKS / 512 },
	{ "one word per 1023 ticks", 1023, 0, 0, LIMIT_WINDOW_TICKS / 1023 },
	{ "BURST 1: two words per 1023 ticks", 1023, 0, 1, 2 * LIMIT_WINDOW_TICKS / 1023 },
	{ "BURST 2: four words per 1023 ticks", 1023, 0, 2, 4 * LIMIT_WINDOW_TICKS / 1023 },
	{ "INTERVAL1 limits alone", 0, 512, 0, LIMIT_WINDOW_TICKS / 512 },
	{ "the longer interval wins", 256, 512, 0, LIMIT_WINDOW_TICKS / 512 },
	{ "the longer interval wins in the other field", 512, 256, 0, LIMIT_WINDOW_TICKS / 512 },
};

static const struct pll_case PLL_CASES[] = {
	{ "FB_DIV 316 gives the rate of TIMER_COUNT", PLL_BASE_FB_DIV, 0, PLL_CNTL, true },
	{ "FB_DIV 400", 400, 0, PLL_CNTL, true },
	{ "FB_DIV 1023", 1023, 0, PLL_CNTL, true },
	{ "FB_DIV 800, REF_DIV 1", 800, 1, PLL_CNTL, true },
	{ "FB_DIV 316, REF_DIV 2", PLL_BASE_FB_DIV, 2, PLL_CNTL, true },
	{ "PWDN stops the clock", PLL_BASE_FB_DIV, 0, PLL_CNTL | W218X_PLL_32_I2S_CNTL_PWDN, false },
	{ "RESET stops the clock", PLL_BASE_FB_DIV, 0, PLL_CNTL | W218X_PLL_32_I2S_CNTL_RESET, false },
	{ "bit 8 of the control register stops the clock", PLL_BASE_FB_DIV, 0,
		PLL_CNTL | (1U << W218X_PLL_32_I2S_CNTL_UNK8_SHIFT), false },
};

static uint32_t received[RX_BUFFERS * BUFFER_WORDS];

static void write_tx_buffers(uint32_t pattern) {
	for (uint32_t i = 0; i < TX_BUFFERS * BUFFER_WORDS; i++) {
		uint32_t samples = ((0x8000 | (2 * i)) << 16) | 0x4000 | (2 * i + 1);
		ati_write32(TX_BUFFER + i * 4, pattern != 0 ? pattern : samples);
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(received); i++)
		ati_write32(RX_BUFFER + i * 4, FILL);
	test_watchdog_serve();
}

static void configure_stream(const struct stream *stream) {
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_AUDIO);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_AUDIO, 0);
	write_tx_buffers(stream->pattern);
	ati_mm_write(W218X_I2S_DAC_CNTL, ((stream->tx_divider - 1) << W218X_I2S_DAC_CNTL_CLK0_DIV_SHIFT) |
		((stream->rx_divider - 1) << W218X_I2S_DAC_CNTL_CLK1_DIV_SHIFT));
	ati_mm_write(W218X_AUDIO_CLK_CNTL, stream->clock_control);
	ati_mm_write(W218X_AUDIO_PORT0_ROUTE,
		W218X_AUDIO_PORT0_ROUTE_EXT_CLOCK | (SOURCE_HOST << W218X_AUDIO_PORT0_ROUTE_SRC_SEL_SHIFT));
	ati_mm_write(W218X_AUDIO_PORT1_ROUTE,
		W218X_AUDIO_PORT1_ROUTE_EXT_CLOCK | (SOURCE_CHIP << W218X_AUDIO_PORT1_ROUTE_SRC_SEL_SHIFT));
	ati_mm_write(W218X_AUDIO_PORT2_ROUTE, stream->rx_route);
	ati_mm_write(W218X_AUDIO_ROUTE_CNTL, ROUTE_ALL);
	ati_mm_write(W218X_I2S_FORMAT, stream->tx_format);
	ati_mm_write(W218X_I2S_CLOCK, stream->tx_clock);
	ati_mm_write(W218X_AUDIO_TX_BUF_SIZE, BUFFER_WORDS - 1);
	ati_mm_write(W218X_AUDIO_TX_CNTL, W218X_AUDIO_TX_CNTL_RESET);
	ati_mm_write(W218X_PORT2_FORMAT, stream->rx_format);
	ati_mm_write(W218X_PORT2_CLOCK, stream->rx_clock);
	ati_mm_write(W218X_AUDIO_RX_BUF_SIZE,
		(BUFFER_WORDS - 1) | ((RX_BUFFERS - 1) << W218X_AUDIO_RX_BUF_SIZE_COUNT_SHIFT));
	ati_mm_write(W218X_AUDIO_RX_BUF_ADDR, RX_BUFFER);
	for (uint32_t i = 0; i < TX_BUFFERS; i++)
		ati_mm_write(W218X_AUDIO_TX_BUF_ADDR, TX_BUFFER + i * BUFFER_BYTES);
}

static void start_stream(const struct stream *stream) {
	configure_stream(stream);
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_I2S_EN | W218X_AUDIO_ENABLE_PORT2_EN);
}

static bool wait_buffers(uint32_t count) {
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_AUDIO_RX_LEVEL) & W218X_AUDIO_RX_LEVEL_DONE) < count) {
		if (stopwatch_elapsed_us(started) > TRANSFER_TIMEOUT_US)
			return false;
	}
	return true;
}

static void stop_stream(void) {
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
	for (uint32_t i = 0; i < ARRAY_SIZE(received); i++)
		received[i] = ati_read(RX_BUFFER + i * 4);
	test_watchdog_serve();
}

static uint32_t count_wrong_words(uint32_t even, uint32_t odd) {
	uint32_t errors = 0;
	for (uint32_t i = SETTLED_WORD; i < BUFFER_WORDS; i++)
		errors += received[i] != ((i & 1) == 0 ? even : odd);
	if (errors != 0)
		printf("# received 0x%08lX 0x%08lX\n", received[SETTLED_WORD], received[SETTLED_WORD + 1]);
	return errors;
}

static void test_word_lengths(void) {
	test_category("Sample lengths");
	for (uint32_t i = 0; i < ARRAY_SIZE(WORD_LENGTHS); i++) {
		const struct word_length *length = &WORD_LENGTHS[i];
		printf("# %lu bits\n", length->bits);
		struct stream stream = DEFAULT_STREAM;
		stream.pattern = PATTERN;
		stream.tx_format |= (length->code << W218X_I2S_FORMAT_WORD_LEN_SHIFT) |
			(1U << W218X_I2S_FORMAT_SLOT_WIDTH_SHIFT);
		stream.rx_format |= WORD_32_SLOT_32(PORT2_FORMAT);
		start_stream(&stream);
		bool is_filled = wait_buffers(1);
		stop_stream();
		test_check("the transmitter sends the low bits of a sample from the top bit of the slot",
			is_filled && count_wrong_words(length->sent[0], length->sent[1]) == 0);

		stream = DEFAULT_STREAM;
		stream.pattern = PATTERN;
		stream.tx_format |= WORD_32_SLOT_32(I2S_FORMAT);
		stream.rx_format |= (length->code << W218X_PORT2_FORMAT_WORD_LEN_SHIFT) |
			(1U << W218X_PORT2_FORMAT_SLOT_WIDTH_SHIFT);
		start_stream(&stream);
		is_filled = wait_buffers(1);
		stop_stream();
		test_check("the receiver keeps the top bits of the slot",
			is_filled && count_wrong_words(length->received, length->received) == 0);
	}
}

static bool find_words(const uint32_t expected[3]) {
	for (uint32_t i = 0; i < LEADING_WORDS; i++) {
		if (received[i] == expected[0])
			return received[i + 1] == expected[1] && received[i + 2] == expected[2];
	}
	return false;
}

static void test_options(void) {
	test_category("Sample order and polarity");
	for (uint32_t i = 0; i < ARRAY_SIZE(OPTION_CASES); i++) {
		const struct option_case *option = &OPTION_CASES[i];
		struct stream stream = DEFAULT_STREAM;
		stream.tx_format ^= option->tx_format;
		stream.tx_clock ^= option->tx_clock;
		stream.rx_format ^= option->rx_format;
		stream.rx_clock ^= option->rx_clock;
		stream.rx_route ^= option->rx_route;
		ati_mm_write(W218X_AUDIO_PORT_FLAGS, option->port_flags);
		start_stream(&stream);
		bool is_filled = wait_buffers(1);
		stop_stream();
		if (test_check(option->name, is_filled && find_words(option->expected)))
			continue;
		for (uint32_t word = 0; word < LEADING_WORDS; word += 4) {
			printf("# 0x%08lX 0x%08lX 0x%08lX 0x%08lX\n", received[word], received[word + 1], received[word + 2],
				received[word + 3]);
		}
	}
	ati_mm_write(W218X_AUDIO_PORT_FLAGS, 0);
}

static uint32_t find_mute_change(bool is_muted) {
	uint32_t change = LEADING_WORDS;
	while (change < ARRAY_SIZE(received) && (received[change] == 0) != is_muted)
		change++;
	for (uint32_t i = change; i < ARRAY_SIZE(received); i++) {
		if ((received[i] == 0) != is_muted)
			return 0;
	}
	return change;
}

static void test_mute(const char *port, uint32_t format_register, bool is_receiver) {
	test_category(port);
	_Static_assert(W218X_I2S_FORMAT_MUTE == W218X_PORT2_FORMAT_MUTE, "both ports have MUTE in one place");
	for (uint32_t i = 0; i < ARRAY_SIZE(MUTE_CASES); i++) {
		const struct mute_case *mute = &MUTE_CASES[i];
		struct stream stream = DEFAULT_STREAM;
		stream.tx_divider = SLOW_DIVIDER;
		uint32_t *format = is_receiver ? &stream.rx_format : &stream.tx_format;
		uint32_t changed_format = *format | mute->to;
		*format |= mute->from;
		start_stream(&stream);
		bool is_filled = wait_buffers(MUTE_WORD / BUFFER_WORDS);
		stopwatch_usleep(MUTE_DELAY_US);
		ati_mm_write(format_register, changed_format);
		is_filled = is_filled && wait_buffers(RX_BUFFERS);
		stop_stream();
		uint32_t change = find_mute_change(mute->is_muted);
		printf("# the sound changes at word %lu\n", change);
		uint32_t next_buffer = MUTE_WORD + BUFFER_WORDS;
		uint32_t start = mute->is_next_buffer ? next_buffer : MUTE_WORD + LEADING_WORDS;
		uint32_t end = mute->is_next_buffer ? next_buffer + LEADING_WORDS : next_buffer - LEADING_WORDS;
		test_check(mute->name, is_filled && change >= start && change < end);
	}
}

static void test_transmit_fifo(void) {
	test_category("Transmit FIFO");
	struct stream stream = DEFAULT_STREAM;
	stream.tx_divider = FIFO_DIVIDER;
	stream.pattern = PATTERN;
	start_stream(&stream);
	for (uint32_t i = 0; i < BUFFER_WORDS; i++)
		ati_write32(TX_BUFFER + i * 4, REWRITTEN);
	bool is_filled = wait_buffers(1);
	stop_stream();
	uint32_t old_words = 0;
	for (uint32_t i = 0; i < BUFFER_WORDS; i++)
		old_words += received[i] == PATTERN;
	test_check("the buffer is received", is_filled);
	test_eq_u32("the port takes 16 words at its start, the rest while it sends", TX_FIFO_WORDS, old_words);
}

static uint32_t read_buffer_ticks(void) {
	uint32_t times[3];
	for (uint32_t buffer = 0; buffer < ARRAY_SIZE(times); buffer++) {
		times[buffer] = ati_mm_read(W218X_AUDIO_RX_DONE_TIME);
		ati_mm_read(W218X_AUDIO_RX_DONE_FIFO);
	}
	return times[2] - times[1];
}

static void test_clocks(void) {
	test_category("Clocks of the ports");
	for (uint32_t i = 0; i < ARRAY_SIZE(CLOCK_CASES); i++) {
		const struct clock_case *clock = &CLOCK_CASES[i];
		struct stream stream = DEFAULT_STREAM;
		stream.clock_control = clock->clock_control;
		if (!clock->has_source_clock)
			stream.rx_route &= ~W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK;
		start_stream(&stream);
		if (clock->divider == 0) {
			stopwatch_usleep_wd(STOPPED_US);
			test_eq_u32(clock->name, 0, ati_mm_read(W218X_AUDIO_RX_LEVEL));
			continue;
		}
		bool is_filled = wait_buffers(3);
		test_check("three buffers fill", is_filled);
		test_eq_u32(clock->name, BUFFER_WORDS * FRAME_BITS * clock->divider, read_buffer_ticks());
	}
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
}

static void pll_start(const struct pll_case *pll) {
	ati_mm_write(W218X_PLL_32_I2S_CNTL, PLL_CNTL | W218X_PLL_32_I2S_CNTL_PWDN | W218X_PLL_32_I2S_CNTL_RESET);
	ati_mm_write(W218X_PLL_32_I2S_REF_FB_DIV, (pll->fb_div << W218X_PLL_32_I2S_REF_FB_DIV_FB_DIV_SHIFT) |
		(pll->ref_div << W218X_PLL_32_I2S_REF_FB_DIV_REF_DIV_SHIFT) | W218X_PLL_32_I2S_REF_FB_DIV_UNK29);
	stopwatch_usleep(PLL_STEP_US);
	ati_mm_write(W218X_PLL_32_I2S_CNTL, PLL_CNTL | W218X_PLL_32_I2S_CNTL_RESET);
	stopwatch_usleep(PLL_STEP_US);
	ati_mm_write(W218X_PLL_32_I2S_CNTL, PLL_CNTL);
	stopwatch_usleep(PLL_STEP_US);
	ati_mm_write(W218X_PLL_32_I2S_CNTL, pll->control);
	stopwatch_usleep(PLL_STEP_US);
	test_watchdog_serve();
}

static void test_pll_clock(void) {
	test_category("Audio clock from PLL_32_I2S");
	const uint32_t saved_control = ati_mm_read(W218X_PLL_32_I2S_CNTL);
	struct stream stream = DEFAULT_STREAM;
	stream.clock_control |= AUDIO_CLOCK_PLL_32_I2S << W218X_AUDIO_CLK_CNTL_CLK0_SEL_SHIFT;
	for (uint32_t i = 0; i < ARRAY_SIZE(PLL_CASES); i++) {
		const struct pll_case *pll = &PLL_CASES[i];
		pll_start(pll);
		start_stream(&stream);
		if (!pll->has_clock) {
			stopwatch_usleep_wd(STOPPED_US);
			test_eq_u32(pll->name, 0, ati_mm_read(W218X_AUDIO_RX_LEVEL));
			continue;
		}
		bool is_filled = wait_buffers(3);
		uint32_t ticks = read_buffer_ticks();
		uint32_t expected = BUFFER_WORDS * FRAME_BITS * FAST_DIVIDER * (PLL_BASE_FB_DIV + 1) * (pll->ref_div + 1) /
			(pll->fb_div + 1);
		printf("# %lu ticks per buffer, expected %lu\n", ticks, expected);
		test_check(pll->name, is_filled && abs((int32_t) (ticks - expected)) <= (int) PLL_TOLERANCE_TICKS);
	}
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
	ati_mm_write(W218X_PLL_32_I2S_CNTL, saved_control);
}

static bool is_shifted_stream(uint32_t shift) {
	uint32_t previous = 0;
	for (uint32_t i = SETTLED_WORD; i < SETTLED_WORD + SHIFT_CHECK_WORDS; i++) {
		uint32_t word = (uint32_t) ((((uint64_t) received[i] << 32) | received[i + 1]) >> (32 - shift));
		if ((word & CHANNEL_MASK) != CHANNEL_BITS || (i != SETTLED_WORD && word != previous + SAMPLE_STEP))
			return false;
		previous = word;
	}
	return true;
}

static void test_transmitter_data_source(void) {
	test_category("Source 3 of the receive port: the data of the transmitter without its clock");
	struct stream stream = DEFAULT_STREAM;
	stream.rx_route = SOURCE_TRANSMITTER_DATA << W218X_AUDIO_PORT2_ROUTE_SRC_SEL_SHIFT;
	start_stream(&stream);
	bool is_filled = wait_buffers(1);
	stop_stream();
	uint32_t shift = 0;
	while (shift < FRAME_BITS && !is_shifted_stream(shift))
		shift++;
	printf("# the stream is shifted by %lu bits\n", shift);
	test_check("the samples arrive in order at an arbitrary bit position", is_filled && shift < FRAME_BITS);

	stream.rx_route |= W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK;
	start_stream(&stream);
	stopwatch_usleep_wd(STOPPED_US);
	test_eq_u32("the source gives no clock", 0, ati_mm_read(W218X_AUDIO_RX_LEVEL));
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
}

static uint32_t count_words_in_window(void) {
	stopwatch_t started = stopwatch_get();
	uint32_t first_tick = ati_mm_read(W218X_TIMER_COUNT);
	while (ati_mm_read(W218X_TIMER_COUNT) - first_tick < LIMIT_WINDOW_TICKS) {
		if (stopwatch_elapsed_us(started) > TRANSFER_TIMEOUT_US)
			break;
	}
	stop_stream();
	uint32_t words = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(received); i++)
		words += received[i] != FILL && received[i] != 0;
	return words;
}

static void test_memory_limit(const char *port, uint32_t limit_register) {
	test_category(port);
	if (test_is_qemu()) {
		test_skip("words of a limited port", "requires the time of every memory access");
		return;
	}
	for (uint32_t i = 0; i < ARRAY_SIZE(LIMIT_CASES); i++) {
		const struct limit_case *limit = &LIMIT_CASES[i];
		struct stream stream = DEFAULT_STREAM;
		stream.tx_divider = LIMIT_DIVIDER;
		stream.pattern = PATTERN;
		/* The audio block reset leaves a transmitter dead that still waited for its next memory access. */
		ati_soft_reset();
		configure_stream(&stream);
		ati_mm_write(W218X_AUDIO_RX_BUF_SIZE, ARRAY_SIZE(received) - 1);
		ati_mm_write(limit_register, (limit->interval0 << W218X_AUDIO_RX_MEMORY_LIMIT_INTERVAL0_SHIFT) |
			(limit->interval1 << W218X_AUDIO_RX_MEMORY_LIMIT_INTERVAL1_SHIFT) |
			(limit->burst << W218X_AUDIO_RX_MEMORY_LIMIT_BURST_SHIFT));
		ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_I2S_EN | W218X_AUDIO_ENABLE_PORT2_EN);
		uint32_t words = count_words_in_window();
		ati_mm_write(limit_register, 0);
		printf("# %lu words, expected %lu\n", words, limit->words);
		uint32_t extra_words = LIMIT_EXTRA_ACCESSES << limit->burst;
		test_check(limit->name, test_u32_in_interval(words, limit->words, limit->words + extra_words));
	}
}

static uint32_t read_status(void) {
	return ati_mm_read(W218X_AUDIO_STATUS);
}

static void test_status(void) {
	test_category("Audio events");
	struct stream stream = DEFAULT_STREAM;
	ati_soft_reset();
	configure_stream(&stream);
	ati_mm_write(W218X_AUDIO_STATUS, STATUS_EVENTS);
	test_eq_u32("both ports are stopped", STATUS_STOPPED, read_status());
	ati_mm_write(W218X_AUDIO_STATUS, STATUS_STOPPED);
	test_eq_u32("the stopped bits cannot be cleared", STATUS_STOPPED, read_status());
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_I2S_EN | W218X_AUDIO_ENABLE_PORT2_EN);
	stopwatch_usleep(STATUS_EARLY_US);
	test_eq_u32("the first buffer starts", W218X_AUDIO_STATUS_TX_STARTED, read_status());
	test_check("two buffers fill", wait_buffers(2));
	test_eq_u32("buffers end at both ports", STATUS_BUFFER_EVENTS, read_status());
	stopwatch_usleep_wd(STATUS_FULL_US);
	test_eq_u32("the full ring and the empty queue lose words", STATUS_EVENTS, read_status());
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_AUDIO);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_AUDIO, 0);
	test_eq_u32("the audio block reset clears the receive events only", STATUS_TX_EVENTS | STATUS_STOPPED,
		read_status());
	ati_mm_write(W218X_AUDIO_STATUS, W218X_AUDIO_STATUS_TX_DONE);
	test_eq_u32("a written 1 clears its event", (STATUS_TX_EVENTS & ~W218X_AUDIO_STATUS_TX_DONE) | STATUS_STOPPED,
		read_status());
	ati_mm_write(W218X_AUDIO_STATUS, STATUS_EVENTS);
	test_eq_u32("all events clear", STATUS_STOPPED, read_status());
}

int main(void) {
	test_start("ATI audio loopback");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_word_lengths();
	test_options();
	test_mute("Transmit MUTE", W218X_I2S_FORMAT, false);
	test_mute("Receive MUTE", W218X_PORT2_FORMAT, true);
	test_transmit_fifo();
	test_clocks();
	test_pll_clock();
	test_transmitter_data_source();
	test_memory_limit("Memory rate limit of the receive port", W218X_AUDIO_RX_MEMORY_LIMIT);
	test_memory_limit("Memory rate limit of the transmit port", W218X_AUDIO_TX_MEMORY_LIMIT);
	test_status();
	ati_soft_reset();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
