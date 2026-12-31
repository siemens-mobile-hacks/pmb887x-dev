#include <pmb887x.h>
#include <stddef.h>
#include <stdlib.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "ati/dsp/monitor.h"
#include "ati/media/audio-kernel.h"
#include "ati/media/audio-streams.inc"
#include "test.h"

#define TASK_STATE_OFFSET 0x40U
#define MEMORY_START (ATI_SDRAM_BASE + 0x50000U)
#define MEMORY_ALIGN 0x1000U
#define STREAM_RING_GAP 4U
/* Measured on a C81: the kernel clears BLOCK_LAST when a frame takes only a part of the block. */
#define LAST_BLOCK_BYTES 4U
#define DECODED_RING_BYTES 0x2800U
#define OUTPUT_RING_BYTES 0x4000U
#define RENDER_SCRATCH_BYTES 0x40U
#define RENDER_WORK_BYTES 32000U
#define RING_BLOCKS 64U
#define BITS_PER_SAMPLE 16U
#define VOLUME_MAX 100U
#define PROGRESS_TIMEOUT_US 200000U
#define CORE_MHZ 41U
#define PLL2_START_US 1000U
#define MAX_DIFFERENCE 1
#define MAX_SAMPLES 13824U

enum task_slot {
	TASK_RENDER,
	TASK_DECODER,
};

enum module_id {
	MODULE_AAC = 4,
	MODULE_MP3 = 6,
	MODULE_HOST_RENDER = 17,
};

enum stream_state {
	STREAM_STATE_STOPPED = 2,
	STREAM_STATE_RUNNING = 4,
};

enum block_flag {
	BLOCK_DATA = 1U << 1,
	BLOCK_START = 1U << 26,
	BLOCK_TIMED = 1U << 27,
	BLOCK_LAST = 1U << 31,
};

struct ring_block {
	uint32_t flags;
	uint32_t time;
	uint32_t position;
	uint32_t bytes;
};

struct ring {
	uint32_t data;
	uint32_t size;
	uint32_t read;
	uint32_t write;
	struct ring_block blocks[RING_BLOCKS];
	uint32_t read_index;
	uint32_t write_index;
	uint32_t count;
	uint32_t reserved[9];
};
_Static_assert(offsetof(struct ring, read_index) == 0x410 && sizeof(struct ring) == 0x440, "ring layout");

struct decoder_state {
	uint32_t stream_ring;
	uint32_t output_ring;
	uint32_t request;
	uint32_t state;
	uint32_t status;
	uint32_t options;
	uint32_t reserved0;
	uint32_t is_first;
	uint32_t reserved1[2];
	uint32_t volume_left;
	uint32_t volume_right;
	uint32_t sample_rate;
	uint32_t reserved2[3];
	uint32_t unknown40;
	uint32_t unknown44;
	uint32_t low_level;
	uint32_t render;
	uint32_t work;
};
_Static_assert(offsetof(struct decoder_state, volume_left) == 0x28 && offsetof(struct decoder_state, work) == 0x50,
	"decoder layout");

struct render_input {
	uint32_t decoder;
	uint32_t ring;
	uint32_t control;
	uint32_t reserved[4];
	uint32_t unknown1c;
};

struct render_state {
	uint32_t reserved0;
	uint32_t output_ring;
	uint32_t reserved1;
	uint32_t options;
	uint32_t flags;
	uint32_t request;
	uint32_t state;
	uint32_t status;
	uint32_t reserved2[6];
	uint32_t sample_rate;
	uint32_t channels;
	uint32_t reserved3;
	uint32_t unknown44;
	uint32_t bits;
	uint32_t volume_left;
	uint32_t volume_right;
	uint32_t unknown54;
	uint32_t unknown58;
	struct render_input inputs[3];
	uint32_t scratch;
	uint32_t reserved4;
	uint32_t work;
};
_Static_assert(offsetof(struct render_state, inputs) == 0x5C && offsetof(struct render_state, work) == 0xC4,
	"render layout");

