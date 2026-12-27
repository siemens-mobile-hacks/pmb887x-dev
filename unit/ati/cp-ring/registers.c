#include <pmb887x.h>

#include "ati/common/ati.h"
#include "ati/common/cp.h"
#include "test.h"

#define TIMEOUT_US 20000U
#define SETTLE_US 200U
#define WRITE_BACK (ATI_SRAM_BASE + 0x18000U)
#define INDIRECT_BUFFER (ATI_SRAM_BASE + 0x18100U)
#define UNTOUCHED 0xEEEEEEEEU
#define SCRATCH_COUNT 6U
#define QUEUE_DWORDS 16U
#define COMMAND_FIFO_ENTRIES 16U
#define PACKET_DWORDS 2U
#define PENDING_PACKETS 64U
#define INDIRECT_PACKETS 32U
#define STEPS 6U
#define RING_CONTROL ((CP_RB_BUFSZ << W218X_CP_RB_CNTL_RB_BUFSZ_SHIFT) | W218X_CP_RB_CNTL_RB_NO_UPDATE)
#define SMALL_RING_DWORDS 64U
#define SMALL_RING_CONTROL ((5U << W218X_CP_RB_CNTL_RB_BUFSZ_SHIFT) | W218X_CP_RB_CNTL_RB_NO_UPDATE)
#define POINTER_MODES \
	(W218X_CIF_CNTL_DBG_DIS_PM4_HW_UPDATE | W218X_CIF_CNTL_DBG_DIS_ADDR_COMP_PM4_SW_UPDATE)
#define MAX_FETCH_NONE 2U
#define SCRATCH_VALUE 0x11223340U
#define COUNTED_VALUE 0x5AC31234U
#define WAIT_FOREVER W218X_WAIT_UNTIL_UNK5
#define CP_STAT_BUSY (W218X_CP_STAT_CP_BUSY | W218X_CP_STAT_CMDSTRM_BUSY | W218X_CP_STAT_CSI_BUSY)
#define CP_STAT_RING (W218X_CP_STAT_CSF_PRIMARY_BUSY | W218X_CP_STAT_CSQ_PRIMARY_BUSY)
#define CP_STAT_INDIRECT (W218X_CP_STAT_CSF_INDIRECT_BUSY | W218X_CP_STAT_CSQ_INDIRECT_BUSY)

struct watermark_case {
	uint32_t ring_dwords;
	uint32_t buffer_size;
};

static uint32_t get_scratch_offset(uint32_t index) {
	return W218X_SCRATCH_REG0 + index * sizeof(uint32_t);
}

static void put_packets(uint32_t count) {
	for (uint32_t i = 0; i < count; i++) {
		cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
		cp_ring_put(i + 1);
	}
}

static void restart(uint32_t ring_control) {
	cp_restart();
	for (uint32_t i = 0; i < SCRATCH_COUNT; i++)
		ati_mm_write(get_scratch_offset(i), 0);
	ati_mm_write(W218X_CP_RB_CNTL, ring_control);
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE);
	test_watchdog_reset();
}

static void restart_halted(uint32_t ring_control) {
	restart(ring_control);
	ati_mm_write(W218X_CP_ME_CNTL, 0);
}

static bool is_watermark_set(void) {
	return (ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_RB_WATERMARK_STAT) != 0;
}

static void queue_until(uint32_t write_pointer) {
	ati_mm_write(W218X_CP_RB_WPTR, write_pointer);
	stopwatch_usleep(SETTLE_US);
}

static bool is_watermark_set_at(uint32_t write_pointer) {
	queue_until(write_pointer);
	return is_watermark_set();
}

