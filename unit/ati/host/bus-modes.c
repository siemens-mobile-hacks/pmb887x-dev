#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define WRAP_BYTES 0x1000U
#define FILL(word) (0x11223344U + ((word) * 0x01010101U))
#define DATA(word) (0xA0B0C0D0U + ((word) * 0x01010101U))
#define BURST_WORDS 4U
#define RECTANGLE_PITCH 0x40U
#define RECTANGLE_ROW_HALFWORDS 4U
#define RECTANGLE_HEADER ((RECTANGLE_ROW_HALFWORDS << 8) | (RECTANGLE_PITCH >> 2))
#define OLD_ADDRESS (ATI_SRAM_BASE + 0x200U)
#define OLD_WORD 0x77665544U
#define OLD_ODD_WORD 0x66554433U
#define MODE_RESET_TIMEOUT_US 40000U
#define FETCH_US 20U
#define BAM_RESERVED (6U << W218X_HOST_INDEX_BAM_SHIFT)
#define BAM_COUNT 8U

struct channel {
	const char *name;
	uint32_t address_index;
	uint32_t data_index;
	uint8_t ready;
	uint8_t trigger;
};

static const struct channel CHANNELS[] = {
	{ "A", W218X_CFG_IND_ADDR_A_0, W218X_CFG_IND_DATA_A_0, W218X_CFG_INTF_CNTL_RD_DATA_RDY_A,
		W218X_CFG_INTF_CNTL_RD_FETCH_TRIGGER_A },
	{ "B", W218X_CFG_IND_ADDR_B_0, W218X_CFG_IND_DATA_B_0, W218X_CFG_INTF_CNTL_RD_DATA_RDY_B,
		W218X_CFG_INTF_CNTL_RD_FETCH_TRIGGER_B },
};

static uint32_t read_next_dword(void) {
	ati_wait_read_ready();
	return MMIO32(ati_board_data_window);
}

static void fill_words(uint32_t offset, uint32_t count) {
	for (uint32_t i = 0; i < count; i++)
		ati_write32(ATI_SRAM_BASE + offset + i * 4, FILL(i));
}

static void write_burst(uint32_t bam, uint32_t offset) {
	ati_address_write(bam, ATI_SRAM_BASE + offset);
	for (uint32_t i = 0; i < BURST_WORDS; i++)
		MMIO32(ati_board_data_window) = DATA(i);
}

static void read_burst(uint32_t bam, uint32_t offset, uint32_t *words) {
	ati_address_write(bam, ATI_SRAM_BASE + offset);
	for (uint32_t i = 0; i < BURST_WORDS; i++)
		words[i] = read_next_dword();
}

static void check_linear_mode(uint32_t mode) {
	const uint32_t number = mode >> W218X_HOST_INDEX_BAM_SHIFT;
	char name[80];
	uint32_t words[BURST_WORDS];
	static const uint32_t EXPECTED[BURST_WORDS] = { DATA(0), DATA(1), DATA(2), DATA(3) };
	fill_words(0, BURST_WORDS);
	write_burst(mode, 0);
	ati_read_words(ATI_SRAM_BASE, words, BURST_WORDS);
	snprintf(name, sizeof(name), "BAM %lu writes consecutive dwords", number);
	test_eq_memory(name, EXPECTED, words, sizeof(EXPECTED));
	read_burst(mode, 0, words);
	snprintf(name, sizeof(name), "BAM %lu reads consecutive dwords", number);
	test_eq_memory(name, EXPECTED, words, sizeof(EXPECTED));
}

static void test_wrap_mode(void) {
	test_category("BAM 4, address wrapping");
	uint32_t words[BURST_WORDS];
	ati_mm_write(W218X_WRAP_BUF_A, ATI_SRAM_BASE);
	fill_words(0, 2);
	write_burst(W218X_HOST_INDEX_BAM_WRAP, WRAP_BYTES - 8);
	test_eq_u32("the mode sets INTF_CNTL.RING_BUF_A", W218X_CFG_INTF_CNTL_RING_BUF_A,
		ati_cfg_read(W218X_CFG_INTF_CNTL) & W218X_CFG_INTF_CNTL_RING_BUF_A);
	ati_read_words(ATI_SRAM_BASE + WRAP_BYTES - 8, words, 2);
	ati_read_words(ATI_SRAM_BASE, words + 2, 2);
	static const uint32_t EXPECTED[BURST_WORDS] = { DATA(0), DATA(1), DATA(2), DATA(3) };
	test_eq_memory("a write burst wraps to the start of the window", EXPECTED, words, sizeof(EXPECTED));
	read_burst(W218X_HOST_INDEX_BAM_WRAP, WRAP_BYTES - 8, words);
	test_eq_memory("a read burst wraps to the start of the window", EXPECTED, words, sizeof(EXPECTED));
}

