#include <pmb887x.h>
#include <pmic/D1094XX.h>
#include <usb-cdc-acm.h>
#include <stdarg.h>
#include <string.h>

#include "board.h"
#include "boot.h"
#include "cache.h"
#include "chaos.h"
#include "ffs-disk.h"
#include "flash-disk.h"
#include "flashing.h"
#include "fullflash.h"
#include "keypad.h"
#include "lcd.h"
#include "pasic.h"
#include "patching.h"
#include "regions.h"
#include "reset.h"
#include "rtc.h"
#include "sd.h"
#include "storage.h"
#include "ui.h"
#include "usb-link.h"
#include "vkp.h"
#include "workspace.h"
#include "watchdog.h"

#define EMERGENCY_MAX_FILES		128
#define EMERGENCY_PARENT_DIR	".."
#define EMERGENCY_MAX_LINES		16
#define EMERGENCY_POWER_OFF_MS	1000
#define EMERGENCY_BACKLIGHT		10
#define EMERGENCY_PHASE4_SETTLE_MS	1
#define EMERGENCY_PHASE4_CONFIG		0x11
#define EMERGENCY_MAX_HEX_BYTES	16
#define EMERGENCY_MB			(1024 * 1024)
#define EMERGENCY_FAT_EPOCH_YEAR	1980

enum emergency_menu_item {
	EMERGENCY_MENU_REBOOT,
	EMERGENCY_MENU_APPLY,
	EMERGENCY_MENU_BACKUP,
	EMERGENCY_MENU_PATCH,
	EMERGENCY_MENU_CHAOS,
	EMERGENCY_MENU_FULLFLASH,
	EMERGENCY_MENU_STORAGE,
	EMERGENCY_MENU_INFO,
	EMERGENCY_MENU_POWER_OFF,
};

typedef struct emergency_lines_t emergency_lines_t;

struct emergency_lines_t {
	char text[EMERGENCY_MAX_LINES][UI_LINE_SIZE];
	const char *pointers[EMERGENCY_MAX_LINES];
	uint32_t count;
};

static const char *const EMERGENCY_MENU_ITEMS[] = {
	[EMERGENCY_MENU_REBOOT] = "Reboot system now",
	[EMERGENCY_MENU_APPLY] = "Restore from SD card",
	[EMERGENCY_MENU_BACKUP] = "Backup to SD card",
	[EMERGENCY_MENU_PATCH] = "Apply patch (VKP)",
	[EMERGENCY_MENU_CHAOS] = "Start V-Klay via USB",
	[EMERGENCY_MENU_FULLFLASH] = "Mount Fullflash via USB",
	[EMERGENCY_MENU_STORAGE] = "Mount SD & FFS via USB",
	[EMERGENCY_MENU_INFO] = "Phone info",
	[EMERGENCY_MENU_POWER_OFF] = "Power off",
};

static uint8_t emergency_hwid;
static pasic_t emergency_pasic;
static bool emergency_has_pasic;
static uint32_t emergency_boot_addrsel0;
static storage_entry_t emergency_entries[EMERGENCY_MAX_FILES];
static storage_file_t emergency_file;
union recovery_workspace workspace;
static region_t emergency_regions[REGION_MAX_COUNT];
static uint32_t emergency_region_count;
static region_t emergency_image_regions[REGION_MAX_COUNT];
static uint32_t emergency_image_region_count;

static void emergency_add_line(emergency_lines_t *lines, const char *format, ...) {
	if (lines->count == EMERGENCY_MAX_LINES)
		return;

	va_list arguments;
	va_start(arguments, format);
	vsnprintf(lines->text[lines->count], UI_LINE_SIZE, format, arguments);
	va_end(arguments);
	lines->pointers[lines->count] = lines->text[lines->count];
	lines->count++;
}

static void emergency_show_message(const char *title, const char *line1, const char *line2) {
	const char *lines[] = { line1, line2 };
	ui_show_text(title, lines, line2 ? 2 : 1);
}

static const char *emergency_get_model(void) {
	const char *model = board_get_model_name(emergency_hwid);
	return model ? model : "Phone";
}

static void emergency_update_header(void) {
	rtc_time_t time;
	char date[UI_LINE_SIZE];
	if (rtc_read_time(&time)) {
		snprintf(date, sizeof(date), "%04u-%02u-%02u %02u:%02u", time.year, time.month, time.day, time.hour,
			time.minute);
	} else {
		snprintf(date, sizeof(date), "No date");
	}
	ui_set_status(emergency_get_model(), date);
}

static bool emergency_read_phone(__attribute__((unused)) void *_context, uint32_t offset, void *buffer, uint32_t size) {
	const flash_chip_t *chip = flashing_mount();
	if (!chip || offset > chip->size || size > chip->size - offset)
		return false;
	ui_animate_spinner();
	memcpy(buffer, (const void *) (chip->address + offset), size);
	return true;
}

static bool emergency_read_file(void *context, uint32_t offset, void *buffer, uint32_t size) {
	ui_animate_spinner();
	return storage_read(context, offset, buffer, size);
}

static void emergency_read_phone_info(bool with_keys, fullflash_info_t *info) {
	const flash_chip_t *chip = flashing_mount();
	fullflash_reader_t reader = { .read = emergency_read_phone, .size = chip ? chip->size : 0 };
	fullflash_read_info(&reader, with_keys, info);

	uint8_t otp[FULLFLASH_OTP_IMEI_SIZE];
	if (flashing_read_otp(FLASHING_OTP_IMEI, otp, sizeof(otp)))
		fullflash_decode_otp_imei(otp, info->imei);
}

