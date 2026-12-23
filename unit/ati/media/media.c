#include <pmb887x.h>

#include "ati/common/ati-board.h"
#include "ati/common/ati.h"
#include "test.h"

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
#define CODEC_REQUEST_ECHO 0x01000001U
#define CODEC_REPLY_TIMEOUT_US 100000U

enum codec_message {
	CODEC_MESSAGE_POWERUP = 0,
	CODEC_MESSAGE_ECHO = 1,
};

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

static uint32_t queue_receive_header(uint32_t queue) {
	uint32_t index = ati_read(queue + QUEUE_READ);
	uint32_t header = ati_read(queue + index * 4);
	ati_write32(queue + QUEUE_READ, (index + (header & QUEUE_HEADER_WORDS)) % QUEUE_WORDS);
	return header;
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

static void test_dsp1_codec(void) {
	test_category("Media DSP 1 JPEG codec boot");
	if (!codec_image_is_present()) {
		test_skip("media DSP 1 codec boot", "the board firmware has no JPEG codec at the known address");
		return;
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
		return;
	test_eq_u32("the message raises GEN_INT_STATUS.DSP1_INT_STAT", W218X_GEN_INT_STATUS_DSP1_INT_STAT,
		ati_mm_read(W218X_GEN_INT_STATUS) & W218X_GEN_INT_STATUS_DSP1_INT_STAT);
	gpio_init_input(GPIO_MM_INT0, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	gpio_init_input(GPIO_MM_INT1, GPIO_IS_NONE, GPIO_PS_MANUAL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
	ati_mm_update(W218X_CIF_CNTL, 0, W218X_CIF_CNTL_INTB_OE);
	ati_mm_update(W218X_CIF_IO, 0, W218X_CIF_IO_INTB_SRP);
	ati_mm_update(W218X_CIF_CNTL_DBG, W218X_CIF_CNTL_DBG_INT1_ACTIVE_HIGH, W218X_CIF_CNTL_DBG_INT1_OE);
	ati_mm_write(W218X_GEN_INT_CNTL, W218X_GEN_INT_CNTL_DSP1_INT_EN);
	stopwatch_usleep_wd(100);
	test_check("the DSP 1 interrupt drives MM_INT0 low", !gpio_get(GPIO_MM_INT0));
	test_check("MM_INT1 stays released", gpio_get(GPIO_MM_INT1));
	ati_mm_write(W218X_GEN_INT_CNTL, 0);
	test_eq_u32("powerup message: id 0, 3 words", (CODEC_MESSAGE_POWERUP << QUEUE_HEADER_ID_SHIFT) | 3,
		queue_receive_header(QUEUE_TO_HOST));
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

	uint32_t index = ati_read(QUEUE_TO_DSP + QUEUE_WRITE);
	ati_write32(QUEUE_TO_DSP + index * 4, CODEC_REQUEST_ECHO);
	ati_write32(QUEUE_TO_DSP + QUEUE_WRITE, (index + 1) % QUEUE_WORDS);
	test_check("the codec answers a host message", queue_wait(QUEUE_TO_HOST, CODEC_REPLY_TIMEOUT_US));
	test_eq_u32("the codec consumed the host message", ati_read(QUEUE_TO_DSP + QUEUE_WRITE),
		ati_read(QUEUE_TO_DSP + QUEUE_READ));
	test_eq_u32("echo answer: message id 1", CODEC_MESSAGE_ECHO,
		queue_receive_header(QUEUE_TO_HOST) >> QUEUE_HEADER_ID_SHIFT);
}

int main(void) {
	test_start("ATI W218x media blocks");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_dsp0_semaphores();
	test_dsp1_codec();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
