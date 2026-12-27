#include <pmb887x.h>
#include <gen/dsp.h>
#include <gen/peripheral/pmic/D1094XX.h>
#include <siemens/pasic.h>
#include <stopwatch.h>

#include "ati/common/ati.h"
#include "dsp/dsp-hw.h"
#include "test.h"

#define RING_WORDS 64U
#define RX_RING (TEAK_I2S2_RAM_BASE + RING_WORDS)
/* 104 MHz * 441 / 8125 / 4 is the bit clock of 44.1 kHz stereo. */
#define BIT_CLOCK_NUM (TEAK_I2S2_NUM0_FREF_CLOCK_104MHZ | 441U)
#define BIT_CLOCK_DEN 8125U
#define RECEIVE_MS 5U
#define TX_BUFFER ATI_SRAM_BASE
#define TX_BUFFER_WORDS 1024U
#define TX_BUFFER_COUNT 4U
#define TX_NUMBER (TX_BUFFER_WORDS - 1)
#define TX_LEFT 0x4000U
#define TX_RIGHT 0x6000U
#define HOST_WORD 0x9001U
/* The receiver starts one bit clock late for the words of the processor. */
#define RETURNED_WORD(index) (((HOST_WORD | ((index) << 4)) << 1 & 0xFFFFU) | 1U)
/* The receiver still moves while it stops, so the oldest ring words may be new ones. */
#define SEAM_WORDS 4U
#define SLOTS_RESET 4U
#define TX_CLOCK_DIVIDER 16U
#define FRAME_BITS 32U
/* With idle slots the first bit of a slot can repeat the idle line, depending on when the transmitter starts. */
#define SLOT_STABLE_BITS 0x7FFFU
#define PORT_ENABLE_SSI (W218X_AUDIO_ENABLE_SSI_SEL | W218X_AUDIO_ENABLE_SSI_EN)
#define FRAME_PULSE (TEAK_I2S2_CTRL_TXPCM | TEAK_I2S2_CTRL_RXPCM)
/* The first frame pulses come before the first SSI word. */
#define SSI_LEAD_WORDS 8U
#define SSI_RX_BUFFER (TX_BUFFER + TX_BUFFER_WORDS * 4)
#define SSI_RX_BUFFER_WORDS 256U
#define GATE_TO_HOST_1 (2U << W218X_AUDIO_ROUTE_CNTL_ROUTE0_SHIFT)
#define GATE_TO_HOST_5 (2U << W218X_AUDIO_ROUTE_CNTL_ROUTE4_SHIFT)
#define GATES_TO_HOST (GATE_TO_HOST_1 | GATE_TO_HOST_5)
#define GATES_HOST_DATA ((1U << W218X_AUDIO_ROUTE_CNTL_ROUTE0_SHIFT) | (1U << W218X_AUDIO_ROUTE_CNTL_ROUTE4_SHIFT))
#define GATES_ALL (W218X_AUDIO_ROUTE_CNTL_ROUTE0 | W218X_AUDIO_ROUTE_CNTL_ROUTE4 | W218X_AUDIO_ROUTE_CNTL_ROUTE6)

#define PASIC_RATE_8000_HZ 0U
#define PASIC_RATE_16000_HZ 3U
/* The value of the phone firmware: frames of 32 clocks. */
#define PASIC_I2S_FORMAT 0x72U
#define RX_CLOCK_LINE (2U << TEAK_I2S2_CSEL_RXCLKSEL_SHIFT)
#define CLOCK_SETTLE_MS 20U
#define RATE_WINDOW_US 50000U
#define RATE_TOLERANCE_PERCENT 2U

enum port_source {
	SOURCE_HOST = 0,
	SOURCE_AUDIO_CHIP = 1,
	SOURCE_TRANSMITTER = 2,
};

enum ssi_route {
	SSI_ROUTE_NONE = 0,
	SSI_ROUTE_HOST = 1,
	SSI_ROUTE_OTHER = 2,
};

