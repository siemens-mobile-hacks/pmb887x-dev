#include <pmb887x.h>

#include "ati/common/ati.h"
#include "test.h"

#define TX_BUFFER 0x110000U
#define RX_BUFFER 0x112000U
#define BUFFER_WORDS 64U
#define BUFFER_BYTES (BUFFER_WORDS * 4)
#define BUFFER_COUNT 4U
#define FILL 0xA5A5A5A5U
#define FRAME_BITS 32U
#define BIT_CLOCK_DIV 2U
#define SLOW_BIT_CLOCK_DIV 8U
#define TX_TICKS_TOLERANCE 32U
#define TX_QUEUE_MAX 15U
#define START_DELAY_TICKS 100000U
#define START_TOLERANCE_TICKS 512U
#define PAST_START_TICKS 1000U
#define TRANSFER_TIMEOUT_US 50000U
#define SETTLE_US 5000U
#define CLK_CNTL_FIRMWARE_MODE0 0x023387C8U
#define DAC_CNTL_DIVIDERS ((1U << W218X_I2S_DAC_CNTL_CLK1_DIV_SHIFT) | (1U << W218X_I2S_DAC_CNTL_CLK2_DIV_SHIFT))
#define ROUTE_FIRMWARE 0x800000F3U
#define TX_FORMAT_FIRMWARE 0x00010001U
#define TX_CLOCK_FIRMWARE 0x00000110U
#define RX_FORMAT (1U << W218X_PORT2_FORMAT_MODE_SHIFT)
#define RX_ENTRY_SIZE ((BUFFER_WORDS - 1) << W218X_AUDIO_RX_DONE_FIFO_SIZE_SHIFT)
#define RX_CLOCK (1U << W218X_PORT2_CLOCK_DIV_SHIFT)
#define RX_BUFFER_COUNT_MAX 8U
#define SHORT_SAMPLE_BITS 16U
#define SLOT_WIDTH_CODES 4U

static const uint8_t SAMPLE_BITS[] = { 16, 18, 20, 24, 32, 8, 13, 14 };

static void audio_reset(uint32_t bit_clock_div) {
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_AUDIO);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_AUDIO, 0);
	ati_mm_write(W218X_I2S_DAC_CNTL, DAC_CNTL_DIVIDERS | (bit_clock_div - 1));
	ati_mm_write(W218X_AUDIO_CLK_CNTL, CLK_CNTL_FIRMWARE_MODE0);
	ati_mm_write(W218X_AUDIO_ROUTE_CNTL, ROUTE_FIRMWARE);
}

static uint32_t level_make(uint32_t busy, uint32_t pending) {
	return (busy << W218X_AUDIO_RX_LEVEL_BUSY_SHIFT) | pending;
}

static bool level_wait(uint32_t reg, uint32_t expected) {
	stopwatch_t started = stopwatch_get();
	while (ati_mm_read(reg) != expected) {
		if (stopwatch_elapsed_us(started) >= TRANSFER_TIMEOUT_US)
			return false;
	}
	return true;
}

static void rx_set_ring(uint32_t buffer_count) {
	ati_mm_write(
		W218X_AUDIO_RX_BUF_SIZE,
		(BUFFER_WORDS - 1) | ((buffer_count - 1) << W218X_AUDIO_RX_BUF_SIZE_COUNT_SHIFT)
	);
}

static void rx_start(uint32_t bit_clock_div, uint32_t format, uint32_t clock) {
	audio_reset(bit_clock_div);
	for (uint32_t offset = 0; offset < BUFFER_BYTES * RX_BUFFER_COUNT_MAX; offset += 4)
		ati_write32(RX_BUFFER + offset, FILL);
	ati_mm_write(W218X_PORT2_FORMAT, format);
	ati_mm_write(W218X_PORT2_CLOCK, clock);
	rx_set_ring(BUFFER_COUNT);
	ati_mm_write(W218X_AUDIO_RX_BUF_ADDR, RX_BUFFER);
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_PORT2_EN);
}

static bool rx_wait_buffers(uint32_t count) {
	stopwatch_t started = stopwatch_get();
	while ((ati_mm_read(W218X_AUDIO_RX_LEVEL) & W218X_AUDIO_RX_LEVEL_DONE) < count) {
		if (stopwatch_elapsed_us(started) >= TRANSFER_TIMEOUT_US)
			return false;
	}
	return true;
}

