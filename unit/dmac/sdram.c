#include <pmb887x.h>
#include <string.h>

#include "test.h"

#define CHANNEL 7
#define BLOCK_SIZE 32
#define AHB_BOUNDARY 1024

static uint8_t external[AHB_BOUNDARY + BLOCK_SIZE] __attribute__((aligned(AHB_BOUNDARY)));
static __SRAM_NOINIT uint8_t internal[BLOCK_SIZE] __attribute__((aligned(16)));

static const struct burst_case {
	const char *name;
	bool write;
	uint32_t control;
	uint32_t flow;
	uint16_t offset;
	uint8_t bytes;
	uint8_t delivered;
} CASES[] = {
	{ "Read eight bytes per burst", false, DMAC_CH_CONTROL_SB_SIZE_SZ_8, 0, 0, 32, 32 },
	{ "Read a short final burst", false, DMAC_CH_CONTROL_SB_SIZE_SZ_16, 0, 0, 15, 15 },
	{ "Read sixteen bytes with single writes", false, DMAC_CH_CONTROL_SB_SIZE_SZ_16, 0, 0, 16, 0 },
	{ "Read an unaligned byte burst", false, DMAC_CH_CONTROL_SB_SIZE_SZ_32, 0, 1, 32, 0 },
	{ "Read halfwords", false, DMAC_CH_CONTROL_SB_SIZE_SZ_16 | DMAC_CH_CONTROL_S_WIDTH_WORD, 0, 0, 32, 32 },
	{ "SDRAM prefetch fails before the first peripheral request", false, DMAC_CH_CONTROL_SB_SIZE_SZ_16,
		DMAC_CH_CONFIG_FLOW_CTRL_MEM2PER, 0, 32, 0 },
	{ "Read across 1 KiB with single writes", false, DMAC_CH_CONTROL_SB_SIZE_SZ_16, 0, AHB_BOUNDARY - 8, 32, 32 },
	{ "Read across 1 KiB with full bursts", false, DMAC_CH_CONTROL_SB_SIZE_SZ_16 | DMAC_CH_CONTROL_DB_SIZE_SZ_16,
		0, AHB_BOUNDARY - 8, 32, 16 },
	{ "Write after eight-byte reads", true, DMAC_CH_CONTROL_SB_SIZE_SZ_8 | DMAC_CH_CONTROL_DB_SIZE_SZ_16,
		0, 0, 32, 32 },
	{ "Write after sixteen-byte reads", true, DMAC_CH_CONTROL_SB_SIZE_SZ_16 | DMAC_CH_CONTROL_DB_SIZE_SZ_16,
		0, 0, 32, 0 },
	{ "Write after four 32-bit reads", true,
		DMAC_CH_CONTROL_SB_SIZE_SZ_4 | DMAC_CH_CONTROL_S_WIDTH_DWORD | DMAC_CH_CONTROL_DB_SIZE_SZ_16, 0, 0, 32, 0 },
	{ "Write from a peripheral", true, DMAC_CH_CONTROL_SB_SIZE_SZ_16 | DMAC_CH_CONTROL_DB_SIZE_SZ_16,
		DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM, 0, 32, 0 },
	{ "Write across 1 KiB with full bursts", true, DMAC_CH_CONTROL_SB_SIZE_SZ_16 | DMAC_CH_CONTROL_DB_SIZE_SZ_16,
		0, AHB_BOUNDARY - 8, 32, 16 },
};

static void test_burst(const struct burst_case *c) {
	SCU_RST_REQ |= SCU_RST_REQ_DMA1;
	SCU_RST_REQ &= ~SCU_RST_REQ_DMA1;
	uint8_t *src = c->write ? internal : external + c->offset;
	uint8_t *dst = c->write ? external + c->offset : internal;
	uint8_t expected[BLOCK_SIZE] = { 0 };
	for (size_t i = 0; i < BLOCK_SIZE; i++)
		src[i] = i + 1;
	memcpy(expected, src, c->delivered);
	memset(dst, 0, BLOCK_SIZE);

	uint32_t width = 1U << ((c->control & DMAC_CH_CONTROL_S_WIDTH) >> DMAC_CH_CONTROL_S_WIDTH_SHIFT);
	DMAC_CONFIG = DMAC_CONFIG_ENABLE;
	DMAC_CH_SRC_ADDR(CHANNEL) = (uint32_t) src;
	DMAC_CH_DST_ADDR(CHANNEL) = (uint32_t) dst;
	DMAC_CH_CONTROL(CHANNEL) = c->control | DMAC_CH_CONTROL_SI | DMAC_CH_CONTROL_DI | DMAC_CH_CONTROL_I |
		(c->bytes / width);
	DMAC_CH_CONFIG(CHANNEL) = c->flow | DMAC_CH_CONFIG_ENABLE;
	if (c->flow == DMAC_CH_CONFIG_FLOW_CTRL_PER2MEM)
		DMAC_SOFT_BREQ = BIT(0);

	stopwatch_t start = stopwatch_get();
	while ((DMAC_CH_CONFIG(CHANNEL) & DMAC_CH_CONFIG_ENABLE) && stopwatch_elapsed_ms(start) < 20)
		test_watchdog_serve();

	bool error = DMAC_RAW_ERR_STATUS & BIT(CHANNEL);
	bool complete = DMAC_RAW_TC_STATUS & BIT(CHANNEL);
	bool enabled = DMAC_CH_CONFIG(CHANNEL) & DMAC_CH_CONFIG_ENABLE;
	uint32_t remaining = DMAC_CH_CONTROL(CHANNEL) & DMAC_CH_CONTROL_TRANSFER_SIZE;
	bool expect_error = c->delivered < c->bytes;
	bool failed_read = !c->write && expect_error;
	uint32_t consumed = DMAC_CH_SRC_ADDR(CHANNEL) - (uint32_t) src;
	if (!test_check(c->name, !enabled && error == expect_error && complete != expect_error &&
		(!failed_read || consumed == c->delivered) &&
		remaining * width + c->delivered == c->bytes && !memcmp(dst, expected, BLOCK_SIZE))) {
		printf("# Expected %u bytes delivered, got %lu bytes remaining, error %d, complete %d, enabled %d\n",
			c->delivered, remaining * width, error, complete, enabled);
	}
}

int main(void) {
	test_start("DMA bursts between SDRAM and SRAM");
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++)
		test_burst(&CASES[i]);
	return test_finish();
}
