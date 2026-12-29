#include <pmb887x.h>
#include <printf.h>
#include <stopwatch.h>

#include "cpu/mmu.h"
#include "cpu/move-unit.h"
#include "test.h"

#define LOOP_ITERATIONS 20000
#define BODY_REPEATS 8
#define LOOP_OVERHEAD_CYCLES 4
#define TOLERANCE_MCYCLES 60

typedef void move_workload(uint32_t iterations, const uint32_t *data);

move_workload move_timing_nop;
move_workload move_timing_umcr;
move_workload move_timing_umrc;
move_workload move_timing_umbbr;
move_workload move_timing_umrbb;
move_workload move_timing_ubbld;
move_workload move_timing_usald;
move_workload move_timing_umcr_nop;
move_workload move_timing_umrc_nop;
move_workload move_timing_ubbld_nop;
move_workload move_timing_usald_nop;
move_workload move_timing_umrc_use;
move_workload move_timing_umrc_umcr;
move_workload move_timing_umrc_umrc;

static const uint32_t line[8] __attribute__((aligned(32))) = { 1, 2, 3, 4, 5, 6, 7, 8 };

/* Every instruction takes one cycle more than in ARM DDI 0235C. UMRC delays an instruction that uses Rd. */
static const struct {
	const char *name;
	move_workload *run;
	uint32_t byte_offset;
	uint32_t mcycles;
} WORKLOADS[] = {
	{ "NOP", move_timing_nop, 0, 1000 },
	{ "UMCR", move_timing_umcr, 0, 2000 },
	{ "UMRC to the same register, 7 of 8 delayed", move_timing_umrc, 0, 2875 },
	{ "UMBBR", move_timing_umbbr, 0, 2000 },
	{ "UMRBB to the same register, 7 of 8 delayed", move_timing_umrbb, 0, 2875 },
	{ "UBBLD", move_timing_ubbld, 0, 3000 },
	{ "UBBLD with byte offset", move_timing_ubbld, 1, 3000 },
	{ "USALD", move_timing_usald, 0, 3000 },
	{ "USALD with byte offset 1", move_timing_usald, 1, 4000 },
	{ "USALD with byte offset 2", move_timing_usald, 2, 4000 },
	{ "USALD with byte offset 3", move_timing_usald, 3, 4000 },
	{ "UMCR and 3 NOPs", move_timing_umcr_nop, 0, 5000 },
	{ "UMRC and 3 NOPs", move_timing_umrc_nop, 0, 5000 },
	{ "UBBLD and 3 NOPs", move_timing_ubbld_nop, 0, 6000 },
	{ "USALD and 3 NOPs", move_timing_usald_nop, 0, 6000 },
	{ "UMRC, use of Rd, 2 NOPs", move_timing_umrc_use, 0, 6000 },
	{ "UMRC, UMCR, 2 NOPs", move_timing_umrc_umcr, 0, 6000 },
	{ "UMRC, UMRC to another register, 2 NOPs", move_timing_umrc_umrc, 0, 6000 },
};

static uint32_t measure_mcycles(move_workload *run) {
	run(1, line);
	(void) *(const volatile uint32_t *) line;
	bool irq_was_disabled = cpu_enable_irq(false);
	stopwatch_t start = stopwatch_get();
	run(LOOP_ITERATIONS, line);
	uint64_t elapsed_ns = stopwatch_elapsed_ns(start);
	cpu_enable_irq(!irq_was_disabled);

	uint32_t loop = (uint32_t) (elapsed_ns * (cpu_get_freq() / 1000) / 1000 / LOOP_ITERATIONS);
	return (loop - LOOP_OVERHEAD_CYCLES * 1000) / BODY_REPEATS;
}

int main(void) {
	test_start("MOVE coprocessor cycles");
	cpu_mmu_enable(true);
	for (size_t i = 0; i < ARRAY_SIZE(WORKLOADS); i++) {
		move_register_write(MOVE_BYTE_OFFSET, WORKLOADS[i].byte_offset);
		uint32_t mcycles = measure_mcycles(WORKLOADS[i].run);

		printf("# %s: %u mcycles, expected %u\n", WORKLOADS[i].name, (unsigned int) mcycles,
			(unsigned int) WORKLOADS[i].mcycles);
		test_check(WORKLOADS[i].name, test_u32_in_interval(mcycles, WORKLOADS[i].mcycles - TOLERANCE_MCYCLES,
			WORKLOADS[i].mcycles + TOLERANCE_MCYCLES));
		test_watchdog_serve();
	}
	return test_finish();
}
