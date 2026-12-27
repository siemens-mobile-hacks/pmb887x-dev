#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#define SOURCE (ATI_SRAM_BASE + 0x8000U)
#define DESTINATION (ATI_SRAM_BASE + 0x10000U)
#define TABLES (ATI_SRAM_BASE + 0xF000U)
#define DESCRIPTOR_WORDS 4U
#define DESCRIPTOR_BYTES (DESCRIPTOR_WORDS * sizeof(uint32_t))
#define WINDOW_WORDS 16U
#define WINDOW_BYTES (WINDOW_WORDS * sizeof(uint32_t))
#define UNTOUCHED 0xEEEEEEEEU
#define LONG_BYTES 0x4000U
#define TIMEOUT_US 20000U
#define SRAM_BLOCK_BYTES 0x10000U
#define BUSY_BYTES 0x4000U
#define BUSY_COPIES 40U
#define SETTLE_US 300U
#define CHAINED_BYTES 8U
#define CHAINED_WORDS (CHAINED_BYTES / sizeof(uint32_t))
#define SECOND_SOURCE_WORD 8U
#define SECOND_DESTINATION_WORD 4U
#define EOL W218X_DMA_COMMAND_EOL
#define QUEUED_TABLES 2U
#define STALL_MASK_BITS 8U
#define SCRATCH_PATTERN 0xCAFE0000U

struct descriptor {
	uint32_t source;
	uint32_t destination;
	uint32_t command;
};

struct copy_case {
	const char *name;
	uint32_t source_offset;
	uint32_t destination_offset;
	uint32_t bytes;
	uint32_t options;
};

static const struct copy_case COPY_CASES[] = {
	{ "16 bytes", 0, 0, 16, 0 },
	{ "one byte", 0, 0, 1, 0 },
	{ "33 bytes", 0, 0, 33, 0 },
	{ "no bytes", 0, 0, 0, 0 },
	{ "source offset 1", 1, 0, 9, 0 },
	{ "source offset 2", 2, 0, 9, 0 },
	{ "source offset 3", 3, 0, 9, 0 },
	{ "destination offset 1", 0, 1, 9, 0 },
	{ "destination offset 2", 0, 2, 9, 0 },
	{ "destination offset 3", 0, 3, 9, 0 },
	{ "both offsets differ", 1, 3, 21, 0 },
	{ "SAIC repeats the source word", 0, 0, 16, W218X_DMA_COMMAND_SAIC },
	{ "DAIC writes one word again and again", 0, 0, 16, W218X_DMA_COMMAND_DAIC },
};

static uint32_t source_words[WINDOW_WORDS];

static void write_descriptor(uint32_t index, const struct descriptor *descriptor) {
	const uint32_t words[DESCRIPTOR_WORDS] = { descriptor->source, descriptor->destination, descriptor->command, 0 };
	ati_write_words(TABLES + index * DESCRIPTOR_BYTES, words, DESCRIPTOR_WORDS);
}

static void prepare_memory(void) {
	for (uint32_t i = 0; i < WINDOW_WORDS; i++) {
		source_words[i] = 0x13579BD0U + i * 0x01030507U;
		ati_write32(DESTINATION + i * sizeof(uint32_t), UNTOUCHED);
	}
	ati_write_words(SOURCE, source_words, WINDOW_WORDS);
}

static bool is_interrupt_set(void) {
	return (ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_DMA_STAT) != 0;
}

static bool is_active(void) {
	return (ati_mm_read(W218X_DMA_STATUS) & W218X_DMA_STATUS_ACTIVE) != 0;
}

static void start_table(uint32_t index) {
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_DMA_STAT);
	ati_mm_write(W218X_DMA_TABLE_ADDR, TABLES + index * DESCRIPTOR_BYTES);
}

static bool wait_idle(void) {
	stopwatch_t started = stopwatch_get();
	while (is_active()) {
		if (stopwatch_elapsed_us(started) > TIMEOUT_US)
			return false;
	}
	test_watchdog_serve();
	return true;
}

static bool run_descriptor(uint32_t source, uint32_t destination, uint32_t command) {
	const struct descriptor descriptor = { source, destination, command | EOL };
	write_descriptor(0, &descriptor);
	start_table(0);
	return wait_idle();
}

