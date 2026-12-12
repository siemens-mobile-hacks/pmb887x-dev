#include "ui.h"

#include <pmb887x.h>
#include <string.h>

#include "font.h"
#include "lcd.h"
#include "sprite.h"

#define UI_MAX_WIDTH			240
#define UI_MAX_BAND_HEIGHT		24
#define UI_MAX_LINES			48
#define UI_SCAN_PERIOD_MS		10
#define UI_REPEAT_DELAY_MS		500
#define UI_REPEAT_PERIOD_MS		120
#define UI_MARQUEE_STEP_MS		60
#define UI_MARQUEE_PAUSE_MS		1000
#define UI_MARQUEE_STEP_PX		2
#define UI_PROGRESS_REDRAW_MS	250
#define UI_SCROLLBAR_WIDTH		3
#define UI_LIST_START			(UINT32_MAX - 1)
#define UI_ELLIPSIS				"..."
#define UI_SPRITE_STEPS			64
#define UI_SPRITE_TURN_MS		2000
#define UI_SPRITE_FRAME_MS		60
#define UI_SPRITE_MAX_SCALE		2
#define UI_SINE_ONE				4096

static const uint16_t UI_COLOR_BACKGROUND = 0xFFFF;
static const uint16_t UI_COLOR_TEXT = 0x0000;
static const uint16_t UI_COLOR_STATUS_BACKGROUND = 0xE71C;
static const uint16_t UI_COLOR_STATUS_TEXT = 0x4208;
static const uint16_t UI_COLOR_TITLE_BACKGROUND = 0x2318;
static const uint16_t UI_COLOR_INVERTED_TEXT = 0xFFFF;
static const uint16_t UI_COLOR_SELECTION = 0x341C;
static const uint16_t UI_COLOR_SOFTKEY_BACKGROUND = 0x3186;
static const uint16_t UI_COLOR_SCROLLBAR = 0x9CD3;
static const uint16_t UI_COLOR_BAR_EMPTY = 0xDEFB;
static const uint16_t UI_COLOR_DANGER_BAR_EMPTY = 0x7064;
static const uint16_t UI_COLOR_GOOD_TEXT = 0x0400;
static const uint16_t UI_COLOR_BAD_TEXT = 0xC000;

typedef struct ui_span_t ui_span_t;
typedef struct ui_layout_t ui_layout_t;
typedef struct ui_item_layout_t ui_item_layout_t;

struct ui_span_t {
	const char *text;
	const font_t *font;
	int32_t x;
	int32_t clip_left;
	int32_t clip_right;
	uint16_t color;
};

struct ui_layout_t {
	const font_t *regular;
	const font_t *bold;
	uint32_t width;
	uint32_t margin;
	uint32_t line_height;
	uint32_t tab_x;
	uint32_t title_y;
	uint32_t content_y;
	uint32_t content_lines;
	int32_t list_right;
	uint32_t softkey_y;
};

struct ui_item_layout_t {
	char label[UI_LINE_SIZE];
	const char *value;
	int32_t label_x;
	int32_t label_right;
	int32_t value_x;
};

static const int16_t UI_QUARTER_SINE[UI_SPRITE_STEPS / 4 + 1] = {
	0, 401, 799, 1189, 1567, 1931, 2276, 2598, 2896, 3166, 3406, 3612, 3784, 3920, 4017, 4076, 4096,
};

static ui_layout_t ui;
static uint16_t ui_band[UI_MAX_WIDTH * UI_MAX_BAND_HEIGHT];
static char ui_status_left[UI_LINE_SIZE];
static char ui_status_right[UI_LINE_SIZE];
static uint32_t ui_held_keys = UINT32_MAX;
static char ui_lines[UI_MAX_LINES][UI_LINE_SIZE];
static uint16_t ui_line_colors[UI_MAX_LINES];
static uint16_t ui_content_background = 0xFFFF;
static uint16_t ui_content_text;
static uint16_t ui_sprite_background = 0xFFFF;
static stopwatch_t ui_progress_started;
static stopwatch_t ui_progress_drawn;
static bool ui_progress_is_drawn;
static uint16_t ui_sprite[UI_SPRITE_MAX_SCALE * SPRITE_SIZE * UI_SPRITE_MAX_SCALE * SPRITE_SIZE];
static uint32_t ui_sprite_x;
static uint32_t ui_sprite_y;
static uint32_t ui_sprite_size;
static stopwatch_t ui_sprite_drawn;
static uint32_t ui_progress_line;
static uint32_t ui_activity_lines;

void ui_set_status(const char *left, const char *right) {
	snprintf(ui_status_left, sizeof(ui_status_left), "%s", left);
	snprintf(ui_status_right, sizeof(ui_status_right), "%s", right);
}