static void check_watermark_interrupt(void) {
	gpio_init_input(GPIO_MM_INT0, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	restart_halted(RING_CONTROL);
	ati_mm_update(W218X_CIF_CNTL, W218X_CIF_CNTL_INTERRUPT_ACTIVE_HIGH, W218X_CIF_CNTL_INTB_OE);
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	test_check("a full ring sets the status", is_watermark_set_at(CP_RING_DWORDS - 1));
	test_check("the masked status leaves MM_INT0 released", !ati_int0_is_low());
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_RB_WATERMARK_INT_EN);
	test_check("RB_WATERMARK_INT_EN drives MM_INT0", ati_int0_is_low());
	test_check("RB_WATERMARK_INT_MASK hides it", ati_int0_is_masked_by(W218X_DSP_INT_MASK_RB_WATERMARK_INT_MASK));
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	test_check("masking releases it", !ati_int0_is_low());
}

static void test_watermark(void) {
	test_category("CP_RB_CNTL.RB_WATERMARK");
	static const struct watermark_case RINGS[] = { { 1024, 9 }, { CP_RING_DWORDS, CP_RB_BUFSZ } };
	static const uint32_t SIXTEENTHS[] = { 8, 12, 14, 15 };
	for (uint32_t i = 0; i < CP_RING_DWORDS; i++)
		ati_write32(CP_RING_BASE + i * sizeof(uint32_t), i % PACKET_DWORDS ? i : cp_type0(W218X_SCRATCH_REG0, 1));
	for (uint32_t ring = 0; ring < ARRAY_SIZE(RINGS); ring++) {
		for (uint32_t code = 0; code < ARRAY_SIZE(SIXTEENTHS); code++) {
			restart_halted((RINGS[ring].buffer_size << W218X_CP_RB_CNTL_RB_BUFSZ_SHIFT) |
				W218X_CP_RB_CNTL_RB_NO_UPDATE | (code << W218X_CP_RB_CNTL_RB_WATERMARK_SHIFT));
			queue_until(QUEUE_DWORDS);
			ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_RB_WATERMARK_STAT);
			uint32_t threshold = RINGS[ring].ring_dwords * SIXTEENTHS[code] / 16 + QUEUE_DWORDS;
			bool is_early = is_watermark_set_at(threshold - 1);
			bool is_raised = is_watermark_set_at(threshold);
			printf("# ring of %lu dwords, %lu of them written\n", RINGS[ring].ring_dwords, threshold);
			test_check("RB_WATERMARK_STAT rises at this dword", !is_early && is_raised);
		}
	}
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_RB_WATERMARK_STAT);
	test_check("the full ring sets it again", is_watermark_set());
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE);
	stopwatch_usleep_wd(TIMEOUT_US);
	test_check("it stays after the ring is empty", is_watermark_set());
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_RB_WATERMARK_STAT);
	test_check("until it is acknowledged", !is_watermark_set());
	check_watermark_interrupt();
}

static void check_write_back(uint32_t block_size) {
	uint32_t period = 2U << block_size;
	restart_halted((CP_RB_BUFSZ << W218X_CP_RB_CNTL_RB_BUFSZ_SHIFT) | (block_size << W218X_CP_RB_CNTL_RB_BLKSZ_SHIFT));
	ati_write32(WRITE_BACK, UNTOUCHED);
	ati_mm_write(W218X_CP_RB_RPTR_ADDR, WRITE_BACK | W218X_CP_RB_RPTR_ADDR_RB_RPTR_SWAP);
	put_packets(2 * period);
	cp_ring_commit(SETTLE_US);
	uint32_t errors = 0;
	for (uint32_t packet = 1; packet <= period; packet++) {
		ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_STEP);
		uint32_t read_pointer = ati_mm_read(W218X_CP_RB_RPTR);
		uint32_t written = read_pointer / period * period;
		errors += ati_read(WRITE_BACK) != (written ? written : UNTOUCHED);
	}
	printf("# RB_BLKSZ %lu\n", block_size);
	test_eq_u32("the read pointer is written every 2^(RB_BLKSZ + 1) dwords", 0, errors);
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE);
}