static uint32_t count_wrong_bytes(const struct copy_case *test) {
	uint8_t expected[WINDOW_BYTES];
	uint32_t measured_words[WINDOW_WORDS];
	const uint8_t *measured = (const uint8_t *) measured_words;
	const uint8_t *source = (const uint8_t *) source_words;
	uint32_t source_mask = (test->options & W218X_DMA_COMMAND_SAIC) ? sizeof(uint32_t) - 1 : UINT32_MAX;
	uint32_t destination_mask = (test->options & W218X_DMA_COMMAND_DAIC) ? sizeof(uint32_t) - 1 : UINT32_MAX;
	for (uint32_t i = 0; i < WINDOW_BYTES; i++)
		expected[i] = UNTOUCHED & 0xFFU;
	for (uint32_t i = 0; i < test->bytes; i++)
		expected[test->destination_offset + (i & destination_mask)] = source[test->source_offset + (i & source_mask)];
	ati_read_words(DESTINATION, measured_words, WINDOW_WORDS);
	uint32_t errors = 0;
	for (uint32_t i = 0; i < WINDOW_BYTES; i++)
		errors += expected[i] != measured[i];
	return errors;
}

static void test_copies(void) {
	test_category("One descriptor");
	for (uint32_t i = 0; i < ARRAY_SIZE(COPY_CASES); i++) {
		const struct copy_case *test = &COPY_CASES[i];
		prepare_memory();
		bool is_done = run_descriptor(SOURCE + test->source_offset, DESTINATION + test->destination_offset,
			test->bytes | test->options);
		test_check(test->name, is_done && is_interrupt_set() && count_wrong_bytes(test) == 0);
	}
	test_eq_u32("DMA_ACT_DSCRPTR shows the descriptor", TABLES, ati_mm_read(W218X_DMA_ACT_DSCRPTR));
	test_eq_u32("BYTE_COUNT ends at 0", W218X_DMA_COMMAND_DAIC | EOL, ati_mm_read(W218X_DMA_COMMAND));
}

static void test_ignored_fields(void) {
	test_category("Fields without an effect in the SRAM");
	static const struct copy_case PLAIN = { .bytes = 16 };
	uint32_t swaps = W218X_DMA_COMMAND_SRC_SWAP | W218X_DMA_COMMAND_DST_SWAP;
	prepare_memory();
	test_check("SRC_SWAP and DST_SWAP", run_descriptor(SOURCE, DESTINATION, PLAIN.bytes | swaps) &&
		count_wrong_bytes(&PLAIN) == 0);
	prepare_memory();
	test_check("bit 21 above BYTE_COUNT", run_descriptor(SOURCE, DESTINATION, PLAIN.bytes | W218X_DMA_COMMAND_UNK21) &&
		count_wrong_bytes(&PLAIN) == 0);
	prepare_memory();
	const struct descriptor descriptor = { SOURCE, DESTINATION, PLAIN.bytes | EOL };
	write_descriptor(0, &descriptor);
	ati_mm_write(W218X_DMA_STATUS, W218X_DMA_STATUS_SWAP);
	ati_mm_write(W218X_DMA_TABLE_ADDR, TABLES | W218X_DMA_TABLE_ADDR_CP_SYNC | W218X_DMA_TABLE_ADDR_UNK1);
	test_check("DMA_STATUS.SWAP and the low bits of DMA_TABLE_ADDR", wait_idle() && count_wrong_bytes(&PLAIN) == 0);
	ati_mm_write(W218X_DMA_STATUS, 0);
}

static void test_registers(void) {
	test_category("SAS and DAS: MM registers");
	prepare_memory();
	bool is_done = run_descriptor(SOURCE, W218X_SCRATCH_REG0, 2 * sizeof(uint32_t) | W218X_DMA_COMMAND_DAS);
	test_check("DAS writes two registers", is_done && ati_mm_read(W218X_SCRATCH_REG0) == source_words[0] &&
		ati_mm_read(W218X_SCRATCH_REG1) == source_words[1]);
	ati_mm_write(W218X_SCRATCH_REG0, SCRATCH_PATTERN);
	ati_mm_write(W218X_SCRATCH_REG1, SCRATCH_PATTERN + 1);
	is_done = run_descriptor(W218X_SCRATCH_REG0, DESTINATION, 2 * sizeof(uint32_t) | W218X_DMA_COMMAND_SAS);
	test_check("SAS reads two registers", is_done && ati_read(DESTINATION) == SCRATCH_PATTERN &&
		ati_read(DESTINATION + sizeof(uint32_t)) == SCRATCH_PATTERN + 1);
}