static void emergency_add_hex_line(emergency_lines_t *lines, const char *label, const uint8_t *data, uint32_t size) {
	char hex[2 * EMERGENCY_MAX_HEX_BYTES + 1];
	for (uint32_t i = 0; i < size && i < EMERGENCY_MAX_HEX_BYTES; i++)
		snprintf(hex + 2 * i, 3, "%02X", data[i]);
	emergency_add_line(lines, "%s\t%s", label, hex);
}

static void __attribute__((noreturn)) emergency_reboot(void) {
	if (emergency_has_pasic) {
		pasic_restore_registers();
		pasic_extend_watchdog_timeout();
	}
	sd_power_off();
	watchdog_stop();

	reset_request_normal_mode();
	for (uint32_t irq = 0; irq < VIC_IRQ_COUNT; irq++)
		VIC_CON(irq) = 0;
	cache_disable();
	watchdog_stop_pmic();
	reset_execute_from_sram(emergency_boot_addrsel0);
}

static void emergency_enable_card_clock(void) {
	CGU_CON0 = (CGU_CON0 & ~CGU_CON0_PHASE4_CONFIG) | (EMERGENCY_PHASE4_CONFIG << CGU_CON0_PHASE4_CONFIG_SHIFT);
	CGU_OSC |= CGU_OSC_PHASE4_POWER_UP | CGU_OSC_PHASE4_BYPASS_N;
	stopwatch_msleep_wd(EMERGENCY_PHASE4_SETTLE_MS);
	uint32_t phase4_hz = cpu_get_phase_freq(4);
	if (phase4_hz != 0)
		sd_set_module_clock(CGU_CON3_MMCI_CLKSEL_PHASE4, phase4_hz);
}

static const char *emergency_get_card_type_name(enum sd_card_type type) {
	switch (type) {
		case SD_CARD_SDSC:
			return "SDSC";
		case SD_CARD_SDHC:
			return "SDHC/SDXC";
		case SD_CARD_MMC:
			return "MMC";
	}
	return "-";
}

static void emergency_add_card_info(emergency_lines_t *lines) {
	emergency_enable_card_clock();
	if (sd_init() != SD_STATUS_OK) {
		emergency_add_line(lines, "Card\tnot found");
		return;
	}
	emergency_add_line(lines, "Card\t%s, %lu MHz", emergency_get_card_type_name(sd_get_card_type()),
		sd_get_bus_clock() / 1000000);

	storage_info_t info;
	if (storage_mount() && storage_get_info(&info)) {
		emergency_add_line(lines, "FS\t%s, %lu MB, %lu MB free", info.is_exfat ? "exFAT" : "FAT",
			info.total_mb, info.free_mb);
	} else {
		emergency_add_line(lines, "FS\tnot found");
	}
	sd_power_off();
}

static void emergency_show_info(void) {
	emergency_lines_t lines = { .count = 0 };
	const flash_chip_t *chip = flashing_mount();
	fullflash_info_t info;

	ui_show_spinner();
	emergency_read_phone_info(true, &info);
	emergency_add_line(&lines, "Board\t%s (HWID %02X)", emergency_get_model(), emergency_hwid);
	emergency_add_line(&lines, "LCD\t%s", lcd_get_panel_name());
	if (emergency_has_pasic) {
		emergency_add_line(&lines, "PMIC\tfamily %u rev %u", emergency_pasic.family, emergency_pasic.revision);
	} else {
		emergency_add_line(&lines, "PMIC\tnot found");
	}
	for (uint32_t i = 0; i < flash_get_chip_count(); i++) {
		const flash_chip_t *flash = flash_get_chip(i);
		emergency_add_line(&lines, "Flash\tCS%u, %04X:%04X, %lu MB", flash->cs, flash->vid, flash->pid[0],
			flash->size >> 20);
	}
	if (!chip)
		emergency_add_line(&lines, "Flash\tnot found");
	emergency_add_card_info(&lines);
	emergency_add_line(&lines, "Model\t%s", info.model[0] != 0 ? info.model : "-");
	emergency_add_line(&lines, "IMEI\t%s", info.imei[0] != 0 ? info.imei : "-");

	uint8_t otp_esn[FULLFLASH_OTP_ESN_SIZE];
	char esn[FULLFLASH_ESN_LENGTH + 1] = "-";
	if (flashing_read_otp(FLASHING_OTP_ESN, otp_esn, sizeof(otp_esn)))
		fullflash_decode_otp_esn(otp_esn, esn);
	emergency_add_line(&lines, "ESN\t%s", esn);
	if (info.has_skey) {
		uint32_t skey = info.skey[0] | (info.skey[1] << 8) | (info.skey[2] << 16) | ((uint32_t) info.skey[3] << 24);
		emergency_add_line(&lines, "SKEY\t%08lu", skey);
	} else {
		emergency_add_line(&lines, "SKEY\t-");
	}
	if (info.has_hash) {
		emergency_add_hex_line(&lines, "HASH", info.hash, sizeof(info.hash));
	} else {
		emergency_add_line(&lines, "HASH\t-");
	}
	if (info.has_bkey) {
		emergency_add_hex_line(&lines, "BKEY", info.bkey, sizeof(info.bkey));
	} else {
		emergency_add_line(&lines, "BKEY\t-");
	}
	emergency_add_line(&lines, "Boot\tbootcore %u.%u, firmware %s", info.bootcore_major, info.bootcore_minor,
		boot_is_firmware_present() ? "ok" : "missing");
	ui_show_text("Phone info", lines.pointers, lines.count);
}