static uint32_t rx_count_filled_words(uint32_t buffer) {
	uint32_t count = 0;
	for (uint32_t offset = 0; offset < BUFFER_BYTES; offset += 4)
		count += ati_read(RX_BUFFER + buffer * BUFFER_BYTES + offset) != FILL;
	return count;
}

static void rx_check_entries(uint32_t ticks_per_buffer) {
	uint32_t previous = 0;
	for (uint32_t i = 0; i < BUFFER_COUNT; i++) {
		uint32_t time = ati_mm_read(W218X_AUDIO_RX_DONE_TIME);
		uint32_t entry = ati_mm_read(W218X_AUDIO_RX_DONE_FIFO);
		test_eq_u32("finished buffer entry", RX_ENTRY_SIZE | i, entry);
		uint32_t level = ati_mm_read(W218X_AUDIO_RX_LEVEL);
		test_eq_u32("a read removes the entry", level_make(BUFFER_COUNT, BUFFER_COUNT - 1 - i), level);
		if (i > 0)
			test_eq_u32("timer ticks per buffer", ticks_per_buffer, time - previous);
		previous = time;
	}
}

static void test_rx_ring(void) {
	test_category("Receive ring");
	rx_start(BIT_CLOCK_DIV, RX_FORMAT, RX_CLOCK);
	test_check("receive fills all buffers", level_wait(W218X_AUDIO_RX_LEVEL, level_make(BUFFER_COUNT, BUFFER_COUNT)));
	for (uint32_t i = 0; i < BUFFER_COUNT; i++)
		test_eq_u32("words written to the buffer", BUFFER_WORDS, rx_count_filled_words(i));

	for (uint32_t offset = 0; offset < BUFFER_BYTES; offset += 4)
		ati_write32(RX_BUFFER + offset, FILL);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("full ring stops", level_make(BUFFER_COUNT, BUFFER_COUNT), ati_mm_read(W218X_AUDIO_RX_LEVEL));
	test_eq_u32("full ring keeps buffer 0", 0, rx_count_filled_words(0));
	rx_check_entries(BUFFER_WORDS * FRAME_BITS * BIT_CLOCK_DIV);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("reading entries releases nothing", level_make(BUFFER_COUNT, 0), ati_mm_read(W218X_AUDIO_RX_LEVEL));

	ati_mm_write(W218X_AUDIO_RX_CNTL, W218X_AUDIO_RX_CNTL_RELEASE);
	test_check("a released buffer is filled again", level_wait(W218X_AUDIO_RX_LEVEL, level_make(BUFFER_COUNT, 1)));
	test_eq_u32("words written after the release", BUFFER_WORDS, rx_count_filled_words(0));
	uint32_t entry = ati_mm_read(W218X_AUDIO_RX_DONE_FIFO);
	test_eq_u32("entry after the full ring", RX_ENTRY_SIZE | W218X_AUDIO_RX_DONE_FIFO_OVERRUN, entry);

	ati_mm_write(W218X_AUDIO_RX_CNTL, W218X_AUDIO_RX_CNTL_RESET);
	test_eq_u32("reset clears the counters", 0, ati_mm_read(W218X_AUDIO_RX_LEVEL));
	test_check("receive restarts", level_wait(W218X_AUDIO_RX_LEVEL, level_make(BUFFER_COUNT, BUFFER_COUNT)));
	for (uint32_t i = 1; i <= BUFFER_COUNT; i++) {
		uint32_t buffer = ati_mm_read(W218X_AUDIO_RX_DONE_FIFO) & W218X_AUDIO_RX_DONE_FIFO_BUF;
		test_eq_u32("reset keeps the ring position", i % BUFFER_COUNT, buffer);
	}
}

static void test_rx_bit_clock(void) {
	test_category("Receive bit clock");
	rx_start(BIT_CLOCK_DIV * 2, RX_FORMAT, RX_CLOCK);
	test_check("receive at half the rate", level_wait(W218X_AUDIO_RX_LEVEL, level_make(BUFFER_COUNT, BUFFER_COUNT)));
	rx_check_entries(BUFFER_WORDS * FRAME_BITS * BIT_CLOCK_DIV * 2);

	rx_start(BIT_CLOCK_DIV, RX_FORMAT, W218X_PORT2_CLOCK_DIV);
	test_check("receive with the port divider", rx_wait_buffers(BUFFER_COUNT));
	rx_check_entries(BUFFER_WORDS * FRAME_BITS * BIT_CLOCK_DIV);
}