static void test_write_back(void) {
	test_category("CP_RB_RPTR_ADDR");
	for (uint32_t block_size = 1; block_size <= 5; block_size++)
		check_write_back(block_size);
	restart((CP_RB_BUFSZ << W218X_CP_RB_CNTL_RB_BUFSZ_SHIFT) | (5U << W218X_CP_RB_CNTL_RB_BLKSZ_SHIFT));
	ati_mm_write(W218X_CP_RB_RPTR_ADDR, WRITE_BACK);
	put_packets(1);
	test_check("the idle CP writes it at once", cp_ring_commit(TIMEOUT_US) && ati_read(WRITE_BACK) == PACKET_DWORDS);
	restart(RING_CONTROL);
	ati_write32(WRITE_BACK, UNTOUCHED);
	put_packets(1);
	test_check("RB_NO_UPDATE turns it off", cp_ring_commit(TIMEOUT_US) && ati_read(WRITE_BACK) == UNTOUCHED);
}

static void check_scratch_copies(const char *name, uint32_t mask, bool is_host) {
	restart(RING_CONTROL);
	for (uint32_t i = 0; i < SCRATCH_COUNT; i++)
		ati_write32(WRITE_BACK + i * sizeof(uint32_t), UNTOUCHED);
	ati_mm_write(W218X_SCRATCH_ADDR, WRITE_BACK);
	ati_mm_write(W218X_SCRATCH_UMSK, mask | W218X_SCRATCH_UMSK_SCRATCH_SWAP);
	for (uint32_t i = 0; i < SCRATCH_COUNT; i++) {
		if (is_host) {
			ati_mm_write(get_scratch_offset(i), SCRATCH_VALUE + i);
		} else {
			cp_ring_put(cp_type0(get_scratch_offset(i), 1));
			cp_ring_put(SCRATCH_VALUE + i);
		}
	}
	bool is_done = cp_ring_commit(TIMEOUT_US);
	stopwatch_usleep(SETTLE_US);
	uint32_t copied = 0;
	uint32_t wrong = 0;
	for (uint32_t i = 0; i < SCRATCH_COUNT; i++) {
		uint32_t value = ati_read(WRITE_BACK + i * sizeof(uint32_t));
		copied |= value != UNTOUCHED ? BIT(i) : 0;
		wrong += value != UNTOUCHED && value != SCRATCH_VALUE + i;
	}
	test_check(name, is_done && copied == mask && wrong == 0);
	ati_mm_write(W218X_SCRATCH_UMSK, 0);
}

static void test_scratch_copies(void) {
	test_category("SCRATCH_UMSK and SCRATCH_ADDR");
	check_scratch_copies("CP writes of the six registers are copied", 0x3F, false);
	check_scratch_copies("a mask selects the registers", 0x25, false);
	check_scratch_copies("host writes are copied too", 0x1A, true);
}

static void test_step(void) {
	test_category("CP_ME_CNTL.ME_STEP");
	restart_halted(RING_CONTROL);
	put_packets(PENDING_PACKETS);
	cp_ring_commit(SETTLE_US);
	uint32_t errors = 0;
	for (uint32_t step = 0; step <= STEPS; step++) {
		errors += ati_mm_read(W218X_SCRATCH_REG0) != step;
		ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_STEP);
	}
	test_eq_u32("every step runs one packet", 0, errors);
	restart_halted(RING_CONTROL);
	for (uint32_t i = 0; i < PENDING_PACKETS; i++)
		cp_ring_put(PM4_TYPE2);
	cp_ring_commit(SETTLE_US);
	test_eq_u32("the halted CP drops type 2 packets", PENDING_PACKETS, ati_mm_read(W218X_CP_RB_RPTR));
	test_eq_u32("the CP stays halted", 0, ati_mm_read(W218X_CP_ME_CNTL) &
		(W218X_CP_ME_CNTL_ME_STEP | W218X_CP_ME_CNTL_ME_MODE));
}

