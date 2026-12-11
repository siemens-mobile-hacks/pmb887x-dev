#include "vkp.h"

#include <pmb887x.h>
#include <string.h>

#define VKP_MAX_HEX_NUMBER_DIGITS	8
#define VKP_MAX_BINARY_DIGITS		32
#define VKP_MAX_NUMBER_BYTES		8
#define VKP_MAX_ASCII_ESCAPE		0x7E
#define VKP_UTF8_BOM				"\xEF\xBB\xBF"
#define VKP_WINDOW_SIZE				(64 * 1024)

static const uint16_t VKP_CP1251_HIGH[128] = {
	0x0402, 0x0403, 0x201A, 0x0453, 0x201E, 0x2026, 0x2020, 0x2021,
	0x20AC, 0x2030, 0x0409, 0x2039, 0x040A, 0x040C, 0x040B, 0x040F,
	0x0452, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
	0x0000, 0x2122, 0x0459, 0x203A, 0x045A, 0x045C, 0x045B, 0x045F,
	0x00A0, 0x040E, 0x045E, 0x0408, 0x00A4, 0x0490, 0x00A6, 0x00A7,
	0x0401, 0x00A9, 0x0404, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x0407,
	0x00B0, 0x00B1, 0x0406, 0x0456, 0x0491, 0x00B5, 0x00B6, 0x00B7,
	0x0451, 0x2116, 0x0454, 0x00BB, 0x0458, 0x0405, 0x0455, 0x0457,
	0x0410, 0x0411, 0x0412, 0x0413, 0x0414, 0x0415, 0x0416, 0x0417,
	0x0418, 0x0419, 0x041A, 0x041B, 0x041C, 0x041D, 0x041E, 0x041F,
	0x0420, 0x0421, 0x0422, 0x0423, 0x0424, 0x0425, 0x0426, 0x0427,
	0x0428, 0x0429, 0x042A, 0x042B, 0x042C, 0x042D, 0x042E, 0x042F,
	0x0430, 0x0431, 0x0432, 0x0433, 0x0434, 0x0435, 0x0436, 0x0437,
	0x0438, 0x0439, 0x043A, 0x043B, 0x043C, 0x043D, 0x043E, 0x043F,
	0x0440, 0x0441, 0x0442, 0x0443, 0x0444, 0x0445, 0x0446, 0x0447,
	0x0448, 0x0449, 0x044A, 0x044B, 0x044C, 0x044D, 0x044E, 0x044F,
};

static const uint8_t VKP_DECIMAL_DIGITS[VKP_MAX_NUMBER_BYTES] = { 3, 5, 8, 10, 13, 15, 17, 20 };

static const char *const VKP_PRAGMAS[] = {
	"warn_no_old_on_apply",
	"warn_if_new_exist_on_apply",
	"warn_if_old_exist_on_undo",
	"undo",
	"old_equal_ff",
};

static const char VKP_PLACEHOLDER_CHARS[] = "XxYyZzHhNnMSL?";

typedef struct vkp_parser_t vkp_parser_t;
typedef struct vkp_group_t vkp_group_t;

struct vkp_parser_t {
	const vkp_reader_t *reader;
	uint32_t window_start;
	uint32_t window_length;
	bool is_read_failed;
	uint32_t position;
	uint32_t line;
	bool is_utf8;
	int32_t offset;
	bool is_old_equal_ff;
	bool is_undoable;
	vkp_patch_t *patch;
};

struct vkp_group_t {
	uint32_t offset;
	uint32_t size;
};

static char vkp_window[VKP_WINDOW_SIZE];

static char vkp_peek(vkp_parser_t *parser, uint32_t ahead) {
	uint32_t position = parser->position + ahead;
	if (position >= parser->reader->length || parser->is_read_failed)
		return 0;

	bool is_in_window = position >= parser->window_start && position - parser->window_start < parser->window_length;
	if (!is_in_window) {
		parser->window_start = parser->position;
		parser->window_length = MIN(parser->reader->length - parser->window_start, VKP_WINDOW_SIZE);
		if (!parser->reader->read(parser->reader->context, parser->window_start, vkp_window, parser->window_length)) {
			parser->is_read_failed = true;
			return 0;
		}
	}
	return vkp_window[position - parser->window_start];
}