enum ssi_word_length {
	SSI_WORD_LENGTH_16 = 0,
	SSI_WORD_LENGTH_8 = 1,
	SSI_WORD_LENGTH_13 = 2,
	SSI_WORD_LENGTH_14 = 3,
};

static uint16_t words[RING_WORDS];
static uint32_t clk_cntl_reset;

static void i2s_pins_configure(void) {
	static const uint32_t OUTPUTS[] = {
		GPIO_I2S2_CLK0, GPIO_I2S2_TX, GPIO_I2S2_WA0, GPIO_I2S2_CLK1, GPIO_I2S2_WA1,
	};
	for (size_t i = 0; i < ARRAY_SIZE(OUTPUTS); i++) {
		gpio_init_output(OUTPUTS[i], GPIO_OS_ALT0, GPIO_PS_ALT, false,
			GPIO_PPEN_PUSHPULL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OUTPUT_ENABLED);
	}
	gpio_init_input(GPIO_I2S2_RX, GPIO_IS_ALT0, GPIO_PS_ALT, GPIO_PDPU_PULLUP, GPIO_ENAQ_ON);
}

static bool i2s_configure(void) {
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
	};
	for (size_t i = 0; i < ARRAY_SIZE(REGISTERS); i++) {
		if (!dsp_hw_write_reg(REGISTERS[i].address, REGISTERS[i].value))
			return false;
	}
	for (size_t i = 0; i < RING_WORDS; i++)
		words[i] = HOST_WORD | (i << 4);
	return dsp_hw_write_data(TEAK_I2S2_RAM_BASE, words, RING_WORDS);
}

static bool word_is_idle(uint16_t word) {
	return word == 0 || word == UINT16_MAX;
}

static bool i2s_get_rx_position(uint16_t *position) {
	uint16_t value;
	if (!dsp_hw_read_reg(TEAK_I2S2_RWADDR, &value))
		return false;
	*position = (value & TEAK_I2S2_RWADDR_WRADDR) >> TEAK_I2S2_RWADDR_WRADDR_SHIFT;
	return true;
}

static bool i2s_run(uint16_t frame_mode, uint16_t directions, uint32_t port_enable) {
	uint16_t position;
	uint16_t ring[RING_WORDS];
	uint16_t stopped = TEAK_I2S2_CTRL_I2SON | frame_mode;
	uint16_t running = stopped | directions;
	bool started = dsp_hw_write_reg(TEAK_I2S2_CTRL, 0) &&
		dsp_hw_write_reg(TEAK_I2S2_CTRL, stopped) &&
		dsp_hw_write_reg(TEAK_I2S2_CTRL, running);
	if (!started)
		return false;
	ati_mm_write(W218X_AUDIO_ENABLE, port_enable);
	stopwatch_usleep_wd(RECEIVE_MS * 1000);
	bool received = dsp_hw_write_reg(TEAK_I2S2_CTRL, stopped) &&
		i2s_get_rx_position(&position) &&
		dsp_hw_read_data(RX_RING, ring, RING_WORDS);
	if (!received)
		return false;

	for (size_t i = 0; i < RING_WORDS; i++)
		words[i] = ring[(position + i) % RING_WORDS];
	printf("# oldest words:");
	for (size_t i = SEAM_WORDS; i < SEAM_WORDS + 8; i++)
		printf(" %04X", words[i]);
	printf("\n");
	return true;
}

static bool i2s_receive(uint16_t frame_mode, uint32_t port_enable) {
	return i2s_run(frame_mode, TEAK_I2S2_CTRL_I2STXSTART | TEAK_I2S2_CTRL_I2SRXSTART, port_enable);
}