static uint32_t get_free_places(uint32_t field, uint32_t shift) {
	return (ati_mm_read(W218X_CP_CSQ_CNTL) & field) >> shift;
}

static void check_state(uint32_t status, uint32_t ring_places, uint32_t indirect_places) {
	uint32_t watched = CP_STAT_BUSY | CP_STAT_RING | CP_STAT_INDIRECT | W218X_CP_STAT_RCIU_BUSY;
	test_eq_u32("CP_STAT", status, ati_mm_read(W218X_CP_STAT) & watched);
	test_eq_u32("free places in the ring queue", ring_places,
		get_free_places(W218X_CP_CSQ_CNTL_CSQ_CNT_PRIMARY, W218X_CP_CSQ_CNTL_CSQ_CNT_PRIMARY_SHIFT));
	test_eq_u32("free places in the indirect buffer queue", indirect_places,
		get_free_places(W218X_CP_CSQ_CNTL_CSQ_CNT_INDIRECT, W218X_CP_CSQ_CNTL_CSQ_CNT_INDIRECT_SHIFT));
}

static void check_command_fifo(uint32_t expected) {
	uint32_t watched = W218X_RBBM_STATUS_CF_PIPE_BUSY | W218X_RBBM_STATUS_ENG_EV_BUSY |
		W218X_RBBM_STATUS_CP_CMDSTRM_BUSY | W218X_RBBM_STATUS_GUI_ACTIVE | W218X_RBBM_STATUS_CMDFIFO_AVAIL;
	test_eq_u32("RBBM_STATUS", expected, ati_mm_read(W218X_RBBM_STATUS) & watched);
}

static uint32_t get_queue_position(uint32_t field, uint32_t shift) {
	return (ati_mm_read(W218X_CP_CSQ_STAT) & field) >> shift;
}

static void test_idle_state(void) {
	test_category("Status registers of the idle CP");
	restart(RING_CONTROL);
	check_state(0, QUEUE_DWORDS - 1, QUEUE_DWORDS - 1);
	check_command_fifo(COMMAND_FIFO_ENTRIES);
}

static void test_halted_state(void) {
	test_category("Status registers of the halted CP");
	restart_halted(RING_CONTROL);
	put_packets(PENDING_PACKETS);
	cp_ring_commit(SETTLE_US);
	check_state(CP_STAT_BUSY | CP_STAT_RING, 1, QUEUE_DWORDS - 1);
	check_command_fifo(W218X_RBBM_STATUS_GUI_ACTIVE | W218X_RBBM_STATUS_CP_CMDSTRM_BUSY | COMMAND_FIFO_ENTRIES);
	uint32_t read = get_queue_position(W218X_CP_CSQ_STAT_CSQ_RPTR_PRIMARY, W218X_CP_CSQ_STAT_CSQ_RPTR_PRIMARY_SHIFT);
	uint32_t write = get_queue_position(W218X_CP_CSQ_STAT_CSQ_WPTR_PRIMARY, W218X_CP_CSQ_STAT_CSQ_WPTR_PRIMARY_SHIFT);
	test_eq_u32("CP_CSQ_STAT: the first packet has left the queue", QUEUE_DWORDS - PACKET_DWORDS,
		(write - read) % QUEUE_DWORDS);
	test_eq_u32("CP_RB_RPTR stands behind it", PACKET_DWORDS, ati_mm_read(W218X_CP_RB_RPTR));
}