static char vkp_next(vkp_parser_t *parser) {
	char character = vkp_peek(parser, 0);
	parser->position++;
	return character;
}

static bool vkp_is_end(vkp_parser_t *parser) {
	return parser->position >= parser->reader->length || parser->is_read_failed;
}

static bool vkp_fail(vkp_parser_t *parser, enum vkp_error error) {
	parser->patch->error = error;
	parser->patch->error_line = parser->line;
	return false;
}

static bool vkp_is_hex(char character) {
	return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f') ||
		(character >= 'A' && character <= 'F');
}

static uint32_t vkp_get_hex_value(char character) {
	if (character >= '0' && character <= '9')
		return character - '0';
	return (character | 0x20) - 'a' + 10;
}

static bool vkp_is_word(char character) {
	return vkp_is_hex(character) || (character >= 'g' && character <= 'z') || (character >= 'G' && character <= 'Z') ||
		character == '_';
}

static bool vkp_is_placeholder(char character) {
	return character != 0 && strchr(VKP_PLACEHOLDER_CHARS, character) != NULL;
}

static bool vkp_starts_with(vkp_parser_t *parser, const char *prefix) {
	for (uint32_t i = 0; prefix[i] != 0; i++) {
		if (vkp_peek(parser, i) != prefix[i])
			return false;
	}
	return true;
}

static bool vkp_is_line_end(vkp_parser_t *parser) {
	char character = vkp_peek(parser, 0);
	return character == 0 || character == '\n' || character == '\r';
}

static void vkp_skip_newline(vkp_parser_t *parser) {
	if (vkp_next(parser) == '\r' && vkp_peek(parser, 0) == '\n')
		parser->position++;
	parser->line++;
}

static bool vkp_is_line_comment(vkp_parser_t *parser) {
	char character = vkp_peek(parser, 0);
	bool is_pragma = vkp_starts_with(parser, "#pragma");
	return character == ';' || (character == '#' && !is_pragma) || vkp_starts_with(parser, "//");
}

static bool vkp_is_block_comment(vkp_parser_t *parser) {
	return vkp_starts_with(parser, "/*");
}

static void vkp_skip_line_comment(vkp_parser_t *parser) {
	while (!vkp_is_line_end(parser))
		parser->position++;
}

static void vkp_skip_block_comment(vkp_parser_t *parser) {
	parser->position += 2;
	while (!vkp_is_end(parser) && !vkp_starts_with(parser, "*/")) {
		if (vkp_next(parser) == '\n')
			parser->line++;
	}
	parser->position = MIN(parser->position + 2, parser->reader->length);
}

static bool vkp_is_line_escape(vkp_parser_t *parser) {
	char next = vkp_peek(parser, 1);
	return vkp_peek(parser, 0) == '\\' && (next == '\n' || (next == '\r' && vkp_peek(parser, 2) == '\n'));
}

static void vkp_skip_blank(vkp_parser_t *parser) {
	while (true) {
		char character = vkp_peek(parser, 0);
		if (character == ' ' || character == '\t') {
			parser->position++;
		} else if (vkp_is_line_escape(parser)) {
			parser->position++;
			vkp_skip_newline(parser);
		} else {
			return;
		}
	}
}

static bool vkp_is_expression_end(vkp_parser_t *parser) {
	return vkp_is_line_end(parser) || vkp_is_line_comment(parser) || vkp_is_block_comment(parser);
}

static bool vkp_finish_line(vkp_parser_t *parser) {
	vkp_skip_blank(parser);
	if (vkp_is_line_comment(parser))
		vkp_skip_line_comment(parser);
	else if (vkp_is_block_comment(parser))
		vkp_skip_block_comment(parser);
	return vkp_is_expression_end(parser) || vkp_fail(parser, VKP_ERROR_SYNTAX);
}