static void port_configure(enum port_source source, bool ext_clock, uint32_t gates, uint32_t slot_count) {
	ati_soft_reset();
	/* The reset route of port 2 stops the clock of the audio chip. */
	ati_mm_write(W218X_AUDIO_PORT2_ROUTE, W218X_AUDIO_PORT2_ROUTE_EXT_CLOCK);
	ati_mm_write(W218X_AUDIO_PORT1_ROUTE, W218X_AUDIO_PORT1_ROUTE_EXT_CLOCK);
	ati_mm_write(W218X_AUDIO_PORT0_ROUTE, (source << W218X_AUDIO_PORT0_ROUTE_SRC_SEL_SHIFT) |
		(ext_clock ? W218X_AUDIO_PORT0_ROUTE_EXT_CLOCK : 0));
	ati_mm_write(W218X_AUDIO_ROUTE_CNTL, W218X_AUDIO_ROUTE_CNTL_ROUTE_EN | gates);
	ati_mm_write(W218X_AUDIO_CLK_CNTL, 0);
	ati_mm_update(W218X_SSI_CNTL, W218X_SSI_CNTL_SLOTS, (slot_count - 1) << W218X_SSI_CNTL_SLOTS_SHIFT);
	ati_mm_write(W218X_I2S_FORMAT, W218X_I2S_FORMAT_UNK16 | (1U << W218X_I2S_FORMAT_MODE_SHIFT));
	ati_mm_write(W218X_AUDIO_TX_BUF_SIZE, TX_BUFFER_WORDS - 1);
	for (uint32_t i = 0; i < TX_BUFFER_COUNT; i++)
		ati_mm_write(W218X_AUDIO_TX_BUF_ADDR, TX_BUFFER);
}

static void ssi_configure(enum ssi_route route, uint32_t slot_count, enum ssi_word_length length, uint32_t flags) {
	ati_mm_write(
		W218X_SSI_CNTL,
		W218X_SSI_CNTL_SSI_EN | flags | ((slot_count - 1) << W218X_SSI_CNTL_SLOTS_SHIFT) |
			(route << W218X_SSI_CNTL_ROUTE_SHIFT) | (length << W218X_SSI_CNTL_WORD_LEN_SHIFT)
	);
	/* The SSI route takes effect only with the next write of AUDIO_ROUTE_CNTL. */
	ati_mm_write(W218X_AUDIO_ROUTE_CNTL, ati_mm_read(W218X_AUDIO_ROUTE_CNTL));
}

static void test_host_words(void) {
	test_category("The ATI returns the words of the processor");
	port_configure(SOURCE_HOST, false, GATES_HOST_DATA | GATES_TO_HOST, 1);
	if (!test_check("the DSP receives", i2s_receive(0, W218X_AUDIO_ENABLE_I2S_EN)))
		return;
	uint32_t errors = 0;
	for (size_t i = SEAM_WORDS + 1; i < RING_WORDS; i++) {
		uint16_t index = (words[i - 1] - RETURNED_WORD(0)) / (RETURNED_WORD(1) - RETURNED_WORD(0)) + 1;
		errors += words[i] != RETURNED_WORD(index % RING_WORDS);
	}
	test_eq_u32("every word arrives in order", 0, errors);
}

static uint32_t count_wrong_transmitter_words(uint16_t inverted) {
	uint32_t errors = 0;
	uint16_t number = (words[SEAM_WORDS] ^ inverted) & TX_NUMBER;
	for (size_t i = SEAM_WORDS; i < RING_WORDS; i += 2, number++) {
		errors += (words[i] ^ inverted) != (TX_LEFT | number);
		errors += (words[i + 1] ^ inverted) != (TX_RIGHT | number);
	}
	return errors;
}

static void test_transmitter_words(void) {
	test_category("The ATI transmitter sends on the clock of the processor");
	port_configure(SOURCE_TRANSMITTER, false, GATES_TO_HOST, 1);
	if (!test_check("the DSP receives", i2s_receive(0, W218X_AUDIO_ENABLE_I2S_EN)))
		return;
	test_eq_u32("left and right words arrive in order", 0, count_wrong_transmitter_words(0));
}