struct image {
	const volatile uint32_t *words;
	uint32_t bytes;
};

struct codec {
	const char *name;
	enum module_id module;
	struct image module_image;
	struct image library_image;
	uint32_t work_bytes;
	uint32_t stream_ring_bytes;
	uint32_t input_unknown1c;
	const uint8_t *stream;
	uint32_t stream_bytes;
	const uint16_t *samples;
	uint32_t samples_count;
};

static const struct image RENDER_IMAGE = { ATI_BOARD_HOST_RENDER_MODULE, 0x500 };
static const struct codec CODECS[] = {
	{
		"MP3", MODULE_MP3, { ATI_BOARD_MP3_MODULE, 0x4C0 }, { ATI_BOARD_MP3_LIBRARY, 0x9700 }, 0x5880, 0x840, 1,
		MP3_STREAM, sizeof(MP3_STREAM), MP3_SAMPLES, ARRAY_SIZE(MP3_SAMPLES),
	},
	{
		"AAC", MODULE_AAC, { ATI_BOARD_AAC_MODULE, 0x500 }, { ATI_BOARD_AAC_LIBRARY, 0x1A200 }, 0x18E40, 0x640, 0,
		AAC_STREAM, sizeof(AAC_STREAM), AAC_SAMPLES, ARRAY_SIZE(AAC_SAMPLES),
	},
};

static uint32_t memory_next;
static uint16_t decoded[MAX_SAMPLES];

static uint32_t memory_allocate(uint32_t bytes) {
	uint32_t address = memory_next;
	memory_next += (bytes + MEMORY_ALIGN - 1) & ~(MEMORY_ALIGN - 1);
	return address;
}

/* The render module reads its buffers before it writes them. */
static uint32_t memory_allocate_cleared(uint32_t bytes) {
	uint32_t address = memory_allocate(bytes);
	for (uint32_t offset = 0; offset < bytes; offset += 4)
		ati_write32(address + offset, 0);
	return address;
}

static uint32_t image_copy(const struct image *image) {
	uint32_t address = memory_allocate(image->bytes);
	for (uint32_t i = 0; i < image->bytes / 4; i++) {
		ati_write32(address + i * 4, image->words[i]);
		test_watchdog_serve();
	}
	return address;
}

static uint32_t ring_create(uint32_t data_base, uint32_t bytes) {
	uint32_t ring = memory_allocate_cleared(sizeof(struct ring));
	ati_write32(ring + offsetof(struct ring, data), data_base + memory_allocate(bytes));
	ati_write32(ring + offsetof(struct ring, size), bytes);
	ati_write32(ring + offsetof(struct ring, count), RING_BLOCKS);
	return ring;
}

static uint32_t task_create(
	enum task_slot slot,
	enum module_id module,
	const struct image *image,
	uint32_t state_bytes
) {
	uint32_t context = memory_allocate_cleared(TASK_STATE_OFFSET + state_bytes);
	uint32_t state = context + TASK_STATE_OFFSET;
	ati_write32(context, DSP_NCW2_BASE + state);
	ati_write32(context + 4, slot);
	ati_write32(AUDIO_KERNEL_CONTEXTS + slot * 12, DSP_NCW2_BASE + context);
	ati_write32(AUDIO_KERNEL_CONTEXTS + slot * 12 + 4, TASK_STATE_OFFSET + state_bytes);
	ati_write32(AUDIO_KERNEL_CONTEXTS + slot * 12 + 8, module);
	ati_write32(AUDIO_KERNEL_MODULES + slot * 8, image->bytes);
	ati_write32(AUDIO_KERNEL_MODULES + slot * 8 + 4, image_copy(image));
	return state;
}

