#include "reset.h"

#include <pmb887x.h>
#include <string.h>

#define RESET_SRAM_ADDRESS		0x00096000
#define RESET_BOOT_BUSCON0		0x80520600
#define RESET_BOOT_BUSAP0		0xFFFFFFFF
#define RESET_FLASH_DELAY_LOOPS	100
#define RESET_RECORD_TYPE		1
#define RESET_DEFAULT_MODE		1
#define RESET_NORMAL_MODE		0x12
#define RESET_REASON			1

struct reset_mailbox {
	uint8_t type;
	uint8_t size;
	uint8_t header_xor;
	uint8_t data[3];
	uint8_t data_xor;
};

_Static_assert(sizeof(struct reset_mailbox) == 7, "Bootcore reset mailbox size");

extern uint8_t _reset_text_start[];
extern uint8_t _reset_text_end[];

void reset_request_normal_mode(void) {
	uint32_t chip = SCU_CHIPID;
	bool is_upper = (chip & SCU_CHIPID_CHIPD) == SCU_CHIPID_CHIPD_PMB8876 && (chip & SCU_CHIPID_CHREV) > 0x10;
	volatile struct reset_mailbox *mailbox = (volatile struct reset_mailbox *) (is_upper ? 0x81000 : 0x80000);
	uint8_t size = sizeof(mailbox->data) + sizeof(mailbox->data_xor);
	uint32_t previous = RESET_DEFAULT_MODE;
	bool has_record = mailbox->type == RESET_RECORD_TYPE && mailbox->size == size;
	if (has_record && mailbox->header_xor == (RESET_RECORD_TYPE ^ size)) {
		uint8_t low = mailbox->data[0];
		uint8_t high = mailbox->data[1];
		if ((low ^ high ^ mailbox->data[2]) == mailbox->data_xor)
			previous = ((low >> 7) | ((uint32_t) high << 1)) & 0x7F;
	}

	uint32_t record = previous | (RESET_NORMAL_MODE << 7) | (RESET_REASON << 14);
	mailbox->data[0] = record;
	mailbox->data[1] = record >> 8;
	mailbox->data[2] = 0;
	mailbox->data_xor = (uint8_t) record ^ (uint8_t) (record >> 8);
	mailbox->type = RESET_RECORD_TYPE;
	mailbox->size = size;
	mailbox->header_xor = RESET_RECORD_TYPE ^ size;
}

static inline __attribute__((always_inline)) void reset_set_endinit(bool enabled) {
	uint32_t con1 = SCU_WDTCON1;
	uint32_t con0 = SCU_WDTCON0;
	uint32_t password = (con0 & (SCU_WDTCON0_WDTREL | SCU_WDTCON0_WDTPW)) | SCU_WDTCON0_WDTHPW1;
	SCU_WDTCON0 = password | (con0 & SCU_WDTCON0_ENDINIT) | (con1 & (SCU_WDTCON1_WDTIR | SCU_WDTCON1_WDTDR));
	SCU_WDTCON0 = password | SCU_WDTCON0_WDTLCK | (enabled ? SCU_WDTCON0_ENDINIT : 0);
}

static void __attribute__((noreturn, section(".reset_text"), target("arm"), noinline)) reset_run(uint32_t addrsel0) {
	GPIO_PIN(GPIO_RF_CLK) = GPIO_PS_MANUAL;
	GPIO_PIN(GPIO_RF_CLK) = GPIO_PS_MANUAL | GPIO_DIR_OUT;
	EBU_ADDRSEL(0) = addrsel0;
	EBU_BUSCON(0) = RESET_BOOT_BUSCON0;
	EBU_BUSAP(0) = RESET_BOOT_BUSAP0;
	GPIO_PIN(GPIO_RF_CLK) = GPIO_PS_MANUAL | GPIO_PDPU_PULLUP;
	GPIO_PIN(GPIO_RF_CLK) = GPIO_PS_MANUAL;
	uint32_t delay = RESET_FLASH_DELAY_LOOPS;
	__asm__ volatile("1: subs %0, %0, #1\n bne 1b" : "+r"(delay) :: "cc");

	CGU_CON1 = 0;
	CGU_CON2 = 0;
	CGU_CON3 = 0;

	reset_set_endinit(false);
	SCU_BOOT_FLAG = 0;
	SCU_RST_CON = 0;
	reset_set_endinit(true);
	while (true);
}

void reset_execute_from_sram(uint32_t boot_addrsel0) {
	uint32_t size = _reset_text_end - _reset_text_start;
	memcpy((void *) RESET_SRAM_ADDRESS, _reset_text_start, size);
	__asm__ volatile("mcr p15, 0, %0, c7, c5, 0" :: "r"(0) : "memory");
	uint32_t offset = (uint32_t) reset_run - (uint32_t) _reset_text_start;
	void (*run)(uint32_t) = (void (*)(uint32_t)) (RESET_SRAM_ADDRESS + offset);
	run(boot_addrsel0);
	__builtin_unreachable();
}
