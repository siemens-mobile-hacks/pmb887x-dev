#include <pmb887x.h>

#include "ati/common/ati.h"
#include "ati/common/camera.h"
#include "ati/common/cp.h"
#include "ati/image-path/image-path.h"
#include "test.h"

#define SCRATCH_COUNT 6U
#define SMALL_RING_BUFSZ 7U
#define SMALL_RING_DWORDS 256U
#define TIMEOUT_US 20000U
#define STALL_TIMEOUT_US 5000U
#define WAIT_UNTIL_TIMEOUT_US 60000U
#define WAIT_UNTIL_NEVER W218X_WAIT_UNTIL_UNK5
#define COMMAND_FIFO_ENTRIES 16U
#define HALTED_PACKETS 16U
#define WAIT_UNTIL_STALLING_BITS 0x000039BEU
#define MAX_PACKET_DWORDS 0x4000U
#define FEED_DWORDS 256U
#define PREFETCH_DWORDS 16U
#define PREFETCH_PACKETS 32U
#define PENDING_PACKETS 1024U
#define RESTART_VALUE 0x600DCAFEU
#define IMAGE_SOURCE 0x100000U
#define IMAGE_OUTPUT 0x110000U
#define IMAGE_WIDTH 96U
#define IMAGE_LINES 64U
#define CAMERA_FRAME_TIMEOUT_US 1000000U
#define NO_IMAGE_TIMEOUT_US 5000U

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

static void test_partial_packet(void) {
	test_category("Packet written in parts");
	scratch_clear();
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_GUI_IDLE_STAT);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 2));
	cp_ring_put(0x11111111);
	test_check("the CP stays busy inside an incomplete packet", !cp_ring_commit(STALL_TIMEOUT_US));
	test_eq_u32("the available dword is executed", 0x11111111, ati_mm_read(W218X_SCRATCH_REG0));
	uint32_t busy = W218X_CP_STAT_CP_BUSY | W218X_CP_STAT_CMDSTRM_BUSY;
	test_eq_u32("CP_STAT reports the busy CP", busy, ati_mm_read(W218X_CP_STAT) & busy);
	test_eq_u32("GUI_IDLE is not set", 0,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_GUI_IDLE_STAT);
	cp_ring_put(0x22222222);
	test_check("the rest of the packet completes it", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("the second dword is executed", 0x22222222, ati_mm_read(W218X_SCRATCH_REG1));
	test_eq_u32("CP_STAT reports the idle CP", 0, ati_mm_read(W218X_CP_STAT) & busy);
}

static void test_halt(void) {
	test_category("CP_ME_CNTL.ME_MODE");
	scratch_clear();
	ati_mm_write(W218X_CP_ME_CNTL, 0);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
	cp_ring_put(0x5A5A5A5A);
	test_check("ME_MODE 0 halts the microengine", !cp_ring_commit(STALL_TIMEOUT_US));
	test_eq_u32("the packet has not run", 0, ati_mm_read(W218X_SCRATCH_REG0));
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_PM4_IDLE_INT_STAT);
	test_eq_u32("a busy CP does not set the acknowledged PM4_IDLE again", 0,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_PM4_IDLE_INT_STAT);
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE);
	test_check("ME_MODE 1 continues", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("the packet runs", 0x5A5A5A5A, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("the idle CP sets PM4_IDLE", W218X_GEN_INT_STATUS_PM4_IDLE_INT_STAT,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_PM4_IDLE_INT_STAT);

	scratch_clear();
	cp_ring_put(cp_type0(W218X_CP_ME_CNTL, 1));
	cp_ring_put(0);
	for (uint32_t i = 1; i <= HALTED_PACKETS; i++) {
		cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
		cp_ring_put(i);
	}
	test_check("a packet halts the microengine", !cp_ring_commit(STALL_TIMEOUT_US));
	uint32_t executed = ati_mm_read(W218X_SCRATCH_REG0);
	printf("# %lu packets run after the halting one\n", executed);
	test_check("the packets behind it wait", executed < HALTED_PACKETS);
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE);
	test_check("ME_MODE 1 continues", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("all packets have run", HALTED_PACKETS, ati_mm_read(W218X_SCRATCH_REG0));

	cp_ring_put(cp_type0(W218X_CP_ME_CNTL, 1));
	cp_ring_put(0);
	test_check("the CP becomes idle when the halting packet is the last one", cp_ring_commit(TIMEOUT_US));
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE);
}

