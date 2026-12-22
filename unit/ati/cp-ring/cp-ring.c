#include <pmb887x.h>

#include "ati/common/ati.h"
#include "ati/common/cp.h"
#include "test.h"

#define SCRATCH_COUNT 6U
#define SMALL_RING_BUFSZ 7U
#define SMALL_RING_DWORDS 256U
#define TIMEOUT_US 20000U
#define STALL_TIMEOUT_US 5000U
#define WAIT_UNTIL_TIMEOUT_US 60000U
#define WAIT_UNTIL_STALLING_BITS 0x000039BEU

static void scratch_clear(void) {
	for (uint32_t i = 0; i < SCRATCH_COUNT; i++)
		ati_mm_write(W218X_SCRATCH_REG0 + i * 4, 0);
}

static void test_type0(void) {
	test_category("Type-0 packets");
	scratch_clear();
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 3));
	cp_ring_put(0x11111111);
	cp_ring_put(0x22222222);
	cp_ring_put(0x33333333);
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("first register", 0x11111111, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("register index increments", 0x22222222, ati_mm_read(W218X_SCRATCH_REG1));
	test_eq_u32("third register", 0x33333333, ati_mm_read(W218X_SCRATCH_REG2));

	scratch_clear();
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 3) | PM4_TYPE0_ONE_REG_WR);
	cp_ring_put(0x44444444);
	cp_ring_put(0x55555555);
	cp_ring_put(0x66666666);
	test_check("ONE_REG packet completes", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("bit 15 writes every dword to one register", 0x66666666, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("next register is untouched", 0, ati_mm_read(W218X_SCRATCH_REG1));
}

static void test_type1(void) {
	test_category("Type-1 packets");
	scratch_clear();
	cp_ring_put(PM4_TYPE1 | (W218X_SCRATCH_REG2 >> 2) | ((W218X_SCRATCH_REG5 >> 2) << 12));
	cp_ring_put(0x77777777);
	cp_ring_put(0x88888888);
	test_check("packet completes", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("first index from bits 11:0", 0x77777777, ati_mm_read(W218X_SCRATCH_REG2));
	test_eq_u32("second index from bits 23:12", 0x88888888, ati_mm_read(W218X_SCRATCH_REG5));
	test_eq_u32("other registers are untouched", 0, ati_mm_read(W218X_SCRATCH_REG3));
}

static void test_type2_and_nop(void) {
	test_category("Type-2 and NOP packets");
	scratch_clear();
	cp_ring_put(PM4_TYPE2);
	cp_ring_put(PM4_TYPE2);
	cp_ring_put(cp_type3(PM4_NOP, 3));
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
	cp_ring_put(0xDEADBEEF);
	cp_ring_put(0x12345678);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG1, 1));
	cp_ring_put(0xCAFEF00D);
	test_check("packets complete", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("NOP body is not executed", 0, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("packet after NOP executes", 0xCAFEF00D, ati_mm_read(W218X_SCRATCH_REG1));
}

static void test_wait_until(void) {
	test_category("WAIT_UNTIL");
	scratch_clear();
	cp_ring_put(cp_type0(W218X_WAIT_UNTIL, 1));
	cp_ring_put(0x00000000);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
	cp_ring_put(0x0BADF00D);
	test_check("WAIT_UNTIL without conditions does not stall", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("following packet executes", 0x0BADF00D, ati_mm_read(W218X_SCRATCH_REG0));
}

static void test_ring_wrap(void) {
	test_category("Ring wrap");
	cp_ring_init();
	scratch_clear();
	uint32_t filler = CP_RING_DWORDS - 3;
	bool filled = true;
	for (uint32_t done = 0; done < filler;) {
		uint32_t chunk = filler - done > 256 ? 256 : filler - done;
		for (uint32_t i = 0; i < chunk; i++)
			cp_ring_put(PM4_TYPE2);
		filled = cp_ring_commit(TIMEOUT_US) && filled;
		done += chunk;
	}
	test_check("filler completes", filled);
	test_eq_u32("read pointer before wrap", CP_RING_DWORDS - 3, ati_mm_read(W218X_CP_RB_RPTR));
	test_eq_u32("config register PM4_RPTR mirrors RPTR[7:0]", (CP_RING_DWORDS - 3) & W218X_CFG_PM4_RPTR_PM4_RPTR,
		ati_cfg_read(W218X_CFG_PM4_RPTR));
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 5));
	for (uint32_t i = 0; i < 5; i++)
		cp_ring_put(0xA0000000U + i);
	test_check("packet across the ring end completes", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("read pointer after wrap", 3, ati_mm_read(W218X_CP_RB_RPTR));
	test_eq_u32("PM4_RPTR follows the wrapped read pointer", 3, ati_cfg_read(W218X_CFG_PM4_RPTR));
	test_eq_u32("last dword came from the ring start", 0xA0000004, ati_mm_read(W218X_SCRATCH_REG4));
}

static void test_small_ring(void) {
	test_category("Ring size");
	cp_ring_init();
	ati_mm_write(W218X_CP_RB_CNTL, SMALL_RING_BUFSZ | W218X_CP_RB_CNTL_RB_NO_UPDATE);
	scratch_clear();
	uint32_t packet = SMALL_RING_DWORDS - 4;
	for (uint32_t i = 0; i < packet; i++)
		cp_ring_put(PM4_TYPE2);
	test_check("filler completes", cp_ring_commit(TIMEOUT_US));
	ati_write32(CP_RING_BASE + packet * 4, cp_type0(W218X_SCRATCH_REG0, 6));
	for (uint32_t i = 0; i < 6; i++)
		ati_write32(CP_RING_BASE + ((packet + 1 + i) % SMALL_RING_DWORDS) * 4, 0xB0000000U + i);
	ati_mm_write(W218X_CP_RB_WPTR, 3);
	stopwatch_t started = stopwatch_get();
	while (ati_mm_read(W218X_CP_RB_RPTR) != 3 && stopwatch_elapsed_us(started) < TIMEOUT_US)
		test_watchdog_serve();
	test_eq_u32("RB_BUFSZ 7 wraps after 256 dwords", 3, ati_mm_read(W218X_CP_RB_RPTR));
	test_eq_u32("register fed from ring slot 0", 0xB0000003, ati_mm_read(W218X_SCRATCH_REG3));
	ati_mm_write(W218X_CP_RB_CNTL, CP_RB_BUFSZ | W218X_CP_RB_CNTL_RB_NO_UPDATE);
	cp_ring_init();
}

static void test_wait_for_interrupt(void) {
	test_category("WAIT_FOR_INTERRUPT");
	ati_mm_write(W218X_CLI_CNTL, ati_mm_read(W218X_CLI_CNTL) | W218X_CLI_CNTL_EN_CLI);
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	scratch_clear();
	cp_ring_put(cp_type3(PM4_WAIT_FOR_INTERRUPT, 1));
	cp_ring_put(W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
	cp_ring_put(0x600DCAFE);
	test_check("the CP stalls until the status bit is set", !cp_ring_commit(STALL_TIMEOUT_US));
	test_eq_u32("the packet after the wait has not run", 0, ati_mm_read(W218X_SCRATCH_REG0));
	ati_cli_start(0, 16);
	test_check("CLI completion releases the CP", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("the packet after the wait runs", 0x600DCAFE, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("the microcode acknowledges the awaited status bit", 0,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_CLI_ACTIVE_STAT);
}

static void test_wait_until_conditions(void) {
	test_category("WAIT_UNTIL conditions");
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1 | W218X_GRAPHIC_CNTL_EN_GRAPHIC);
	uint32_t stalled = 0;
	for (uint32_t bit = 0; bit < 32; bit++) {
		scratch_clear();
		cp_ring_put(cp_type0(W218X_WAIT_UNTIL, 1));
		cp_ring_put(1U << bit);
		cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
		cp_ring_put(0x1234);
		if (!cp_ring_commit(WAIT_UNTIL_TIMEOUT_US)) {
			stalled |= 1U << bit;
			cp_restart();
		}
		test_watchdog_serve();
	}
	printf("# WAIT_UNTIL bits that stall with the CRTC running: %08lX\n", stalled);
	test_eq_u32("bits 1-5, 7, 8 and 11-13 stall, every other bit passes", WAIT_UNTIL_STALLING_BITS, stalled);
}

static void indirect_buffer_put(uint32_t address, const uint32_t *packets, uint32_t dwords) {
	for (uint32_t i = 0; i < dwords; i++)
		ati_write32(address + i * 4, packets[i]);
}

static void test_indirect_buffer(void) {
	test_category("Indirect buffer");
	uint32_t ib1 = ATI_SRAM_BASE + 0x18000U;
	uint32_t ib2 = ATI_SRAM_BASE + 0x18100U;
	const uint32_t first[] = {
		cp_type0(W218X_SCRATCH_REG0, 2), 0x11111111, 0x22222222,
	};
	indirect_buffer_put(ib1, first, ARRAY_SIZE(first));
	scratch_clear();
	cp_ring_put(cp_type0(W218X_CP_IB_BASE, 2));
	cp_ring_put(ib1 & W218X_CP_IB_BASE_IB_BASE);
	cp_ring_put(ARRAY_SIZE(first));
	cp_ring_put(cp_type0(W218X_SCRATCH_REG1, 1));
	cp_ring_put(0x33333333);
	test_check("a ring write of CP_IB_BASE and CP_IB_BUFSZ completes", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("the buffer runs", 0x11111111, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("the ring continues after the buffer", 0x33333333, ati_mm_read(W218X_SCRATCH_REG1));
	test_eq_u32("CP_IB_BUFSZ reads 0 once the buffer is consumed", 0, ati_mm_read(W218X_CP_IB_BUFSZ));

	const uint32_t chaining[] = {
		cp_type0(W218X_SCRATCH_REG0, 1), 0x44444444,
		cp_type0(W218X_CP_IB_BASE, 2), ib2 & W218X_CP_IB_BASE_IB_BASE, 2,
		cp_type0(W218X_SCRATCH_REG1, 1), 0x55555555,
	};
	const uint32_t second[] = {
		cp_type0(W218X_SCRATCH_REG1, 1), 0x66666666,
	};
	indirect_buffer_put(ib1, chaining, ARRAY_SIZE(chaining));
	indirect_buffer_put(ib2, second, ARRAY_SIZE(second));
	scratch_clear();
	cp_ring_put(cp_type0(W218X_CP_IB_BASE, 2));
	cp_ring_put(ib1 & W218X_CP_IB_BASE_IB_BASE);
	cp_ring_put(ARRAY_SIZE(chaining));
	cp_ring_put(cp_type0(W218X_SCRATCH_REG2, 1));
	cp_ring_put(0x77777777);
	test_check("a buffer that writes CP_IB_BASE and CP_IB_BUFSZ completes", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("the first buffer runs up to the write", 0x44444444, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("the second buffer replaces the rest of the first: no return", 0x66666666,
		ati_mm_read(W218X_SCRATCH_REG1));
	test_eq_u32("the ring continues after the second buffer", 0x77777777, ati_mm_read(W218X_SCRATCH_REG2));

	indirect_buffer_put(ib1, first, ARRAY_SIZE(first));
	scratch_clear();
	ati_mm_write(W218X_CP_IB_BASE, ib1 & W218X_CP_IB_BASE_IB_BASE);
	ati_mm_write(W218X_CP_IB_BUFSZ, ARRAY_SIZE(first));
	stopwatch_usleep(1000);
	test_eq_u32("a host write of CP_IB_BUFSZ runs the buffer on an idle CP", 0x22222222,
		ati_mm_read(W218X_SCRATCH_REG1));
}

int main(void) {
	test_start("ATI CP ring and PM4");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!cp_microcode_is_present()) {
		test_skip("CP microcode tests", "the board firmware has no CP microcode at the known address");
		return test_finish();
	}
	cp_load_microcode();
	cp_ring_init();
	test_eq_u32("RPTR after init", 0, ati_mm_read(W218X_CP_RB_RPTR));
	test_type0();
	test_type1();
	test_type2_and_nop();
	test_wait_until();
	test_ring_wrap();
	test_small_ring();
	test_wait_for_interrupt();
	test_wait_until_conditions();
	test_indirect_buffer();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