static bool emergency_open_card(void) {
	ui_show_spinner();
	emergency_enable_card_clock();
	switch (sd_init()) {
		case SD_STATUS_OK:
			break;
		case SD_STATUS_NO_CARD:
			emergency_show_message("SD card", "No card found.", NULL);
			return false;
		case SD_STATUS_UNSUPPORTED:
			emergency_show_message("SD card", "Unsupported card.", NULL);
			return false;
		case SD_STATUS_IO_ERROR:
			emergency_show_message("SD card", "Card I/O error.", NULL);
			return false;
	}
	if (!storage_mount()) {
		sd_power_off();
		emergency_show_message("SD card", "No FAT or exFAT partition.", NULL);
		return false;
	}
	return true;
}

static const flash_chip_t *emergency_prepare_card(void) {
	const flash_chip_t *chip = flashing_mount();
	if (!chip) {
		emergency_show_message("Flash", "Flash chip not detected.", NULL);
		return NULL;
	}
	if (!emergency_open_card())
		return NULL;
	fullflash_reader_t reader = { .read = emergency_read_phone, .size = chip->size };
	emergency_region_count = regions_scan(chip, &reader, emergency_regions);
	return chip;
}

static void emergency_format_region(char *line, const region_t *region) {
	if ((region->size & (EMERGENCY_MB - 1)) == 0) {
		snprintf(line, UI_LINE_SIZE, "%s\t%lu MB", region->name, region->size >> 20);
	} else {
		snprintf(line, UI_LINE_SIZE, "%s\t%lu KB", region->name, region->size >> 10);
	}
}

static bool emergency_show_progress(uint32_t address, uint32_t done, uint32_t total) {
	if (ui_is_cancel_pressed())
		return false;
	ui_progress_update(address, done, total);
	return true;
}

static void emergency_leave_dir(char *path) {
	char *slash = strrchr(path, '/');
	if (slash) {
		*slash = 0;
	} else {
		path[0] = 0;
	}
}

static storage_file_t *emergency_select_file(const char *extension) {
	static char labels[EMERGENCY_MAX_FILES + 1][UI_LINE_SIZE];
	const char *items[EMERGENCY_MAX_FILES + 1];
	char path[STORAGE_PATH_MAX] = "";

	while (true) {
		ui_show_spinner();
		uint32_t count = storage_list(path, extension, emergency_entries, EMERGENCY_MAX_FILES);
		bool is_root = path[0] == 0;
		uint32_t first = is_root ? 0 : 1;
		if (!is_root) {
			snprintf(labels[0], sizeof(labels[0]), "%s", EMERGENCY_PARENT_DIR);
			items[0] = labels[0];
		}
		for (uint32_t i = 0; i < count; i++) {
			const storage_entry_t *entry = &emergency_entries[i];
			snprintf(labels[first + i], sizeof(labels[0]), "%s%s", entry->name, entry->is_directory ? "/" : "");
			items[first + i] = labels[first + i];
		}

		char title[UI_LINE_SIZE];
		snprintf(title, sizeof(title), "/%s", path);
		uint32_t item_count = first + count;
		if (item_count == 0) {
			char line[UI_LINE_SIZE];
			snprintf(line, sizeof(line), "No %s files or folders on the card.", extension);
			emergency_show_message(title, line, NULL);
			return NULL;
		}
		uint32_t selected = ui_menu(title, items, item_count, 0);

		bool is_parent = selected == UI_MENU_CANCELLED || selected < first;
		if (is_parent && is_root)
			return NULL;
		if (is_parent) {
			emergency_leave_dir(path);
			continue;
		}

		const storage_entry_t *entry = &emergency_entries[selected - first];
		if (entry->is_directory) {
			snprintf(path, sizeof(path), "%s", entry->path);
			continue;
		}
		if (!storage_open(entry, &emergency_file)) {
			emergency_show_message(title, "Cannot open the file.", NULL);
			return NULL;
		}
		return &emergency_file;
	}
}

static bool emergency_check_full_image(storage_file_t *file, bool *has_bootcore) {
	emergency_lines_t lines = { .count = 0 };
	fullflash_info_t image;
	fullflash_info_t phone;
	fullflash_reader_t image_reader = { .read = emergency_read_file, .context = file, .size = storage_get_size(file) };

	ui_progress_start("Restore", "Reading image info...", false);
	fullflash_read_info(&image_reader, false, &image);
	emergency_read_phone_info(false, &phone);

	const char *board_model = board_get_model_name(emergency_hwid);
	emergency_add_line(&lines, "Image\t%s, IMEI %s", image.model[0] != 0 ? image.model : "-",
		image.imei[0] != 0 ? image.imei : "-");
	emergency_add_line(&lines, "Phone\t%s, IMEI %s", board_model ? board_model : phone.model,
		phone.imei[0] != 0 ? phone.imei : "-");
	if (board_model && strcmp(image.model, board_model) != 0)
		emergency_add_line(&lines, "WARNING: other phone model!");
	if (image.imei[0] != 0 && phone.imei[0] != 0 && strcmp(image.imei, phone.imei) != 0)
		emergency_add_line(&lines, "WARNING: other phone's IMEI!");
	if (!image.has_bootcore)
		emergency_add_line(&lines, "No bootcore in the image.");
	*has_bootcore = image.has_bootcore;
	return ui_confirm(file->name, lines.pointers, lines.count, "Continue");
}

static const region_t *emergency_find_region_by_name(const region_t *regions, uint32_t count, const char *name) {
	for (uint32_t i = 0; i < count; i++) {
		if (strcmp(regions[i].name, name) == 0)
			return &regions[i];
	}
	return NULL;
}