static const font_glyph_t *ui_get_glyph(const font_t *font, char character) {
	if (character < FONT_FIRST_CHAR || character > FONT_LAST_CHAR)
		character = '?';
	return &font->glyphs[character - FONT_FIRST_CHAR];
}

static uint32_t ui_get_text_width(const font_t *font, const char *text) {
	uint32_t width = 0;
	for (; *text != 0; text++)
		width += ui_get_glyph(font, *text)->advance;
	return width;
}

void ui_init(void) {
	bool is_large = lcd_get_width() >= UI_LARGE_SCREEN_WIDTH;
	ui.regular = is_large ? &FONT_REGULAR_LARGE : &FONT_REGULAR_SMALL;
	ui.bold = is_large ? &FONT_BOLD_LARGE : &FONT_BOLD_SMALL;
	ui.width = MIN(lcd_get_width(), UI_MAX_WIDTH);
	ui.margin = is_large ? 4 : 2;
	ui.line_height = ui.regular->ascent + ui.regular->descent + (is_large ? 4 : 2);
	ui.tab_x = 3 * ui.margin + ui_get_text_width(ui.regular, "Model");
	ui.title_y = ui.line_height;
	ui.content_y = 2 * ui.line_height;
	ui.softkey_y = lcd_get_height() - ui.line_height;
	ui.content_lines = (ui.softkey_y - ui.content_y) / ui.line_height;
}

static void ui_render_span(const ui_span_t *span, int32_t baseline, int32_t height) {
	int32_t pen = span->x;
	for (const char *character = span->text; *character != 0 && pen < span->clip_right; character++) {
		const font_glyph_t *glyph = ui_get_glyph(span->font, *character);
		int32_t left = pen + glyph->x_offset;
		int32_t top = baseline - glyph->y_offset - glyph->height;
		pen += glyph->advance;

		for (int32_t row = 0; row < glyph->height; row++) {
			int32_t y = top + row;
			if (y < 0 || y >= height)
				continue;
			uint16_t bits = span->font->bitmap[glyph->bitmap + row];
			for (int32_t column = 0; column < glyph->width; column++) {
				int32_t x = left + column;
				bool is_visible = x >= span->clip_left && x < span->clip_right;
				if (is_visible && (bits & (0x8000 >> column)) != 0)
					ui_band[y * ui.width + x] = span->color;
			}
		}
	}
}

static void ui_draw_band(uint32_t y, uint32_t height, uint16_t background, const ui_span_t *spans, uint32_t count) {
	int32_t baseline = (height - ui.regular->ascent - ui.regular->descent) / 2 + ui.regular->ascent;
	uint32_t pixels = ui.width * height;

	for (uint32_t i = 0; i < pixels; i++)
		ui_band[i] = background;
	for (uint32_t i = 0; i < count; i++)
		ui_render_span(&spans[i], baseline, height);

	lcd_write_rect(0, y, ui.width, height, ui_band);
}

static ui_span_t ui_make_span(const char *text, const font_t *font, int32_t x, uint16_t color) {
	return (ui_span_t) { .text = text, .font = font, .x = x, .clip_left = 0, .clip_right = ui.width, .color = color };
}

static void ui_fit_text(const font_t *font, const char *text, uint32_t width, char *fitted) {
	snprintf(fitted, UI_LINE_SIZE, "%s", text);
	if (ui_get_text_width(font, fitted) <= width)
		return;

	uint32_t ellipsis_width = ui_get_text_width(font, UI_ELLIPSIS);
	uint32_t length = strlen(fitted);
	while (length > 0 && ui_get_text_width(font, fitted) + ellipsis_width > width)
		fitted[--length] = 0;
	strcat(fitted, UI_ELLIPSIS);
}

static void ui_draw_status(void) {
	int32_t right_x = ui.width - ui.margin - ui_get_text_width(ui.regular, ui_status_right);
	ui_span_t spans[] = {
		ui_make_span(ui_status_left, ui.regular, ui.margin, UI_COLOR_STATUS_TEXT),
		ui_make_span(ui_status_right, ui.regular, right_x, UI_COLOR_STATUS_TEXT),
	};
	ui_draw_band(0, ui.line_height, UI_COLOR_STATUS_BACKGROUND, spans, ARRAY_SIZE(spans));
}

static void ui_draw_title(const char *title) {
	char fitted[UI_LINE_SIZE];
	ui_fit_text(ui.bold, title, ui.width - 2 * ui.margin, fitted);
	ui_span_t span = ui_make_span(fitted, ui.bold, ui.margin, UI_COLOR_INVERTED_TEXT);
	ui_draw_band(ui.title_y, ui.line_height, UI_COLOR_TITLE_BACKGROUND, &span, 1);
}

