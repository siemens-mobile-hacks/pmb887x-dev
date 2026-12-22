#include <pmb887x.h>

#include "dmac.h"
#include "s1d/common/s1d.h"
#include "s1d/s1d13732/common/s1d13732-host.h"
#include "test.h"

#define PAGE_SIZE 0x10000U
#define ADDRESS_SPACE_SIZE 0x80000U
#define DMA_CHANNEL 4
#define DMA_WORDS 256
#define DMA_TIMEOUT_MS 100
#define RECT_BUFFER_WORDS 16

static uint16_t dma_source[DMA_WORDS] __attribute__((aligned(16)));
static uint16_t dma_result[DMA_WORDS];

static void write_sequence(uint32_t address, uint32_t count, uint16_t first) {
	s1d13732_memory_write_start(address);
	for (uint32_t i = 0; i < count; i++)
		s1d13732_host_send_word(first + i);
	s1d13732_burst_write_stop();
}

static uint16_t read_word(uint32_t address) {
	uint16_t value;
	s1d_memory_read(address, &value, sizeof(value));
	return value;
}

static uint32_t current_address(void) {
	uint32_t high = s1d13732_register_read(S1D13732_MEM_ADDR_1) & S1D13732_MEM_ADDR_1_VALUE;
	return (high << 16) | (s1d13732_register_read(S1D13732_MEM_ADDR_0) & S1D13732_MEM_ADDR_0_VALUE);
}

static void clear_errors(void) {
	s1d13732_register_write(
		S1D13732_IND_IF_INT_STATUS,
		S1D13732_IND_IF_INT_STATUS_MEM_WRITE_ERROR_INT_FLAG | S1D13732_IND_IF_INT_STATUS_MEM_READ_ERROR_INT_FLAG
	);
}

static void test_address_latch(void) {
	static const uint16_t ADDRESS = 0x0200;
	uint16_t value = 0xAAAA;

	test_category("Address latch");
	for (uint32_t page = 0; page < 3; page++)
		write_sequence(page * PAGE_SIZE + ADDRESS, 2, 0x1000 * (page + 1));

	s1d13732_register_write(S1D13732_MEM_ADDR_1, 0);
	s1d13732_register_write(S1D13732_MEM_ADDR_0, ADDRESS | S1D13732_MEM_ADDR_0_READ_WRITE_CYCLE);
	s1d13732_register_write(S1D13732_MEM_ADDR_1, 1);
	s1d13732_burst_read(S1D13732_MEM_PORT, &value, 1);
	test_eq_u32("low register starts the read", 0x1000, value);

	s1d13732_register_write(S1D13732_MEM_ADDR_1, 0);
	s1d13732_register_write(S1D13732_MEM_ADDR_0, ADDRESS);
	s1d13732_register_write(S1D13732_MEM_ADDR_1, 2);
	value = 0xAAAA;
	s1d13732_burst_write(S1D13732_MEM_PORT, &value, 1);
	test_eq_u32("write uses the final high register", 0xAAAA, read_word(2 * PAGE_SIZE + ADDRESS));
	test_eq_u32("write leaves the earlier page", 0x1000, read_word(ADDRESS));
}

static void test_auto_increment(void) {
	uint16_t actual[4];
	static const uint16_t EXPECTED[] = { 0x5000, 0x5001, 0x5002, 0x5003 };

	test_category("Address increment");
	write_sequence(PAGE_SIZE - 4, 4, 0x5000);
	test_eq_u32("address after four written words", PAGE_SIZE + 4, current_address());
	s1d13732_memory_set_read_address(PAGE_SIZE - 4);
	for (uint32_t i = 0; i < ARRAY_SIZE(actual); i++)
		actual[i] = s1d13732_register_read(S1D13732_MEM_PORT);
	test_eq_memory("single reads advance the address", EXPECTED, actual, sizeof(EXPECTED));

	s1d13732_memory_set_write_address(PAGE_SIZE);
	s1d13732_register_write(S1D13732_MEM_PORT, 0x6000);
	s1d13732_register_write(S1D13732_MEM_PORT, 0x6001);
	test_eq_u32("first single write", 0x6000, read_word(PAGE_SIZE));
	test_eq_u32("second single write", 0x6001, read_word(PAGE_SIZE + 2));
}