static bool emergency_check_image_region(const region_t *region) {
	if (regions_find(emergency_image_regions, emergency_image_region_count, region))
		return true;

	emergency_lines_t lines = { .count = 0 };
	const region_t *image_region =
		emergency_find_region_by_name(emergency_image_regions, emergency_image_region_count, region->name);
	emergency_add_line(&lines, "The image has another layout.");
	emergency_add_line(&lines, "Phone\t%s at %08lX, %lu KB", region->name, FLASHING_BASE + region->start,
		region->size >> 10);
	if (image_region) {
		emergency_add_line(&lines, "Image\t%s at %08lX, %lu KB", image_region->name,
			FLASHING_BASE + image_region->start, image_region->size >> 10);
	} else {
		emergency_add_line(&lines, "Image\tno %s", region->name);
	}
	ui_show_text("Cannot write region", lines.pointers, lines.count);
	return false;
}

static bool emergency_confirm_image_layout(void) {
	bool is_same = regions_is_same_layout(emergency_regions, emergency_region_count, emergency_image_regions,
		emergency_image_region_count);
	if (is_same)
		return true;

	const char *lines[] = { "The image has another region layout than the phone. The image layout replaces it." };
	return ui_confirm("Layout differs", lines, ARRAY_SIZE(lines), "Write");
}

static uint32_t emergency_plan_full_image(storage_file_t *file, const flash_chip_t *chip, flashing_range_t *ranges) {
	bool has_bootcore;
	if (!emergency_check_full_image(file, &has_bootcore))
		return 0;

	char labels[REGION_MAX_COUNT + 2][UI_LINE_SIZE];
	const char *pointers[REGION_MAX_COUNT + 2];
	const region_t *choices[REGION_MAX_COUNT + 2];
	uint32_t count = 0;

	strcpy(labels[count], "All except bootcore");
	choices[count++] = NULL;
	if (has_bootcore) {
		strcpy(labels[count], "Everything");
		choices[count++] = NULL;
	}
	for (uint32_t i = 0; i < emergency_region_count; i++) {
		if (i == REGION_INDEX_FULL || (i == REGION_INDEX_BOOTCORE && !has_bootcore))
			continue;
		emergency_format_region(labels[count], &emergency_regions[i]);
		choices[count++] = &emergency_regions[i];
	}
	for (uint32_t i = 0; i < count; i++)
		pointers[i] = labels[i];

	uint32_t selected = ui_menu("What to write", pointers, count, 0);
	if (selected == UI_MENU_CANCELLED)
		return 0;

	fullflash_reader_t image_reader = { .read = emergency_read_file, .context = file, .size = storage_get_size(file) };
	emergency_image_region_count = regions_scan(chip, &image_reader, emergency_image_regions);

	const region_t *bootcore = &emergency_regions[REGION_INDEX_BOOTCORE];
	if (choices[selected]) {
		if (!emergency_check_image_region(choices[selected]))
			return 0;
		ranges[0] = (flashing_range_t) {
			.flash_offset = choices[selected]->start,
			.file_offset = choices[selected]->start,
			.size = choices[selected]->size,
		};
		return 1;
	}
	if (!emergency_confirm_image_layout())
		return 0;
	ranges[0] = (flashing_range_t) {
		.flash_offset = bootcore->size,
		.file_offset = bootcore->size,
		.size = chip->size - bootcore->size,
	};
	if (selected == 0)
		return 1;
	ranges[1] = (flashing_range_t) { .flash_offset = 0, .file_offset = 0, .size = bootcore->size };
	return 2;
}

static bool emergency_is_named_after(const storage_file_t *file, const region_t *region) {
	uint32_t length = strlen(region->name);
	for (const char *start = file->name; *start != 0; start++) {
		if (start != file->name && start[-1] != '_')
			continue;
		if (strncmp(start, region->name, length) == 0 && (start[length] == '_' || start[length] == '.'))
			return true;
	}
	return false;
}

static bool emergency_is_region_file(storage_file_t *file, const region_t *region) {
	const flash_chip_t *chip = flashing_mount();
	fullflash_reader_t reader = { .read = emergency_read_file, .context = file, .size = storage_get_size(file) };
	return storage_get_size(file) == region->size && regions_is_region_image(chip, &reader, region);
}

static const region_t *emergency_find_file_region(storage_file_t *file) {
	for (uint32_t i = REGION_INDEX_BOOTCORE; i < emergency_region_count; i++) {
		const region_t *region = &emergency_regions[i];
		if (emergency_is_named_after(file, region) && emergency_is_region_file(file, region))
			return region;
	}
	for (uint32_t i = REGION_INDEX_BOOTCORE; i < emergency_region_count; i++) {
		if (emergency_is_region_file(file, &emergency_regions[i]))
			return &emergency_regions[i];
	}
	return NULL;
}

static uint32_t emergency_plan_region_file(storage_file_t *file, flashing_range_t *ranges) {
	const region_t *region = emergency_find_file_region(file);
	if (!region) {
		char line[UI_LINE_SIZE];
		snprintf(line, sizeof(line), "No region matches this file (%lu bytes).", storage_get_size(file));
		emergency_show_message("Unknown image", line, NULL);
		return 0;
	}

	emergency_lines_t lines = { .count = 0 };
	emergency_add_line(&lines, "Region file for %s at %08lX, %lu KB.", region->name, FLASHING_BASE + region->start,
		region->size >> 10);
	if (region == &emergency_regions[REGION_INDEX_BOOTCORE])
		emergency_add_line(&lines, "This overwrites the bootcore!");
	if (!ui_confirm(file->name, lines.pointers, lines.count, "Continue"))
		return 0;

	ranges[0] = (flashing_range_t) { .flash_offset = region->start, .file_offset = 0, .size = region->size };
	return 1;
}