static bool vkp_emit(vkp_parser_t *parser, uint8_t byte) {
	if (parser->patch->data_size == VKP_MAX_DATA)
		return vkp_fail(parser, VKP_ERROR_TOO_BIG);
	parser->patch->data[parser->patch->data_size++] = byte;
	return true;
}

static bool vkp_emit_number(vkp_parser_t *parser, uint64_t value, uint32_t bytes) {
	for (uint32_t i = 0; i < bytes; i++) {
		if (!vkp_emit(parser, value >> (8 * i)))
			return false;
	}
	return true;
}

static bool vkp_parse_hex_number(vkp_parser_t *parser) {
	parser->position += 2;
	uint32_t digits = 0;
	uint32_t value = 0;
	while (vkp_is_hex(vkp_peek(parser, 0))) {
		value = (value << 4) | vkp_get_hex_value(vkp_peek(parser, 0));
		parser->position++;
		digits++;
	}
	if (vkp_is_placeholder(vkp_peek(parser, 0)))
		return vkp_fail(parser, VKP_ERROR_PLACEHOLDER);
	if (digits == 0 || digits > VKP_MAX_HEX_NUMBER_DIGITS || vkp_is_word(vkp_peek(parser, 0)))
		return vkp_fail(parser, VKP_ERROR_NUMBER);
	return vkp_emit_number(parser, value, (digits + 1) / 2);
}

static bool vkp_parse_binary_number(vkp_parser_t *parser) {
	parser->position += 2;
	uint32_t digits = 0;
	uint32_t value = 0;
	while (vkp_peek(parser, 0) == '0' || vkp_peek(parser, 0) == '1') {
		value = (value << 1) | (vkp_peek(parser, 0) - '0');
		parser->position++;
		digits++;
	}
	if (digits == 0 || digits > VKP_MAX_BINARY_DIGITS || vkp_is_word(vkp_peek(parser, 0)))
		return vkp_fail(parser, VKP_ERROR_NUMBER);
	return vkp_emit_number(parser, value, (digits + 7) / 8);
}

static bool vkp_parse_decimal_number(vkp_parser_t *parser) {
	parser->position += 2;
	char sign = vkp_peek(parser, 0);
	bool is_signed = sign == '+' || sign == '-';
	if (is_signed)
		parser->position++;

	uint32_t digits = 0;
	uint64_t value = 0;
	while (vkp_peek(parser, 0) >= '0' && vkp_peek(parser, 0) <= '9') {
		uint64_t digit = vkp_peek(parser, 0) - '0';
		if (value > (UINT64_MAX - digit) / 10)
			return vkp_fail(parser, VKP_ERROR_NUMBER);
		value = value * 10 + digit;
		parser->position++;
		digits++;
	}
	if (vkp_is_placeholder(vkp_peek(parser, 0)))
		return vkp_fail(parser, VKP_ERROR_PLACEHOLDER);
	if (digits == 0 || vkp_is_word(vkp_peek(parser, 0)))
		return vkp_fail(parser, VKP_ERROR_NUMBER);

	for (uint32_t bytes = 1; bytes <= VKP_MAX_NUMBER_BYTES; bytes++) {
		uint32_t width = VKP_DECIMAL_DIGITS[bytes - 1];
		if (digits > width)
			continue;
		if (digits < width && width > VKP_DECIMAL_DIGITS[0])
			return vkp_fail(parser, VKP_ERROR_NUMBER);

		uint32_t bits = 8 * bytes;
		uint64_t limit = bits == 64 ? UINT64_MAX : (1ULL << (is_signed ? bits - 1 : bits)) - 1;
		if (is_signed && bits == 64)
			limit = INT64_MAX;
		if (value > limit)
			return vkp_fail(parser, VKP_ERROR_NUMBER);
		uint64_t encoded = sign == '-' ? (uint64_t) -(int64_t) value : value;
		return vkp_emit_number(parser, encoded, bytes);
	}
	return vkp_fail(parser, VKP_ERROR_NUMBER);
}