static void test_read_pointer_reset(void) {
	test_category("Read pointer reset");
	cp_ring_put(PM4_TYPE2);
	test_check("filler completes", cp_ring_commit(TIMEOUT_US));
	ati_mm_write(W218X_CP_RB_RPTR_WR, 0);
	test_check("CP_RB_RPTR_WR has no effect", ati_mm_read(W218X_CP_RB_RPTR) != 0);
	ati_mm_write(W218X_CP_CSQ_CNTL, W218X_CP_CSQ_CNTL_CSQ_MODE_OFF);
	test_eq_u32("CSQ_MODE off clears RPTR", 0, ati_mm_read(W218X_CP_RB_RPTR));
	cp_ring_init();
	cp_ring_put(PM4_TYPE2);
	test_check("filler completes", cp_ring_commit(TIMEOUT_US));
	ati_mm_write(W218X_CP_RB_BASE, CP_RING_BASE);
	test_eq_u32("a write of CP_RB_BASE clears RPTR", 0, ati_mm_read(W218X_CP_RB_RPTR));
	cp_ring_init();
}

static void test_command_fifo(void) {
	test_category("Command FIFO behind WAIT_UNTIL");
	scratch_clear();
	cp_ring_put(cp_type0(W218X_WAIT_UNTIL, 1));
	cp_ring_put(WAIT_UNTIL_NEVER);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
	cp_ring_put(0x1234);
	test_check("WAIT_UNTIL keeps the engine busy", !cp_ring_commit(STALL_TIMEOUT_US));
	test_eq_u32("the CP itself is idle", 0, ati_mm_read(W218X_CP_STAT) & W218X_CP_STAT_CP_BUSY);
	test_eq_u32("the write behind WAIT_UNTIL takes a FIFO entry", COMMAND_FIFO_ENTRIES - 1,
		ati_mm_read(W218X_RBBM_STATUS) & W218X_RBBM_STATUS_CMDFIFO_AVAIL);
	ati_mm_write(W218X_SCRATCH_REG1, 0x5678);
	test_eq_u32("a host write of a scratch register waits in the FIFO", 0, ati_mm_read(W218X_SCRATCH_REG1));
	test_eq_u32("it takes the next entry", COMMAND_FIFO_ENTRIES - 2,
		ati_mm_read(W218X_RBBM_STATUS) & W218X_RBBM_STATUS_CMDFIFO_AVAIL);
	cp_restart();

	cp_ring_put(cp_type0(W218X_WAIT_UNTIL, 1));
	cp_ring_put(WAIT_UNTIL_NEVER);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, COMMAND_FIFO_ENTRIES * 4) | PM4_TYPE0_ONE_REG_WR);
	for (uint32_t i = 0; i < COMMAND_FIFO_ENTRIES * 4; i++)
		cp_ring_put(i);
	test_check("more writes than entries", !cp_ring_commit(STALL_TIMEOUT_US));
	test_eq_u32("the FIFO is full", 0, ati_mm_read(W218X_RBBM_STATUS) & W218X_RBBM_STATUS_CMDFIFO_AVAIL);
	test_check("the full FIFO stops the CP", (ati_mm_read(W218X_CP_STAT) & W218X_CP_STAT_CP_BUSY) != 0);
	cp_restart();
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

