#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "keypad.h"

#define UI_LARGE_SCREEN_WIDTH	240
#define UI_MENU_CANCELLED	UINT32_MAX
#define UI_LINE_SIZE		64
#define UI_MARK_GOOD		"\x01"
#define UI_MARK_BAD			"\x02"

enum ui_choice {
	UI_CHOICE_LEFT,
	UI_CHOICE_OK,
	UI_CHOICE_BACK,
};

typedef struct ui_softkeys_t ui_softkeys_t;

struct ui_softkeys_t {
	const char *left;
	const char *ok;
	const char *right;
};

void ui_init(void);
void ui_set_status(const char *left, const char *right);
enum keypad_key ui_wait_key(void);
bool ui_is_cancel_pressed(void);
uint32_t ui_menu(const char *title, const char *const *items, uint32_t count, uint32_t selected);
bool ui_checklist(const char *title, const char *const *items, bool *checked, uint32_t count);
bool ui_confirm(const char *title, const char *const *lines, uint32_t count, const char *action);
enum ui_choice ui_choose(const char *title, const char *const *lines, uint32_t count, const char *left, const char *ok);
void ui_activity_update(const char *const *lines, uint32_t count);
void ui_activity_start(const char *title, const ui_softkeys_t *softkeys, const char *const *lines, uint32_t count);
void ui_show_text(const char *title, const char *const *lines, uint32_t count);
void ui_show_spinner(void);
void ui_animate_spinner(void);
void ui_progress_start(const char *title, const char *operation, bool is_danger);
void ui_progress_update(uint32_t address, uint32_t done, uint32_t total);