static void ui_draw_softkeys(const ui_softkeys_t *softkeys) {
	const char *left = softkeys->left ? softkeys->left : "";
	const char *ok = softkeys->ok ? softkeys->ok : "";
	const char *right = softkeys->right ? softkeys->right : "";
	int32_t ok_x = (ui.width - ui_get_text_width(ui.bold, ok)) / 2;
	int32_t right_x = ui.width - ui.margin - ui_get_text_width(ui.bold, right);
	ui_span_t spans[] = {
		ui_make_span(left, ui.bold, ui.margin, UI_COLOR_INVERTED_TEXT),
		ui_make_span(ok, ui.bold, ok_x, UI_COLOR_INVERTED_TEXT),
		ui_make_span(right, ui.bold, right_x, UI_COLOR_INVERTED_TEXT),
	};
	ui_draw_band(ui.softkey_y, ui.line_height, UI_COLOR_SOFTKEY_BACKGROUND, spans, ARRAY_SIZE(spans));
}

static void ui_draw_colored_frame(const char *title, const ui_softkeys_t *softkeys, uint16_t background, uint16_t text) {
	ui_sprite_size = 0;
	ui_content_background = background;
	ui_content_text = text;
	ui_draw_status();
	ui_draw_title(title);
	lcd_fill_rect(0, ui.content_y, lcd_get_width(), ui.softkey_y - ui.content_y, background);
	ui_draw_softkeys(softkeys);
}

static void ui_draw_frame(const char *title, const ui_softkeys_t *softkeys) {
	ui_draw_colored_frame(title, softkeys, UI_COLOR_BACKGROUND, UI_COLOR_TEXT);
}

static uint32_t ui_get_line_y(uint32_t line) {
	return ui.content_y + line * ui.line_height;
}

static uint32_t ui_get_text_right(void) {
	return ui.width - ui.margin - UI_SCROLLBAR_WIDTH;
}

static void ui_draw_scrollbar(uint32_t first, uint32_t total) {
	uint32_t x = ui.width - UI_SCROLLBAR_WIDTH;
	uint32_t height = ui.softkey_y - ui.content_y;
	if (total <= ui.content_lines) {
		lcd_fill_rect(x, ui.content_y, UI_SCROLLBAR_WIDTH, height, ui_content_background);
		return;
	}

	uint32_t thumb = MAX(height * ui.content_lines / total, ui.line_height / 2);
	uint32_t offset = (height - thumb) * first / (total - ui.content_lines);
	lcd_fill_rect(x, ui.content_y, UI_SCROLLBAR_WIDTH, height, UI_COLOR_BAR_EMPTY);
	lcd_fill_rect(x, ui.content_y + offset, UI_SCROLLBAR_WIDTH, thumb, UI_COLOR_SCROLLBAR);
}

static void ui_draw_text_line(uint32_t line, const char *text, uint16_t color) {
	char label[UI_LINE_SIZE];
	const char *tab = strchr(text, '\t');
	snprintf(label, sizeof(label), "%.*s", tab ? (int) (tab - text) : (int) strlen(text), text);

	ui_span_t spans[] = {
		ui_make_span(label, ui.regular, ui.margin, color),
		ui_make_span(tab ? tab + 1 : "", ui.regular, ui.tab_x, color),
	};
	spans[0].clip_right = tab ? ui.tab_x : ui_get_text_right();
	spans[1].clip_right = ui_get_text_right();
	ui_draw_band(ui_get_line_y(line), ui.line_height, ui_content_background, spans, ARRAY_SIZE(spans));
}

static uint32_t ui_get_fitting_length(const char *text, uint32_t length, uint32_t width) {
	uint32_t used = 0;
	uint32_t fitting = 0;
	while (fitting < length) {
		used += ui_get_glyph(ui.regular, text[fitting])->advance;
		if (used > width)
			break;
		fitting++;
	}
	return MAX(fitting, 1);
}

static uint32_t ui_wrap(const char *text, uint32_t width, char (*lines)[UI_LINE_SIZE], uint32_t max_lines) {
	uint32_t count = 0;
	while (*text != 0 && count < max_lines) {
		uint32_t length = MIN(strlen(text), UI_LINE_SIZE - 1);
		uint32_t fitting = ui_get_fitting_length(text, length, width);
		if (fitting < strlen(text)) {
			uint32_t space = fitting;
			while (space > 0 && text[space] != ' ')
				space--;
			fitting = space > 0 ? space : fitting;
		}
		snprintf(lines[count++], UI_LINE_SIZE, "%.*s", (int) fitting, text);
		text += fitting;
		while (*text == ' ')
			text++;
	}
	return count;
}

