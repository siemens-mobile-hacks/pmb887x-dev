#include "timings.h"

#include <pmb887x.h>

#include "mmu.h"

#define SDRAM_CS 1
#define SDRAM_CONTROLLER 0
#define ADDRSEL_WINDOW_BITS 27
#define SDRAM_BANKS 4
#define MIN_PAGE_BYTES 256

#define REFRESH_CLOCKS_UNIT 64
#define REFRESH_INTERVALS_PER_S 128000
#define FREQUENT_REFRESH ((4 << EBU_SDRMREF_REFRESHC_SHIFT) | EBU_SDRMREF_REFRESHR)

#define TRFC_CLOCKS_CRCE 8

/* Intervals between commands in SDRAM clocks that the SDRMCON and SDRMOD fields can express. */
const struct timing_range TIMING_RANGES[TIMING_COUNT] = {
	[TIMING_CL] = { "CL", 2, 3 },
	[TIMING_RCD] = { "tRCD", 2, 5 },
	[TIMING_RP] = { "tRP", 2, 5 },
	[TIMING_RFC] = { "tRFC", 2, 17 },
	[TIMING_RAS] = { "tRAS", 1, 16 },
};

const struct timings SLOWEST_TIMINGS = { { 3, 5, 5, 17, 16 } };

bool sdram_read_geometry(struct sdram *sdram) {
	uint32_t addrsel = EBU_ADDRSEL(SDRAM_CS);
	if ((addrsel & EBU_ADDRSEL_REGENAB) == 0)
		return false;

	uint32_t mask = (addrsel & EBU_ADDRSEL_MASK) >> EBU_ADDRSEL_MASK_SHIFT;
	uint32_t sdrmcon = EBU_SDRMCON(SDRAM_CONTROLLER);
	sdram->bytes = BIT(ADDRSEL_WINDOW_BITS - mask);
	sdram->bank_bytes = sdram->bytes / SDRAM_BANKS;
	sdram->page_bytes = MIN_PAGE_BYTES << ((sdrmcon & EBU_SDRMCON_AWIDTH) >> EBU_SDRMCON_AWIDTH_SHIFT);
	sdram->geometry = sdrmcon & (EBU_SDRMCON_AWIDTH | EBU_SDRMCON_PAGEM | EBU_SDRMCON_BANKM);
	return true;
}

void sdram_set_refresh(const struct sdram *sdram, enum refresh_mode mode) {
	uint32_t sdrmref = 0;
	if (mode == REFRESH_NORMAL)
		sdrmref = (sdram->hz / REFRESH_INTERVALS_PER_S / REFRESH_CLOCKS_UNIT) << EBU_SDRMREF_REFRESHC_SHIFT;
	if (mode == REFRESH_FREQUENT)
		sdrmref = FREQUENT_REFRESH;
	EBU_SDRMREF(SDRAM_CONTROLLER) = sdrmref;
}

static uint32_t timings_to_sdrmcon(const struct sdram *sdram, const struct timings *timings) {
	const uint32_t *clocks = timings->clocks;
	uint32_t rfc = clocks[TIMING_RFC] - TIMING_RANGES[TIMING_RFC].min;
	return (
		sdram->geometry |
		sdram->clock_sdrmcon |
		EBU_SDRMCON_CRFSH |
		EBU_SDRMCON_CRSC |
		((clocks[TIMING_RCD] - TIMING_RANGES[TIMING_RCD].min) << EBU_SDRMCON_CRCD_SHIFT) |
		((clocks[TIMING_RP] - TIMING_RANGES[TIMING_RP].min) << EBU_SDRMCON_CRP_SHIFT) |
		((clocks[TIMING_RAS] - TIMING_RANGES[TIMING_RAS].min) << EBU_SDRMCON_CRAS_SHIFT) |
		((rfc % TRFC_CLOCKS_CRCE) << EBU_SDRMCON_CRC_SHIFT) |
		(rfc >= TRFC_CLOCKS_CRCE ? EBU_SDRMCON_CRCE : 0)
	);
}

void sdram_set_timings(const struct sdram *sdram, const struct timings *timings) {
	mmu_flush_dcache();
	EBU_SDRMCON(SDRAM_CONTROLLER) = timings_to_sdrmcon(sdram, timings);
	sdram_set_refresh(sdram, REFRESH_NORMAL);
	EBU_SDRMOD(SDRAM_CONTROLLER) = (timings->clocks[TIMING_CL] << EBU_SDRMOD_CASLAT_SHIFT) | EBU_SDRMOD_BURSTL_8;
	while ((EBU_SDRSTAT(SDRAM_CONTROLLER) & EBU_SDRSTAT_SDRM_BUSY) != 0);
}