static void test_blocked_state(void) {
	test_category("Status registers inside of an indirect buffer behind WAIT_UNTIL");
	restart(RING_CONTROL);
	for (uint32_t i = 0; i < INDIRECT_PACKETS; i++) {
		ati_write32(INDIRECT_BUFFER + 2 * i * sizeof(uint32_t), cp_type0(W218X_SCRATCH_REG0, 1));
		ati_write32(INDIRECT_BUFFER + (2 * i + 1) * sizeof(uint32_t), i);
	}
	cp_ring_put(cp_type0(W218X_WAIT_UNTIL, 1));
	cp_ring_put(WAIT_FOREVER);
	cp_ring_put(cp_type0(W218X_CP_IB_BASE, 2));
	cp_ring_put(INDIRECT_BUFFER);
	cp_ring_put(INDIRECT_PACKETS * PACKET_DWORDS);
	put_packets(PENDING_PACKETS);
	cp_ring_commit(SETTLE_US);
	check_command_fifo(W218X_RBBM_STATUS_GUI_ACTIVE | W218X_RBBM_STATUS_CP_CMDSTRM_BUSY |
		W218X_RBBM_STATUS_CF_PIPE_BUSY | W218X_RBBM_STATUS_ENG_EV_BUSY);
	uint32_t read = get_queue_position(W218X_CP_CSQ_STAT_CSQ_RPTR_INDIRECT, W218X_CP_CSQ_STAT_CSQ_RPTR_INDIRECT_SHIFT);
	uint32_t write = get_queue_position(W218X_CP_CSQ_STAT_CSQ_WPTR_INDIRECT, W218X_CP_CSQ_STAT_CSQ_WPTR_INDIRECT_SHIFT);
	uint32_t queued = (write - read) % QUEUE_DWORDS;
	test_eq_u32("CP_CSQ_STAT and CP_CSQ_CNTL agree about the indirect buffer queue", QUEUE_DWORDS - 1 - queued,
		get_free_places(W218X_CP_CSQ_CNTL_CSQ_CNT_INDIRECT, W218X_CP_CSQ_CNTL_CSQ_CNT_INDIRECT_SHIFT));
	test_check("the queue is not empty", queued > 0);
	uint32_t blocked = CP_STAT_BUSY | CP_STAT_RING | CP_STAT_INDIRECT | W218X_CP_STAT_RCIU_BUSY;
	test_eq_u32("CP_STAT", blocked, ati_mm_read(W218X_CP_STAT) & blocked);
}

static void test_ring_fetch(void) {
	test_category("CP_RB_CNTL.MAX_FETCH and BUF_SWAP");
	for (uint32_t fetch = 0; fetch < 4; fetch++) {
		restart(RING_CONTROL | (fetch << W218X_CP_RB_CNTL_MAX_FETCH_SHIFT));
		put_packets(PENDING_PACKETS);
		bool is_done = cp_ring_commit(TIMEOUT_US) && ati_mm_read(W218X_SCRATCH_REG0) == PENDING_PACKETS;
		printf("# MAX_FETCH %lu\n", fetch);
		if (fetch == MAX_FETCH_NONE) {
			test_eq_u32("the CP reads nothing", 0, ati_mm_read(W218X_CP_RB_RPTR));
		} else {
			test_check("the packets run", is_done);
		}
	}
	restart(RING_CONTROL | W218X_CP_RB_CNTL_BUF_SWAP);
	put_packets(1);
	test_check("BUF_SWAP does not change the packets", cp_ring_commit(TIMEOUT_US) &&
		ati_mm_read(W218X_SCRATCH_REG0) == 1);
}

static bool runs_first_packets(uint32_t ring_control) {
	restart_halted(ring_control);
	for (uint32_t i = 0; i < QUEUE_DWORDS / PACKET_DWORDS; i++) {
		cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
		cp_ring_put(1);
	}
	cp_ring_put(cp_type0(W218X_SCRATCH_REG1, 1));
	cp_ring_put(1);
	ati_mm_write(W218X_CP_RB_RPTR_WR, QUEUE_DWORDS);
	ati_mm_write(W218X_CP_ME_CNTL, W218X_CP_ME_CNTL_ME_MODE);
	test_check("the packet behind them runs", cp_ring_commit(TIMEOUT_US) && ati_mm_read(W218X_SCRATCH_REG1) == 1);
	return ati_mm_read(W218X_SCRATCH_REG0) != 0;
}

