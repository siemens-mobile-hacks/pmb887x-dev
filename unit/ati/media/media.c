#include <pmb887x.h>
#include <stdlib.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

#include "ati/media/picture.inc"

#define SEMAPHORE_COUNT 16U
#define CODEC_IMAGE_BYTES 0xBFC0U
#define CODEC_CODE 0x100000U
#define CODEC_CODE_BYTES 0x10000U
#define CODEC_DATA_BYTES 0x25D0U
#define CODEC_MESSAGES 0x113000U
#define CODEC_MESSAGES_BYTES 0x2B60U
#define CODEC_PICTURE 0x116000U
#define QUEUE_WORDS 0x80U
#define QUEUE_READ 0x200U
#define QUEUE_WRITE 0x204U
#define QUEUE_TO_HOST (CODEC_MESSAGES + 0x2C)
#define QUEUE_TO_DSP (CODEC_MESSAGES + 0x234)
#define QUEUE_HEADER_WORDS 0xFFFFU
#define QUEUE_HEADER_ID_SHIFT 16U
#define CODEC_PICTURE_POINTER (CODEC_MESSAGES + 0x478)
#define CODEC_INPUT_FORMAT (CODEC_MESSAGES + 0x48C)
#define CODEC_REPLY_TIMEOUT_US 100000U
#define DECODE_TIMEOUT_US 500000U
#define MESSAGE_WORDS_MAX 8U
#define COEFFICIENTS 0x11B000U
#define COEFFICIENT_BLOCKS (PICTURE_WIDTH / 8 * 3)
#define ROW_SURFACE 0x11C000U
#define OUTPUT_SURFACE 0x11D000U
#define SURFACE_BYTES (PICTURE_WIDTH * PICTURE_HEIGHT * 3 / 2)
#define SURFACE_FILL 0x5A5A5A5AU
#define SURFACE_FORMAT_YUV420 9U
/* The fixed-point IDCT of the codec rounds differently from the floating-point reference. */
#define PIXEL_TOLERANCE 1

enum codec_message {
	CODEC_MESSAGE_POWERUP = 0,
	CODEC_MESSAGE_ECHO = 1,
	CODEC_MESSAGE_NOTIFY = 2,
};

enum codec_request {
	CODEC_REQUEST_ECHO = 0x100,
	CODEC_REQUEST_ADD_SURFACE = 0x101,
	CODEC_REQUEST_CONFIGURE = 0x102,
	CODEC_REQUEST_START = 0x103,
	CODEC_REQUEST_END_OF_STREAM = 0x105,
	CODEC_REQUEST_STREAM_BYTES = 0x106,
	CODEC_REQUEST_INPUT_FORMAT = 0x10B,
};

enum codec_event {
	CODEC_EVENT_COMPLETE = 1,
	CODEC_EVENT_ERROR = 2,
	CODEC_EVENT_DECODE_FAILED = 7,
	CODEC_EVENT_FRAME_HEADER = 12,
};

struct codec_plane {
	uint32_t width;
	uint32_t height;
	uint32_t address;
	uint32_t pitch;
	uint32_t plane_count;
};

struct codec_surface {
	uint32_t handle;
	uint32_t width;
	uint32_t height;
	uint32_t address;
	uint32_t pitch;
	uint32_t size;
	uint32_t format;
	uint32_t plane_count;
	struct codec_plane planes[3];
	uint32_t runtime[3];
};

struct codec_configuration {
	uint32_t source[4];
	uint32_t target[4];
	uint32_t overlay_index;
	uint32_t overlay_buffer;
	uint32_t overlay_options[7];
	uint32_t scale_numerator;
	uint32_t scale_denominator;
	uint32_t output_size[2];
	struct codec_surface output;
	struct codec_surface second_output;
	uint32_t output_whole_frame;
	uint32_t has_overlay;
	uint32_t overlay_mode;
	uint32_t picture_size[2];
	uint32_t coefficient_blocks;
	uint32_t coefficients;
};