static void test_rx_formats(void) {
	static const uint8_t SLOT_BITS[SLOT_WIDTH_CODES] = { 16, 32, 24, 24 };
	test_category("Receive sample and slot sizes");
	for (uint32_t slot = 0; slot < SLOT_WIDTH_CODES; slot++) {
		for (uint32_t length = 0; length < ARRAY_SIZE(SAMPLE_BITS); length++) {
			uint32_t samples_per_word = SAMPLE_BITS[length] == SHORT_SAMPLE_BITS ? 2 : 1;
			uint32_t ticks = BUFFER_WORDS * samples_per_word * SLOT_BITS[slot] * BIT_CLOCK_DIV;
			uint32_t format = RX_FORMAT | (slot << W218X_PORT2_FORMAT_SLOT_WIDTH_SHIFT) |
				(length << W218X_PORT2_FORMAT_WORD_LEN_SHIFT);
			printf("# SLOT_WIDTH %lu, WORD_LEN %lu\n", slot, length);
			rx_start(BIT_CLOCK_DIV, format, RX_CLOCK);
			if (SAMPLE_BITS[length] > SLOT_BITS[slot]) {
				stopwatch_usleep_wd(SETTLE_US);
				test_eq_u32("a sample longer than the slot is not received", 0, ati_mm_read(W218X_AUDIO_RX_LEVEL));
				continue;
			}
			test_check("two buffers fill", rx_wait_buffers(2));
			uint32_t first = ati_mm_read(W218X_AUDIO_RX_DONE_TIME);
			ati_mm_read(W218X_AUDIO_RX_DONE_FIFO);
			test_eq_u32("timer ticks per buffer", ticks, ati_mm_read(W218X_AUDIO_RX_DONE_TIME) - first);
		}
	}
}

static void test_rx_disable(void) {
	test_category("Receive port disabled inside a buffer");
	rx_start(SLOW_BIT_CLOCK_DIV, RX_FORMAT, RX_CLOCK);
	uint32_t second_buffer = RX_BUFFER + BUFFER_BYTES;
	bool filled = rx_wait_buffers(1);
	stopwatch_t started = stopwatch_get();
	while (ati_read(second_buffer) == FILL && stopwatch_elapsed_us(started) < TRANSFER_TIMEOUT_US)
		;
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
	test_check("the first buffer fills", filled);
	uint32_t received = rx_count_filled_words(1);
	printf("# %lu words in the second buffer\n", received);
	test_check("words reach the memory before the buffer ends", received > 0 && received < BUFFER_WORDS);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("a disabled port writes nothing", received, rx_count_filled_words(1));
	test_eq_u32("the partial buffer counts as finished", level_make(2, 2), ati_mm_read(W218X_AUDIO_RX_LEVEL));
	test_eq_u32("entry of the full buffer", RX_ENTRY_SIZE, ati_mm_read(W218X_AUDIO_RX_DONE_FIFO));
	uint32_t partial = ((received - 1) << W218X_AUDIO_RX_DONE_FIFO_SIZE_SHIFT) | W218X_AUDIO_RX_DONE_FIFO_PARTIAL | 1;
	test_eq_u32("entry of the partial buffer", partial, ati_mm_read(W218X_AUDIO_RX_DONE_FIFO));

	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_PORT2_EN);
	test_check("the enabled port receives", rx_wait_buffers(1));
	test_eq_u32("the ring starts from buffer 0", RX_ENTRY_SIZE, ati_mm_read(W218X_AUDIO_RX_DONE_FIFO));
}

static void test_rx_soft_reset(void) {
	test_category("Soft reset of a running receive port");
	rx_start(SLOW_BIT_CLOCK_DIV, RX_FORMAT, RX_CLOCK);
	bool filled = rx_wait_buffers(2);
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_AUDIO);
	test_check("two buffers fill", filled);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("the reset clears and stops the counters", 0, ati_mm_read(W218X_AUDIO_RX_LEVEL));
	test_eq_u32("the reset keeps the enable", W218X_AUDIO_ENABLE_PORT2_EN, ati_mm_read(W218X_AUDIO_ENABLE));
	test_eq_u32("the reset keeps the buffer address", RX_BUFFER, ati_mm_read(W218X_AUDIO_RX_BUF_ADDR));
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_AUDIO, 0);
	test_check("receive restarts", level_wait(W218X_AUDIO_RX_LEVEL, level_make(BUFFER_COUNT, BUFFER_COUNT)));
	rx_check_entries(BUFFER_WORDS * FRAME_BITS * SLOW_BIT_CLOCK_DIV);
}

