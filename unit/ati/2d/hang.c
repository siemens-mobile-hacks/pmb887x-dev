#include <pmb887x.h>

#include "ati/common/2d-engine.h"
#include "ati/common/ati.h"
#include "test.h"

#define SURFACE 0x110000U
#define SOURCE 0x111000U
#define PITCH 32U
#define COLOR 0xF00FU
#define COLOR_PAIR ((COLOR << 16) | COLOR)
#define PATTERN 0x5555AAAAU
#define SETTLE_US 500U
#define IDLE_TIMEOUT_US 10000U
#define E2_OPCODES 32U
#define FREE_WRITES 40U
#define HOST_DATA_WORDS 11U
#define REGISTER_BITS 32U
#define COMMAND_FIFO_ENTRIES 16U
#define REGISTER_COPY_STEP 0x4000U
#define REGISTER_COPIES 4U
#define GMC_BRUSH(type) \
	((GMC_SOLID_FILL_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE) | \
		((type) << W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SHIFT))
#define GMC_E2_WITHOUT_DATATYPE \
	((GMC_SRCCOPY_16BPP & ~W218X_DP_GUI_MASTER_CNTL_GMC_DST_DATATYPE) | W218X_DP_GUI_MASTER_CNTL_GMC_DP_OP)
#define HANGING_BRUSH 3U

static void start_operation(uint32_t gmc) {
	ati_mm_write(W218X_SRC_OFFSET, SOURCE);
	ati_mm_write(W218X_SRC_PITCH, PITCH);
	ati_mm_write(W218X_DST_OFFSET, SURFACE);
	ati_mm_write(W218X_DST_PITCH, PITCH);
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	ati_mm_write(W218X_DEFAULT_SC_BOTTOM_RIGHT, DEFAULT_SC_BOTTOM_RIGHT_MAX);
	ati_mm_write(W218X_DP_MIX, DP_MIX_PATCOPY);
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, gmc);
	ati_mm_write(W218X_DP_CNTL, DP_CNTL_POSITIVE_X_Y);
	ati_mm_write(W218X_DP_BRUSH_FRGD_CLR, COLOR);
	ati_mm_write(W218X_SRC_X_Y, 0);
	ati_mm_write(W218X_DST_X_Y, 0);
	ati_mm_write(W218X_DST_WIDTH_HEIGHT, ati_2d_dst_size(2, 1));
	stopwatch_usleep_wd(SETTLE_US);
}

static bool is_engine_hung(void) {
	return !ati_engine_wait_idle(stopwatch_get(), IDLE_TIMEOUT_US);
}

static bool is_chip_answering(void) {
	uint32_t id = 0;
	return ati_read32(ATI_MM_BASE + W218X_CHIP_ID, &id) && id == ATI_CHIP_ID;
}

static bool is_fill_working(void) {
	ati_write32(SURFACE, 0);
	start_operation(GMC_SOLID_FILL_16BPP);
	return !is_engine_hung() && ati_read(SURFACE) == COLOR_PAIR;
}

static bool is_revived_by_soft_reset(void) {
	ati_soft_reset();
	return is_chip_answering() && is_fill_working();
}

static void hang_engine(void) {
	ati_soft_reset();
	start_operation(GMC_BRUSH(HANGING_BRUSH));
}

static void test_brushes(void) {
	test_category("Brush types that hang the engine");
	static const uint8_t BRUSHES[] = { 3, 4, 5, 9, 11, 12 };
	for (uint32_t i = 0; i < ARRAY_SIZE(BRUSHES); i++) {
		char name[64];
		ati_soft_reset();
		start_operation(GMC_BRUSH(BRUSHES[i]));
		bool is_hung = is_engine_hung();
		ati_2d_reset();
		snprintf(name, sizeof(name), "brush %u hangs until SOFT_RESET_E2", BRUSHES[i]);
		test_check(name, is_hung && is_fill_working());
		test_watchdog_reset();
	}
}