static bool vkp_parse_hex_data(vkp_parser_t *parser) {
	uint32_t digits = 0;
	uint32_t byte = 0;
	while (vkp_is_hex(vkp_peek(parser, 0))) {
		byte = (byte << 4) | vkp_get_hex_value(vkp_next(parser));
		digits++;
		if (digits % 2 == 0 && !vkp_emit(parser, byte & 0xFF))
			return false;
	}
	if (vkp_is_placeholder(vkp_peek(parser, 0)))
		return vkp_fail(parser, VKP_ERROR_PLACEHOLDER);
	if (vkp_is_word(vkp_peek(parser, 0)))
		return vkp_fail(parser, VKP_ERROR_SYNTAX);
	return digits % 2 == 0 || vkp_fail(parser, VKP_ERROR_ODD_HEX);
}

static uint32_t vkp_read_char(vkp_parser_t *parser) {
	uint8_t first = vkp_next(parser);
	if (first < 0x80)
		return first;
	if (!parser->is_utf8)
		return VKP_CP1251_HIGH[first - 0x80];

	uint32_t continuation = first >= 0xF0 ? 3 : (first >= 0xE0 ? 2 : 1);
	uint32_t code = first & (0x3F >> continuation);
	for (uint32_t i = 0; i < continuation; i++)
		code = (code << 6) | (vkp_next(parser) & 0x3F);
	return code;
}

static bool vkp_emit_char(vkp_parser_t *parser, uint32_t code, bool is_unicode) {
	if (is_unicode) {
		if (code > 0xFFFF)
			return vkp_fail(parser, VKP_ERROR_STRING);
		return vkp_emit(parser, code) && vkp_emit(parser, code >> 8);
	}
	if (code < 0x80)
		return vkp_emit(parser, code);
	for (uint32_t i = 0; i < ARRAY_SIZE(VKP_CP1251_HIGH); i++) {
		if (VKP_CP1251_HIGH[i] == code && code != 0)
			return vkp_emit(parser, 0x80 + i);
	}
	return vkp_fail(parser, VKP_ERROR_STRING);
}

static bool vkp_parse_hex_escape(vkp_parser_t *parser, uint32_t digits, uint32_t *value) {
	*value = 0;
	for (uint32_t i = 0; i < digits; i++) {
		char character = vkp_peek(parser, 0);
		if (!vkp_is_hex(character))
			return vkp_fail(parser, VKP_ERROR_STRING);
		*value = (*value << 4) | vkp_get_hex_value(character);
		parser->position++;
	}
	return true;
}

static char vkp_get_simple_escape(char character) {
	static const char ESCAPES[][2] = {
		{ 'a', '\a' }, { 'b', '\b' }, { 't', '\t' }, { 'r', '\r' }, { 'n', '\n' }, { 'v', '\v' }, { 'f', '\f' },
		{ 'e', 0x1B }, { '\\', '\\' }, { '/', '/' }, { '*', '*' }, { '"', '"' }, { '\'', '\'' }, { '`', '`' },
		{ ' ', ' ' },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(ESCAPES); i++) {
		if (ESCAPES[i][0] == character)
			return ESCAPES[i][1];
	}
	return 0;
}

static bool vkp_parse_escape(vkp_parser_t *parser, bool is_unicode) {
	char character = vkp_peek(parser, 0);
	uint32_t value;

	if (character == '\r' || character == '\n') {
		vkp_skip_newline(parser);
		return true;
	}
	parser->position++;
	if (character == 'x') {
		if (!vkp_parse_hex_escape(parser, 2, &value))
			return false;
		if (!is_unicode && value > VKP_MAX_ASCII_ESCAPE)
			return vkp_fail(parser, VKP_ERROR_STRING);
		return is_unicode ? vkp_emit(parser, value) && vkp_emit(parser, 0) : vkp_emit(parser, value);
	}
	if (character == 'u') {
		if (!is_unicode || !vkp_parse_hex_escape(parser, 4, &value))
			return vkp_fail(parser, VKP_ERROR_STRING);
		return vkp_emit(parser, value) && vkp_emit(parser, value >> 8);
	}
	if (character >= '0' && character <= '7') {
		value = character - '0';
		for (uint32_t i = 1; i < 3 && vkp_peek(parser, 0) >= '0' && vkp_peek(parser, 0) <= '7'; i++)
			value = (value << 3) | (vkp_next(parser) - '0');
		if (value > 0xFF)
			return vkp_fail(parser, VKP_ERROR_STRING);
		return is_unicode ? vkp_emit(parser, value) && vkp_emit(parser, 0) : vkp_emit(parser, value);
	}

	char escaped = vkp_get_simple_escape(character);
	if (escaped == 0)
		return vkp_fail(parser, VKP_ERROR_STRING);
	return vkp_emit_char(parser, (uint8_t) escaped, is_unicode);
}