static bool is_chain_copied(void) {
	uint32_t errors = 0;
	for (uint32_t i = 0; i < WINDOW_WORDS; i++) {
		uint32_t expected = UNTOUCHED;
		if (i < CHAINED_WORDS)
			expected = source_words[i];
		if (i >= SECOND_DESTINATION_WORD && i < SECOND_DESTINATION_WORD + CHAINED_WORDS)
			expected = source_words[i - SECOND_DESTINATION_WORD + SECOND_SOURCE_WORD];
		errors += ati_read(DESTINATION + i * sizeof(uint32_t)) != expected;
	}
	return errors == 0;
}

static void test_chain(void) {
	test_category("Descriptor chain");
	static const struct {
		const char *name;
		uint32_t options[2];
		bool is_interrupt_expected;
	} CASES[] = {
		{ "INTDIS in none", { 0, 0 }, true },
		{ "INTDIS in the first", { W218X_DMA_COMMAND_INTDIS, 0 }, true },
		{ "INTDIS in the second", { 0, W218X_DMA_COMMAND_INTDIS }, false },
		{ "INTDIS in both", { W218X_DMA_COMMAND_INTDIS, W218X_DMA_COMMAND_INTDIS }, false },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		prepare_memory();
		const struct descriptor first = { SOURCE, DESTINATION, CHAINED_BYTES | CASES[i].options[0] };
		const struct descriptor second = {
			SOURCE + SECOND_SOURCE_WORD * sizeof(uint32_t),
			DESTINATION + SECOND_DESTINATION_WORD * sizeof(uint32_t),
			CHAINED_BYTES | CASES[i].options[1] | EOL,
		};
		write_descriptor(0, &first);
		write_descriptor(1, &second);
		start_table(0);
		printf("# %s\n", CASES[i].name);
		test_check("both descriptors run", wait_idle() && is_chain_copied());
		test_eq_u32("DMA_STAT", CASES[i].is_interrupt_expected, is_interrupt_set());
		test_eq_u32("DMA_ACT_DSCRPTR shows the second descriptor", TABLES + DESCRIPTOR_BYTES,
			ati_mm_read(W218X_DMA_ACT_DSCRPTR));
	}
}

static void test_interrupt(void) {
	test_category("DMA_INT_EN");
	gpio_init_input(GPIO_MM_INT0, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	ati_mm_update(W218X_CIF_CNTL, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH, W218X_CIF_CNTL_INTB_OE);
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	run_descriptor(SOURCE, DESTINATION, 4);
	test_check("a disabled DMA_STAT leaves MM_INT0 released", is_interrupt_set() && !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_DMA_INT_EN);
	test_check("an enabled one drives it", ati_int0_is_low());
	test_check("DMA_INT_MASK hides it", ati_int0_is_masked_by(W218X_DSP_INT_MASK_DMA_INT_MASK));
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_DMA_STAT);
	test_check("the acknowledge releases it", !ati_int0_is_low() && !is_interrupt_set());
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
}

static void test_queue(void) {
	test_category("Queue of tables");
	test_eq_u32("DTAQ_AVAIL: the idle DMA has places for two tables", QUEUED_TABLES,
		ati_mm_read(W218X_DMA_STATUS) & W218X_DMA_STATUS_DTAQ_AVAIL);
	uint32_t number = ati_mm_read(W218X_DMA_STATUS) & W218X_DMA_STATUS_LAST_TABLE_NUM;
	prepare_memory();
	const struct descriptor first = { SOURCE, DESTINATION, CHAINED_BYTES | EOL };
	const struct descriptor second = {
		SOURCE + CHAINED_BYTES, DESTINATION + CHAINED_BYTES, CHAINED_BYTES | EOL,
	};
	write_descriptor(0, &first);
	write_descriptor(1, &second);
	ati_mm_write(W218X_DMA_STALL_CNTL, W218X_DMA_STALL_CNTL_DMA_STALL_ENABLE | BIT(0));
	start_table(0);
	stopwatch_usleep(SETTLE_US);
	test_check("DMA_STALL_CNTL with bit 0 keeps the table waiting", is_active() && ati_read(DESTINATION) == UNTOUCHED);
	test_check("LAST_TABLE_NUM changes with every table",
		(ati_mm_read(W218X_DMA_STATUS) & W218X_DMA_STATUS_LAST_TABLE_NUM) != number);
	ati_mm_write(W218X_DMA_TABLE_ADDR, TABLES + DESCRIPTOR_BYTES);
	stopwatch_usleep(SETTLE_US);
	test_eq_u32("a second table takes a place", QUEUED_TABLES - 1,
		ati_mm_read(W218X_DMA_STATUS) & W218X_DMA_STATUS_DTAQ_AVAIL);
	ati_mm_write(W218X_DMA_STALL_CNTL, 0);
	static const struct copy_case BOTH = { .bytes = 2 * CHAINED_BYTES };
	test_check("both tables run after the stall", wait_idle() && count_wrong_bytes(&BOTH) == 0);
}

