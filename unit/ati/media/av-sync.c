#include <pmb887x.h>
#include <gen/dsp.h>
#include <stopwatch.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "dsp/dsp-hw.h"
#include "test.h"

#define TICK_CLOCKS 120U
#define REFERENCE_HZ (ATI_BOARD_PLL32_RESET_MULTIPLIER * ATI_BOARD_CRYSTAL_HZ)
#define SAMPLE_RATE 44100U
/* 104 MHz * 441 / 8125 / 4 is the bit clock of 44.1 kHz stereo. */
#define BIT_CLOCK_NUM (TEAK_I2S2_NUM0_FREF_CLOCK_104MHZ | 441U)
#define BIT_CLOCK_DEN 8125U
#define RX_RING_WORDS 64U
#define RX_RING (TEAK_I2S2_RAM_BASE + RX_RING_WORDS)
#define GATES_TO_HOST ((2U << W218X_AUDIO_ROUTE_CNTL_ROUTE0_SHIFT) | (2U << W218X_AUDIO_ROUTE_CNTL_ROUTE4_SHIFT))
#define SOURCE_TRANSMITTER 2U

#define SURFACE_BYTES 0x400U
#define SOUND ATI_SDRAM_BASE
#define SOUND_WORDS 1024U
#define SOUND_QUEUED 3U
#define EVENT_COUNT 6U
#define BUFFERS_PER_EVENT 20U
#define SOUND_TOTAL ((EVENT_COUNT - 1) * BUFFERS_PER_EVENT + SOUND_QUEUED)
#define START_DELAY_TICKS (REFERENCE_HZ / TICK_CLOCKS / 10)
#define EVENT_TIMEOUT_US 4000000U
#define POLL_US 500U
/* The first word of the receive ring is replaced once per ring. */
#define SOUND_LATE_MAX_US (RX_RING_WORDS / 2 * 1000000U / SAMPLE_RATE + POLL_US)
#define PICTURE_LATE_MAX_US (ATI_CRTC_H_TOTAL * ATI_CRTC_V_TOTAL * 1000U / ATI_BOARD_REFERENCE_KHZ + POLL_US)

struct event {
	uint32_t due;
	uint32_t heard;
	uint32_t seen;
	bool is_requested;
	bool is_seen;
	bool is_heard;
};

static uint32_t sound_words[SOUND_WORDS];
static struct event events[EVENT_COUNT];

static uint32_t ticks_to_us(uint32_t ticks) {
	return (uint32_t) ((uint64_t) ticks * TICK_CLOCKS * 1000000 / REFERENCE_HZ);
}

static bool receiver_start(void) {
	static const struct {
		uint16_t address;
		uint16_t value;
	} REGISTERS[] = {
		{ TEAK_I2S2_CTRL, 0 },
		{ TEAK_I2S2_CSEL, TEAK_I2S2_CSEL_RXCLKSEL },
		{ TEAK_I2S2_NUM0, BIT_CLOCK_NUM },
		{ TEAK_I2S2_DEN0, BIT_CLOCK_DEN },
		{ TEAK_I2S2_TXCONF, TEAK_I2S2_TXCONF_PERIOD_CLOCKS_32 },
		{ TEAK_I2S2_RXCONF, TEAK_I2S2_RXCONF_PERIOD_CLOCKS_32 | TEAK_I2S2_RXCONF_EDGE | TEAK_I2S2_RXCONF_DEL },
		{ TEAK_I2S2_CTRL, TEAK_I2S2_CTRL_I2SON },
		{ TEAK_I2S2_CTRL, TEAK_I2S2_CTRL_I2SON | TEAK_I2S2_CTRL_I2STXSTART | TEAK_I2S2_CTRL_I2SRXSTART },
	};
	static const uint32_t OUTPUTS[] = {
		GPIO_I2S2_CLK0, GPIO_I2S2_TX, GPIO_I2S2_WA0, GPIO_I2S2_CLK1, GPIO_I2S2_WA1,
	};
	static const uint16_t SILENCE[2 * RX_RING_WORDS];
	for (size_t i = 0; i < ARRAY_SIZE(OUTPUTS); i++) {
		gpio_init_output(OUTPUTS[i], GPIO_OS_ALT0, GPIO_PS_ALT, false,
			GPIO_PPEN_PUSHPULL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OUTPUT_ENABLED);
	}
	gpio_init_input(GPIO_I2S2_RX, GPIO_IS_ALT0, GPIO_PS_ALT, GPIO_PDPU_PULLUP, GPIO_ENAQ_ON);
	if (!dsp_hw_write_data(TEAK_I2S2_RAM_BASE, SILENCE, ARRAY_SIZE(SILENCE)))
		return false;
	for (size_t i = 0; i < ARRAY_SIZE(REGISTERS); i++) {
		if (!dsp_hw_write_reg(REGISTERS[i].address, REGISTERS[i].value))
			return false;
	}
	return true;
}

/* Both halves of every word carry the number of the buffer. */
static uint32_t get_sound_word(uint32_t buffer) {
	return (buffer + 1) * 0x01010101U;
}

/* A refill during the play takes the processor longer than the sound may be late. */
static void sound_prepare(void) {
	for (uint32_t buffer = 0; buffer < SOUND_TOTAL; buffer++) {
		for (uint32_t i = 0; i < SOUND_WORDS; i++)
			sound_words[i] = get_sound_word(buffer);
		ati_write_words(SOUND + buffer * sizeof(sound_words), sound_words, SOUND_WORDS);
		test_watchdog_serve();
	}
}