static bool feed_ring(uint32_t first_value, uint32_t count) {
	uint32_t sent = 0;
	while (sent < count) {
		uint32_t chunk = MIN(count - sent, FEED_DWORDS);
		for (uint32_t i = 0; i < chunk; i++)
			cp_ring_put(first_value + sent + i);
		sent += chunk;
		cp_ring_commit(0);
		uint32_t wptr = ati_mm_read(W218X_CP_RB_WPTR);
		stopwatch_t started = stopwatch_get();
		while (ati_mm_read(W218X_CP_RB_RPTR) != wptr) {
			if (stopwatch_elapsed_us(started) > TIMEOUT_US)
				return false;
		}
		test_watchdog_serve();
	}
	return true;
}

static void test_longest_packets(void) {
	test_category("Packets of 16384 dwords, four times the ring");
	cp_ring_init();
	scratch_clear();
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, MAX_PACKET_DWORDS) | PM4_TYPE0_ONE_REG_WR);
	test_check("the CP takes a type-0 body but its last dword", feed_ring(0, MAX_PACKET_DWORDS - 1));
	test_check("it stays inside the packet", !cp_ring_commit(STALL_TIMEOUT_US));
	test_check("the last dword completes it", feed_ring(MAX_PACKET_DWORDS - 1, 1) && cp_ring_commit(TIMEOUT_US));
	test_eq_u32("which is written to the register", MAX_PACKET_DWORDS - 1, ati_mm_read(W218X_SCRATCH_REG0));

	cp_ring_put(cp_type3(PM4_NOP, MAX_PACKET_DWORDS));
	test_check("a NOP takes its body", feed_ring(cp_type0(W218X_SCRATCH_REG1, 1), MAX_PACKET_DWORDS));
	cp_ring_put(cp_type0(W218X_SCRATCH_REG2, 1));
	cp_ring_put(MAX_PACKET_DWORDS);
	test_check("the next packet completes", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("the body is not executed", 0, ati_mm_read(W218X_SCRATCH_REG1));
	test_eq_u32("the next packet is executed", MAX_PACKET_DWORDS, ati_mm_read(W218X_SCRATCH_REG2));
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
	cp_ring_put(PM4_TYPE2);
	test_check("filler completes", cp_ring_commit(TIMEOUT_US));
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
	test_eq_u32("the other status bits stay", W218X_GEN_INT_STATUS_GUI_IDLE_STAT,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_GUI_IDLE_STAT);
}

static void crtc_start(void) {
	ati_crtc_start(W218X_GRAPHIC_CNTL_EN_CRTC | W218X_GRAPHIC_CNTL_UNK1 | W218X_GRAPHIC_CNTL_EN_GRAPHIC);
}

static void test_wait_until_conditions(void) {
	test_category("WAIT_UNTIL conditions");
	crtc_start();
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
			crtc_start();
		}
		test_watchdog_serve();
	}
	printf("# WAIT_UNTIL bits that stall with the CRTC running: %08lX\n", stalled);
	test_eq_u32("bits 1-5, 7, 8 and 11-13 stall, every other bit passes", WAIT_UNTIL_STALLING_BITS, stalled);

	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL,
		W218X_GRAPHIC_DB_BUF_CNTL_EN_DB_BUF | W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE);
	cp_ring_put(cp_type0(W218X_WAIT_UNTIL, 1));
	cp_ring_put(W218X_WAIT_UNTIL_WAIT_DB_BUF_UPDATE);
	test_check("WAIT_DB_BUF_UPDATE is released by the CRTC frame that applies a pending latch",
		cp_ring_commit(WAIT_UNTIL_TIMEOUT_US));

	cp_ring_put(cp_type0(W218X_WAIT_UNTIL, 1));
	cp_ring_put(W218X_WAIT_UNTIL_WAIT_DB_BUF_UPDATE);
	test_check("WAIT_DB_BUF_UPDATE stalls without a pending latch", !cp_ring_commit(WAIT_UNTIL_TIMEOUT_US));
	ati_mm_write(W218X_GRAPHIC_DB_BUF_CNTL,
		W218X_GRAPHIC_DB_BUF_CNTL_EN_DB_BUF | W218X_GRAPHIC_DB_BUF_CNTL_DB_BUF_CNTL_UPDATE);
	test_check("a latch written during the wait releases it too", cp_ring_commit(WAIT_UNTIL_TIMEOUT_US));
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