static bool slot_is_idle(uint16_t word) {
	uint16_t bits = word & SLOT_STABLE_BITS;
	return bits == 0 || bits == SLOT_STABLE_BITS;
}

static void test_slots(void) {
	test_category("The reset value of SSI_CNTL makes frames of four slots");
	port_configure(SOURCE_TRANSMITTER, false, GATES_TO_HOST, SLOTS_RESET);
	if (!test_check("the DSP receives", i2s_receive(0, W218X_AUDIO_ENABLE_I2S_EN)))
		return;
	size_t first = SEAM_WORDS;
	while (first < SEAM_WORDS + SLOTS_RESET && slot_is_idle(words[first]))
		first++;
	uint32_t errors = 0;
	uint16_t expected = words[first] & SLOT_STABLE_BITS;
	for (size_t i = first; i < RING_WORDS; i++) {
		if ((i - first) % SLOTS_RESET != 0) {
			errors += !slot_is_idle(words[i]);
			continue;
		}
		errors += (words[i] & SLOT_STABLE_BITS) != expected;
		expected += SLOTS_RESET / 2;
	}
	test_eq_u32("one word of four arrives, the line is idle in the other slots", 0, errors);
}

static void test_gates(void) {
	static const struct {
		const char *name;
		uint32_t gates;
	} GATES[] = {
		{ "ROUTE0 bit 1 off", GATES_ALL & ~GATE_TO_HOST_1 },
		{ "ROUTE4 bit 5 off", GATES_ALL & ~GATE_TO_HOST_5 },
	};
	test_category("Closed gates");
	for (size_t i = 0; i < ARRAY_SIZE(GATES); i++) {
		port_configure(SOURCE_TRANSMITTER, false, GATES[i].gates, 1);
		if (!test_check("the DSP receives", i2s_receive(0, W218X_AUDIO_ENABLE_I2S_EN)))
			return;
		uint32_t active = 0;
		for (size_t word = SEAM_WORDS; word < RING_WORDS; word++)
			active += !word_is_idle(words[word]);
		test_eq_u32(GATES[i].name, 0, active);
	}
}

static void test_ssi_words(void) {
	static const struct {
		const char *name;
		uint32_t slot_count;
		enum ssi_word_length length;
		uint16_t half;
		uint32_t shift;
	} FORMATS[] = {
		{ "one slot sends the upper half of every word", 1, SSI_WORD_LENGTH_16, TX_LEFT, 1 },
		{ "two slots move the lower half to the processor", 2, SSI_WORD_LENGTH_16, TX_RIGHT, 1 },
		{ "14-bit words", 1, SSI_WORD_LENGTH_14, TX_LEFT, 3 },
		{ "13-bit words", 1, SSI_WORD_LENGTH_13, TX_LEFT, 4 },
		{ "8-bit words", 1, SSI_WORD_LENGTH_8, TX_LEFT, 9 },
	};
	test_category("The SSI transmitter sends one word per frame pulse");
	for (size_t i = 0; i < ARRAY_SIZE(FORMATS); i++) {
		port_configure(SOURCE_HOST, false, GATES_TO_HOST, FORMATS[i].slot_count);
		ssi_configure(SSI_ROUTE_HOST, FORMATS[i].slot_count, FORMATS[i].length, 0);
		if (!test_check("the DSP receives", i2s_receive(FRAME_PULSE, PORT_ENABLE_SSI)))
			return;
		uint32_t errors = 0;
		uint16_t number = (words[SSI_LEAD_WORDS] >> FORMATS[i].shift) & TX_NUMBER;
		for (size_t word = SSI_LEAD_WORDS; word < RING_WORDS; word++, number++)
			errors += words[word] != (uint16_t) ((FORMATS[i].half | number) << FORMATS[i].shift);
		test_eq_u32(FORMATS[i].name, 0, errors);
	}
}