static const char *emergency_get_flash_status_name(enum flash_status status) {
	switch (status) {
		case FLASH_STATUS_DONE:
			return "done";
		case FLASH_STATUS_FAILED:
			return "failed";
		case FLASH_STATUS_TIMEOUT:
			return "timeout";
		case FLASH_STATUS_MISMATCH:
			return "verify mismatch";
		case FLASH_STATUS_PROTECTED:
			return "block is locked";
		case FLASH_STATUS_NOT_BLANK:
			return "not blank";
	}
	return "unknown";
}

static void emergency_start_flash_verification(void) {
	ui_progress_start("Verify", "Checking flash MD5", false);
}

static void emergency_show_flashing_result(const char *title, const flashing_result_t *result) {
	char line[UI_LINE_SIZE];
	switch (result->outcome) {
		case FLASHING_DONE:
			emergency_show_message(title, "Done.", "MD5 verified.");
			break;
		case FLASHING_CANCELLED:
			snprintf(line, sizeof(line), "Stopped before %08lX.", result->flash.address);
			emergency_show_message("Cancelled", line, "The flash is written partly.");
			break;
		case FLASHING_MD5_MISMATCH:
			emergency_show_message("Verification failed", "Flash MD5 mismatch.", NULL);
			break;
		case FLASHING_VERIFY_FAILED:
			emergency_show_message("Verification failed", "Cannot read back the flash.", NULL);
			break;
		case FLASHING_VERIFY_CANCELLED:
			emergency_show_message("Cancelled", "Writing finished. MD5 verification was cancelled.", NULL);
			break;
		case FLASHING_FAILED:
			snprintf(line, sizeof(line), "Error at %08lX:", result->flash.address);
			emergency_show_message("Writing failed", line, emergency_get_flash_status_name(result->flash.status));
			break;
	}
}

static void emergency_apply_image(void) {
	const flash_chip_t *chip = emergency_prepare_card();
	if (!chip)
		return;

	storage_file_t *file = emergency_select_file(".bin");
	flashing_range_t ranges[2];
	uint32_t range_count = 0;
	if (file && storage_get_size(file) == chip->size) {
		range_count = emergency_plan_full_image(file, chip, ranges);
	} else if (file) {
		range_count = emergency_plan_region_file(file, ranges);
	}

	const char *warning[] = { "Do not remove the battery or the card while writing." };
	if (range_count == 0 || !ui_confirm(file->name, warning, ARRAY_SIZE(warning), "Write")) {
		if (file)
			storage_close(file);
		sd_power_off();
		return;
	}

	char operation[UI_LINE_SIZE];
	snprintf(operation, sizeof(operation), "Writing %s", file->name);
	ui_progress_start("Restore", operation, true);
	flashing_result_t result = flashing_write(file, ranges, range_count, emergency_show_progress);
	storage_close(file);
	sd_power_off();
	fullflash_reader_t reader = { .read = emergency_read_phone, .size = chip->size };
	for (uint32_t i = 0; i < range_count && result.outcome == FLASHING_DONE; i++) {
		emergency_start_flash_verification();
		result.outcome = flashing_verify_md5(&reader, ranges[i].flash_offset, &ranges[i], emergency_show_progress);
	}
	emergency_show_flashing_result("Restore", &result);
}

static void emergency_make_backup_name(const region_t *region, const char *imei, char *name) {
	rtc_time_t now;
	if (!rtc_read_time(&now))
		now = (rtc_time_t) { .year = EMERGENCY_FAT_EPOCH_YEAR, .month = 1, .day = 1 };
	snprintf(name, STORAGE_NAME_MAX, "%s_%s_%s_%04u%02u%02u_%02u%02u%02u.bin", emergency_get_model(), region->name, imei,
		now.year, now.month, now.day, now.hour, now.minute, now.second);
}

static enum flashing_outcome emergency_backup_region(
	const region_t *region,
	const char *imei,
	uint32_t index,
	uint32_t count
) {
	char name[STORAGE_NAME_MAX];
	char operation[UI_LINE_SIZE];

	emergency_make_backup_name(region, imei, name);
	snprintf(operation, sizeof(operation), "(%lu/%lu) %s/%s", index + 1, count, STORAGE_BACKUP_DIR, name);
	ui_progress_start("Backup", operation, false);
	if (!storage_create(STORAGE_BACKUP_DIR, name, &emergency_file))
		return FLASHING_FAILED;

	flashing_range_t range = { .flash_offset = region->start, .size = region->size };
	enum flashing_outcome outcome = flashing_backup(&emergency_file, &range, emergency_show_progress);
	if (outcome != FLASHING_DONE) {
		storage_close(&emergency_file);
	} else if (!storage_reopen_read(&emergency_file)) {
		outcome = FLASHING_VERIFY_FAILED;
	} else {
		ui_progress_start("Verify backup MD5", name, false);
		fullflash_reader_t reader = {
			.read = emergency_read_file,
			.context = &emergency_file,
			.size = storage_get_size(&emergency_file),
		};
		if (reader.size == range.size) {
			outcome = flashing_verify_md5(&reader, 0, &range, emergency_show_progress);
		} else {
			outcome = FLASHING_MD5_MISMATCH;
		}
		if (!storage_close(&emergency_file) && outcome == FLASHING_DONE)
			outcome = FLASHING_FAILED;
	}
	if (outcome != FLASHING_DONE && !storage_remove(&emergency_file))
		return FLASHING_FAILED;
	return outcome;
}

