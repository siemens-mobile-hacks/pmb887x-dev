#include <pmb887x.h>

#include "ati/image-path/reference.h"

#define PLANES 3U
#define WORD 4U

enum channel_direction {
	CHANNEL_READ,
	CHANNEL_WRITE,
};

enum layout {
	LAYOUT_PACKED,
	LAYOUT_SEMI_PLANAR,
	LAYOUT_PLANAR,
};

struct plane_block {
	uint32_t pointer;
	uint32_t width;
	uint32_t lines;
	uint32_t pitch;
};

struct channel_walk {
	const struct ati_image_channel *channel;
	enum channel_direction direction;
	enum layout layout;
	uint32_t block;
	uint32_t plane;
	uint32_t line;
	uint32_t column;
};

static enum layout get_layout(const struct ati_image_channel *channel) {
	switch (channel->config & W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES) {
		case W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_PACKED:
			return LAYOUT_PACKED;
		case W218X_RTDMA_VP_WR_BUF_NUM_OF_PLANES_SEMI_PLANAR:
			return LAYOUT_SEMI_PLANAR;
	}
	return LAYOUT_PLANAR;
}

/* Channel 2 looks only at the low bit of the format. */
static uint32_t get_format(const struct channel_walk *walk) {
	uint32_t format = walk->channel->config & W218X_RTDMA_VP_WR_BUF_BUF_FORMAT;
	return walk->direction == CHANNEL_READ ? format & W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420 : format;
}

static struct plane_block get_plane_block(const struct channel_walk *walk) {
	const struct ati_image_channel *channel = walk->channel;
	const uint32_t pointers[PLANES] = { channel->y, channel->u, channel->v };
	struct plane_block block = {
		.pointer = pointers[walk->plane] & ~(WORD - 1),
		.width = channel->block_width,
		.lines = channel->block_lines,
		.pitch = channel->pitch,
	};

	if (walk->layout == LAYOUT_PACKED) {
		block.width *= 2;
	} else if (walk->plane > 0) {
		if (get_format(walk) == W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV420)
			block.lines /= 2;
		if (walk->layout == LAYOUT_PLANAR) {
			block.width /= 2;
			block.pitch /= 2;
		}
	}
	return block;
}

/* A mirrored word keeps RGB16 pixels, the chroma bytes of packed 4:2:2 and the UV pairs of a semi-planar output. */
static uint32_t get_mirrored_byte(const struct channel_walk *walk, uint32_t byte) {
	uint32_t format = get_format(walk);
	if (format == W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_RGB16)
		return byte ^ 2;
	if (format == W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_RGB8)
		return byte ^ 3;
	if (walk->layout == LAYOUT_PACKED && format == W218X_RTDMA_VP_WR_BUF_BUF_FORMAT_YUV422)
		return (byte & 1) != 0 ? byte ^ 2 : byte;
	if (walk->layout == LAYOUT_SEMI_PLANAR && walk->plane == 1 && walk->direction == CHANNEL_WRITE)
		return byte ^ 2;
	return byte ^ 3;
}

static uint32_t get_address(const struct channel_walk *walk, const struct plane_block *block) {
	uint32_t config = walk->channel->config;
	if (walk->direction == CHANNEL_READ)
		config &= W218X_RTDMA_VP_RD_BUF_MIRROR | W218X_RTDMA_VP_RD_BUF_FLIP_VERTICAL;
	bool is_rotated = (config & W218X_RTDMA_VP_WR_BUF_FLIP_ROTATE_180) != 0;
	bool is_column_order = (config & W218X_RTDMA_VP_WR_BUF_FLIP_MIRROR_COLUMNS) != 0;
	bool is_mirrored = (config & W218X_RTDMA_VP_WR_BUF_MIRROR) != 0;
	bool is_bottom_up = is_rotated != ((config & W218X_RTDMA_VP_WR_BUF_FLIP_VERTICAL) != 0);
	bool is_right_to_left = is_rotated != (is_column_order != is_mirrored);
	uint32_t blocks_per_line = walk->channel->width / walk->channel->block_width;
	uint32_t blocks_per_column = walk->channel->lines / walk->channel->block_lines;
	uint32_t block_x = is_column_order ? walk->block / blocks_per_column : walk->block % blocks_per_line;
	uint32_t block_y = is_column_order ? walk->block % blocks_per_column : walk->block / blocks_per_line;
	uint32_t x = block_x * block->width + walk->column;
	uint32_t y = block_y * block->lines + walk->line;
	uint32_t line = is_bottom_up ? block->pointer - y * block->pitch : block->pointer + y * block->pitch;

	if (!is_right_to_left)
		return line + x;
	return line - (x & ~(WORD - 1)) + get_mirrored_byte(walk, x % WORD);
}