static void test_ssi_routes(void) {
	static const enum ssi_route CLOSED[] = { SSI_ROUTE_NONE, SSI_ROUTE_OTHER };
	test_category("Other SSI routes send nothing to the processor");
	for (size_t i = 0; i < ARRAY_SIZE(CLOSED); i++) {
		port_configure(SOURCE_HOST, false, GATES_TO_HOST, 1);
		ssi_configure(CLOSED[i], 1, SSI_WORD_LENGTH_16, 0);
		if (!test_check("the DSP receives", i2s_receive(FRAME_PULSE, PORT_ENABLE_SSI)))
			return;
		uint32_t active = 0;
		for (size_t word = SEAM_WORDS; word < RING_WORDS; word++)
			active += !word_is_idle(words[word]);
		test_eq_u32("the line is idle", 0, active);
	}
}

static void test_ssi_receiver(void) {
	static const struct {
		const char *name;
		enum ssi_route route;
		bool ati_clock;
		bool has_buffers;
		bool has_data;
		bool is_silent;
	} CASES[] = {
		{ "words of the processor arrive", SSI_ROUTE_HOST, true, true, true, false },
		{ "another route receives zeros", SSI_ROUTE_OTHER, true, true, false, false },
		{ "nothing arrives without the ATI clock", SSI_ROUTE_HOST, false, false, false, false },
		{ "zeros of the processor arrive as zeros", SSI_ROUTE_HOST, true, true, false, true },
	};
	static const uint16_t ZEROS[RING_WORDS];
	static const uint16_t HOST_WORDS[RING_WORDS] = { [0 ... RING_WORDS - 1] = HOST_WORD };
	test_category("The SSI receiver samples on the clock of the ATI");
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		port_configure(SOURCE_HOST, false, GATES_ALL, 1);
		if (CASES[i].ati_clock)
			ati_mm_write(W218X_AUDIO_CLK_CNTL, clk_cntl_reset);
		ssi_configure(CASES[i].route, 1, SSI_WORD_LENGTH_16, W218X_SSI_CNTL_RX_EN);
		for (uint32_t word = 0; word < SSI_RX_BUFFER_WORDS; word++)
			ati_write32(SSI_RX_BUFFER + word * 4, 0);
		ati_mm_write(W218X_AUDIO_RX_BUF_SIZE, SSI_RX_BUFFER_WORDS - 1);
		ati_mm_write(W218X_AUDIO_RX_BUF_ADDR, SSI_RX_BUFFER);
		const uint16_t *host_words = CASES[i].is_silent ? ZEROS : HOST_WORDS;
		if (!test_check("the DSP words load", dsp_hw_write_data(TEAK_I2S2_RAM_BASE, host_words, RING_WORDS)))
			return;
		if (!test_check("the DSP sends", i2s_receive(0, PORT_ENABLE_SSI)))
			return;
		uint32_t buffers = ati_mm_read(W218X_AUDIO_RX_LEVEL) & W218X_AUDIO_RX_LEVEL_DONE;
		uint32_t active = 0;
		for (uint32_t word = 0; word < SSI_RX_BUFFER_WORDS; word++)
			active += ati_read(SSI_RX_BUFFER + word * 4) != 0;
		printf("# %lu buffers, %lu words with data\n", buffers, active);
		test_check(CASES[i].name, (buffers != 0) == CASES[i].has_buffers && (active != 0) == CASES[i].has_data);
	}
}

static void port0_set_format(uint32_t route, uint32_t flags) {
	ati_mm_update(W218X_AUDIO_PORT0_ROUTE, 0, route);
	ati_mm_write(W218X_AUDIO_PORT_FLAGS, flags);
	ati_mm_write(W218X_AUDIO_ROUTE_CNTL, ati_mm_read(W218X_AUDIO_ROUTE_CNTL));
}