static uint32_t ui_wrap_labeled(const char *line, const char *tab, char (*lines)[UI_LINE_SIZE], uint32_t max_lines) {
	char values[UI_MAX_LINES][UI_LINE_SIZE];
	uint32_t count = ui_wrap(tab + 1, ui_get_text_right() - ui.tab_x, values, MIN(max_lines, UI_MAX_LINES));
	for (uint32_t i = 0; i < count; i++) {
		int label_length = i == 0 ? (int) (tab - line) : 0;
		snprintf(lines[i], UI_LINE_SIZE, "%.*s\t%s", label_length, line, values[i]);
	}
	return count;
}

static uint16_t ui_get_line_color(const char **line) {
	if (**line == UI_MARK_GOOD[0]) {
		(*line)++;
		return UI_COLOR_GOOD_TEXT;
	} else if (**line == UI_MARK_BAD[0]) {
		(*line)++;
		return UI_COLOR_BAD_TEXT;
	}
	return ui_content_text;
}

static uint32_t ui_wrap_lines(const char *const *lines, uint32_t count) {
	uint32_t total = 0;
	for (uint32_t i = 0; i < count && total < UI_MAX_LINES; i++) {
		const char *line = lines[i];
		uint16_t color = ui_get_line_color(&line);
		const char *tab = strchr(line, '\t');
		uint32_t first = total;
		if (line[0] == 0) {
			ui_lines[total++][0] = 0;
		} else if (tab) {
			total += ui_wrap_labeled(line, tab, &ui_lines[total], UI_MAX_LINES - total);
		} else {
			total += ui_wrap(line, ui_get_text_right() - ui.margin, &ui_lines[total], UI_MAX_LINES - total);
		}
		for (uint32_t j = first; j < total; j++)
			ui_line_colors[j] = color;
	}
	return total;
}

static void ui_draw_wrapped(uint32_t first, uint32_t total) {
	for (uint32_t line = 0; line < ui.content_lines; line++) {
		uint32_t index = first + line;
		if (index < total) {
			ui_draw_text_line(line, ui_lines[index], ui_line_colors[index]);
		} else {
			ui_draw_text_line(line, "", ui_content_text);
		}
	}
	ui_draw_scrollbar(first, total);
}

static uint32_t ui_read_keys(void) {
	uint32_t keys = keypad_scan();
	while (true) {
		stopwatch_msleep_wd(UI_SCAN_PERIOD_MS);
		uint32_t confirmed = keypad_scan();
		if (confirmed == keys)
			return keys;
		keys = confirmed;
	}
}

static bool ui_is_repeatable(enum keypad_key key) {
	return key == KEYPAD_KEY_UP || key == KEYPAD_KEY_DOWN;
}

static bool ui_poll_key(uint32_t timeout_ms, enum keypad_key *key) {
	static enum keypad_key repeat_key;
	static stopwatch_t repeat_deadline;
	stopwatch_t started = stopwatch_get();

	do {
		uint32_t keys = ui_read_keys();
		uint32_t pressed = keys & ~ui_held_keys;
		ui_held_keys = keys;

		if (pressed != 0) {
			*key = __builtin_ctz(pressed);
			repeat_key = *key;
			repeat_deadline = stopwatch_get() + UI_REPEAT_DELAY_MS * stopwatch_ticks_per_ms();
			return true;
		}

		bool is_repeating = ui_is_repeatable(repeat_key) && (keys & keypad_mask(repeat_key)) != 0;
		if (is_repeating && stopwatch_get() >= repeat_deadline) {
			repeat_deadline = stopwatch_get() + UI_REPEAT_PERIOD_MS * stopwatch_ticks_per_ms();
			*key = repeat_key;
			return true;
		}
	} while (stopwatch_elapsed_ms(started) < timeout_ms);
	return false;
}

enum keypad_key ui_wait_key(void) {
	enum keypad_key key;
	while (!ui_poll_key(UINT32_MAX, &key));
	return key;
}

bool ui_is_cancel_pressed(void) {
	uint32_t keys = keypad_scan();
	uint32_t pressed = keys & ~ui_held_keys;
	ui_held_keys = keys;
	return (pressed & keypad_mask(KEYPAD_KEY_SOFT_RIGHT)) != 0;
}

static void ui_draw_checkbox(uint32_t line, bool is_checked, uint16_t color) {
	uint32_t size = ui.regular->ascent - 1;
	uint32_t x = ui.margin;
	uint32_t y = ui_get_line_y(line) + (ui.line_height - size) / 2;
	uint32_t mark_inset = size / 4 + 1;

	lcd_fill_rect(x, y, size, 1, color);
	lcd_fill_rect(x, y + size - 1, size, 1, color);
	lcd_fill_rect(x, y, 1, size, color);
	lcd_fill_rect(x + size - 1, y, 1, size, color);
	if (is_checked)
		lcd_fill_rect(x + mark_inset, y + mark_inset, size - 2 * mark_inset, size - 2 * mark_inset, color);
}