static uint32_t walk_next_address(struct channel_walk *walk) {
	static const uint32_t PLANE_COUNT[] = { [LAYOUT_PACKED] = 1, [LAYOUT_SEMI_PLANAR] = 2, [LAYOUT_PLANAR] = 3 };
	struct plane_block block = get_plane_block(walk);
	uint32_t address = get_address(walk, &block);

	walk->column++;
	if (walk->column < block.width)
		return address;
	walk->column = 0;
	walk->line++;
	if (walk->line < block.lines)
		return address;
	walk->line = 0;
	walk->plane++;
	if (walk->plane < PLANE_COUNT[walk->layout])
		return address;
	walk->plane = 0;
	walk->block++;
	return address;
}

static struct channel_walk walk_start(const struct ati_image_channel *channel, enum channel_direction direction) {
	return (struct channel_walk) {
		.channel = channel,
		.direction = direction,
		.layout = get_layout(channel),
	};
}

static void read_stream(
	struct channel_walk *walk,
	const struct reference_memory *memory,
	uint8_t *data,
	uint32_t size
) {
	for (uint32_t i = 0; i < size; i++)
		data[i] = memory->bytes[walk_next_address(walk) - memory->base];
}

static void write_stream(struct channel_walk *walk, struct reference_memory *memory, uint8_t value) {
	uint32_t offset = walk_next_address(walk) - memory->base;
	if (offset < memory->size)
		memory->bytes[offset] = value;
}

/* 4:2:2 lines are averaged in pairs and round down. */
static void read_chroma(
	struct channel_walk *walk,
	const struct reference_memory *memory,
	bool is_yuv422,
	uint8_t chroma[2][REFERENCE_MCU_CHROMA]
) {
	for (uint32_t component = 0; component < 2; component++) {
		if (!is_yuv422) {
			read_stream(walk, memory, chroma[component], REFERENCE_MCU_CHROMA);
			continue;
		}
		uint8_t lines[2 * REFERENCE_MCU_CHROMA];
		read_stream(walk, memory, lines, sizeof(lines));
		for (uint32_t i = 0; i < REFERENCE_MCU_CHROMA; i++) {
			uint32_t top = (i / 8) * 16 + i % 8;
			chroma[component][i] = (lines[top] + lines[top + 8]) / 2;
		}
	}
}

void reference_copy(
	const struct ati_image_path *path,
	const struct reference_memory *source,
	struct reference_memory *output
) {
	struct channel_walk in = walk_start(&path->source, CHANNEL_READ);
	struct channel_walk out = walk_start(&path->output, CHANNEL_WRITE);
	bool is_yuv422 = (path->control & W218X_JM_CONTROL_JM_CTL_INPUT_FMT) == W218X_JM_CONTROL_JM_CTL_INPUT_FMT_YUV422;
	bool is_interleaved = (path->output_options & W218X_JM_OUTPUT_CNTL_NV12) != 0;
	uint32_t mcus = (path->width / ATI_IMAGE_BLOCK) * (path->lines / ATI_IMAGE_BLOCK);

	for (uint32_t mcu = 0; mcu < mcus; mcu++) {
		uint8_t luma[REFERENCE_MCU_LUMA];
		uint8_t chroma[2][REFERENCE_MCU_CHROMA];
		read_stream(&in, source, luma, sizeof(luma));
		read_chroma(&in, source, is_yuv422, chroma);
		for (uint32_t i = 0; i < sizeof(luma); i++)
			write_stream(&out, output, luma[i]);
		for (uint32_t i = 0; i < 2 * REFERENCE_MCU_CHROMA; i++) {
			uint8_t planar = chroma[i / REFERENCE_MCU_CHROMA][i % REFERENCE_MCU_CHROMA];
			write_stream(&out, output, is_interleaved ? chroma[i % 2][i / 2] : planar);
		}
	}
}
