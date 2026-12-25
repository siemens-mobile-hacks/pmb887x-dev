#pragma once

#include "ati/common/ati.h"

#define AUDIO_KERNEL_CODE ATI_SDRAM_BASE
#define AUDIO_KERNEL_BLOCK (ATI_SDRAM_BASE + 0x40000U)
#define AUDIO_KERNEL_TASKS (AUDIO_KERNEL_BLOCK + 0x14)
#define AUDIO_KERNEL_STATE (AUDIO_KERNEL_BLOCK + 0x18)
#define AUDIO_KERNEL_MODULES (AUDIO_KERNEL_BLOCK + 0x1C)
#define AUDIO_KERNEL_CONTEXTS (AUDIO_KERNEL_BLOCK + 0x9C)
#define AUDIO_KERNEL_LIBRARIES (AUDIO_KERNEL_BLOCK + 0x15C)
#define AUDIO_KERNEL_CORE_MHZ_HIGH (AUDIO_KERNEL_BLOCK + 0x2E4)
#define AUDIO_KERNEL_CORE_MHZ_NORMAL (AUDIO_KERNEL_BLOCK + 0x2E8)
#define AUDIO_KERNEL_CORE_MHZ_LOW (AUDIO_KERNEL_BLOCK + 0x2EC)
#define AUDIO_KERNEL_IDLE_US (AUDIO_KERNEL_BLOCK + 0x2F0)
#define AUDIO_KERNEL_WRITES_READ (AUDIO_KERNEL_BLOCK + 0x2F4)
#define AUDIO_KERNEL_WRITES_WRITE (AUDIO_KERNEL_BLOCK + 0x2F8)
#define AUDIO_KERNEL_WRITES (AUDIO_KERNEL_BLOCK + 0x2FC)
#define AUDIO_KERNEL_BLOCK_BYTES 0x380U
#define AUDIO_KERNEL_DEFAULT_IDLE_US 5000U

enum audio_kernel_state {
	AUDIO_KERNEL_STATE_PAUSE_REQUEST = 1U << 0,
	AUDIO_KERNEL_STATE_PAUSED = 1U << 1,
	AUDIO_KERNEL_STATE_READY = 1U << 2,
};

bool audio_kernel_is_present(void);
void audio_kernel_load(uint32_t core_mhz);
uint32_t audio_kernel_count_load_errors(void);
bool audio_kernel_start(void);
void audio_kernel_stop(void);
bool audio_kernel_wait_memory(uint32_t address, uint32_t mask, uint32_t expected);