static void test_rx_ring_size(void) {
	test_category("Ring size changed while receiving");
	rx_start(SLOW_BIT_CLOCK_DIV, RX_FORMAT, RX_CLOCK);
	bool filled = rx_wait_buffers(2);
	rx_set_ring(RX_BUFFER_COUNT_MAX);
	test_check("two buffers fill", filled);
	uint32_t full = level_make(RX_BUFFER_COUNT_MAX, RX_BUFFER_COUNT_MAX);
	test_check("the larger ring fills", level_wait(W218X_AUDIO_RX_LEVEL, full));
	for (uint32_t i = 0; i < RX_BUFFER_COUNT_MAX; i++)
		test_eq_u32("the ring continues", RX_ENTRY_SIZE | i, ati_mm_read(W218X_AUDIO_RX_DONE_FIFO));

	rx_start(SLOW_BIT_CLOCK_DIV, RX_FORMAT, RX_CLOCK);
	filled = rx_wait_buffers(2);
	rx_set_ring(2);
	test_check("two buffers fill", filled);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("the smaller ring is full", level_make(2, 2), ati_mm_read(W218X_AUDIO_RX_LEVEL));
}

static void tx_configure(uint32_t bit_clock_div, uint32_t format, uint32_t clock) {
	audio_reset(bit_clock_div);
	ati_mm_write(W218X_I2S_FORMAT, format);
	ati_mm_write(W218X_I2S_CLOCK, clock);
	ati_mm_write(W218X_AUDIO_TX_BUF_SIZE, BUFFER_WORDS - 1);
	ati_mm_write(W218X_AUDIO_TX_CNTL, W218X_AUDIO_TX_CNTL_RESET);
}

static void tx_record(uint32_t levels[BUFFER_COUNT + 1], uint32_t times[BUFFER_COUNT]) {
	uint32_t level = ati_mm_read(W218X_AUDIO_TX_LEVEL);
	uint32_t time = ati_mm_read(W218X_AUDIO_TX_TIME);
	uint32_t level_count = 0;
	uint32_t time_count = 0;
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_I2S_EN);
	stopwatch_t started = stopwatch_get();
	while (level_count <= BUFFER_COUNT && stopwatch_elapsed_us(started) < TRANSFER_TIMEOUT_US) {
		uint32_t new_time = ati_mm_read(W218X_AUDIO_TX_TIME);
		if (new_time != time && time_count < BUFFER_COUNT)
			times[time_count++] = new_time;
		time = new_time;

		uint32_t new_level = ati_mm_read(W218X_AUDIO_TX_LEVEL);
		if (new_level != level)
			levels[level_count++] = new_level;
		level = new_level;
	}
	test_eq_u32("queue level changes", BUFFER_COUNT + 1, level_count);
	test_eq_u32("buffer starts", BUFFER_COUNT, time_count);
}

static void test_tx_queue(uint32_t bit_clock_div) {
	test_category("Transmit queue");
	uint32_t ticks = BUFFER_WORDS * FRAME_BITS * bit_clock_div;
	tx_configure(bit_clock_div, TX_FORMAT_FIRMWARE, TX_CLOCK_FIRMWARE);
	for (uint32_t i = 0; i < BUFFER_COUNT; i++) {
		ati_mm_write(W218X_AUDIO_TX_BUF_ADDR, TX_BUFFER + i * BUFFER_BYTES);
		test_eq_u32("queued buffers", level_make(i + 1, i + 1), ati_mm_read(W218X_AUDIO_TX_LEVEL));
	}
	stopwatch_usleep_wd(SETTLE_US);
	uint32_t queued = ati_mm_read(W218X_AUDIO_TX_LEVEL);
	test_eq_u32("a disabled port keeps the queue", level_make(BUFFER_COUNT, BUFFER_COUNT), queued);

	uint32_t levels[BUFFER_COUNT + 1] = { 0 };
	uint32_t times[BUFFER_COUNT] = { 0 };
	tx_record(levels, times);
	for (uint32_t i = 0; i < BUFFER_COUNT; i++)
		test_eq_u32("data is fetched one buffer ahead", level_make(BUFFER_COUNT - i, BUFFER_COUNT - i - 1), levels[i]);
	test_eq_u32("the queue drains", 0, levels[BUFFER_COUNT]);
	for (uint32_t i = 1; i < BUFFER_COUNT; i++) {
		uint32_t elapsed = times[i] - times[i - 1];
		printf("# buffer %lu starts %lu ticks after the previous one, %lu expected\n", i, elapsed, ticks);
		test_check(
			"timer ticks per buffer",
			test_u32_in_interval(elapsed, ticks - TX_TICKS_TOLERANCE, ticks + TX_TICKS_TOLERANCE)
		);
	}
}