_Static_assert(sizeof(struct codec_surface) == 0x68, "codec surface layout");
_Static_assert(sizeof(struct codec_configuration) == 0x50 * 4, "codec configuration layout");

static void test_dsp0_semaphores(void) {
	test_category("Media DSP 0 semaphores");
	uint32_t errors = 0;
	for (uint32_t i = 0; i < SEMAPHORE_COUNT; i++) {
		uint32_t offset = W218X_DSP0_SEMAPHORE(i);
		if (ati_mm_read(offset) != 0)
			errors++;
		if (ati_mm_read(offset) != 1)
			errors++;
	}
	test_eq_u32("each free semaphore reads 0 once, then 1", 0, errors);

	ati_mm_write(W218X_DSP0_SEMAPHORE(1), 0);
	test_eq_u32("writing 0 releases the semaphore", 0, ati_mm_read(W218X_DSP0_SEMAPHORE(1)));
	test_eq_u32("the read acquired it again", 1, ati_mm_read(W218X_DSP0_SEMAPHORE(1)));
	test_eq_u32("other semaphores keep their state", 1, ati_mm_read(W218X_DSP0_SEMAPHORE(2)));
	ati_mm_write(W218X_DSP0_SEMAPHORE(1), 1);
	test_eq_u32("writing 1 does not release it", 1, ati_mm_read(W218X_DSP0_SEMAPHORE(1)));
	ati_mm_write(W218X_DSP0_SEMAPHORE(1), 0x10);
	test_eq_u32("bit 0 decides: writing 0x10 releases it", 0, ati_mm_read(W218X_DSP0_SEMAPHORE(1)));
}

static bool queue_wait(uint32_t queue, uint32_t timeout_us) {
	stopwatch_t started = stopwatch_get();
	while (ati_read(queue + QUEUE_READ) == ati_read(queue + QUEUE_WRITE)) {
		if (stopwatch_elapsed_us(started) > timeout_us)
			return false;
		test_watchdog_serve();
	}
	return true;
}

static uint32_t queue_receive(uint32_t queue, uint32_t message[MESSAGE_WORDS_MAX]) {
	uint32_t index = ati_read(queue + QUEUE_READ);
	uint32_t header = ati_read(queue + index * 4);
	uint32_t word_count = header & QUEUE_HEADER_WORDS;
	for (uint32_t i = 0; i < MIN(word_count, MESSAGE_WORDS_MAX); i++)
		message[i] = ati_read(queue + (index + i) % QUEUE_WORDS * 4);
	ati_write32(queue + QUEUE_READ, (index + word_count) % QUEUE_WORDS);
	return header;
}

static void codec_send(enum codec_request request, const void *payload, uint32_t payload_words) {
	const uint32_t *words = payload;
	uint32_t index = ati_read(QUEUE_TO_DSP + QUEUE_WRITE);
	ati_write32(QUEUE_TO_DSP + index * 4, (request << QUEUE_HEADER_ID_SHIFT) | (payload_words + 1));
	for (uint32_t i = 0; i < payload_words; i++)
		ati_write32(QUEUE_TO_DSP + (index + 1 + i) % QUEUE_WORDS * 4, words[i]);
	ati_write32(QUEUE_TO_DSP + QUEUE_WRITE, (index + 1 + payload_words) % QUEUE_WORDS);
}

static bool codec_image_is_present(void) {
	return ATI_BOARD_MEDIA_CODEC[0] == 0x1049C500U && ATI_BOARD_MEDIA_CODEC[1] == 0xE52049D5U;
}

