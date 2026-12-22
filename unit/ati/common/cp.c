#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/common/cp.h"
#include "test.h"

#define CP_ME_DISPATCH_FIRST 0x04U
#define CP_ME_DISPATCH_LAST 0x0BU

static uint32_t ring_wptr;

bool cp_microcode_is_present(void) {
	return ATI_BOARD_CP_MICROCODE[0] == 0x21007000U &&
		ATI_BOARD_CP_MICROCODE[2] == 0x20007000U &&
		ATI_BOARD_CP_MICROCODE[4] == 0x000000C2U &&
		ATI_BOARD_CP_MICROCODE[0x1C6] == 0x04006081U;
}

void cp_load_microcode(void) {
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE | W218X_CP_ME_CNTL_ME_STATMUX);
	ati_mm_write(W218X_CP_ME_RAM_ADDR, 0);
	for (uint32_t i = 0; i < CP_ME_RAM_WORDS; i++) {
		ati_mm_write(W218X_CP_ME_RAM_DATAH, ATI_BOARD_CP_MICROCODE[i * 2 + 1]);
		ati_mm_write(W218X_CP_ME_RAM_DATAL, ATI_BOARD_CP_MICROCODE[i * 2]);
	}
}

void cp_me_write(uint32_t address, struct cp_insn insn) {
	ati_mm_write(W218X_CP_ME_RAM_ADDR, address);
	ati_mm_write(W218X_CP_ME_RAM_DATAH, insn.hi);
	ati_mm_write(W218X_CP_ME_RAM_DATAL, insn.lo);
}

struct cp_insn cp_me_read(uint32_t address) {
	ati_mm_write(W218X_CP_ME_RAM_RADDR, address);
	uint32_t hi = ati_mm_read(W218X_CP_ME_RAM_DATAH);
	uint32_t lo = ati_mm_read(W218X_CP_ME_RAM_DATAL);
	return (struct cp_insn) { lo, hi };
}

uint32_t cp_statmux_read(uint32_t mux) {
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE | mux);
	return (ati_mm_read(W218X_CP_ME_CNTL) & W218X_CP_ME_CNTL_ME_STAT) >> W218X_CP_ME_CNTL_ME_STAT_SHIFT;
}

struct cp_me_state cp_me_state_read(void) {
	return (struct cp_me_state) {
		.base = cp_statmux_read(W218X_CP_ME_CNTL_ME_STATMUX_BASE),
		.index = cp_statmux_read(W218X_CP_ME_CNTL_ME_STATMUX_INDEX),
		.acc = cp_statmux_read(W218X_CP_ME_CNTL_ME_STATMUX_ACC_LO) |
			(cp_statmux_read(W218X_CP_ME_CNTL_ME_STATMUX_ACC_HI) << 16),
		.scr = cp_statmux_read(W218X_CP_ME_CNTL_ME_STATMUX_SCR),
		.pc = cp_statmux_read(W218X_CP_ME_CNTL_ME_STATMUX_PC),
	};
}

void cp_ring_init(void) {
	uint32_t cif_cntl_dbg = ati_mm_read(W218X_CIF_CNTL_DBG);
	ati_mm_write(W218X_CIF_CNTL_DBG, cif_cntl_dbg | W218X_CIF_CNTL_DBG_DIS_PM4_HW_UPDATE);
	ati_mm_write(W218X_CP_CSQ_CNTL, W218X_CP_CSQ_CNTL_CSQ_MODE_OFF);
	ati_mm_write(W218X_CP_RB_BASE, CP_RING_BASE);
	ati_mm_write(W218X_CP_RB_WPTR, 0);
	ati_mm_write(W218X_CP_RB_RPTR_WR, 0);
	uint32_t ring_window = (CP_RING_BASE << W218X_WRAP_BUF_A_OFFSET_ADDR_A_SHIFT) & W218X_WRAP_BUF_A_OFFSET_ADDR_A;
	ati_mm_write(W218X_WRAP_BUF_A, ring_window | (CP_RING_WRAP_BLOCK_SIZE << W218X_WRAP_BUF_A_BLOCK_SIZE_A_SHIFT));
	ati_mm_write(W218X_CP_CSQ_CNTL, W218X_CP_CSQ_CNTL_CSQ_MODE_RING_INDIRECT);
	ati_mm_write(W218X_CP_RB_CNTL, (CP_RB_BUFSZ << W218X_CP_RB_CNTL_RB_BUFSZ_SHIFT) | W218X_CP_RB_CNTL_RB_NO_UPDATE);
	ati_mm_write(W218X_CIF_CNTL_DBG, cif_cntl_dbg);
	ring_wptr = 0;
}

void cp_ring_put(uint32_t value) {
	ati_write32(CP_RING_BASE + ring_wptr * 4, value);
	ring_wptr = (ring_wptr + 1) % CP_RING_DWORDS;
}

bool cp_ring_commit(uint32_t timeout_us) {
	ati_mm_write(W218X_CP_RB_WPTR, ring_wptr);
	stopwatch_t started = stopwatch_get();
	while (ati_mm_read(W218X_CP_RB_RPTR) != ring_wptr ||
		(ati_mm_read(W218X_RBBM_STATUS) & W218X_RBBM_STATUS_GUI_ACTIVE) != 0) {
		if (stopwatch_elapsed_us(started) > timeout_us)
			return false;
		test_watchdog_serve();
	}
	return true;
}

void cp_me_install_dispatch(uint32_t routine) {
	uint32_t routine_per_byte = routine * 0x01010101U;
	for (uint32_t word = CP_ME_DISPATCH_FIRST; word <= CP_ME_DISPATCH_LAST; word++)
		cp_me_write(word, (struct cp_insn) { routine_per_byte, 0 });
}

void cp_restart(void) {
	ati_soft_reset();
	cp_load_microcode();
	cp_ring_init();
}

uint32_t cp_type0(uint32_t offset, uint32_t count) {
	return ((count - 1) << 16) | (offset >> 2);
}

uint32_t cp_type3(uint32_t opcode, uint32_t count) {
	return PM4_TYPE3 | ((count - 1) << 16) | (opcode << 8);
}
