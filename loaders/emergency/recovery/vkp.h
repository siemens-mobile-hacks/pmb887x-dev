#pragma once

#include <stdbool.h>
#include <stdint.h>

#define VKP_MAX_WRITES		98304
#define VKP_MAX_DATA		(2560 * 1024)

enum vkp_error {
	VKP_ERROR_NONE,
	VKP_ERROR_SYNTAX,
	VKP_ERROR_NUMBER,
	VKP_ERROR_STRING,
	VKP_ERROR_PLACEHOLDER,
	VKP_ERROR_ODD_HEX,
	VKP_ERROR_OLD_SHORTER,
	VKP_ERROR_PRAGMA,
	VKP_ERROR_TOO_BIG,
	VKP_ERROR_EMPTY,
	VKP_ERROR_READ,
};

typedef struct vkp_reader_t vkp_reader_t;
typedef struct vkp_write_t vkp_write_t;
typedef struct vkp_patch_t vkp_patch_t;

struct vkp_reader_t {
	bool (*read)(void *context, uint32_t offset, void *buffer, uint32_t size);
	void *context;
	uint32_t length;
};

struct vkp_write_t {
	uint32_t address;
	uint32_t size;
	uint32_t old_offset;
	uint32_t new_offset;
	uint32_t line;
	bool has_old;
	bool is_undoable;
};

struct vkp_patch_t {
	vkp_write_t writes[VKP_MAX_WRITES];
	uint32_t count;
	uint8_t data[VKP_MAX_DATA];
	uint32_t data_size;
	enum vkp_error error;
	uint32_t error_line;
};

bool vkp_parse(const vkp_reader_t *reader, vkp_patch_t *patch);
const char *vkp_get_error_name(enum vkp_error error);