static void codec_load(void) {
	ati_mm_update(W218X_RBBM_SOFT_RESET, 0, W218X_RBBM_SOFT_RESET_DSP1);
	ati_mm_write(W218X_DSP1_CTRL_RUN, 0);
	ati_mm_write(W218X_DSP1_PMB_CACHE_OFFSET0, CODEC_CODE);
	ati_mm_write(W218X_DSP1_PMB_CACHE_SIZE0, CODEC_CODE_BYTES + CODEC_DATA_BYTES);
	for (uint32_t i = 0; i < CODEC_IMAGE_BYTES / 4; i++)
		ati_write32(CODEC_CODE + i * 4, ATI_BOARD_MEDIA_CODEC[i]);
	ati_mm_write(W218X_DSP1_PMB_CACHE_OFFSET1, 0);
	ati_mm_write(W218X_DSP1_PMB_CACHE_SIZE1, UINT32_MAX);
	ati_mm_write(W218X_DSP1_PMB_NONCACHE_OFFSET1, 0);
	ati_mm_write(W218X_DSP1_PMB_NONCACHE_SIZE1, UINT32_MAX);
	ati_mm_write(W218X_DSP1_PMB_NONCACHE_OFFSET0, 0);
	ati_mm_write(W218X_DSP1_PMB_NONCACHE_SIZE0, CODEC_MESSAGES + CODEC_MESSAGES_BYTES);
	ati_mm_write(W218X_DSP1_MAILBOX(0), CODEC_MESSAGES);
	ati_mm_write(W218X_DSP1_MAILBOX(1), CODEC_CODE + CODEC_CODE_BYTES);
	ati_mm_update(W218X_DSP_INT_MASK, W218X_DSP_INT_MASK_DSP1_INT_MASK, 0);
	ati_mm_update(W218X_DSP1_CTRL_INT_ENABLE, 0, W218X_DSP1_CTRL_INT_ENABLE_DOORBELL);
	for (uint32_t offset = 0; offset < CODEC_MESSAGES_BYTES; offset += 4)
		ati_write32(CODEC_MESSAGES + offset, 0);
	ati_write32(CODEC_PICTURE_POINTER, CODEC_PICTURE);
}