static uint32_t render_create(uint32_t output_ring) {
	uint32_t scratch = DSP_CW4_BASE + memory_allocate_cleared(RENDER_SCRATCH_BYTES);
	uint32_t work = DSP_CW4_BASE + memory_allocate_cleared(RENDER_WORK_BYTES);
	uint32_t state = task_create(TASK_RENDER, MODULE_HOST_RENDER, &RENDER_IMAGE, 0x100);
	ati_write32(state + offsetof(struct render_state, output_ring), DSP_NCW2_BASE + output_ring);
	ati_write32(state + offsetof(struct render_state, options), 0x82003000);
	ati_write32(state + offsetof(struct render_state, request), STREAM_STATE_STOPPED);
	ati_write32(state + offsetof(struct render_state, state), STREAM_STATE_STOPPED);
	ati_write32(state + offsetof(struct render_state, sample_rate), STREAM_SAMPLE_RATE);
	ati_write32(state + offsetof(struct render_state, channels), 1);
	ati_write32(state + offsetof(struct render_state, unknown44), 2);
	ati_write32(state + offsetof(struct render_state, bits), BITS_PER_SAMPLE);
	ati_write32(state + offsetof(struct render_state, volume_left), VOLUME_MAX);
	ati_write32(state + offsetof(struct render_state, volume_right), VOLUME_MAX);
	ati_write32(state + offsetof(struct render_state, unknown58), 1);
	ati_write32(state + offsetof(struct render_state, scratch), scratch);
	ati_write32(state + offsetof(struct render_state, work), work);
	return state;
}

static uint32_t decoder_create(const struct codec *codec, uint32_t stream_ring, uint32_t render) {
	uint32_t state = task_create(TASK_DECODER, codec->module, &codec->module_image, 0x80);
	ati_write32(AUDIO_KERNEL_LIBRARIES, image_copy(&codec->library_image));
	ati_write32(AUDIO_KERNEL_LIBRARIES + 4, codec->library_image.bytes);
	ati_write32(AUDIO_KERNEL_LIBRARIES + 8, codec->module);

	uint32_t decoded_ring = DSP_CW4_BASE + ring_create(DSP_CW4_BASE, DECODED_RING_BYTES);
	ati_write32(state + offsetof(struct decoder_state, stream_ring), DSP_NCW2_BASE + stream_ring);
	ati_write32(state + offsetof(struct decoder_state, output_ring), decoded_ring);
	ati_write32(state + offsetof(struct decoder_state, request), STREAM_STATE_STOPPED);
	ati_write32(state + offsetof(struct decoder_state, state), STREAM_STATE_STOPPED);
	ati_write32(state + offsetof(struct decoder_state, status), 4);
	ati_write32(state + offsetof(struct decoder_state, options), 0x3000);
	ati_write32(state + offsetof(struct decoder_state, is_first), 1);
	ati_write32(state + offsetof(struct decoder_state, volume_left), VOLUME_MAX);
	ati_write32(state + offsetof(struct decoder_state, volume_right), VOLUME_MAX);
	ati_write32(state + offsetof(struct decoder_state, sample_rate), STREAM_SAMPLE_RATE);
	ati_write32(state + offsetof(struct decoder_state, unknown40), 2);
	ati_write32(state + offsetof(struct decoder_state, unknown44), 16);
	ati_write32(state + offsetof(struct decoder_state, low_level), codec->stream_ring_bytes / 2);
	ati_write32(state + offsetof(struct decoder_state, render), DSP_NCW2_BASE + render);
	ati_write32(state + offsetof(struct decoder_state, work), DSP_CW4_BASE + memory_allocate(codec->work_bytes));

	uint32_t input = render + offsetof(struct render_state, inputs);
	ati_write32(input + offsetof(struct render_input, decoder), DSP_NCW2_BASE + state);
	ati_write32(input + offsetof(struct render_input, ring), decoded_ring);
	ati_write32(input + offsetof(struct render_input, control), 0x80000001);
	ati_write32(input + offsetof(struct render_input, unknown1c), codec->input_unknown1c);
	return state;
}