static void emergency_backup_to_card(void) {
	if (!emergency_prepare_card())
		return;

	char labels[REGION_MAX_COUNT][UI_LINE_SIZE];
	const char *pointers[REGION_MAX_COUNT];
	bool checked[REGION_MAX_COUNT] = { false };
	for (uint32_t i = 0; i < emergency_region_count; i++) {
		emergency_format_region(labels[i], &emergency_regions[i]);
		pointers[i] = labels[i];
	}
	if (!ui_checklist("Backup to SD card", pointers, checked, emergency_region_count)) {
		sd_power_off();
		return;
	}

	uint32_t count = 0;
	for (uint32_t i = 0; i < emergency_region_count; i++)
		count += checked[i] ? 1 : 0;

	fullflash_info_t phone = { 0 };
	if (count != 0)
		emergency_read_phone_info(false, &phone);
	const char *imei = phone.imei[0] ? phone.imei : "UNKNOWN";

	emergency_lines_t lines = { .count = 0 };
	enum flashing_outcome outcome = FLASHING_DONE;
	for (uint32_t i = 0, index = 0; i < emergency_region_count && outcome == FLASHING_DONE; i++) {
		if (!checked[i])
			continue;
		outcome = emergency_backup_region(&emergency_regions[i], imei, index++, count);
		if (outcome == FLASHING_DONE)
			emergency_add_line(&lines, "%s saved (MD5 OK)", emergency_regions[i].name);
	}
	sd_power_off();

	if (count == 0) {
		emergency_add_line(&lines, "No region selected.");
	} else if (outcome == FLASHING_CANCELLED || outcome == FLASHING_VERIFY_CANCELLED) {
		emergency_add_line(&lines, "Cancelled. Unverified backup removed.");
	} else if (outcome == FLASHING_MD5_MISMATCH) {
		emergency_add_line(&lines, "Backup MD5 mismatch. File removed.");
	} else if (outcome == FLASHING_VERIFY_FAILED) {
		emergency_add_line(&lines, "Cannot read back the backup.");
	} else if (outcome == FLASHING_FAILED) {
		emergency_add_line(&lines, "Card I/O error. Check the backup file.");
	}
	ui_show_text("Backup", lines.pointers, lines.count);
}

static bool emergency_load_patch(storage_file_t *file) {
	vkp_reader_t reader = { .read = emergency_read_file, .context = file, .length = storage_get_size(file) };
	ui_show_spinner();
	if (vkp_parse(&reader, &workspace.patch))
		return true;

	char line[UI_LINE_SIZE];
	snprintf(line, sizeof(line), "Line %lu: %s.", workspace.patch.error_line, vkp_get_error_name(workspace.patch.error));
	emergency_show_message(file->name, line, NULL);
	return false;
}

static bool emergency_choose_patch_direction(
	const char *name,
	const patching_check_t *apply,
	const patching_check_t *revert,
	enum patching_direction *direction
) {
	emergency_lines_t lines = { .count = 0 };
	const char *action = NULL;
	if (apply->conflicts == 0 && apply->changes != 0) {
		emergency_add_line(&lines, UI_MARK_GOOD "The patch can be applied.");
		action = "Apply";
		*direction = PATCHING_APPLY;
	} else if (revert->conflicts == 0) {
		emergency_add_line(&lines, UI_MARK_GOOD "The patch is applied.");
		action = "Revert";
		*direction = PATCHING_REVERT;
	} else {
		emergency_add_line(&lines, UI_MARK_BAD "The patch cannot be applied.");
		emergency_add_line(&lines, UI_MARK_BAD "%lu writes do not match the flash, first at %08lX, line %lu.",
			apply->conflicts, apply->conflict_address, apply->conflict_line);
	}

	uint32_t bytes = 0;
	for (uint32_t i = 0; i < workspace.patch.count; i++)
		bytes += workspace.patch.writes[i].size;
	emergency_add_line(&lines, "");
	emergency_add_line(&lines, "Writes\t%lu, %lu bytes", workspace.patch.count, bytes);
	if (apply->is_bootcore_changed || revert->is_bootcore_changed)
		emergency_add_line(&lines, UI_MARK_BAD "The patch changes the bootcore!");
	return ui_choose(name, lines.pointers, lines.count, action, NULL) == UI_CHOICE_LEFT;
}

static bool emergency_confirm_patch(const char *name, const patching_check_t *check, enum patching_direction direction) {
	char line[UI_LINE_SIZE];
	bool is_apply = direction == PATCHING_APPLY;
	snprintf(line, sizeof(line), "%s changes %lu writes.", is_apply ? "Applying" : "Reverting", check->changes);
	const char *lines[] = { line, "Do not remove the battery while writing." };
	return ui_confirm(name, lines, ARRAY_SIZE(lines), is_apply ? "Apply" : "Revert");
}