static void test_wrong_direction(void) {
	uint16_t value = 0xBBBB;

	test_category("Access against the selected direction");
	write_sequence(0x100, 4, 0x1110);
	clear_errors();
	s1d13732_memory_set_read_address(0x100);
	s1d13732_burst_write(S1D13732_MEM_PORT, &value, 1);
	for (uint32_t i = 0; i < 4; i++)
		test_eq_u32("write in read mode keeps SRAM", 0x1110 + i, read_word(0x100 + i * 2));
	test_eq_u32("write in read mode sets no error", 0, s1d13732_register_read(S1D13732_IND_IF_INT_STATUS));
	s1d13732_memory_set_write_address(0x100);
	s1d13732_burst_read(S1D13732_MEM_PORT, &value, 1);
	test_eq_u32(
		"read in write mode sets the read error",
		S1D13732_IND_IF_INT_STATUS_MEM_READ_ERROR_INT_FLAG,
		s1d13732_register_read(S1D13732_IND_IF_INT_STATUS)
	);
	s1d13732_register_write(S1D13732_IND_IF_INT_STATUS, S1D13732_IND_IF_INT_STATUS_MEM_WRITE_ERROR_INT_FLAG);
	test_eq_u32(
		"clearing another flag keeps the read error",
		S1D13732_IND_IF_INT_STATUS_MEM_READ_ERROR_INT_FLAG,
		s1d13732_register_read(S1D13732_IND_IF_INT_STATUS)
	);
	clear_errors();
	test_eq_u32("writing one clears the read error", 0, s1d13732_register_read(S1D13732_IND_IF_INT_STATUS));
}

static void test_memory_end(void) {
	uint16_t actual[4];

	test_category("End of SRAM");
	write_sequence(0, 2, 0x0A00);
	clear_errors();
	write_sequence(s1d_memory_size - 4, 4, 0xE000);
	test_eq_u32("words above the end do not alias address 0", 0x0A00, read_word(0));

	s1d_memory_read(ADDRESS_SPACE_SIZE - 4, actual, sizeof(actual));
	test_eq_u32("address wraps to 0 after 512 KiB", 0x0A00, actual[2]);
	test_eq_u32("wrapped address keeps counting", 0x0A01, actual[3]);
	test_eq_u32("access above the end sets no error", 0, s1d13732_register_read(S1D13732_IND_IF_INT_STATUS));
}

static void set_rectangle(uint32_t address, uint32_t width, uint32_t offset, bool read) {
	s1d13732_register_write(S1D13732_MEM_RECT_OFFSET, (offset - 1) * 2);
	s1d13732_register_write(S1D13732_MEM_RECT_WIDTH, (width - 1) * 2);
	s1d13732_register_write(S1D13732_MEM_ADDR_1, (address >> 16) | S1D13732_MEM_ADDR_1_MODE);
	s1d13732_register_write(S1D13732_MEM_ADDR_0, address | (read ? S1D13732_MEM_ADDR_0_READ_WRITE_CYCLE : 0));
}

static void test_rectangle(void) {
	static const struct {
		uint32_t width;
		uint32_t offset;
	} CASES[] = { { 1, 1 }, { 1, 3 }, { 2, 3 }, { 2, 5 }, { 3, 5 }, { 5, 5 } };
	static const uint16_t WRITTEN[] = { 0xC000, 0xC001, 0xC002, 0xC003, 0xC004, 0xC005 };
	uint16_t expected[RECT_BUFFER_WORDS], actual[RECT_BUFFER_WORDS], read_back[ARRAY_SIZE(WRITTEN)];

	test_category("Rectangular access");
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		uint32_t width = CASES[i].width, offset = CASES[i].offset;

		printf("# width=%lu, line offset=%lu\n", width, offset);
		write_sequence(0x1000, RECT_BUFFER_WORDS, 0x5500);
		for (uint32_t word = 0; word < RECT_BUFFER_WORDS; word++)
			expected[word] = 0x5500 + word;
		for (uint32_t word = 0; word < ARRAY_SIZE(WRITTEN); word++)
			expected[word / width * offset + word % width] = WRITTEN[word];

		set_rectangle(0x1000, width, offset, false);
		s1d13732_burst_write(S1D13732_MEM_PORT, WRITTEN, ARRAY_SIZE(WRITTEN));
		set_rectangle(0x1000, width, offset, true);
		s1d13732_burst_read(S1D13732_MEM_PORT, read_back, ARRAY_SIZE(read_back));

		s1d_memory_read(0x1000, actual, sizeof(actual));
		test_eq_memory("written lines", expected, actual, sizeof(expected));
		test_eq_memory("rectangle read", WRITTEN, read_back, sizeof(WRITTEN));
	}
}