static void ui_get_item_layout(const char *item, const bool *checked, ui_item_layout_t *layout) {
	const char *tab = strchr(item, '\t');
	int32_t right = ui.list_right;

	snprintf(layout->label, sizeof(layout->label), "%.*s", tab ? (int) (tab - item) : (int) strlen(item), item);
	layout->value = tab ? tab + 1 : "";
	layout->label_x = ui.margin + (checked ? ui.regular->ascent + ui.margin : 0);
	layout->value_x = right - (int32_t) ui_get_text_width(ui.regular, layout->value);
	layout->label_right = tab ? layout->value_x - (int32_t) ui.margin : right;
}

static int32_t ui_get_item_overflow(const char *item, const bool *checked) {
	ui_item_layout_t layout;
	ui_get_item_layout(item, checked, &layout);
	return (int32_t) ui_get_text_width(ui.regular, layout.label) - (layout.label_right - layout.label_x);
}

static void ui_draw_item(uint32_t line, const char *item, bool is_selected, const bool *checked, int32_t scroll) {
	uint16_t background = is_selected ? UI_COLOR_SELECTION : UI_COLOR_BACKGROUND;
	uint16_t color = is_selected ? UI_COLOR_INVERTED_TEXT : UI_COLOR_TEXT;
	ui_item_layout_t layout;
	char fitted[UI_LINE_SIZE];

	ui_get_item_layout(item, checked, &layout);
	if (is_selected) {
		snprintf(fitted, sizeof(fitted), "%s", layout.label);
	} else {
		ui_fit_text(ui.regular, layout.label, layout.label_right - layout.label_x, fitted);
	}
	ui_span_t spans[] = {
		ui_make_span(fitted, ui.regular, layout.label_x - scroll, color),
		ui_make_span(layout.value, ui.regular, layout.value_x, color),
	};
	spans[0].clip_left = layout.label_x;
	spans[0].clip_right = layout.label_right;
	ui_draw_band(ui_get_line_y(line), ui.line_height, background, spans, ARRAY_SIZE(spans));
	if (checked)
		ui_draw_checkbox(line, *checked, color);
}

static uint32_t ui_list(
	const char *title,
	const ui_softkeys_t *softkeys,
	const char *const *items,
	uint32_t count,
	uint32_t selected,
	bool *checked
) {
	uint32_t visible = ui.content_lines;
	uint32_t drawn_first = UINT32_MAX;
	uint32_t drawn_selected = UINT32_MAX;
	int32_t scroll = 0;
	stopwatch_t scroll_paused = 0;

	ui.list_right = count > visible ? ui_get_text_right() : ui.width - ui.margin;
	ui_draw_frame(title, softkeys);

	while (true) {
		uint32_t first = selected < visible ? 0 : selected - visible + 1;
		if (first != drawn_first) {
			for (uint32_t line = 0; line < visible; line++) {
				uint32_t index = first + line;
				if (index < count) {
					ui_draw_item(line, items[index], index == selected, checked ? &checked[index] : NULL, 0);
				} else {
					ui_draw_text_line(line, "", ui_content_text);
				}
			}
			if (count > visible)
				ui_draw_scrollbar(first, count);
		} else if (selected != drawn_selected) {
			ui_draw_item(drawn_selected - first, items[drawn_selected], false,
				checked ? &checked[drawn_selected] : NULL, 0);
			ui_draw_item(selected - first, items[selected], true, checked ? &checked[selected] : NULL, 0);
		}
		if (selected != drawn_selected) {
			scroll = 0;
			scroll_paused = stopwatch_get();
		}
		drawn_first = first;
		drawn_selected = selected;

		enum keypad_key key;
		if (!ui_poll_key(UI_MARQUEE_STEP_MS, &key)) {
			int32_t overflow = ui_get_item_overflow(items[selected], checked);
			if (overflow <= 0 || stopwatch_elapsed_ms(scroll_paused) < UI_MARQUEE_PAUSE_MS)
				continue;
			scroll = scroll >= overflow ? 0 : MIN(scroll + UI_MARQUEE_STEP_PX, overflow);
			if (scroll == 0 || scroll == overflow)
				scroll_paused = stopwatch_get();
			ui_draw_item(selected - first, items[selected], true, checked ? &checked[selected] : NULL, scroll);
			continue;
		}

		switch (key) {
			case KEYPAD_KEY_UP:
				selected = selected == 0 ? count - 1 : selected - 1;
				break;
			case KEYPAD_KEY_DOWN:
				selected = selected + 1 == count ? 0 : selected + 1;
				break;
			case KEYPAD_KEY_CENTER:
				if (!checked)
					return selected;
				checked[selected] = !checked[selected];
				ui_draw_item(selected - first, items[selected], true, &checked[selected], 0);
				scroll = 0;
				scroll_paused = stopwatch_get();
				break;
			case KEYPAD_KEY_SOFT_LEFT:
				return checked ? UI_LIST_START : selected;
			case KEYPAD_KEY_SOFT_RIGHT:
				return UI_MENU_CANCELLED;
			default:
				break;
		}
	}
}