static void test_format_on_host_clock(void) {
	static const struct {
		const char *name;
		uint32_t route;
		uint32_t flags;
		uint16_t inverted;
	} CASES[] = {
		{ "FMT29 inverts the data", W218X_AUDIO_PORT0_ROUTE_FMT29, 0, UINT16_MAX },
		{ "FMT30 changes nothing", W218X_AUDIO_PORT0_ROUTE_FMT30, 0, 0 },
		{ "FMT31 changes nothing", W218X_AUDIO_PORT0_ROUTE_FMT31, 0, 0 },
		{ "PORT0_FLAGS change nothing", 0, W218X_AUDIO_PORT_FLAGS_PORT0_FLAGS, 0 },
	};
	test_category("Format bits of port 0 on the clock of the processor");
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		port_configure(SOURCE_TRANSMITTER, false, GATES_TO_HOST, 1);
		port0_set_format(CASES[i].route, CASES[i].flags);
		if (!test_check("the DSP receives", i2s_receive(0, W218X_AUDIO_ENABLE_I2S_EN)))
			return;
		test_eq_u32(CASES[i].name, 0, count_wrong_transmitter_words(CASES[i].inverted));
	}
}

static void transmitter_clock_start(void) {
	ati_mm_write(W218X_I2S_DAC_CNTL, (TX_CLOCK_DIVIDER - 1) << W218X_I2S_DAC_CNTL_CLK0_DIV_SHIFT);
	ati_mm_write(W218X_AUDIO_CLK_CNTL, W218X_AUDIO_CLK_CNTL_CLK_ON | W218X_AUDIO_CLK_CNTL_CLK0_ON |
		W218X_AUDIO_CLK_CNTL_UNK3 | W218X_AUDIO_CLK_CNTL_UNK7 | (1U << W218X_AUDIO_CLK_CNTL_UNK10_SHIFT) |
		W218X_AUDIO_CLK_CNTL_UNK15 | W218X_AUDIO_CLK_CNTL_UNK16);
	ati_mm_write(W218X_I2S_CLOCK, W218X_I2S_CLOCK_DIV_EN | (1U << W218X_I2S_CLOCK_DIV_SHIFT));
}

static uint32_t get_transmitter_frame(size_t first_word, uint32_t bit_offset) {
	uint64_t bits = 0;
	for (size_t i = 0; i < 4; i++)
		bits = (bits << 16) | words[first_word + i];
	return (uint32_t) (bits >> (FRAME_BITS - bit_offset));
}

static bool has_transmitter_frames_at(uint32_t bit_offset, uint32_t inverted) {
	uint32_t frame = get_transmitter_frame(SEAM_WORDS, bit_offset) ^ inverted;
	uint32_t number = frame & TX_NUMBER;
	for (size_t i = SEAM_WORDS; i + 4 <= RING_WORDS; i += 2, number++) {
		frame = get_transmitter_frame(i, bit_offset) ^ inverted;
		if (frame != (((TX_LEFT | number) << 16) | TX_RIGHT | number))
			return false;
	}
	return true;
}

/* The start of the transmitter decides at which bit of a received word its frames begin. */
static bool has_transmitter_frames(uint32_t inverted) {
	for (uint32_t bit_offset = 0; bit_offset < FRAME_BITS; bit_offset++) {
		if (has_transmitter_frames_at(bit_offset, inverted))
			return true;
	}
	return false;
}