static void test_sustain_mode(void) {
	test_category("BAM 5, sustained address");
	uint32_t words[BURST_WORDS];
	fill_words(0, 2);
	read_burst(W218X_HOST_INDEX_BAM_SUSTAIN, 0, words);
	static const uint32_t EXPECTED[BURST_WORDS] = { FILL(0), FILL(0), FILL(0), FILL(0) };
	test_eq_memory("every dword read returns the addressed dword", EXPECTED, words, sizeof(EXPECTED));
	write_burst(W218X_HOST_INDEX_BAM_SUSTAIN, 0);
	test_eq_u32("the mode sets BUS_CNTL.EN_SUSTAIN_DWORD_ADDR_A", W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_A,
		ati_cfg_read(W218X_CFG_BUS_CNTL) & W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_A);
	test_eq_u32("writes leave the last halfword in the low half", (FILL(0) & 0xFFFF0000) | (DATA(3) >> 16),
		ati_read(ATI_SRAM_BASE));
	test_eq_u32("the next dword is untouched", FILL(1), ati_read(ATI_SRAM_BASE + 4));
}

static void test_other_modes(void) {
	test_category("BAM 3, 6 and 7");
	check_linear_mode(W218X_HOST_INDEX_BAM_RECTANGLE);
	ati_address_write(W218X_HOST_INDEX_BAM_RECTANGLE, ATI_SRAM_BASE);
	test_eq_u32("BAM 3 only sets BUS_CNTL.RECTANGLE_ACCESS", W218X_CFG_BUS_CNTL_RECTANGLE_ACCESS,
		ati_cfg_read(W218X_CFG_BUS_CNTL) & W218X_CFG_BUS_CNTL_RECTANGLE_ACCESS);
	ati_soft_reset();
	check_linear_mode(BAM_RESERVED);
	check_linear_mode(W218X_HOST_INDEX_BAM_WORD);
}

static void test_mode_readback(void) {
	test_category("Mode in the status port");
	uint32_t errors = 0;
	for (uint32_t number = 0; number < BAM_COUNT; number++) {
		uint32_t mode = number << W218X_HOST_INDEX_BAM_SHIFT;
		ati_soft_reset();
		ati_address_write(mode, ATI_SRAM_BASE);
		uint32_t expected = mode == W218X_HOST_INDEX_BAM_WORD ? 0 : mode;
		uint32_t actual = ati_status_read() & W218X_HOST_INDEX_BAM;
		if (actual == expected)
			continue;
		printf("# BAM %lu reads 0x%02lX\n", number, actual);
		errors++;
	}
	ati_soft_reset();
	test_eq_u32("the status port returns the mode, BAM 7 reads 0", 0, errors);
}

static void test_rectangle_read(void) {
	test_category("RECTANGLE_ACCESS reads");
	uint32_t words[BURST_WORDS];
	fill_words(0, 2);
	ati_write32(ATI_SRAM_BASE + RECTANGLE_PITCH, DATA(0));
	ati_write32(ATI_SRAM_BASE + RECTANGLE_PITCH + 4, DATA(1));
	uint8_t cpu_defaults = ati_cfg_read(W218X_CFG_CPU_DEFAULTS);
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, cpu_defaults | W218X_CFG_CPU_DEFAULTS_UPDATE_RECTANGLE_PARAM);
	uint8_t bus_cntl = ati_cfg_read(W218X_CFG_BUS_CNTL);
	ati_cfg_write(W218X_CFG_BUS_CNTL, bus_cntl | W218X_CFG_BUS_CNTL_RECTANGLE_ACCESS);
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, ATI_SRAM_BASE);
	MMIO16(ati_board_data_window) = RECTANGLE_HEADER;
	for (uint32_t i = 0; i < BURST_WORDS; i++)
		words[i] = read_next_dword();
	static const uint32_t EXPECTED[BURST_WORDS] = { FILL(0), FILL(1), DATA(0), DATA(1) };
	test_eq_memory("two rows of four halfwords are read at PITCH", EXPECTED, words, sizeof(EXPECTED));
	ati_soft_reset();
}