static void sound_queue(uint32_t buffer) {
	ati_mm_write(W218X_AUDIO_TX_BUF_ADDR, (SOUND + buffer * sizeof(sound_words)) |
		(buffer == 0 ? W218X_AUDIO_TX_BUF_ADDR_TIMED : 0));
}

static void sound_configure(uint32_t start) {
	ati_mm_write(W218X_AUDIO_PORT2_ROUTE, W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK);
	ati_mm_write(W218X_AUDIO_PORT1_ROUTE, W218X_AUDIO_PORT1_ROUTE_EXT_CLOCK);
	ati_mm_write(W218X_AUDIO_PORT0_ROUTE, SOURCE_TRANSMITTER << W218X_AUDIO_PORT0_ROUTE_SRC_SEL_SHIFT);
	ati_mm_write(W218X_AUDIO_ROUTE_CNTL, W218X_AUDIO_ROUTE_CNTL_ROUTE_EN | GATES_TO_HOST);
	ati_mm_write(W218X_AUDIO_CLK_CNTL, 0);
	ati_mm_update(W218X_SSI_CNTL, W218X_SSI_CNTL_SLOTS, 0);
	ati_mm_write(W218X_I2S_FORMAT, W218X_I2S_FORMAT_UNK16 | (1U << W218X_I2S_FORMAT_MODE_SHIFT));
	ati_mm_write(W218X_AUDIO_TX_BUF_SIZE, SOUND_WORDS - 1);
	ati_mm_write(W218X_AUDIO_TX_START_TIME, start);
	for (uint32_t i = 0; i < SOUND_QUEUED; i++)
		sound_queue(i);
	ati_mm_write(W218X_AUDIO_ENABLE, W218X_AUDIO_ENABLE_I2S_EN);
}

static void update_picture(struct event *event, uint32_t index) {
	uint32_t now = ati_mm_read(W218X_TIMER_COUNT);
	if (!event->is_requested && (int32_t) (now - event->due) >= 0) {
		ati_mm_write(W218X_GRAPHIC_OFFSET, ATI_SRAM_BASE + (index + 1) * SURFACE_BYTES);
		ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL, ATI_GRAPHIC_LATCH_UPDATE);
		event->is_requested = true;
	} else if (event->is_requested && !event->is_seen &&
		(ati_mm_read(W218X_GRAPHIC_DB_BUF_CNTL) & W218X_GRAPHIC_DB_BUF_CNTL_UPDATE_DB_BUF_DONE) == 0) {
		event->seen = now - event->due;
		event->is_seen = true;
	}
}

static void update_sound(struct event *event, uint32_t index) {
	uint16_t word;
	if (event->is_heard || !dsp_hw_read_data(RX_RING, &word, 1))
		return;
	if (word != (uint16_t) get_sound_word(index * BUFFERS_PER_EVENT))
		return;
	event->heard = ati_mm_read(W218X_TIMER_COUNT) - event->due;
	event->is_heard = true;
}

static uint32_t run_events(void) {
	uint32_t start = ati_mm_read(W218X_TIMER_COUNT) + START_DELAY_TICKS;
	for (uint32_t i = 0; i < EVENT_COUNT; i++) {
		uint64_t samples = i * BUFFERS_PER_EVENT * SOUND_WORDS;
		events[i] = (struct event) { .due = start + (uint32_t) (samples * REFERENCE_HZ / (SAMPLE_RATE * TICK_CLOCKS)) };
	}
	sound_configure(start);
	uint32_t queued = SOUND_QUEUED;
	uint32_t index = 0;
	stopwatch_t started = stopwatch_get();
	while (index < EVENT_COUNT && stopwatch_elapsed_us(started) < EVENT_TIMEOUT_US) {
		test_watchdog_serve();
		uint32_t waiting = ati_mm_read(W218X_AUDIO_TX_LEVEL) & W218X_AUDIO_TX_LEVEL_WAITING;
		if (queued < SOUND_TOTAL && waiting < SOUND_QUEUED - 1)
			sound_queue(queued++);
		update_picture(&events[index], index);
		update_sound(&events[index], index);
		index += events[index].is_seen && events[index].is_heard;
	}
	return index;
}

int main(void) {
	test_start("ATI sound and picture");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	if (!test_check("DSP clock runs from the PLL", dsp_hw_clocks_select_pll()))
		return test_finish();
	if (!test_check("DSP boots", dsp_hw_reset()))
		return test_finish();
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!test_check("the DSP receives", receiver_start()))
		return test_finish();
	ati_mm_write(W218X_TIMER_PERIOD, TICK_CLOCKS - 1);
	ati_mm_write(W218X_TIMER_CNTL, W218X_TIMER_CNTL_TIMER_EN);
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	ati_sdram_start();
	sound_prepare();
	test_eq_u32("every event is heard and seen", EVENT_COUNT, run_events());
	for (uint32_t i = 0; i < EVENT_COUNT; i++) {
		uint32_t heard_us = ticks_to_us(events[i].heard);
		uint32_t seen_us = ticks_to_us(events[i].seen);
		printf("# event %lu: heard after %lu us, seen after %lu us\n", i, heard_us, seen_us);
		test_check("the sound is on the line at its time", heard_us <= SOUND_LATE_MAX_US);
		test_check("the display takes the picture within a frame", seen_us <= PICTURE_LATE_MAX_US);
	}
	ati_soft_reset();
	test_check("I2S stops", dsp_hw_write_reg(TEAK_I2S2_CTRL, 0));
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