static void test_format_on_transmitter_clock(void) {
	static const struct {
		const char *name;
		uint32_t route;
		uint32_t flags;
		uint32_t inverted;
		uint16_t clock_edge;
		bool has_frames;
	} CASES[] = {
		{ "the frames arrive in order", 0, 0, 0, TEAK_I2S2_RXCONF_EDGE, true },
		{ "but not on the other clock edge", 0, 0, 0, 0, false },
		{ "FMT31 inverts the bit clock: the edge is wrong", W218X_AUDIO_PORT0_ROUTE_FMT31, 0, 0,
			TEAK_I2S2_RXCONF_EDGE, false },
		{ "and the other edge is right", W218X_AUDIO_PORT0_ROUTE_FMT31, 0, 0, 0, true },
		{ "FMT29 inverts the data", W218X_AUDIO_PORT0_ROUTE_FMT29, 0, UINT32_MAX, TEAK_I2S2_RXCONF_EDGE, true },
		{ "FMT30 changes nothing", W218X_AUDIO_PORT0_ROUTE_FMT30, 0, 0, TEAK_I2S2_RXCONF_EDGE, true },
		{ "PORT0_FLAGS change nothing", 0, W218X_AUDIO_PORT_FLAGS_PORT0_FLAGS, 0, TEAK_I2S2_RXCONF_EDGE, true },
	};
	test_category("Format bits of port 0 on the clock of the transmitter");
	gpio_init_input(GPIO_I2S2_CLK1, GPIO_IS_ALT0, GPIO_PS_ALT, GPIO_PDPU_PULLUP, GPIO_ENAQ_ON);
	gpio_init_input(GPIO_I2S2_WA1, GPIO_IS_ALT0, GPIO_PS_ALT, GPIO_PDPU_PULLUP, GPIO_ENAQ_ON);
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		port_configure(SOURCE_TRANSMITTER, true, GATES_TO_HOST, 1);
		transmitter_clock_start();
		port0_set_format(CASES[i].route, CASES[i].flags);
		uint16_t receive_format = TEAK_I2S2_RXCONF_PERIOD_CLOCKS_32 | TEAK_I2S2_RXCONF_DEL | CASES[i].clock_edge;
		bool is_configured = dsp_hw_write_reg(TEAK_I2S2_CTRL, 0) &&
			dsp_hw_write_reg(TEAK_I2S2_CSEL, RX_CLOCK_LINE) && dsp_hw_write_reg(TEAK_I2S2_RXCONF, receive_format);
		bool is_received = is_configured && i2s_run(0, TEAK_I2S2_CTRL_I2SRXSTART, W218X_AUDIO_ENABLE_I2S_EN);
		if (!test_check("the DSP receives", is_received))
			break;
		test_eq_u32(CASES[i].name, CASES[i].has_frames, has_transmitter_frames(CASES[i].inverted));
	}
	ati_mm_write(W218X_AUDIO_PORT_FLAGS, 0);
	const uint16_t reset_format = TEAK_I2S2_RXCONF_PERIOD_CLOCKS_32 | TEAK_I2S2_RXCONF_EDGE | TEAK_I2S2_RXCONF_DEL;
	test_check("the receiver gets its format back",
		dsp_hw_write_reg(TEAK_I2S2_CTRL, 0) && dsp_hw_write_reg(TEAK_I2S2_RXCONF, reset_format));
}

#ifdef BOARD_PMIC_TYPE_D1094XX
static bool audio_chip_configure(void) {
	return pasic_init() &&
		pasic_register_write(D1094XX_I2S_TX_CONTROL, PASIC_I2S_FORMAT) &&
		pasic_register_write(D1094XX_ADC_CONTROL, D1094XX_ADC_CONTROL_EN);
}

static bool i2s_measure_rate(uint32_t *words_per_second) {
	uint16_t previous;
	if (!i2s_get_rx_position(&previous))
		return false;
	stopwatch_t start = stopwatch_get();
	uint32_t elapsed_us = 0;
	uint32_t count = 0;
	while (elapsed_us < RATE_WINDOW_US) {
		uint16_t position;
		if (!i2s_get_rx_position(&position))
			return false;
		elapsed_us = stopwatch_elapsed_us(start);
		count += (position - previous) % RING_WORDS;
		previous = position;
	}
	*words_per_second = (uint64_t) count * 1000000 / elapsed_us;
	return true;
}