uint32_t ui_menu(const char *title, const char *const *items, uint32_t count, uint32_t selected) {
	static const ui_softkeys_t SOFTKEYS = { .left = "Select", .ok = "OK", .right = "Back" };
	return ui_list(title, &SOFTKEYS, items, count, selected, NULL);
}

bool ui_checklist(const char *title, const char *const *items, bool *checked, uint32_t count) {
	static const ui_softkeys_t SOFTKEYS = { .left = "Start", .ok = "Mark", .right = "Back" };
	return ui_list(title, &SOFTKEYS, items, count, 0, checked) == UI_LIST_START;
}

static enum ui_choice ui_view_text(
	const char *title,
	const ui_softkeys_t *softkeys,
	const char *const *lines,
	uint32_t count,
	bool is_danger
) {
	if (is_danger) {
		ui_draw_colored_frame(title, softkeys, SPRITE_DANGER_BACKGROUND, UI_COLOR_INVERTED_TEXT);
	} else {
		ui_draw_frame(title, softkeys);
	}
	uint32_t total = ui_wrap_lines(lines, count);
	uint32_t first = 0;
	ui_draw_wrapped(first, total);

	while (true) {
		uint32_t previous = first;
		switch (ui_wait_key()) {
			case KEYPAD_KEY_UP:
				first = first > 0 ? first - 1 : 0;
				break;
			case KEYPAD_KEY_DOWN:
				first = first + ui.content_lines < total ? first + 1 : first;
				break;
			case KEYPAD_KEY_SOFT_LEFT:
				return UI_CHOICE_LEFT;
			case KEYPAD_KEY_CENTER:
				return UI_CHOICE_OK;
			case KEYPAD_KEY_SOFT_RIGHT:
				return UI_CHOICE_BACK;
			default:
				break;
		}
		if (first != previous)
			ui_draw_wrapped(first, total);
	}
}

bool ui_confirm(const char *title, const char *const *lines, uint32_t count, const char *action) {
	ui_softkeys_t softkeys = { .left = action, .ok = NULL, .right = "Cancel" };
	return ui_view_text(title, &softkeys, lines, count, true) == UI_CHOICE_LEFT;
}

enum ui_choice ui_choose(const char *title, const char *const *lines, uint32_t count, const char *left, const char *ok) {
	ui_softkeys_t softkeys = { .left = left, .ok = ok, .right = "Back" };
	enum ui_choice choice;
	do {
		choice = ui_view_text(title, &softkeys, lines, count, false);
	} while ((choice == UI_CHOICE_LEFT && !left) || (choice == UI_CHOICE_OK && !ok));
	return choice;
}

void ui_show_text(const char *title, const char *const *lines, uint32_t count) {
	static const ui_softkeys_t SOFTKEYS = { .left = NULL, .ok = "OK", .right = "Back" };
	ui_view_text(title, &SOFTKEYS, lines, count, false);
}

static int32_t ui_get_sine(uint32_t step) {
	uint32_t quarter = UI_SPRITE_STEPS / 4;
	step %= UI_SPRITE_STEPS;
	if (step <= quarter)
		return UI_QUARTER_SINE[step];
	if (step <= 2 * quarter)
		return UI_QUARTER_SINE[2 * quarter - step];
	if (step <= 3 * quarter)
		return -UI_QUARTER_SINE[step - 2 * quarter];
	return -UI_QUARTER_SINE[4 * quarter - step];
}

static void ui_draw_sprite(uint32_t step) {
	int32_t size = ui_sprite_size;
	int32_t sine = ui_get_sine(step);
	int32_t cosine = ui_get_sine(step + UI_SPRITE_STEPS / 4);
	int32_t center = size * UI_SINE_ONE;
	bool danger = ui_sprite_background == SPRITE_DANGER_BACKGROUND;
	const uint16_t *pixels = size == SPRITE_SIZE ? SPRITE_PIXELS_32[danger] : SPRITE_PIXELS_64[danger];

	for (int32_t y = 0; y < size; y++) {
		int32_t dy = 2 * y + 1 - size;
		for (int32_t x = 0; x < size; x++) {
			int32_t dx = 2 * x + 1 - size;
			int32_t u = cosine * dx + sine * dy + center;
			int32_t v = cosine * dy - sine * dx + center;
			uint16_t color = ui_sprite_background;
			if (u >= 0 && v >= 0 && u < 2 * center && v < 2 * center)
				color = pixels[(v / (2 * UI_SINE_ONE)) * size + u / (2 * UI_SINE_ONE)];
			ui_sprite[y * size + x] = color;
		}
	}
	lcd_write_rect(ui_sprite_x, ui_sprite_y, size, size, ui_sprite);
	ui_sprite_drawn = stopwatch_get();
}

