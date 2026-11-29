#pragma once

#include <stdint.h> // IWYU pragma: export
#include <stdbool.h> // IWYU pragma: export
#include <stddef.h> // IWYU pragma: export
#include <bitops.h> // IWYU pragma: export

#ifndef CPU_OSC_FREQ
#define CPU_OSC_FREQ	26000000
#endif

#define CPU_CLK32K_FREQ	32768

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define PMB8876_SYSTEM_FREQ 26000000

#define MMIO8(addr)			(*(volatile uint8_t *)(addr))
#define MMIO16(addr)		(*(volatile uint16_t *)(addr))
#define MMIO32(addr)		(*(volatile uint32_t *)(addr))
#define MMIO64(addr)		(*(volatile uint64_t *)(addr))

#define REG_BYTE(addr)		MMIO8(addr)
#define REG_SHORT(addr)		MMIO16(addr)
#define REG(addr)			MMIO32(addr)

#define SET_BIT(value, v, shift, mask)			(value) = (((value) & ~(mask << shift)) | ((v & mask) << shift))
#define GET_BIT(value, shift, mask)				(((value) >> shift) & mask)

#define __IRQ __attribute__((interrupt))
#if defined(BOOT_EXTRAM) || defined(BOOT_FLASH)
#define __SRAM __attribute__((section(".sram"), noinline))
#define __SRAM_NOINIT __attribute__((section(".sram_noinit")))
#else
#define __SRAM
#define __SRAM_NOINIT
#endif
#if defined(BOOT_INTRAM) || defined(BOOT_EXTRAM) || defined(BOOT_FLASH)
#define __TCM __attribute__((section(".tcm"), noinline))
#else
#define __TCM
#endif

#include "gen/board.h" // IWYU pragma: export
#include "gen/cpu.h" // IWYU pragma: export

#if !defined(PMB8875) && !defined(PMB8876)
#error Unknown board!
#endif

// CPU Vectors
__IRQ void reset_handler(void);
__IRQ void undef_handler(void);
__IRQ void swi_handler(void);
__IRQ void prefetch_abort_handler(void);
__IRQ void data_abort_handler(void);
__IRQ void reserved_handler(void);
__IRQ void irq_handler(void);
__IRQ void fiq_handler(void);

#include "printf.h" // IWYU pragma: export
#include "usart.h" // IWYU pragma: export
#include "wdt.h" // IWYU pragma: export
#include "gpio.h" // IWYU pragma: export
#include "i2c.h" // IWYU pragma: export
#include "cpu.h" // IWYU pragma: export
#include "stopwatch.h" // IWYU pragma: export
#include "irq.h" // IWYU pragma: export