static bool i2s_slave_start(void) {
	return dsp_hw_write_reg(TEAK_I2S2_CTRL, 0) &&
		dsp_hw_write_reg(TEAK_I2S2_CSEL, RX_CLOCK_LINE) &&
		dsp_hw_write_reg(TEAK_I2S2_CTRL, TEAK_I2S2_CTRL_I2SON) &&
		dsp_hw_write_reg(TEAK_I2S2_CTRL, TEAK_I2S2_CTRL_I2SON | TEAK_I2S2_CTRL_I2SRXSTART);
}

static void test_audio_chip_clock(void) {
	static const struct {
		const char *name;
		uint8_t rate_code;
		uint8_t mode;
		uint32_t words_per_second;
	} CLOCKS[] = {
		{ "8 kHz stereo", PASIC_RATE_8000_HZ, 0, 16000 },
		{ "16 kHz stereo", PASIC_RATE_16000_HZ, 0, 32000 },
		{ "no clock from the audio chip", PASIC_RATE_16000_HZ, D1094XX_STEREO_MODE_TX_EXT_CLOCK, 0 },
	};
	test_category("The processor receives on the clock of the audio chip");
	if (!test_check("the audio chip configures", audio_chip_configure()))
		return;
	gpio_init_input(GPIO_I2S2_CLK1, GPIO_IS_ALT0, GPIO_PS_ALT, GPIO_PDPU_PULLUP, GPIO_ENAQ_ON);
	gpio_init_input(GPIO_I2S2_WA1, GPIO_IS_ALT0, GPIO_PS_ALT, GPIO_PDPU_PULLUP, GPIO_ENAQ_ON);
	port_configure(SOURCE_AUDIO_CHIP, true, GATES_ALL, 1);
	for (size_t i = 0; i < ARRAY_SIZE(CLOCKS); i++) {
		uint32_t rate = 0;
		bool configured = pasic_adc_sample_rate_set(CLOCKS[i].rate_code) &&
			pasic_register_write(D1094XX_STEREO_MODE, D1094XX_STEREO_MODE_UNK0 | CLOCKS[i].mode);
		stopwatch_msleep_wd(CLOCK_SETTLE_MS);
		if (!test_check("the clock is measured", configured && i2s_slave_start() && i2s_measure_rate(&rate)))
			return;
		uint32_t tolerance = CLOCKS[i].words_per_second * RATE_TOLERANCE_PERCENT / 100;
		printf("# %lu words/s\n", rate);
		test_check(CLOCKS[i].name, rate + tolerance >= CLOCKS[i].words_per_second &&
			rate <= CLOCKS[i].words_per_second + tolerance);
	}
	test_check("the audio chip stops", pasic_register_write(D1094XX_ADC_CONTROL, 0));
}
#else
static void test_audio_chip_clock(void) {
	test_skip("clock of the audio chip", "the board has no D1094xx");
}
#endif

int main(void) {
	test_start("ATI audio output to the processor");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;
	if (!test_check("DSP clock runs from the PLL", dsp_hw_clocks_select_pll()))
		return test_finish();
	if (!test_check("DSP boots", dsp_hw_reset()))
		return test_finish();
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	clk_cntl_reset = ati_mm_read(W218X_AUDIO_CLK_CNTL);
	i2s_pins_configure();
	if (!test_check("I2S configures", i2s_configure()))
		return test_finish();
	for (uint32_t i = 0; i < TX_BUFFER_WORDS; i++)
		ati_write32(TX_BUFFER + i * 4, ((TX_LEFT | i) << 16) | TX_RIGHT | i);

	test_host_words();
	test_transmitter_words();
	test_slots();
	test_gates();
	test_ssi_words();
	test_ssi_routes();
	test_ssi_receiver();
	test_format_on_host_clock();
	test_format_on_transmitter_clock();
	test_audio_chip_clock();

	ati_soft_reset();
	test_check("I2S stops", dsp_hw_write_reg(TEAK_I2S2_CTRL, 0));
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