static uint32_t stream_feed(const struct codec *codec, uint32_t ring, uint32_t data, uint32_t fed) {
	uint32_t write = ati_read(ring + offsetof(struct ring, write));
	uint32_t ring_bytes = codec->stream_ring_bytes;
	uint32_t used = (write + ring_bytes - ati_read(ring + offsetof(struct ring, read))) % ring_bytes;
	uint32_t free_bytes = (ring_bytes - used - STREAM_RING_GAP) & ~3U;
	uint32_t left = codec->stream_bytes - fed;
	uint32_t block_bytes = left > LAST_BLOCK_BYTES ? (left - LAST_BLOCK_BYTES + 3) & ~3U : left;
	uint32_t bytes = MIN(block_bytes, free_bytes);
	if (bytes == 0)
		return 0;
	for (uint32_t i = 0; i < bytes; i += 4) {
		uint32_t word = 0;
		for (uint32_t j = 0; j < 4 && fed + i + j < codec->stream_bytes; j++)
			word |= (uint32_t) codec->stream[fed + i + j] << (j * 8);
		ati_write32(data + (write + i) % ring_bytes, word);
	}

	uint32_t index = ati_read(ring + offsetof(struct ring, write_index));
	uint32_t block = ring + offsetof(struct ring, blocks) + index * sizeof(struct ring_block);
	uint32_t flags = BLOCK_DATA;
	if (fed == 0)
		flags |= BLOCK_START | BLOCK_TIMED;
	if (fed + bytes == codec->stream_bytes)
		flags |= BLOCK_LAST;
	ati_write32(block + offsetof(struct ring_block, time), 0);
	ati_write32(block + offsetof(struct ring_block, position), write);
	ati_write32(block + offsetof(struct ring_block, bytes), bytes);
	ati_write32(block + offsetof(struct ring_block, flags), flags);
	ati_write32(ring + offsetof(struct ring, write), (write + bytes) % ring_bytes);
	ati_write32(ring + offsetof(struct ring, write_index), (index + 1) % RING_BLOCKS);
	return bytes;
}

static uint32_t output_take(uint32_t ring, uint32_t data, uint32_t count) {
	uint32_t index = ati_read(ring + offsetof(struct ring, read_index));
	if (index == ati_read(ring + offsetof(struct ring, write_index)))
		return 0;
	uint32_t block = ring + offsetof(struct ring, blocks) + index * sizeof(struct ring_block);
	uint32_t position = ati_read(block + offsetof(struct ring_block, position));
	uint32_t bytes = ati_read(block + offsetof(struct ring_block, bytes));
	uint32_t taken = MIN(bytes / 2, MAX_SAMPLES - count);
	for (uint32_t i = 0; i < taken; i++) {
		uint32_t offset = (position + i * 2) % OUTPUT_RING_BYTES;
		decoded[count + i] = ati_read(data + (offset & ~3U)) >> ((offset & 2) * 8);
	}
	ati_write32(ring + offsetof(struct ring, read), (position + bytes) % OUTPUT_RING_BYTES);
	ati_write32(ring + offsetof(struct ring, read_index), (index + 1) % RING_BLOCKS);
	return taken;
}

/* One block holds enough of the stream for the first samples. */
static uint32_t measure_first_output(uint32_t output_ring) {
	stopwatch_t started = stopwatch_get();
	uint32_t elapsed_us = 0;
	while (ati_read(output_ring + offsetof(struct ring, write_index)) == 0 && elapsed_us < PROGRESS_TIMEOUT_US) {
		test_watchdog_serve();
		elapsed_us = stopwatch_elapsed_us(started);
	}
	return elapsed_us;
}