static void ui_place_sprite(uint32_t first_line) {
	uint32_t top = ui_get_line_y(first_line);
	uint32_t room = ui.softkey_y > top ? ui.softkey_y - top : 0;
	uint32_t scale = MIN(room / SPRITE_SIZE, UI_SPRITE_MAX_SCALE);
	ui_sprite_size = scale * SPRITE_SIZE;
	ui_sprite_x = (ui.width - ui_sprite_size) / 2;
	ui_sprite_y = top + (room - ui_sprite_size) / 2;
}

void ui_animate_spinner(void) {
	if (ui_sprite_size == 0 || stopwatch_elapsed_ms(ui_sprite_drawn) < UI_SPRITE_FRAME_MS)
		return;
	ui_draw_sprite(stopwatch_elapsed_ms(ui_progress_started) * UI_SPRITE_STEPS / UI_SPRITE_TURN_MS);
}

void ui_show_spinner(void) {
	uint32_t scale = MIN(MAX(ui.width / (3 * SPRITE_SIZE), 1), UI_SPRITE_MAX_SCALE);
	uint32_t window = scale * SPRITE_SIZE + 2 * ui.margin;
	uint32_t x = (ui.width - window) / 2;
	uint32_t y = ui.content_y + (ui.softkey_y - ui.content_y - window) / 2;
	lcd_fill_rect(x, y, window, window, UI_COLOR_SCROLLBAR);
	lcd_fill_rect(x + 1, y + 1, window - 2, window - 2, UI_COLOR_BACKGROUND);
	ui_sprite_background = UI_COLOR_BACKGROUND;
	ui_sprite_size = scale * SPRITE_SIZE;
	ui_sprite_x = x + ui.margin;
	ui_sprite_y = y + ui.margin;
	ui_progress_started = stopwatch_get();
	ui_draw_sprite(0);
}

void ui_activity_update(const char *const *lines, uint32_t count) {
	uint32_t total = ui_wrap_lines(lines, count);
	if (total > ui.content_lines)
		total = ui.content_lines;
	if (total != ui_activity_lines) {
		if (ui_sprite_size)
			lcd_fill_rect(ui_sprite_x, ui_sprite_y, ui_sprite_size, ui_sprite_size, ui_content_background);
		for (uint32_t i = total; i < ui_activity_lines; i++)
			ui_draw_text_line(i, "", ui_content_text);
		ui_activity_lines = total;
		ui_place_sprite(total);
		if (ui_sprite_size)
			ui_draw_sprite(stopwatch_elapsed_ms(ui_progress_started) * UI_SPRITE_STEPS / UI_SPRITE_TURN_MS);
	}
	for (uint32_t i = 0; i < total; i++)
		ui_draw_text_line(i, ui_lines[i], ui_line_colors[i]);
}

void ui_activity_start(const char *title, const ui_softkeys_t *softkeys, const char *const *lines, uint32_t count) {
	ui_draw_frame(title, softkeys);
	ui_sprite_background = ui_content_background;
	ui_progress_started = stopwatch_get();
	ui_activity_lines = 0;
	ui_activity_update(lines, count);
}

void ui_progress_start(const char *title, const char *operation, bool is_danger) {
	static const ui_softkeys_t SOFTKEYS = { .left = NULL, .ok = NULL, .right = "Cancel" };
	const char *lines[] = { operation };
	if (is_danger) {
		ui_draw_colored_frame(title, &SOFTKEYS, SPRITE_DANGER_BACKGROUND, UI_COLOR_INVERTED_TEXT);
	} else {
		ui_draw_frame(title, &SOFTKEYS);
	}
	ui_sprite_background = ui_content_background;
	uint32_t total = ui_wrap_lines(lines, ARRAY_SIZE(lines));
	ui_draw_wrapped(0, total);
	ui_progress_line = MIN(total + 1, ui.content_lines - 3);
	ui_progress_started = stopwatch_get();
	ui_progress_drawn = ui_progress_started;
	ui_progress_is_drawn = false;
	ui_place_sprite(ui_progress_line + 3);
	if (ui_sprite_size != 0)
		ui_draw_sprite(0);
}