static void test_tx_commands(void) {
	test_category("Transmit commands");
	tx_configure(BIT_CLOCK_DIV, TX_FORMAT_FIRMWARE, TX_CLOCK_FIRMWARE);
	for (uint32_t i = 0; i < TX_QUEUE_MAX; i++)
		ati_mm_write(W218X_AUDIO_TX_BUF_ADDR, TX_BUFFER);
	uint32_t full = level_make(TX_QUEUE_MAX, TX_QUEUE_MAX);
	test_eq_u32("15 queued buffers", full, ati_mm_read(W218X_AUDIO_TX_LEVEL));
	ati_mm_write(W218X_AUDIO_TX_CNTL, W218X_AUDIO_TX_CNTL_RESET);
	test_eq_u32("reset empties the queue", 0, ati_mm_read(W218X_AUDIO_TX_LEVEL));
}

static uint32_t tx_start_timed(int32_t delay) {
	tx_configure(BIT_CLOCK_DIV, TX_FORMAT_FIRMWARE, TX_CLOCK_FIRMWARE);
	uint32_t start = ati_mm_read(W218X_TIMER_COUNT) + delay;
	ati_mm_write(W218X_AUDIO_TX_START_TIME, start);
	ati_mm_write(W218X_AUDIO_TX_BUF_ADDR, W218X_AUDIO_TX_BUF_ADDR_TIMED | TX_BUFFER);
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_I2S_EN);
	return start;
}

static void test_tx_timed_start(void) {
	test_category("Timed transmit start");
	uint32_t start = tx_start_timed(START_DELAY_TICKS);
	uint32_t level;
	uint32_t now;
	stopwatch_t started = stopwatch_get();
	do {
		level = ati_mm_read(W218X_AUDIO_TX_LEVEL);
		now = ati_mm_read(W218X_TIMER_COUNT);
	} while (level != 0 && (int32_t) (now - start) < 0 && stopwatch_elapsed_us(started) < TRANSFER_TIMEOUT_US);
	test_check("a timed buffer waits for its time", level != 0);
	test_check("a timed buffer finishes", level_wait(W218X_AUDIO_TX_LEVEL, 0));
	uint32_t late = ati_mm_read(W218X_AUDIO_TX_TIME);
	printf("# buffer starts %lu ticks after the start time\n", late);
	test_check("the start is stamped relative to the start time", late < START_TOLERANCE_TICKS);

	tx_start_timed(-(int32_t) PAST_START_TICKS);
	test_check("a buffer with a past time finishes", level_wait(W218X_AUDIO_TX_LEVEL, 0));
	late = ati_mm_read(W218X_AUDIO_TX_TIME);
	printf("# buffer starts %lu ticks after the past start time\n", late);
	test_check("a past time starts the buffer at once", late > PAST_START_TICKS && late < START_DELAY_TICKS);
}

static void tx_queue_buffers(void) {
	for (uint32_t i = 0; i < BUFFER_COUNT; i++)
		ati_mm_write(W218X_AUDIO_TX_BUF_ADDR, TX_BUFFER + i * BUFFER_BYTES);
}

static uint32_t tx_wait_start(uint32_t previous) {
	stopwatch_t started = stopwatch_get();
	uint32_t time;
	do {
		time = ati_mm_read(W218X_AUDIO_TX_TIME);
	} while (time == previous && stopwatch_elapsed_us(started) < TRANSFER_TIMEOUT_US);
	return time;
}

static void tx_check_period(uint32_t format, uint32_t clock, uint32_t ticks) {
	tx_configure(BIT_CLOCK_DIV, format, clock);
	tx_queue_buffers();
	uint32_t idle = ati_mm_read(W218X_AUDIO_TX_TIME);
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_I2S_EN);
	uint32_t first = tx_wait_start(idle);
	uint32_t second = tx_wait_start(first);
	uint32_t elapsed = tx_wait_start(second) - second;
	printf("# format %05lX, clock %03lX: %lu ticks per buffer, %lu expected\n", format, clock, elapsed, ticks);
	test_check(
		"timer ticks per buffer",
		test_u32_in_interval(elapsed, ticks - TX_TICKS_TOLERANCE, ticks + TX_TICKS_TOLERANCE)
	);
}