static void test_stall_mask(void) {
	test_category("DMA_STALL_CNTL");
	const struct descriptor descriptor = { SOURCE, DESTINATION, CHAINED_BYTES | EOL };
	write_descriptor(0, &descriptor);
	uint32_t running = 0;
	for (uint32_t bit = 0; bit < STALL_MASK_BITS; bit++) {
		ati_mm_write(W218X_DMA_STALL_CNTL, W218X_DMA_STALL_CNTL_DMA_STALL_ENABLE | BIT(bit));
		start_table(0);
		stopwatch_usleep(SETTLE_US);
		running |= is_active() ? 0 : BIT(bit);
		ati_mm_write(W218X_DMA_STALL_CNTL, 0);
		wait_idle();
	}
	test_eq_u32("the mask bits that let the idle chip copy", 0xFE, running);
}

static void test_abort(void) {
	test_category("ABORT_EN");
	static const struct copy_case PLAIN = { .bytes = 16 };
	const struct descriptor longest = { SOURCE, DESTINATION, LONG_BYTES | EOL };
	ati_write32(DESTINATION + LONG_BYTES - sizeof(uint32_t), UNTOUCHED);
	write_descriptor(0, &longest);
	start_table(0);
	uint32_t busy = W218X_CP_STAT_GUIDMA_BUSY | W218X_CP_STAT_CP_BUSY;
	uint32_t status = ati_mm_read(W218X_CP_STAT);
	ati_mm_write(W218X_DMA_STATUS, W218X_DMA_STATUS_ABORT_EN);
	test_eq_u32("CP_STAT shows the running DMA", busy, status & busy);
	test_check("ABORT_EN stops the copy", wait_idle() &&
		ati_read(DESTINATION + LONG_BYTES - sizeof(uint32_t)) == UNTOUCHED);
	ati_mm_write(W218X_DMA_STATUS, 0);
	prepare_memory();
	test_check("the next table runs", run_descriptor(SOURCE, DESTINATION, PLAIN.bytes) &&
		count_wrong_bytes(&PLAIN) == 0);
}

static uint32_t collect_busy_bits(uint32_t source, uint32_t destination, uint32_t reg) {
	const struct descriptor descriptor = { source, destination, BUSY_BYTES | EOL };
	uint32_t collected = 0;
	write_descriptor(0, &descriptor);
	for (uint32_t i = 0; i < BUSY_COPIES; i++) {
		start_table(0);
		stopwatch_t started = stopwatch_get();
		while (is_active() && stopwatch_elapsed_us(started) < TIMEOUT_US)
			collected |= ati_mm_read(reg);
		if (!wait_idle()) {
			test_check("the copy ends", false);
			break;
		}
	}
	return collected;
}

static void test_busy_bits(void) {
	test_category("Busy bits during a copy");
	uint32_t units = W218X_CP_STAT_MRU_BUSY | W218X_CP_STAT_MWU_BUSY | W218X_CP_STAT_GUIDMA_BUSY;
	uint32_t blocks = W218X_MC_STATUS_INT_MEM_CH0_BUSY_STAT | W218X_MC_STATUS_INT_MEM_CH1_BUSY_STAT;
	uint32_t second_block = ATI_SRAM_BASE + SRAM_BLOCK_BYTES;
	test_eq_u32("the idle units", 0, ati_mm_read(W218X_CP_STAT) & units);
	test_eq_u32("the reader and the writer are busy", units,
		collect_busy_bits(ATI_SRAM_BASE, ATI_SRAM_BASE + BUSY_BYTES, W218X_CP_STAT) & units);
	test_eq_u32("the idle SRAM", 0, ati_mm_read(W218X_MC_STATUS) & blocks);
	test_eq_u32("a copy from the first to the second SRAM block uses both", blocks,
		collect_busy_bits(ATI_SRAM_BASE, second_block, W218X_MC_STATUS) & blocks);
	test_eq_u32("a copy inside of the first block uses the first", W218X_MC_STATUS_INT_MEM_CH0_BUSY_STAT,
		collect_busy_bits(ATI_SRAM_BASE, ATI_SRAM_BASE + BUSY_BYTES, W218X_MC_STATUS) & blocks);
}

int main(void) {
	test_start("ATI memory DMA");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_copies();
	test_ignored_fields();
	test_registers();
	test_chain();
	test_interrupt();
	test_queue();
	test_stall_mask();
	test_abort();
	test_busy_bits();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