static void ui_format_megabytes(char *text, size_t size, uint32_t bytes) {
	uint32_t tenths = (bytes >> 10) % 1024 * 10 / 1024;
	snprintf(text, size, "%lu.%lu", bytes >> 20, tenths);
}

static void ui_draw_pair_line(uint32_t line, const char *left, const char *right) {
	int32_t right_x = ui_get_text_right() - ui_get_text_width(ui.regular, right);
	ui_span_t spans[] = {
		ui_make_span(left, ui.regular, ui.margin, ui_content_text),
		ui_make_span(right, ui.regular, right_x, ui_content_text),
	};
	spans[0].clip_right = right_x - (int32_t) ui.margin;
	ui_draw_band(ui_get_line_y(line), ui.line_height, ui_content_background, spans, ARRAY_SIZE(spans));
}

static void ui_draw_progress_bar(uint32_t line, uint32_t percent) {
	int32_t left = ui.margin;
	int32_t right = ui_get_text_right();
	int32_t fill_right = left + 1 + (right - left - 2) * (int32_t) percent / 100;
	uint32_t height = ui.line_height;
	bool is_danger = ui_content_background == SPRITE_DANGER_BACKGROUND;
	uint16_t frame_color = is_danger ? UI_COLOR_INVERTED_TEXT : UI_COLOR_SCROLLBAR;
	uint16_t fill_color = is_danger ? UI_COLOR_INVERTED_TEXT : UI_COLOR_SELECTION;
	uint16_t empty_color = is_danger ? UI_COLOR_DANGER_BAR_EMPTY : UI_COLOR_BAR_EMPTY;
	char text[8];

	for (uint32_t y = 0; y < height; y++) {
		for (int32_t x = 0; x < (int32_t) ui.width; x++) {
			bool is_bar = x >= left && x < right;
			bool is_frame = x == left || x == right - 1 || y == 0 || y == height - 1;
			uint16_t color = ui_content_background;
			if (is_bar && is_frame) {
				color = frame_color;
			} else if (is_bar) {
				color = x < fill_right ? fill_color : empty_color;
			}
			ui_band[y * ui.width + x] = color;
		}
	}

	snprintf(text, sizeof(text), "%lu%%", percent);
	int32_t text_x = (left + right - (int32_t) ui_get_text_width(ui.regular, text)) / 2;
	int32_t baseline = (height - ui.regular->ascent - ui.regular->descent) / 2 + ui.regular->ascent;
	ui_span_t on_fill = ui_make_span(text, ui.regular, text_x, is_danger ? SPRITE_DANGER_BACKGROUND : UI_COLOR_INVERTED_TEXT);
	ui_span_t on_empty = ui_make_span(text, ui.regular, text_x, ui_content_text);
	on_fill.clip_right = fill_right;
	on_empty.clip_left = fill_right;
	ui_render_span(&on_fill, baseline, height);
	ui_render_span(&on_empty, baseline, height);
	lcd_write_rect(0, ui_get_line_y(line), ui.width, height, ui_band);
}

void ui_progress_update(uint32_t address, uint32_t done, uint32_t total) {
	ui_animate_spinner();
	bool is_finished = done == total;
	if (ui_progress_is_drawn && !is_finished && stopwatch_elapsed_ms(ui_progress_drawn) < UI_PROGRESS_REDRAW_MS)
		return;
	ui_progress_is_drawn = true;
	ui_progress_drawn = stopwatch_get();

	uint32_t elapsed_ms = MAX(stopwatch_elapsed_ms(ui_progress_started), 1);
	uint32_t speed = (uint64_t) done * 1000 / elapsed_ms;
	uint32_t left_s = speed != 0 ? (total - done) / speed : 0;
	uint32_t percent = (uint64_t) done * 100 / total;
	char done_text[UI_LINE_SIZE / 2];
	char total_text[UI_LINE_SIZE / 2];
	char left[UI_LINE_SIZE];
	char right[UI_LINE_SIZE];

	ui_draw_progress_bar(ui_progress_line, percent);

	ui_format_megabytes(done_text, sizeof(done_text), done);
	ui_format_megabytes(total_text, sizeof(total_text), total);
	snprintf(left, sizeof(left), "%s/%s MB", done_text, total_text);
	snprintf(right, sizeof(right), "%lu KB/s", speed >> 10);
	ui_draw_pair_line(ui_progress_line + 1, left, right);

	if (speed != 0) {
		snprintf(left, sizeof(left), "%lu:%02lu left", left_s / 60, left_s % 60);
	} else {
		snprintf(left, sizeof(left), "-:-- left");
	}
	snprintf(right, sizeof(right), "%08lX", address);
	ui_draw_pair_line(ui_progress_line + 2, left, right);
}