static bool send_dma(const uint16_t *source, uint32_t count) {
	DIF_TXFCON = DIF_TXFCON_TXFEN | DIF_TXFCON_TXFLU | (1 << DIF_TXFCON_TXFITL_SHIFT);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	DMAC_CH_CONFIG(DMA_CHANNEL) = 0;
	DMAC_TC_CLEAR = BIT(DMA_CHANNEL);
	DMAC_ERR_CLEAR = BIT(DMA_CHANNEL);
	DMAC_SYNC = 0;
	dmac_request_select(DIF_DMA_TX_REQUEST, DIF_DMA_TX_SELECT);
	DMAC_CH_SRC_ADDR(DMA_CHANNEL) = (uint32_t) source;
	DMAC_CH_DST_ADDR(DMA_CHANNEL) = (uint32_t) &DIF_TB;
	DMAC_CH_LLI(DMA_CHANNEL) = 0;
	DMAC_CH_CONTROL(DMA_CHANNEL) = (
		count | DMAC_CH_CONTROL_SB_SIZE_SZ_1 | DMAC_CH_CONTROL_DB_SIZE_SZ_1 | DMAC_CH_CONTROL_S_WIDTH_WORD |
		DMAC_CH_CONTROL_D_WIDTH_WORD | DIF_DMA_TX_AHB | DMAC_CH_CONTROL_SI | DMAC_CH_CONTROL_I
	);
	DMAC_CH_CONFIG(DMA_CHANNEL) = (
		(DIF_DMA_TX_REQUEST << DMAC_CH_CONFIG_DST_PERIPH_SHIFT) | DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER |
		DMAC_CH_CONFIG_INT_MASK_TC
	);
	DIF_DMAE = DIF_DMAE_TX;
	DMAC_CH_CONFIG(DMA_CHANNEL) |= DMAC_CH_CONFIG_ENABLE;

	bool complete = test_wait_for_flag(&DMAC_RAW_TC_STATUS, BIT(DMA_CHANNEL), DMA_TIMEOUT_MS);
	stopwatch_t start = stopwatch_get();
	while ((DIF_FSTAT & DIF_FSTAT_TXFFL) != 0 || (DIF_CON & DIF_CON_BSY) != 0) {
		if (stopwatch_elapsed_ms(start) >= DMA_TIMEOUT_MS) {
			complete = false;
			break;
		}
	}
	DIF_DMAE = 0;
	DMAC_CH_CONFIG(DMA_CHANNEL) = 0;
	DIF_TXFCON = 0;
	return complete;
}

static void test_dma(void) {
	test_category("DMA write");
	for (uint32_t i = 0; i < DMA_WORDS; i++)
		dma_source[i] = (i * 0x2D + 0x53) ^ (i << 7);

	s1d13732_memory_write_start(PAGE_SIZE - DMA_WORDS);
	bool complete = send_dma(dma_source, DMA_WORDS);
	s1d13732_burst_write_stop();

	test_check("DMA completes", complete);
	test_eq_u32("address after the transfer", PAGE_SIZE + DMA_WORDS, current_address());
	s1d_memory_read(PAGE_SIZE - DMA_WORDS, dma_result, sizeof(dma_result));
	test_eq_memory("SRAM holds the transferred words", dma_source, dma_result, sizeof(dma_source));
}

static void test_power_save(void) {
	test_category("Power save");
	write_sequence(0x100, 2, 0x4440);
	s1d13732_register_update(S1D13732_MISC_CFG, 0, S1D13732_MISC_CFG_POWER_SAVE_MODE);
	write_sequence(0x100, 2, 0x9990);
	s1d13732_register_update(S1D13732_MISC_CFG, S1D13732_MISC_CFG_POWER_SAVE_MODE, 0);
	stopwatch_usleep_wd(1000);
	test_eq_u32("write in power save is lost", 0x4440, read_word(0x100));
	test_eq_u32("SRAM is kept", 0x4441, read_word(0x102));
}

int main(void) {
	test_start("S1D13732 memory port");
	s1d_init();
	s1d_start();
	test_address_latch();
	test_auto_increment();
	test_wrong_direction();
	test_memory_end();
	test_rectangle();
	test_dma();
	test_power_save();
	return test_finish();
}