static uint32_t decode(const struct codec *codec, uint32_t stream_ring, uint32_t output_ring) {
	uint32_t stream_data = ati_read(stream_ring + offsetof(struct ring, data)) & 0xFFFFFF;
	uint32_t output_data = ati_read(output_ring + offsetof(struct ring, data)) & 0xFFFFFF;
	uint32_t fed = stream_feed(codec, stream_ring, stream_data, 0);
	uint32_t first_output_us = measure_first_output(output_ring);
	uint32_t count = 0;
	stopwatch_t progress = stopwatch_get();
	while (stopwatch_elapsed_us(progress) < PROGRESS_TIMEOUT_US && count < MAX_SAMPLES) {
		uint32_t fed_bytes = stream_feed(codec, stream_ring, stream_data, fed);
		uint32_t taken = output_take(output_ring, output_data, count);
		if (fed_bytes != 0 || taken != 0)
			progress = stopwatch_get();
		fed += fed_bytes;
		count += taken;
		test_watchdog_serve();
	}
	test_eq_u32("the decoder takes the whole stream", codec->stream_bytes, fed);
	printf("# first samples %lu us after the first stream block\n", first_output_us);
	test_check("the first block gives samples", first_output_us < PROGRESS_TIMEOUT_US);
	return count;
}

static uint32_t count_right_samples(const struct codec *codec, uint32_t count) {
	for (uint32_t i = 0; i < count; i++) {
		int difference = (int16_t) decoded[i] - (int16_t) codec->samples[i];
		if (abs(difference) > MAX_DIFFERENCE)
			return i;
	}
	return count;
}

static void test_codec(const struct codec *codec) {
	test_category(codec->name);
	memory_next = MEMORY_START;
	audio_kernel_load(CORE_MHZ);
	uint32_t stream_ring = ring_create(DSP_NCW2_BASE, codec->stream_ring_bytes);
	uint32_t output_ring = ring_create(DSP_NCW2_BASE, OUTPUT_RING_BYTES);
	uint32_t render = render_create(output_ring);
	uint32_t decoder = decoder_create(codec, stream_ring, render);
	if (!test_check("the kernel starts", audio_kernel_start()))
		return;
	ati_write32(AUDIO_KERNEL_TASKS, (1U << TASK_RENDER) | (1U << TASK_DECODER));
	ati_write32(render + offsetof(struct render_state, request), STREAM_STATE_RUNNING);
	ati_write32(decoder + offsetof(struct decoder_state, request), STREAM_STATE_RUNNING);
	test_check("the renderer runs", audio_kernel_wait_memory(render + offsetof(struct render_state, state),
		UINT32_MAX, STREAM_STATE_RUNNING));
	test_check("the decoder runs", audio_kernel_wait_memory(decoder + offsetof(struct decoder_state, state),
		UINT32_MAX, STREAM_STATE_RUNNING));

	uint32_t count = decode(codec, stream_ring, output_ring);
	test_eq_u32("samples of the whole stream", codec->samples_count, count);
	test_eq_u32("samples equal to the reference before the first wrong one", codec->samples_count,
		count_right_samples(codec, MIN(count, codec->samples_count)));
}

int main(void) {
	test_start("ATI audio decoders");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	if (!audio_kernel_is_present()) {
		test_skip("ATI audio decoders", "the board firmware has no audio kernel at the known address");
		return test_finish();
	}
	ati_pll2_start();
	stopwatch_usleep_wd(PLL2_START_US);
	ati_mm_update(W218X_SCLK_CNTL, W218X_SCLK_CNTL_SCLK_SRC_SEL | W218X_SCLK_CNTL_SCLK_POST_DIV_FAST,
		W218X_SCLK_CNTL_SCLK_SRC_SEL_PLL2 | (1 << W218X_SCLK_CNTL_SCLK_POST_DIV_FAST_SHIFT));
	ati_sdram_start();
	for (size_t i = 0; i < ARRAY_SIZE(CODECS); i++)
		test_codec(&CODECS[i]);
	audio_kernel_stop();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