static void prepare_old_word(void) {
	ati_soft_reset();
	fill_words(0, BURST_WORDS);
	ati_write32(OLD_ADDRESS, OLD_WORD);
	ati_read(OLD_ADDRESS);
}

static void test_status_before_config(void) {
	test_category("Status read followed by a configuration read");
	prepare_old_word();
	ati_cfg_read(W218X_CFG_BUS_CNTL);
	ati_status_read();
	test_eq_u32("configuration, then status: the next read is right", FILL(0), ati_read(ATI_SRAM_BASE));

	prepare_old_word();
	ati_status_read();
	ati_cfg_write(W218X_CFG_SCRATCH, 0);
	test_eq_u32("status, then a configuration write: the next read is right", FILL(0), ati_read(ATI_SRAM_BASE));

	prepare_old_word();
	ati_status_read();
	ati_cfg_read(W218X_CFG_BUS_CNTL);
	uint32_t timeouts = ati_read_timeouts;
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, ATI_SRAM_BASE);
	uint32_t first = read_next_dword();
	uint32_t second = read_next_dword();
	test_eq_u32("status, then configuration: RD_DATA_RDY does not come", 1, ati_read_timeouts - timeouts);
	test_eq_u32("the window returns the word of the previous read", OLD_WORD, first);
	test_eq_u32("the second dword is right", FILL(1), second);
	ati_read_timeouts = timeouts;
}

static void write_channel_address(const struct channel *channel, uint32_t bam, uint32_t address) {
	ati_select(channel->address_index, bam);
	MMIO32(ati_board_data_window) = address;
}

static void read_channel_b(uint32_t mode, uint32_t offset, uint32_t *words) {
	write_channel_address(&CHANNELS[1], mode, ATI_SRAM_BASE + offset);
	for (uint32_t i = 0; i < BURST_WORDS; i++)
		words[i] = read_next_dword();
}

static void test_channel_b_modes(void) {
	test_category("Modes selected with a channel B address");
	uint32_t words[BURST_WORDS];
	ati_soft_reset();
	fill_words(0, BURST_WORDS);
	ati_write32(ATI_SRAM_BASE + WRAP_BYTES - 8, DATA(0));
	ati_write32(ATI_SRAM_BASE + WRAP_BYTES - 4, DATA(1));
	ati_mm_write(W218X_WRAP_BUF_B, ATI_SRAM_BASE);
	read_channel_b(W218X_HOST_INDEX_BAM_WRAP, WRAP_BYTES - 8, words);
	static const uint32_t WRAPPED[BURST_WORDS] = { DATA(0), DATA(1), FILL(0), FILL(1) };
	test_eq_memory("BAM 4 wraps inside WRAP_BUF_B", WRAPPED, words, sizeof(WRAPPED));
	test_eq_u32("BAM 4 sets only RING_BUF_B", W218X_CFG_INTF_CNTL_RING_BUF_B,
		ati_cfg_read(W218X_CFG_INTF_CNTL) & (W218X_CFG_INTF_CNTL_RING_BUF_A | W218X_CFG_INTF_CNTL_RING_BUF_B));

	ati_soft_reset();
	read_channel_b(W218X_HOST_INDEX_BAM_SUSTAIN, 0, words);
	static const uint32_t SUSTAINED[BURST_WORDS] = { FILL(0), FILL(0), FILL(0), FILL(0) };
	test_eq_memory("BAM 5 repeats the addressed dword", SUSTAINED, words, sizeof(SUSTAINED));
	test_eq_u32("BAM 5 sets only EN_SUSTAIN_DWORD_ADDR_B", W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_B,
		ati_cfg_read(W218X_CFG_BUS_CNTL) &
			(W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_A | W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_B));

	ati_soft_reset();
	read_channel_b(W218X_HOST_INDEX_BAM_RECTANGLE, 0, words);
	static const uint32_t LINEAR[BURST_WORDS] = { FILL(0), FILL(1), FILL(2), FILL(3) };
	test_eq_memory("BAM 3 reads consecutive dwords", LINEAR, words, sizeof(LINEAR));
	test_eq_u32("BAM 3 leaves RECTANGLE_ACCESS clear", 0,
		ati_cfg_read(W218X_CFG_BUS_CNTL) & W218X_CFG_BUS_CNTL_RECTANGLE_ACCESS);
}