static void emergency_apply_patch(void) {
	if (!emergency_prepare_card())
		return;

	storage_file_t *file = emergency_select_file(".vkp");
	bool is_loaded = file && emergency_load_patch(file);
	if (file)
		storage_close(file);
	sd_power_off();
	if (!is_loaded)
		return;

	patching_check_t apply;
	patching_check_t revert;
	patching_check(&workspace.patch, PATCHING_APPLY, &apply);
	patching_check(&workspace.patch, PATCHING_REVERT, &revert);

	enum patching_direction direction;
	if (!emergency_choose_patch_direction(file->name, &apply, &revert, &direction))
		return;
	const patching_check_t *check = direction == PATCHING_APPLY ? &apply : &revert;
	if (!emergency_confirm_patch(file->name, check, direction))
		return;

	ui_progress_start(direction == PATCHING_APPLY ? "Apply patch" : "Revert patch", file->name, true);
	flashing_result_t result = patching_execute(&workspace.patch, direction, emergency_show_progress,
		emergency_start_flash_verification);
	emergency_show_flashing_result(direction == PATCHING_APPLY ? "Apply patch" : "Revert patch", &result);
}

static void emergency_power_off(void) {
	if (emergency_has_pasic)
		pasic_power_off();
	stopwatch_msleep_wd(EMERGENCY_POWER_OFF_MS);
	emergency_show_message("Power off", "PMIC did not power off.", NULL);
}


static void emergency_chaos_progress(void) {
	static stopwatch_t updated;
	ui_animate_spinner();
	if (stopwatch_elapsed_ms(updated) < 200)
		return;
	updated = stopwatch_get();
	const char *operation = "Waiting for BSL (AT)";
	switch (chaos_progress.command) {
		case CHAOS_BSL:
			operation = "Receiving BSL loader";
			break;
		case CHAOS_HELLO:
			operation = "Waiting for Chaos";
			break;
		case CHAOS_PING:
			operation = "Connected";
			break;
		case CHAOS_INFO:
			operation = "Phone information";
			break;
		case CHAOS_READ:
			operation = "Reading";
			break;
		case CHAOS_CRC:
			operation = "Calculating CRC";
			break;
		case CHAOS_TEST:
			operation = "Checking empty range";
			break;
		case CHAOS_FLASH:
			operation = "Writing";
			break;
	}
	emergency_lines_t lines = { 0 };
	bool connected = usb_link_configured;
	emergency_add_line(&lines, "%s", connected ? operation : "Waiting for connection");
	if (connected && chaos_progress.length) {
		if (chaos_progress.command != CHAOS_BSL && chaos_progress.command != CHAOS_HELLO)
			emergency_add_line(&lines, "Address  %08lX", chaos_progress.address);
		const char *bytes = lcd_get_width() < UI_LARGE_SCREEN_WIDTH ? "%lu / %lu B" : "Bytes  %lu / %lu";
		emergency_add_line(&lines, bytes, chaos_progress.transferred, chaos_progress.length);
		if (chaos_progress.elapsed_ms) {
			uint32_t rate = (uint64_t) chaos_progress.transferred * 1000 / chaos_progress.elapsed_ms;
			emergency_add_line(&lines, "Speed  %lu KiB/s", rate / 1024);
		}
	}
	ui_activity_update(lines.pointers, lines.count);
}

