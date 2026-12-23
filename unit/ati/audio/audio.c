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

static void rx_start(uint32_t bit_clock_div) {
	audio_reset(bit_clock_div);
	for (uint32_t offset = 0; offset < BUFFER_BYTES * BUFFER_COUNT; offset += 4)
		ati_write32(RX_BUFFER + offset, FILL);
	ati_mm_write(W218X_PORT2_FORMAT, RX_FORMAT);
	ati_mm_write(W218X_PORT2_CLOCK, RX_CLOCK);
	ati_mm_write(
		W218X_AUDIO_RX_BUF_SIZE,
		(BUFFER_WORDS - 1) | ((BUFFER_COUNT - 1) << W218X_AUDIO_RX_BUF_SIZE_COUNT_SHIFT)
	);
	ati_mm_write(W218X_AUDIO_RX_BUF_ADDR, RX_BUFFER);
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_PORT2_EN);
}

static uint32_t rx_count_filled_words(uint32_t buffer) {
	uint32_t count = 0;
	for (uint32_t offset = 0; offset < BUFFER_BYTES; offset += 4)
		count += ati_read(RX_BUFFER + buffer * BUFFER_BYTES + offset) != FILL;
	return count;
}

static void rx_check_entries(uint32_t bit_clock_div) {
	uint32_t previous = 0;
	for (uint32_t i = 0; i < BUFFER_COUNT; i++) {
		uint32_t time = ati_mm_read(W218X_AUDIO_RX_DONE_TIME);
		uint32_t entry = ati_mm_read(W218X_AUDIO_RX_DONE_FIFO);
		test_eq_u32("finished buffer entry", RX_ENTRY_SIZE | i, entry);
		uint32_t level = ati_mm_read(W218X_AUDIO_RX_LEVEL);
		test_eq_u32("a read removes the entry", level_make(BUFFER_COUNT, BUFFER_COUNT - 1 - i), level);
		if (i > 0)
			test_eq_u32("timer ticks per buffer", BUFFER_WORDS * FRAME_BITS * bit_clock_div, time - previous);
		previous = time;
	}
}

static void test_rx_ring(void) {
	test_category("Receive ring");
	rx_start(BIT_CLOCK_DIV);
	test_check("receive fills all buffers", level_wait(W218X_AUDIO_RX_LEVEL, level_make(BUFFER_COUNT, BUFFER_COUNT)));
	for (uint32_t i = 0; i < BUFFER_COUNT; i++)
		test_eq_u32("words written to the buffer", BUFFER_WORDS, rx_count_filled_words(i));

	for (uint32_t offset = 0; offset < BUFFER_BYTES; offset += 4)
		ati_write32(RX_BUFFER + offset, FILL);
	stopwatch_usleep_wd(SETTLE_US);
	test_eq_u32("full ring stops", level_make(BUFFER_COUNT, BUFFER_COUNT), ati_mm_read(W218X_AUDIO_RX_LEVEL));
	test_eq_u32("full ring keeps buffer 0", 0, rx_count_filled_words(0));
	rx_check_entries(BIT_CLOCK_DIV);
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
	rx_start(BIT_CLOCK_DIV * 2);
	test_check("receive at half the rate", level_wait(W218X_AUDIO_RX_LEVEL, level_make(BUFFER_COUNT, BUFFER_COUNT)));
	rx_check_entries(BIT_CLOCK_DIV * 2);
}

static void tx_configure(uint32_t bit_clock_div) {
	audio_reset(bit_clock_div);
	ati_mm_write(W218X_I2S_FORMAT, TX_FORMAT_FIRMWARE);
	ati_mm_write(W218X_I2S_CLOCK, TX_CLOCK_FIRMWARE);
	ati_mm_write(W218X_AUDIO_TX_BUF_SIZE, BUFFER_WORDS - 1);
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
	tx_configure(bit_clock_div);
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
	tx_configure(BIT_CLOCK_DIV);
	for (uint32_t i = 0; i < TX_QUEUE_MAX; i++)
		ati_mm_write(W218X_AUDIO_TX_BUF_ADDR, TX_BUFFER);
	uint32_t full = level_make(TX_QUEUE_MAX, TX_QUEUE_MAX);
	test_eq_u32("15 queued buffers", full, ati_mm_read(W218X_AUDIO_TX_LEVEL));
	ati_mm_write(W218X_AUDIO_TX_CNTL, W218X_AUDIO_TX_CNTL_RESET);
	test_eq_u32("reset empties the queue", 0, ati_mm_read(W218X_AUDIO_TX_LEVEL));
}

static uint32_t tx_start_timed(int32_t delay) {
	tx_configure(BIT_CLOCK_DIV);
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

int main(void) {
	test_start("ATI audio buffers");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_rx_ring();
	test_rx_bit_clock();
	test_tx_queue(BIT_CLOCK_DIV);
	test_tx_queue(BIT_CLOCK_DIV * 4);
	test_tx_commands();
	test_tx_timed_start();
	audio_reset(BIT_CLOCK_DIV);
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