static void test_read_fetch(void) {
	test_category("Read fetch");
	const uint8_t both_ready = W218X_CFG_INTF_CNTL_RD_DATA_RDY_A | W218X_CFG_INTF_CNTL_RD_DATA_RDY_B;
	for (uint32_t i = 0; i < ARRAY_SIZE(CHANNELS); i++) {
		const struct channel *channel = &CHANNELS[i];
		printf("# channel %s\n", channel->name);
		prepare_old_word();
		write_channel_address(channel, W218X_HOST_INDEX_BAM_DWORD, ATI_SRAM_BASE);
		test_check("polling the status port fetches the dword", ati_wait_read_ready());
		test_eq_u32("INTF_CNTL reports it for this channel", channel->ready,
			ati_cfg_read(W218X_CFG_INTF_CNTL) & both_ready);
		ati_select(channel->data_index, W218X_HOST_INDEX_BAM_DWORD);
		test_eq_u32("the window returns the dword", FILL(0), MMIO32(ati_board_data_window));
		test_eq_u32("the read clears the report", 0, ati_cfg_read(W218X_CFG_INTF_CNTL) & both_ready);

		prepare_old_word();
		write_channel_address(channel, W218X_HOST_INDEX_BAM_DWORD, OLD_ADDRESS);
		read_next_dword();
		uint8_t control = ati_cfg_read(W218X_CFG_INTF_CNTL);
		write_channel_address(channel, W218X_HOST_INDEX_BAM_DWORD, ATI_SRAM_BASE);
		ati_cfg_write(W218X_CFG_INTF_CNTL, control | channel->trigger);
		stopwatch_usleep_wd(FETCH_US);
		ati_select(channel->data_index, W218X_HOST_INDEX_BAM_DWORD);
		test_eq_u32("RD_FETCH_TRIGGER without a poll leaves the previous dword in the window", OLD_WORD,
			MMIO32(ati_board_data_window));
	}
}

static void leave_unread_dword(const struct channel *channel) {
	prepare_old_word();
	ati_write32(OLD_ADDRESS + 4, OLD_ODD_WORD);
	ati_read(OLD_ADDRESS + 4);
	write_channel_address(channel, W218X_HOST_INDEX_BAM_DWORD, ATI_SRAM_BASE);
	ati_wait_read_ready();
}

static uint32_t read_window(uint32_t address) {
	ati_address_write(W218X_HOST_INDEX_BAM_DWORD, address);
	return read_next_dword();
}

static void test_unread_dword(void) {
	test_category("Fetched dword that nobody read");
	uint32_t timeouts = ati_read_timeouts;
	leave_unread_dword(&CHANNELS[0]);
	test_eq_u32("the next read of an even dword returns it", FILL(0), read_window(ATI_SRAM_BASE + 8));
	test_eq_u32("RD_DATA_RDY was set for it", timeouts, ati_read_timeouts);
	test_eq_u32("the read after it is right", FILL(2), read_window(ATI_SRAM_BASE + 8));

	leave_unread_dword(&CHANNELS[0]);
	test_eq_u32("the next read of an odd dword returns the last odd one", OLD_ODD_WORD,
		read_window(ATI_SRAM_BASE + 4));
	test_eq_u32("RD_DATA_RDY does not come for it", timeouts + 1, ati_read_timeouts);
	test_eq_u32("the read after it is right", FILL(1), read_window(ATI_SRAM_BASE + 4));
	ati_read_timeouts = timeouts;

	leave_unread_dword(&CHANNELS[1]);
	test_eq_u32("one of channel B sets RD_DATA_RDY for channel A too early: the last even dword", OLD_WORD,
		read_window(ATI_SRAM_BASE + 8));
	leave_unread_dword(&CHANNELS[1]);
	test_eq_u32("the last odd dword", OLD_ODD_WORD, read_window(ATI_SRAM_BASE + 4));
}

static bool wait_mode_reset(void) {
	stopwatch_t started = stopwatch_get();
	while ((ati_status_read() & W218X_HOST_INDEX_BAM) != 0) {
		if (stopwatch_elapsed_us(started) > MODE_RESET_TIMEOUT_US)
			return false;
	}
	return true;
}

static bool is_interrupt_pending(void) {
	return (ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT) != 0;
}

static void acknowledge_new_interrupt(void) {
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT);
	stopwatch_t started = stopwatch_get();
	while (!is_interrupt_pending() && stopwatch_elapsed_us(started) < MODE_RESET_TIMEOUT_US)
		test_watchdog_serve();
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CRTC_VBLANK_STAT);
}