static void test_e2_without_datatype(void) {
	test_category("E2 operations with the destination datatype 0");
	uint32_t hanging = 0;
	uint32_t revived = 0;
	for (uint32_t opcode = 0; opcode < E2_OPCODES; opcode++) {
		ati_soft_reset();
		ati_mm_write(W218X_E2_ARITHMETIC_CNTL, opcode << W218X_E2_ARITHMETIC_CNTL_OPCODE_SHIFT);
		start_operation(GMC_E2_WITHOUT_DATATYPE);
		hanging |= is_engine_hung() ? BIT(opcode) : 0;
		ati_2d_reset();
		revived |= is_fill_working() ? BIT(opcode) : 0;
		test_watchdog_reset();
	}
	test_eq_u32("SRC1_ADD_SRC2, SRC1_SUB_SRC2 and 8 to 16 hang", 0x0001FF0CU, hanging);
	test_eq_u32("SOFT_RESET_E2 ends each of them", UINT32_MAX, revived);
}

static void test_host_view(void) {
	test_category("Host accesses with a hung engine");
	hang_engine();
	test_eq_u32("RBBM_STATUS reads busy with a free command FIFO",
		W218X_RBBM_STATUS_GUI_ACTIVE | W218X_RBBM_STATUS_E2_BUSY | COMMAND_FIFO_ENTRIES,
		ati_mm_read(W218X_RBBM_STATUS) &
			(W218X_RBBM_STATUS_GUI_ACTIVE | W218X_RBBM_STATUS_E2_BUSY | W218X_RBBM_STATUS_CMDFIFO_AVAIL));
	ati_mm_write(W218X_SCRATCH_REG0, PATTERN);
	test_eq_u32("other registers work", PATTERN, ati_mm_read(W218X_SCRATCH_REG0));
	for (uint32_t i = 0; i < FREE_WRITES; i++)
		ati_write32(ATI_SRAM_BASE + (i * sizeof(uint32_t)), PATTERN + i);
	test_eq_u32("SRAM works", PATTERN + FREE_WRITES - 1,
		ati_read(ATI_SRAM_BASE + ((FREE_WRITES - 1) * sizeof(uint32_t))));
	for (uint32_t i = 0; i < FREE_WRITES; i++)
		ati_mm_write(W218X_DP_GUI_MASTER_CNTL, GMC_SOLID_FILL_16BPP);
	test_check("engine setup registers take any number of writes", is_chip_answering());
	ati_2d_reset();
	test_check("SOFT_RESET_E2 brings the engine back", is_fill_working());
}