static bool test_dsp1_codec(void) {
	test_category("Media DSP 1 JPEG codec boot");
	if (!codec_image_is_present()) {
		test_skip("media DSP 1 codec boot", "the board firmware has no JPEG codec at the known address");
		return false;
	}
	codec_load();
	ati_mm_write(W218X_GEN_INT_STATUS, W218X_GEN_INT_STATUS_DSP1_INT_STAT);
	test_eq_u32("no DSP 1 interrupt while held in reset", 0,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_DSP1_INT_STAT);
	stopwatch_usleep_wd(10000);
	test_eq_u32("the held core posts nothing", 0, ati_read(QUEUE_TO_HOST + QUEUE_WRITE));

	ati_mm_write(W218X_DSP1_CTRL_RUN, W218X_DSP1_CTRL_RUN_RUN);
	ati_mm_update(W218X_RBBM_SOFT_RESET, W218X_RBBM_SOFT_RESET_DSP1, 0);
	stopwatch_t started = stopwatch_get();
	bool posted = queue_wait(QUEUE_TO_HOST, CODEC_REPLY_TIMEOUT_US);
	printf("# codec posted its first message after %lu us\n", stopwatch_elapsed_us(started));
	if (!test_check("releasing RBBM_SOFT_RESET.DSP1 boots the core", posted))
		return false;
	test_eq_u32("the message raises GEN_INT_STATUS.DSP1_INT_STAT", W218X_GEN_INT_STATUS_DSP1_INT_STAT,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_DSP1_INT_STAT);
	gpio_init_input(GPIO_MM_INT0, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	gpio_init_input(GPIO_MM_INT1, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	ati_mm_update(W218X_CIF_CNTL, 0, W218X_CIF_CNTL_INTB_OE);
	ati_mm_update(W218X_CIF_IO, 0, W218X_CIF_IO_INTB_SRP);
	ati_mm_update(W218X_CIF_CNTL_DBG, W218X_CIF_CNTL_DBG_INT1_ACTIVE_HIGH, W218X_CIF_CNTL_DBG_INT1_OE);
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_DSP1_INT_EN);
	stopwatch_usleep_wd(100);
	uint32_t message[MESSAGE_WORDS_MAX] = { 0 };
	test_check("the DSP 1 interrupt drives MM_INT0 low", !gpio_get(GPIO_MM_INT0));
	test_check("MM_INT1 stays released", gpio_get(GPIO_MM_INT1));
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	test_eq_u32("powerup message: id 0, 3 words", (CODEC_MESSAGE_POWERUP << QUEUE_HEADER_ID_SHIFT) | 3,
		queue_receive(QUEUE_TO_HOST, message));
	test_id_u32("codec ID in the message block", 0x00020002, ati_read(CODEC_MESSAGES));
	test_eq_u32("software version", 1, ati_read(CODEC_MESSAGES + 4));
	static const uint32_t BUILD_DATE_TIME[] = {
		0x206E614A, 0x32203133, 0x00353030, 0x00000000, 0x353A3831, 0x37313A36, 0x00000000, 0x00000000,
	};
	uint32_t strings[ARRAY_SIZE(BUILD_DATE_TIME)];
	for (uint32_t i = 0; i < ARRAY_SIZE(strings); i++)
		strings[i] = ati_read(CODEC_MESSAGES + 8 + i * 4);
	test_eq_memory("build date and time: \"Jan 31 2005\", \"18:56:17\"", BUILD_DATE_TIME, strings,
		sizeof(strings));

	codec_send(CODEC_REQUEST_ECHO, NULL, 0);
	test_check("the codec answers a host message", queue_wait(QUEUE_TO_HOST, CODEC_REPLY_TIMEOUT_US));
	test_eq_u32("the codec consumed the host message", ati_read(QUEUE_TO_DSP + QUEUE_WRITE),
		ati_read(QUEUE_TO_DSP + QUEUE_READ));
	test_eq_u32("echo answer: message id 1", CODEC_MESSAGE_ECHO,
		queue_receive(QUEUE_TO_HOST, message) >> QUEUE_HEADER_ID_SHIFT);
	return true;
}

static bool codec_wait_event(enum codec_event expected) {
	stopwatch_t started = stopwatch_get();
	while (stopwatch_elapsed_us(started) < DECODE_TIMEOUT_US) {
		uint32_t message[MESSAGE_WORDS_MAX] = { 0 };
		if (!queue_wait(QUEUE_TO_HOST, DECODE_TIMEOUT_US))
			return false;
		uint32_t header = queue_receive(QUEUE_TO_HOST, message);
		if ((header >> QUEUE_HEADER_ID_SHIFT) != CODEC_MESSAGE_NOTIFY)
			continue;
		uint32_t event = message[1] & 0xFF;
		printf("# codec event %lu, argument %lX, after %lu us\n", event, message[2], stopwatch_elapsed_us(started));
		if (event == expected)
			return true;
		if (event == CODEC_EVENT_ERROR || event == CODEC_EVENT_DECODE_FAILED)
			return false;
	}
	return false;
}

static void surface_init(struct codec_surface *surface, uint32_t address) {
	const uint32_t luma_bytes = PICTURE_WIDTH * PICTURE_HEIGHT;
	*surface = (struct codec_surface) {
		.handle = address,
		.width = PICTURE_WIDTH,
		.height = PICTURE_HEIGHT,
		.address = address,
		.pitch = PICTURE_WIDTH,
		.size = SURFACE_BYTES,
		.format = SURFACE_FORMAT_YUV420,
		.plane_count = 3,
		.planes = {
			{ PICTURE_WIDTH, PICTURE_HEIGHT, address, PICTURE_WIDTH, 1 },
			{ PICTURE_WIDTH / 2, PICTURE_HEIGHT / 2, address + luma_bytes, PICTURE_WIDTH / 2, 1 },
			{ PICTURE_WIDTH / 2, PICTURE_HEIGHT / 2, address + luma_bytes * 5 / 4, PICTURE_WIDTH / 2, 1 },
		},
	};
}

static void surface_fill(uint32_t address) {
	for (uint32_t offset = 0; offset < SURFACE_BYTES; offset += 4)
		ati_write32(address + offset, SURFACE_FILL);
}

static void codec_write_picture(void) {
	for (uint32_t offset = 0; offset < sizeof(PICTURE_JPEG); offset += 4) {
		uint32_t word = 0;
		for (uint32_t i = 0; i < 4 && offset + i < sizeof(PICTURE_JPEG); i++)
			word |= (uint32_t) PICTURE_JPEG[offset + i] << (i * 8);
		ati_write32(CODEC_PICTURE + offset, word);
	}
}

static void codec_configure(void) {
	struct codec_surface row_surface;
	surface_init(&row_surface, ROW_SURFACE);
	struct codec_configuration configuration = {
		.source = { 0, 0, PICTURE_WIDTH, PICTURE_HEIGHT },
		.target = { 0, 0, PICTURE_WIDTH, PICTURE_HEIGHT },
		.scale_numerator = 1,
		.scale_denominator = 1,
		.output_size = { PICTURE_WIDTH, PICTURE_HEIGHT },
		.picture_size = { PICTURE_WIDTH, PICTURE_HEIGHT },
		.coefficient_blocks = COEFFICIENT_BLOCKS,
		.coefficients = COEFFICIENTS,
	};
	surface_init(&configuration.output, OUTPUT_SURFACE);
	surface_fill(OUTPUT_SURFACE);
	codec_send(CODEC_REQUEST_ADD_SURFACE, &row_surface, sizeof(row_surface) / 4);
	codec_send(CODEC_REQUEST_CONFIGURE, &configuration, sizeof(configuration) / 4);
}

static void plane_check(const char *name, uint32_t address, const uint8_t *expected, uint32_t size) {
	uint32_t errors = 0;
	int max_difference = 0;
	for (uint32_t offset = 0; offset < size; offset += 4) {
		uint32_t word = ati_read(address + offset);
		for (uint32_t i = 0; i < 4; i++) {
			int difference = (int) ((word >> (i * 8)) & 0xFF) - expected[offset + i];
			max_difference = MAX(max_difference, abs(difference));
			errors += abs(difference) > PIXEL_TOLERANCE;
		}
	}
	printf("# %s: largest difference %d\n", name, max_difference);
	test_eq_u32(name, 0, errors);
}

static void test_dsp1_decode(void) {
	test_category("Media DSP 1 JPEG picture");
	static const uint32_t PARSE_HEADERS[] = { 1, 0, 0, 0 };
	for (uint32_t i = 0; i < ARRAY_SIZE(PARSE_HEADERS); i++)
		ati_write32(CODEC_INPUT_FORMAT + i * 4, PARSE_HEADERS[i]);
	codec_send(CODEC_REQUEST_INPUT_FORMAT, NULL, 0);
	static const uint32_t START_FROM_HEADERS[] = { 0, 0 };
	codec_send(CODEC_REQUEST_START, START_FROM_HEADERS, ARRAY_SIZE(START_FROM_HEADERS));

	codec_write_picture();
	const uint32_t total_bytes = sizeof(PICTURE_JPEG);
	codec_send(CODEC_REQUEST_STREAM_BYTES, &total_bytes, 1);
	codec_send(CODEC_REQUEST_END_OF_STREAM, &total_bytes, 1);
	if (!test_check("the codec parses the frame header", codec_wait_event(CODEC_EVENT_FRAME_HEADER)))
		return;
	codec_configure();
	if (!test_check("the codec decodes the picture", codec_wait_event(CODEC_EVENT_COMPLETE)))
		return;
	const uint32_t luma_bytes = PICTURE_WIDTH * PICTURE_HEIGHT;
	plane_check("Y pixels match the reference decoder", OUTPUT_SURFACE, PICTURE_Y, sizeof(PICTURE_Y));
	plane_check("U pixels match the reference decoder", OUTPUT_SURFACE + luma_bytes, PICTURE_U, sizeof(PICTURE_U));
	plane_check("V pixels match the reference decoder", OUTPUT_SURFACE + luma_bytes * 5 / 4, PICTURE_V,
		sizeof(PICTURE_V));
}

int main(void) {
	test_start("ATI W218x media blocks");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_dsp0_semaphores();
	if (test_dsp1_codec())
		test_dsp1_decode();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