static void test_read_pointer_write(void) {
	test_category("CP_RB_RPTR_WR");
	test_check("without RB_RPTR_WR_ENA the ring starts at 0", runs_first_packets(RING_CONTROL));
	test_check("with it the CP skips the packets before the pointer",
		!runs_first_packets(RING_CONTROL | W218X_CP_RB_CNTL_RB_RPTR_WR_ENA));
}

static uint32_t write_ring_dword(uint32_t slot) {
	ati_write32(CP_RING_BASE + slot * sizeof(uint32_t), PM4_TYPE2);
	return ati_mm_read(W218X_CP_RB_WPTR);
}

static uint32_t set_write_pointer(uint32_t value) {
	ati_mm_write(W218X_CP_RB_WPTR, value);
	return ati_mm_read(W218X_CP_RB_WPTR);
}

static void set_pointer_mode(uint32_t mode) {
	ati_mm_update(W218X_CIF_CNTL_DBG, POINTER_MODES, mode);
}

static void test_counted_write_pointer(void) {
	test_category("CIF_CNTL_DBG: the chip counts the dwords written into the ring");
	restart_halted(SMALL_RING_CONTROL);
	set_pointer_mode(W218X_CIF_CNTL_DBG_DIS_PM4_HW_UPDATE);
	test_eq_u32("DIS_PM4_HW_UPDATE: a ring write leaves CP_RB_WPTR alone", 0, write_ring_dword(0));
	test_eq_u32("and a register write sets it", 10, set_write_pointer(10));

	set_pointer_mode(0);
	test_eq_u32("without it the first ring write counts from 0", 1, write_ring_dword(0));
	test_eq_u32("the slot does not matter", 2, write_ring_dword(SMALL_RING_DWORDS - 1));
	test_eq_u32("a write behind the ring does not count", 2, write_ring_dword(SMALL_RING_DWORDS));
	test_eq_u32("a register write is ignored", 2, set_write_pointer(10));

	set_pointer_mode(W218X_CIF_CNTL_DBG_DIS_ADDR_COMP_PM4_SW_UPDATE);
	test_eq_u32("DIS_ADDR_COMP_PM4_SW_UPDATE lets a register write through", 10, set_write_pointer(10));
	test_eq_u32("the next ring write returns to the count", 3, write_ring_dword(0));

	set_pointer_mode(W218X_CIF_CNTL_DBG_DIS_PM4_HW_UPDATE);
	set_pointer_mode(0);
	for (uint32_t i = 1; i < SMALL_RING_DWORDS; i++)
		write_ring_dword(0);
	test_eq_u32("DIS_PM4_HW_UPDATE clears the count", SMALL_RING_DWORDS - 1, ati_mm_read(W218X_CP_RB_WPTR));
	test_eq_u32("the count wraps with the ring", 0, write_ring_dword(0));

	restart(RING_CONTROL);
	set_pointer_mode(0);
	cp_ring_put(cp_type0(W218X_SCRATCH_REG0, 1));
	cp_ring_put(COUNTED_VALUE);
	stopwatch_usleep(SETTLE_US);
	test_eq_u32("the CP runs a packet without a register write", COUNTED_VALUE, ati_mm_read(W218X_SCRATCH_REG0));
	set_pointer_mode(W218X_CIF_CNTL_DBG_DIS_PM4_HW_UPDATE);
}

int main(void) {
	test_start("ATI CP registers");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!cp_microcode_is_present()) {
		test_skip("CP microcode tests", "the board firmware has no CP microcode at the known address");
		return test_finish();
	}
	test_watermark();
	test_write_back();
	test_scratch_copies();
	test_step();
	test_idle_state();
	test_halted_state();
	test_blocked_state();
	test_ring_fetch();
	test_read_pointer_write();
	test_counted_write_pointer();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