static bool does_interrupt_reset_mode(const struct channel *channel, uint32_t mode) {
	acknowledge_new_interrupt();
	write_channel_address(channel, mode, ATI_SRAM_BASE);
	bool is_reset = wait_mode_reset();
	(void) MMIO32(ati_board_data_window);
	return is_reset;
}

static void test_interrupt_mode_reset(void) {
	test_category("EN_INT_TO_RST_INDIRECT_MODES");
	static const uint32_t RESET_MODES[] = {
		W218X_HOST_INDEX_BAM_PREFETCH, W218X_HOST_INDEX_BAM_RECTANGLE, W218X_HOST_INDEX_BAM_WRAP,
		W218X_HOST_INDEX_BAM_SUSTAIN, BAM_RESERVED,
	};
	const uint8_t interface_modes = W218X_CFG_INTF_CNTL_RING_BUF_A | W218X_CFG_INTF_CNTL_RING_BUF_B;
	const uint8_t bus_modes = W218X_CFG_BUS_CNTL_RECTANGLE_ACCESS | W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_A |
		W218X_CFG_BUS_CNTL_EN_SUSTAIN_DWORD_ADDR_B;
	ati_soft_reset();
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_CRTC_VBLANK_INT_EN);
	test_check("an interrupt keeps the mode while the bit is clear",
		!does_interrupt_reset_mode(&CHANNELS[0], W218X_HOST_INDEX_BAM_SUSTAIN) && is_interrupt_pending());

	ati_mm_update(W218X_CIF_CNTL_DBG, 0, W218X_CIF_CNTL_DBG_EN_INT_TO_RST_INDIRECT_MODES);
	for (uint32_t i = 0; i < ARRAY_SIZE(CHANNELS); i++) {
		for (uint32_t mode = 0; mode < ARRAY_SIZE(RESET_MODES); mode++) {
			printf("# channel %s, BAM %lu\n", CHANNELS[i].name, RESET_MODES[mode] >> W218X_HOST_INDEX_BAM_SHIFT);
			test_check("an interrupt resets the mode", does_interrupt_reset_mode(&CHANNELS[i], RESET_MODES[mode]));
			test_eq_u32("and the INTF_CNTL mode bits", 0, ati_cfg_read(W218X_CFG_INTF_CNTL) & interface_modes);
			test_eq_u32("and the BUS_CNTL mode bits", 0, ati_cfg_read(W218X_CFG_BUS_CNTL) & bus_modes);
		}
	}
	acknowledge_new_interrupt();
	ati_address_write(W218X_HOST_INDEX_BAM_PREFETCH, ATI_SRAM_BASE);
	wait_mode_reset();
	test_eq_u32("the dword fetched with BAM 2 loses RD_DATA_RDY", 0,
		ati_status_read() & W218X_HOST_INDEX_INDEX4_RD_DATA_RDY);
	test_eq_u32("but stays in the window", FILL(0), MMIO32(ati_board_data_window));
	test_check("BAM 1 stays",
		!does_interrupt_reset_mode(&CHANNELS[0], W218X_HOST_INDEX_BAM_BYTE) && is_interrupt_pending());
	ati_address_write(W218X_HOST_INDEX_BAM_SUSTAIN, ATI_SRAM_BASE);
	test_eq_u32("a pending interrupt does not block a new mode", W218X_HOST_INDEX_BAM_SUSTAIN,
		ati_status_read() & W218X_HOST_INDEX_BAM);
	(void) MMIO32(ati_board_data_window);

	ati_soft_reset();
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1);
	ati_mm_update(W218X_CIF_CNTL_DBG, 0, W218X_CIF_CNTL_DBG_EN_INT_TO_RST_INDIRECT_MODES);
	test_check("a source masked in GEN_INT_CNTL does not reset the mode",
		!does_interrupt_reset_mode(&CHANNELS[0], W218X_HOST_INDEX_BAM_SUSTAIN) && is_interrupt_pending());
	ati_soft_reset();
}

int main(void) {
	test_start("ATI W218x bus access modes");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_wrap_mode();
	ati_soft_reset();
	test_sustain_mode();
	ati_soft_reset();
	test_other_modes();
	test_mode_readback();
	test_rectangle_read();
	test_status_before_config();
	test_channel_b_modes();
	test_read_fetch();
	test_unread_dword();
	test_interrupt_mode_reset();
	test_check("no other read timed out", ati_read_timeouts == 0);
	return test_finish();
}