static bool vkp_parse_string(vkp_parser_t *parser) {
	char quote = vkp_next(parser);
	bool is_unicode = quote == '\'';

	while (true) {
		char character = vkp_peek(parser, 0);
		if (vkp_is_end(parser))
			return vkp_fail(parser, VKP_ERROR_STRING);
		if (character == quote) {
			parser->position++;
			return true;
		}
		bool is_comment_mark = vkp_starts_with(parser, "/*") || vkp_starts_with(parser, "*/") ||
			vkp_starts_with(parser, "//");
		if (is_comment_mark)
			return vkp_fail(parser, VKP_ERROR_STRING);

		bool is_done;
		if (character == '\\') {
			parser->position++;
			is_done = vkp_parse_escape(parser, is_unicode);
		} else {
			if (character == '\n')
				parser->line++;
			is_done = vkp_emit_char(parser, vkp_read_char(parser), is_unicode);
		}
		if (!is_done)
			return false;
	}
}

static bool vkp_parse_token(vkp_parser_t *parser) {
	char character = vkp_peek(parser, 0);
	char next = vkp_peek(parser, 1);

	if (character == '"' || character == '\'')
		return vkp_parse_string(parser);
	if (character == '0' && (next == 'x' || next == 'X'))
		return vkp_parse_hex_number(parser);
	if (character == '0' && (next == 'n' || next == 'N') && (vkp_peek(parser, 2) == '0' || vkp_peek(parser, 2) == '1'))
		return vkp_parse_binary_number(parser);
	if (character == '0' && (next == 'i' || next == 'I'))
		return vkp_parse_decimal_number(parser);
	if (vkp_is_hex(character))
		return vkp_parse_hex_data(parser);
	if (vkp_is_placeholder(character))
		return vkp_fail(parser, VKP_ERROR_PLACEHOLDER);
	return vkp_fail(parser, VKP_ERROR_SYNTAX);
}

static bool vkp_parse_group(vkp_parser_t *parser, vkp_group_t *group) {
	group->offset = parser->patch->data_size;
	while (true) {
		if (vkp_is_line_escape(parser)) {
			parser->position++;
			vkp_skip_newline(parser);
		} else if (vkp_peek(parser, 0) == ',') {
			parser->position++;
		} else if (vkp_peek(parser, 0) == ' ' || vkp_peek(parser, 0) == '\t' || vkp_is_expression_end(parser)) {
			break;
		} else if (!vkp_parse_token(parser)) {
			return false;
		}
	}
	group->size = parser->patch->data_size - group->offset;
	return true;
}

static bool vkp_parse_hex_value(vkp_parser_t *parser, uint32_t *value) {
	if (vkp_peek(parser, 0) == '0' && (vkp_peek(parser, 1) == 'x' || vkp_peek(parser, 1) == 'X'))
		parser->position += 2;

	uint32_t digits = 0;
	*value = 0;
	while (vkp_is_hex(vkp_peek(parser, 0))) {
		if ((*value >> 28) != 0)
			return vkp_fail(parser, VKP_ERROR_NUMBER);
		*value = (*value << 4) | vkp_get_hex_value(vkp_peek(parser, 0));
		parser->position++;
		digits++;
	}
	return digits != 0 || vkp_fail(parser, VKP_ERROR_SYNTAX);
}