static void emergency_usb(enum emergency_menu_item item) {
	const char *title = EMERGENCY_MENU_ITEMS[item];
	bool write_bootcore = false;
	if (item == EMERGENCY_MENU_FULLFLASH) {
		const char *options[] = { "Enable write to Bootcore" };
		if (!ui_checklist(title, options, &write_bootcore, ARRAY_SIZE(options)))
			return;
	}
	ui_softkeys_t keys = { .right = "Back" };
	const char *waiting[] = { "Connecting to USB..." };
	ui_activity_start(title, &keys, waiting, ARRAY_SIZE(waiting));
	uint32_t clock_source = CGU_CON2 & CGU_CON2_CLK48M_CLKSEL;
	uint32_t divider = CGU_CON3 & CGU_CON3_CLK48M_CLKDIV;
	emergency_enable_card_clock();
	if (cpu_get_phase_freq(4) != 96000000) {
		emergency_show_message(title, "USB requires a 48 MHz clock.", NULL);
		return;
	}
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_CLK48M_CLKSEL) | CGU_CON2_CLK48M_CLKSEL_PHASE4;
	CGU_CON3 = (CGU_CON3 & ~CGU_CON3_CLK48M_CLKDIV) | CGU_CON3_CLK48M_CLKDIV_DIV2;

	const flash_chip_t *chip = flashing_mount();
	fullflash_info_t phone;
	emergency_read_phone_info(false, &phone);
	const char *model = emergency_get_model();
	const char *function = "V-Klay";
	char product[32];
	char sd_name[17];
	char ffs_name[12];
	struct msc_disk disks[2];
	uint8_t count = 0;
	if (item == EMERGENCY_MENU_STORAGE) {
		function = "SD & FFS";
		f_mount(NULL, "0:", 0);
		uint32_t sectors = sd_init() == SD_STATUS_OK ? sd_get_sector_count() : 0;
		snprintf(sd_name, sizeof(sd_name), "%s SDCARD", model);
		snprintf(ffs_name, sizeof(ffs_name), "%s FFS", model);
		disks[count++] = (struct msc_disk) {
			.name = sd_name, .sectors = sectors, .read = sd_read_blocks, .write = sd_write_blocks,
		};
		disks[count++] = ffs_disk_init(SIEFFS_LAYOUT_ELKA, flash_block_write, ffs_name);
	} else if (item == EMERGENCY_MENU_FULLFLASH) {
		function = "Fullflash";
		fullflash_reader_t reader = { .read = emergency_read_phone, .size = chip ? chip->size : 0 };
		workspace.flash.program = flash_block_write;
		struct flash_disk_config config = {
			.label = model,
			.regions = emergency_regions,
			.region_count = chip ? regions_scan(chip, &reader, emergency_regions) : 0,
			.writer = &workspace.flash,
			.write_bootcore = write_bootcore,
		};
		disks[count++] = flash_disk_init(&config);
	} else {
		workspace.flash.program = flash_block_write;
		chaos_start(emergency_chaos_progress, &workspace.flash);
		usb_cdc_set_status(&chaos_progress, sizeof(chaos_progress));
	}
	snprintf(product, sizeof(product), "%s %s", model, function);
	struct usb_identity identity = {
		.manufacturer = "BenQ-Siemens",
		.product = product,
		.serial = phone.imei[0] ? phone.imei : NULL,
	};
	usb_set_identity(&identity);
	if (item == EMERGENCY_MENU_FULLFLASH)
		disks[0].name = product;
	if (count)
		msc_start(disks, count);
	uint8_t supply;
	bool saved_supply = i2c_smbus_read_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_2, &supply);
	uint32_t serial_pin = GPIO_PIN(GPIO_SERIAL_EN);
	bool connected = usb_link_start(count, ui_animate_spinner);
	if (connected && count) {
		emergency_lines_t lines = { 0 };
		for (uint32_t i = 0; i < count; i++) {
			const char *status = disks[i].write ? "Read/write" : "Read only";
			emergency_add_line(&lines, "%s  %s", disks[i].name, disks[i].sectors ? status : "No media");
		}
		if (item == EMERGENCY_MENU_FULLFLASH)
			emergency_add_line(&lines, "%s", write_bootcore ? UI_MARK_BAD "Bootcore writable" : "Bootcore protected");
		emergency_add_line(&lines, "Eject before leaving.");
		ui_activity_update(lines.pointers, lines.count);
	}
	stopwatch_t scan = stopwatch_get();
	while (connected) {
		if (count) {
			msc_poll();
		} else if (!chaos_poll()) {
			break;
		}
		if (stopwatch_elapsed_ms(scan) >= 20) {
			if (ui_is_cancel_pressed()) {
				bool synced = true;
				for (uint32_t i = 0; i < count; i++) {
					if (disks[i].sync && !disks[i].sync())
						synced = false;
				}
				if (synced)
					break;
				const char *error[] = { "Sync failed.", "Discard pending changes?" };
				if (ui_confirm(title, error, ARRAY_SIZE(error), "Discard"))
					break;
				const char *retry[] = { "Check the disk on the host.", "Press Back to retry." };
				ui_activity_start(title, &keys, retry, ARRAY_SIZE(retry));
			}
			if (count) {
				ui_animate_spinner();
			} else {
				emergency_chaos_progress();
			}
			scan = stopwatch_get();
		}
	}
	usb_link_stop();
	usb_set_identity(NULL);
	GPIO_PIN(GPIO_SERIAL_EN) = serial_pin;
	if (saved_supply)
		i2c_smbus_write_byte(D1094XX_I2C_ADDR, D1094XX_SUPPLY_ENABLE_2, supply);
	CGU_CON2 = (CGU_CON2 & ~CGU_CON2_CLK48M_CLKSEL) | clock_source;
	CGU_CON3 = (CGU_CON3 & ~CGU_CON3_CLK48M_CLKDIV) | divider;
	if (item == EMERGENCY_MENU_STORAGE)
		sd_power_off();
	if (!connected)
		emergency_show_message(title, "USB connection failed.", NULL);
}

int main(void) {
	if ((STM_CLC & MOD_CLC_RMC) == 0)
		STM_CLC = 1 << MOD_CLC_RMC_SHIFT;
	emergency_boot_addrsel0 = EBU_ADDRSEL(0);
	cache_enable();
	watchdog_start();

	gpio_init_output(GPIO_LED_FL_EN, GPIO_OS_NONE, GPIO_PS_MANUAL, false, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF);
	gpio_init_output(GPIO_LED_FL_TRIG, GPIO_OS_NONE, GPIO_PS_MANUAL, false, GPIO_PPEN_PUSHPULL, GPIO_PDPU_NONE,
		GPIO_ENAQ_OFF);
	emergency_hwid = board_read_hwid();
	emergency_has_pasic = pasic_init(&emergency_pasic, emergency_hwid);
	if (!lcd_init(emergency_hwid))
		emergency_reboot();
	if (emergency_has_pasic)
		pasic_set_backlight(&emergency_pasic, EMERGENCY_BACKLIGHT);
	keypad_configure();
	ui_init();

	uint32_t selected = EMERGENCY_MENU_APPLY;
	while (true) {
		emergency_update_header();
		uint32_t item = ui_menu("Emergency Recovery", EMERGENCY_MENU_ITEMS, ARRAY_SIZE(EMERGENCY_MENU_ITEMS), selected);
		if (item == UI_MENU_CANCELLED)
			continue;
		selected = item;

		switch ((enum emergency_menu_item) item) {
			case EMERGENCY_MENU_REBOOT:
				emergency_reboot();
				break;
			case EMERGENCY_MENU_APPLY:
				emergency_apply_image();
				break;
			case EMERGENCY_MENU_BACKUP:
				emergency_backup_to_card();
				break;
			case EMERGENCY_MENU_PATCH:
				emergency_apply_patch();
				break;
			case EMERGENCY_MENU_CHAOS:
			case EMERGENCY_MENU_FULLFLASH:
			case EMERGENCY_MENU_STORAGE:
				emergency_usb(item);
				break;
			case EMERGENCY_MENU_INFO:
				emergency_show_info();
				break;
			case EMERGENCY_MENU_POWER_OFF:
				emergency_power_off();
				break;
		}
	}
}