static void test_tx_formats(void) {
	static const uint8_t SLOT_BITS[SLOT_WIDTH_CODES] = { 16, 32, 24, 32 };
	test_category("Transmit sample and slot sizes");
	for (uint32_t slot = 0; slot < SLOT_WIDTH_CODES; slot++) {
		for (uint32_t length = 0; length < ARRAY_SIZE(SAMPLE_BITS); length++) {
			uint32_t samples_per_word = SAMPLE_BITS[length] <= SHORT_SAMPLE_BITS ? 2 : 1;
			uint32_t format = TX_FORMAT_FIRMWARE | (slot << W218X_I2S_FORMAT_SLOT_WIDTH_SHIFT) |
				(length << W218X_I2S_FORMAT_WORD_LEN_SHIFT);
			uint32_t ticks = BUFFER_WORDS * samples_per_word * SLOT_BITS[slot] * BIT_CLOCK_DIV;
			tx_check_period(format, TX_CLOCK_FIRMWARE, ticks);
		}
	}
	tx_check_period(
		TX_FORMAT_FIRMWARE,
		W218X_I2S_CLOCK_DIV_EN | W218X_I2S_CLOCK_DIV,
		BUFFER_WORDS * FRAME_BITS * BIT_CLOCK_DIV
	);
}

static bool tx_start_slow(uint32_t *first_start) {
	tx_configure(SLOW_BIT_CLOCK_DIV, TX_FORMAT_FIRMWARE, TX_CLOCK_FIRMWARE);
	tx_queue_buffers();
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_I2S_EN);
	bool fetched = level_wait(W218X_AUDIO_TX_LEVEL, level_make(3, 2));
	*first_start = ati_mm_read(W218X_AUDIO_TX_TIME);
	return fetched;
}

static void test_tx_soft_reset(void) {
	test_category("Soft reset of a running transmit port");
	uint32_t ticks = BUFFER_WORDS * FRAME_BITS * SLOW_BIT_CLOCK_DIV;
	uint32_t first_start;
	bool fetched = tx_start_slow(&first_start);
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_AUDIO);
	stopwatch_usleep_wd(SETTLE_US);
	uint32_t level = ati_mm_read(W218X_AUDIO_TX_LEVEL);
	uint32_t elapsed = ati_mm_read(W218X_AUDIO_TX_TIME) - first_start;
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_AUDIO, 0);
	test_check("the second buffer is fetched", fetched);
	printf("# second buffer starts after %lu ticks, %lu expected\n", elapsed, ticks);
	test_check(
		"a fetched buffer starts on time during the reset",
		test_u32_in_interval(elapsed, ticks - TX_TICKS_TOLERANCE, ticks + TX_TICKS_TOLERANCE)
	);
	test_eq_u32("the third buffer waits for the end of the reset", level_make(2, 1), level);
	test_check("the queue drains after the reset", level_wait(W218X_AUDIO_TX_LEVEL, 0));
}

static void test_tx_disable(void) {
	test_category("Transmit port disabled inside a buffer");
	uint32_t first_start;
	bool fetched = tx_start_slow(&first_start);
	ati_mm_write(W218X_AUDIO_ENABLE, 0);
	test_check("the second buffer is fetched", fetched);
	test_eq_u32("disabling drops the playing and the next buffer", level_make(2, 2), ati_mm_read(W218X_AUDIO_TX_LEVEL));
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("the others stay queued", level_make(2, 2), ati_mm_read(W218X_AUDIO_TX_LEVEL));
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_I2S_EN);
	test_check("the enabled port sends them", level_wait(W218X_AUDIO_TX_LEVEL, 0));
}

int main(void) {
	test_start("ATI audio buffers");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_rx_ring();
	test_rx_bit_clock();
	test_rx_formats();
	test_rx_disable();
	test_rx_soft_reset();
	test_rx_ring_size();
	test_tx_queue(BIT_CLOCK_DIV);
	test_tx_queue(BIT_CLOCK_DIV * 4);
	test_tx_formats();
	test_tx_commands();
	test_tx_soft_reset();
	test_tx_disable();
	test_tx_timed_start();
	audio_reset(BIT_CLOCK_DIV);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