static bool vkp_add_write(vkp_parser_t *parser, uint32_t address, const vkp_group_t *groups, uint32_t count) {
	vkp_patch_t *patch = parser->patch;
	if (patch->count == VKP_MAX_WRITES)
		return vkp_fail(parser, VKP_ERROR_TOO_BIG);

	const vkp_group_t *new_data = &groups[count - 1];
	vkp_write_t *write = &patch->writes[patch->count];
	*write = (vkp_write_t) {
		.address = address + parser->offset,
		.size = new_data->size,
		.new_offset = new_data->offset,
		.line = parser->line,
		.has_old = count == 2,
		.is_undoable = parser->is_undoable,
	};
	if (write->has_old) {
		if (groups[0].size < new_data->size)
			return vkp_fail(parser, VKP_ERROR_OLD_SHORTER);
		write->old_offset = groups[0].offset;
	} else if (parser->is_old_equal_ff) {
		write->old_offset = patch->data_size;
		write->has_old = true;
		for (uint32_t i = 0; i < new_data->size; i++) {
			if (!vkp_emit(parser, 0xFF))
				return false;
		}
	}
	patch->count++;
	return true;
}

static bool vkp_parse_record(vkp_parser_t *parser) {
	uint32_t address;
	if (!vkp_parse_hex_value(parser, &address))
		return false;
	if (vkp_peek(parser, 0) != ':')
		return vkp_fail(parser, VKP_ERROR_SYNTAX);
	parser->position++;

	vkp_group_t groups[2];
	uint32_t count = 0;
	while (count < ARRAY_SIZE(groups)) {
		vkp_skip_blank(parser);
		if (vkp_is_expression_end(parser))
			break;
		if (!vkp_parse_group(parser, &groups[count]))
			return false;
		count++;
	}
	if (count == 0 || groups[count - 1].size == 0)
		return vkp_fail(parser, VKP_ERROR_EMPTY);
	return vkp_finish_line(parser) && vkp_add_write(parser, address, groups, count);
}

static bool vkp_parse_offset(vkp_parser_t *parser) {
	bool is_negative = vkp_next(parser) == '-';
	uint32_t value;
	if (!vkp_parse_hex_value(parser, &value))
		return false;
	parser->offset = is_negative ? -(int32_t) value : (int32_t) value;
	return vkp_finish_line(parser);
}

static bool vkp_read_word(vkp_parser_t *parser, char *word, uint32_t size) {
	vkp_skip_blank(parser);
	uint32_t length = 0;
	while (vkp_is_word(vkp_peek(parser, 0)) && length + 1 < size)
		word[length++] = vkp_next(parser);
	word[length] = 0;
	return length != 0;
}

static bool vkp_parse_pragma(vkp_parser_t *parser) {
	char action[16];
	char name[32];
	parser->position += strlen("#pragma");
	if (!vkp_read_word(parser, action, sizeof(action)) || !vkp_read_word(parser, name, sizeof(name)))
		return vkp_fail(parser, VKP_ERROR_PRAGMA);

	bool is_enabled = strcmp(action, "enable") == 0;
	if (!is_enabled && strcmp(action, "disable") != 0)
		return vkp_fail(parser, VKP_ERROR_PRAGMA);

	bool is_known = false;
	for (uint32_t i = 0; i < ARRAY_SIZE(VKP_PRAGMAS); i++)
		is_known |= strcmp(name, VKP_PRAGMAS[i]) == 0;
	if (!is_known)
		return vkp_fail(parser, VKP_ERROR_PRAGMA);

	if (strcmp(name, "undo") == 0)
		parser->is_undoable = is_enabled;
	if (strcmp(name, "old_equal_ff") == 0)
		parser->is_old_equal_ff = is_enabled;
	return vkp_finish_line(parser);
}

static uint32_t vkp_get_utf8_continuation(uint8_t first, bool *is_valid) {
	*is_valid = true;
	if (first < 0x80)
		return 0;
	if (first >= 0xC2 && first < 0xE0)
		return 1;
	if (first >= 0xE0 && first < 0xF0)
		return 2;
	if (first >= 0xF0 && first < 0xF5)
		return 3;
	*is_valid = false;
	return 0;
}