static void test_held_writes(void) {
	test_category("Writes that wait for a hung engine");
	hang_engine();
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	test_check("the chip answers after two writes to DP_WRITE_MSK", is_chip_answering());
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	test_check("the third one silences it", !is_chip_answering());
	ati_cfg_write(W218X_CFG_CPU_DEFAULTS, W218X_CFG_CPU_DEFAULTS_UPDATE_RECTANGLE_PARAM);
	test_eq_u32("the configuration space still works", W218X_CFG_CPU_DEFAULTS_UPDATE_RECTANGLE_PARAM,
		ati_cfg_read(W218X_CFG_CPU_DEFAULTS) & W218X_CFG_CPU_DEFAULTS_UPDATE_RECTANGLE_PARAM);
	test_check("CFG_STATUS.SOFT_RESET brings the chip back", is_revived_by_soft_reset());

	hang_engine();
	ati_mm_write(W218X_DP_WRITE_MSK, UINT32_MAX);
	for (uint32_t i = 0; i < FREE_WRITES; i++) {
		ati_mm_write(W218X_SCRATCH_REG0, PATTERN + i);
		ati_write32(ATI_SRAM_BASE, PATTERN + i);
	}
	test_eq_u32("other registers pass a held write", PATTERN + FREE_WRITES - 1, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("SRAM writes pass it", PATTERN + FREE_WRITES - 1, ati_read(ATI_SRAM_BASE));
	ati_mm_write(W218X_DST_X_Y, 0);
	test_check("one more engine write fits behind it", is_chip_answering());
	ati_mm_write(W218X_DST_X_Y, 0);
	test_check("the next engine write silences the chip", !is_chip_answering());
	test_check("CFG_STATUS.SOFT_RESET brings the chip back", is_revived_by_soft_reset());
}

static void test_host_data(void) {
	test_category("HOST_DATA without an operation");
	static const struct {
		const char *name;
		uint32_t offset;
	} PORTS[] = {
		{ "HOST_DATA 0", W218X_HOST_DATA(0) },
		{ "HOST_DATA 4", W218X_HOST_DATA(4) },
		{ "HOST_DATA_LAST", W218X_HOST_DATA_LAST },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(PORTS); i++) {
		ati_soft_reset();
		printf("# %s\n", PORTS[i].name);
		ati_mm_write(PORTS[i].offset, PATTERN);
		test_check("  one word keeps the engine busy", is_engine_hung());
		for (uint32_t word = 1; word < HOST_DATA_WORDS; word++)
			ati_mm_write(PORTS[i].offset, PATTERN);
		test_check("  the chip answers after 11 words", is_chip_answering());
		ati_mm_write(PORTS[i].offset, PATTERN);
		test_check("  the twelfth word silences it", !is_chip_answering());
		test_check("  CFG_STATUS.SOFT_RESET brings it back", is_revived_by_soft_reset());
		test_watchdog_reset();
	}
	ati_mm_write(W218X_HOST_DATA(0), PATTERN);
	ati_2d_reset();
	test_check("SOFT_RESET_E2 drops a waiting word", is_fill_working());
}

static bool restart_chip(void) {
	test_watchdog_reset();
	return test_check("the chip answers after a power-up", ati_power_on());
}

static void test_silencing_bits(void) {
	test_category("Registers that silence the chip");
	static const struct {
		const char *name;
		uint32_t offset;
		uint32_t bits;
	} REGISTERS[] = {
		{ "MMREG_150 bits", W218X_MMREG_150, 0x0000001C },
		{ "MMREG_150 bits at the next copy of the registers", W218X_MMREG_150 + REGISTER_COPY_STEP, 0x0000001C },
		{ "RBBM_CNTL bits at the next copy of the registers", W218X_RBBM_CNTL + REGISTER_COPY_STEP, UINT32_MAX },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(REGISTERS); i++) {
		uint32_t bits = 0;
		bool is_revived = true;
		for (uint32_t bit = 0; bit < REGISTER_BITS; bit++) {
			if (!restart_chip())
				return;
			ati_mm_write(REGISTERS[i].offset, BIT(bit));
			stopwatch_usleep_wd(SETTLE_US);
			if (is_chip_answering())
				continue;
			bits |= BIT(bit);
			ati_soft_reset();
			is_revived &= is_chip_answering();
		}
		test_eq_u32(REGISTERS[i].name, REGISTERS[i].bits, bits);
		test_check("  CFG_STATUS.SOFT_RESET brings the chip back", is_revived);
	}
}

static void test_register_copies(void) {
	test_category("Copies of the registers above 0x4000");
	static const uint16_t OFFSETS[] = { W218X_MMREG_150, W218X_RBBM_CNTL };
	uint32_t silent = 0;
	for (uint32_t copy = 1; copy < REGISTER_COPIES; copy++) {
		for (uint32_t i = 0; i < ARRAY_SIZE(OFFSETS); i++) {
			if (!restart_chip())
				return;
			ati_mm_write(OFFSETS[i] + copy * REGISTER_COPY_STEP, UINT32_MAX);
			stopwatch_usleep_wd(SETTLE_US);
			silent += !is_chip_answering();
			ati_soft_reset();
		}
	}
	test_eq_u32("ones silence the chip in MMREG_150 and RBBM_CNTL of every copy", 2 * (REGISTER_COPIES - 1), silent);
	if (!restart_chip())
		return;
	ati_mm_write(W218X_RBBM_CNTL, UINT32_MAX);
	stopwatch_usleep_wd(SETTLE_US);
	test_check("RBBM_CNTL itself takes them", is_chip_answering());
	restart_chip();
}

int main(void) {
	test_start("ATI states that hang the chip");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_brushes();
	test_e2_without_datatype();
	test_host_view();
	test_held_writes();
	test_host_data();
	test_silencing_bits();
	test_register_copies();
	ati_soft_reset();
	test_check("the chip works after the last hang", is_fill_working());
	return test_finish();
}