static void test_prefetch(void) {
	test_category("Ring prefetch");
	cp_restart();
	scratch_clear();
	ati_mm_write(W218X_CP_ME_CNTL, 0);
	for (uint32_t i = 0; i < PREFETCH_PACKETS; i++) {
		cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
		cp_ring_put(i + 1);
	}
	test_check("the halted CP does not finish", !cp_ring_commit(STALL_TIMEOUT_US));
	for (uint32_t i = 0; i < PREFETCH_PACKETS; i++)
		ati_write32(CP_RING_BASE + 2 * i * sizeof(uint32_t), cp_type0(W218X_SCRATCH_REG1, 1));
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE);
	test_check("the CP continues", cp_ring_commit(TIMEOUT_US));
	test_eq_u32("the CP has read 16 dwords ahead: they run as they were", PREFETCH_DWORDS / 2,
		ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("the dwords behind them run as rewritten", PREFETCH_PACKETS, ati_mm_read(W218X_SCRATCH_REG1));
}

static bool restart_block(void) {
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_SOFT_RESET_CP);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_SOFT_RESET_CP, 0);
	cp_ring_init();
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG1, 1));
	cp_ring_put(RESTART_VALUE);
	return cp_ring_commit(TIMEOUT_US) && ati_mm_read(W218X_SCRATCH_REG1) == RESTART_VALUE;
}

static void put_pending_packets(void) {
	for (uint32_t i = 0; i < PENDING_PACKETS; i++) {
		cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
		cp_ring_put(i + 1);
	}
}

static void test_block_reset(void) {
	test_category("SOFT_RESET_CP with packets in the ring");
	cp_restart();
	scratch_clear();
	ati_mm_write(W218X_CP_ME_CNTL, 0);
	put_pending_packets();
	test_check("the halted CP does not finish", !cp_ring_commit(STALL_TIMEOUT_US));
	test_check("a new ring runs after the reset, the microcode stays", restart_block());
	test_eq_u32("the old packets are gone", 0, ati_mm_read(W218X_SCRATCH_REG0));

	cp_restart();
	scratch_clear();
	cp_ring_put(cp_type0(W218X_WAIT_UNTIL, 1));
	cp_ring_put(WAIT_UNTIL_NEVER);
	put_pending_packets();
	test_check("WAIT_UNTIL stalls the CP", !cp_ring_commit(STALL_TIMEOUT_US));
	test_check("the reset does not end a wait of the command FIFO", !restart_block());

	cp_restart();
	scratch_clear();
	ati_mm_write(W218X_CP_ME_CNTL, 0);
	put_pending_packets();
	cp_ring_commit(STALL_TIMEOUT_US);
	cp_ring_init();
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG1, 1));
	cp_ring_put(RESTART_VALUE);
	test_check("without the reset a busy CP does not take a new ring", !cp_ring_commit(TIMEOUT_US));
	test_eq_u32("its packet does not run", 0, ati_mm_read(W218X_SCRATCH_REG1));
	cp_restart();
}

static void configure_image(void) {
	struct ati_image_path path = ati_image_get_copy(IMAGE_SOURCE, IMAGE_OUTPUT, IMAGE_WIDTH, IMAGE_LINES);
	ati_image_path_reset();
	ati_image_path_configure(&path);
}

static bool is_wait_stalled(uint32_t condition) {
	cp_ring_put(cp_type0(W218X_WAIT_UNTIL, 1));
	cp_ring_put(condition);
	return !cp_ring_commit(NO_IMAGE_TIMEOUT_US);
}