static bool vkp_check_utf8(const vkp_reader_t *reader, bool *is_utf8) {
	uint32_t pending = 0;
	*is_utf8 = true;
	for (uint32_t offset = 0; offset < reader->length && *is_utf8; offset += VKP_WINDOW_SIZE) {
		uint32_t size = MIN(reader->length - offset, VKP_WINDOW_SIZE);
		if (!reader->read(reader->context, offset, vkp_window, size))
			return false;
		for (uint32_t i = 0; i < size && *is_utf8; i++) {
			uint8_t byte = vkp_window[i];
			if (pending != 0) {
				*is_utf8 = (byte & 0xC0) == 0x80;
				pending--;
			} else {
				pending = vkp_get_utf8_continuation(byte, is_utf8);
			}
		}
	}
	*is_utf8 &= pending == 0;
	return true;
}

static bool vkp_parse_line(vkp_parser_t *parser) {
	char character = vkp_peek(parser, 0);
	bool is_offset = (character == '+' || character == '-') && vkp_is_hex(vkp_peek(parser, 1));
	bool is_prefixed_offset = (character == '+' || character == '-') && vkp_peek(parser, 1) == '0' &&
		(vkp_peek(parser, 2) == 'x' || vkp_peek(parser, 2) == 'X');

	if (vkp_starts_with(parser, "#pragma"))
		return vkp_parse_pragma(parser);
	if (vkp_is_line_comment(parser)) {
		vkp_skip_line_comment(parser);
		return true;
	}
	if (vkp_is_block_comment(parser)) {
		vkp_skip_block_comment(parser);
		return true;
	}
	if (is_offset || is_prefixed_offset)
		return vkp_parse_offset(parser);
	if (vkp_is_hex(character))
		return vkp_parse_record(parser);
	return vkp_fail(parser, VKP_ERROR_SYNTAX);
}

bool vkp_parse(const vkp_reader_t *reader, vkp_patch_t *patch) {
	vkp_parser_t parser = {
		.reader = reader,
		.line = 1,
		.is_undoable = true,
		.patch = patch,
	};
	patch->count = 0;
	patch->data_size = 0;
	patch->error = VKP_ERROR_NONE;
	patch->error_line = 0;
	if (!vkp_check_utf8(reader, &parser.is_utf8))
		return vkp_fail(&parser, VKP_ERROR_READ);
	if (parser.is_utf8 && vkp_starts_with(&parser, VKP_UTF8_BOM))
		parser.position = strlen(VKP_UTF8_BOM);

	while (!vkp_is_end(&parser)) {
		vkp_skip_blank(&parser);
		if (vkp_is_line_end(&parser)) {
			if (!vkp_is_end(&parser))
				vkp_skip_newline(&parser);
			continue;
		}
		if (!vkp_parse_line(&parser))
			break;
	}
	if (parser.is_read_failed)
		return vkp_fail(&parser, VKP_ERROR_READ);
	if (patch->error != VKP_ERROR_NONE)
		return false;
	return patch->count != 0 || vkp_fail(&parser, VKP_ERROR_EMPTY);
}

const char *vkp_get_error_name(enum vkp_error error) {
	switch (error) {
		case VKP_ERROR_NONE:
			return "no error";
		case VKP_ERROR_SYNTAX:
			return "syntax error";
		case VKP_ERROR_NUMBER:
			return "bad number";
		case VKP_ERROR_STRING:
			return "bad string";
		case VKP_ERROR_PLACEHOLDER:
			return "placeholder instead of data";
		case VKP_ERROR_ODD_HEX:
			return "odd number of hex digits";
		case VKP_ERROR_OLD_SHORTER:
			return "old data is shorter than new";
		case VKP_ERROR_PRAGMA:
			return "unknown pragma";
		case VKP_ERROR_TOO_BIG:
			return "patch is too big";
		case VKP_ERROR_EMPTY:
			return "no patch data";
		case VKP_ERROR_READ:
			return "cannot read the file";
	}
	return "unknown error";
}
