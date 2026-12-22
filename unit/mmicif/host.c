#include <pmb887x.h>

#include "host.h"
#include "test.h"

#define MMICIF_HOST_DATA_BASE 0xFA000000U
#define MMICIF_HOST_STATUS_BASE 0xFA0F0000U
#define MMICIF_HOST_STATUS_READ_READY BIT(7)
#define MMICIF_HOST_TIMEOUT_MS 100U
#define MMICIF_HOST_TIMING_SET 1U
#define MMICIF_HOST_READ_CYCLE 10U
#define MMICIF_HOST_WRITE_CYCLE 3U

static void set_cycle(uint32_t cycle) {
	MMICIF_TIMA(MMICIF_HOST_TIMING_SET) =
		(MMICIF_TIMA(MMICIF_HOST_TIMING_SET) & ~MMICIF_TIMA_CYCLE) | (cycle << MMICIF_TIMA_CYCLE_SHIFT);
}

bool mmicif_host_read32(uint32_t address, uint32_t *value) {
	set_cycle(MMICIF_HOST_READ_CYCLE);
	MMIO16(MMICIF_HOST_STATUS_BASE) = 0;
	MMIO32(MMICIF_HOST_DATA_BASE) = address;
	stopwatch_t started = stopwatch_get();
	while ((MMIO16(MMICIF_HOST_STATUS_BASE) & MMICIF_HOST_STATUS_READ_READY) == 0 &&
		stopwatch_elapsed_ms(started) < MMICIF_HOST_TIMEOUT_MS)
		test_watchdog_serve();
	if ((MMIO16(MMICIF_HOST_STATUS_BASE) & MMICIF_HOST_STATUS_READ_READY) == 0)
		return false;
	*value = MMIO32(MMICIF_HOST_DATA_BASE);
	return true;
}

void mmicif_host_write32(uint32_t address, uint32_t value) {
	set_cycle(MMICIF_HOST_WRITE_CYCLE);
	MMIO16(MMICIF_HOST_STATUS_BASE) = 0;
	MMIO32(MMICIF_HOST_DATA_BASE) = address;
	MMIO32(MMICIF_HOST_DATA_BASE) = value;
}