static void test_image_waits(void) {
	test_category("WAIT_UNTIL for an image of channel 1");
	static const struct {
		const char *name;
		uint32_t condition;
		bool is_released;
	} CASES[] = {
		{ "WAIT_RTDMA_VP_WRITE_IDLE", W218X_WAIT_UNTIL_WAIT_RTDMA_VP_WRITE_IDLE, true },
		{ "UNK5", W218X_WAIT_UNTIL_UNK5, true },
		{ "WAIT_RTDMA_VIP_WRITE_IDLE", W218X_WAIT_UNTIL_WAIT_RTDMA_VIP_WRITE_IDLE, false },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		cp_restart();
		configure_image();
		printf("# %s\n", CASES[i].name);
		test_check("stalls while no image runs", is_wait_stalled(CASES[i].condition));
		ati_mm_write(W218X_RTDMA_VP_WR_STA_ACK, ATI_IMAGE_STATUS_ALL);
		ati_mm_update(W218X_RTDMA_CNTL, 0, W218X_RTDMA_CNTL_START);
		bool is_released = cp_ring_commit(TIMEOUT_US);
		bool is_image_done = (ati_mm_read(W218X_RTDMA_VP_WR_STA_ACK) & W218X_RTDMA_VP_WR_STA_ACK_BUF0_STA) != 0;
		test_check(CASES[i].is_released ? "the end of an image releases it" : "an image does not release it",
			is_image_done && is_released == CASES[i].is_released);
	}
	cp_restart();
}

static void test_camera_wait(void) {
	test_category("WAIT_UNTIL for a camera frame");
	cp_restart();
	if (!test_check("the camera starts", ati_camera_start_sensor() != NULL))
		return;
	ati_mm_write(W218X_VIP_V_WINDOW, (IMAGE_LINES - 1) << W218X_VIP_V_WINDOW_END_SHIFT);
	ati_mm_write(W218X_VIP_H_WINDOW, (2 * IMAGE_WIDTH) << W218X_VIP_H_WINDOW_WIDTH_SHIFT);
	ati_mm_write(W218X_VIP_CAPTURE_CONF, 2U << W218X_VIP_CAPTURE_CONF_BUF_MODE_SHIFT);
	ati_mm_write(W218X_VIP_PORT_CONF, W218X_VIP_PORT_CONF_INPUT_EN);
	ati_mm_write(W218X_RTDMA_VIP_BUF, 0);
	ati_mm_write(W218X_RTDMA_VIP_BUF0_Y_PNTR, IMAGE_OUTPUT);
	ati_mm_write(W218X_RTDMA_VIP_BUF_PITCH, 2 * IMAGE_WIDTH);
	ati_mm_write(W218X_RTDMA_VIP_PLANE_SIZE,
		((IMAGE_WIDTH - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_HSIZE_SHIFT) |
		((IMAGE_LINES - 1) << W218X_RTDMA_VIP_PLANE_SIZE_PLANE_VSIZE_SHIFT));
	ati_mm_write(W218X_RTDMA_VIP_BLOCK_SIZE,
		(ATI_IMAGE_BLOCK - 1) << W218X_RTDMA_VIP_BLOCK_SIZE_BLOCK_HSIZE_SHIFT);
	test_check("WAIT_RTDMA_VIP_WRITE_IDLE stalls without a capture",
		is_wait_stalled(W218X_WAIT_UNTIL_WAIT_RTDMA_VIP_WRITE_IDLE));
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, W218X_VIP_CAPTURE_CNTL_START);
	test_check("a captured frame releases it", cp_ring_commit(CAMERA_FRAME_TIMEOUT_US));
	test_check("the frame has ended", (ati_mm_read(W218X_RTDMA_VIP_STA_ACK) & W218X_RTDMA_VIP_STA_ACK_BUF0_STA) != 0);
	ati_mm_write(W218X_VIP_CAPTURE_CNTL, 0);
	ati_camera_stop();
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
	test_partial_packet();
	test_halt();
	test_read_pointer_reset();
	test_command_fifo();
	test_ring_wrap();
	test_longest_packets();
	test_small_ring();
	test_wait_for_interrupt();
	test_wait_until_conditions();
	test_indirect_buffer();
	test_prefetch();
	test_block_reset();
	test_image_waits();
	test_camera_wait();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
