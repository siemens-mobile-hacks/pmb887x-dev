#include <pmb887x.h>

#include "cache.h"
#include "clocks.h"
#include "commands.h"
#include "flash-ebu.h"
#include "link.h"
#include "protocol.h"
#include "watchdog.h"

#define FRAME_TIMEOUT_MS	500
#define IDLE_EXIT_MS		5000

static uint32_t get_time_ms(void) {
	return stopwatch_elapsed_ms(0);
}

static void handle_frame(const frame_t *frame) {
	protocol_start_busy(frame->seq);
	if (frame->type != FRAME_READ)
		command_read_cancel_prefetch();
	switch (frame->type) {
		case FRAME_HELLO:
			command_hello(frame);
			break;
		case FRAME_PING:
			command_ping(frame);
			break;
		case FRAME_SET_SPEED:
			command_set_speed(frame);
			break;
		case FRAME_EXIT:
			command_exit(frame);
			break;
		case FRAME_FLASH_INFO:
			command_flash_info(frame);
			break;
		case FRAME_DUMP_CFI:
			command_dump_cfi(frame);
			break;
		case FRAME_READ:
			command_read(frame);
			break;
		case FRAME_HASH:
			command_hash(frame);
			break;
		case FRAME_BLANK_CHECK:
			command_blank_check(frame);
			break;
		case FRAME_SEARCH:
			command_search(frame);
			break;
		case FRAME_WRITE_BEGIN:
			command_write_begin(frame);
			break;
		case FRAME_WRITE_DATA:
			command_write_data(frame);
			break;
		case FRAME_WRITE_END:
			command_write_end(frame);
			break;
		default:
			protocol_send_error(frame->seq, ERROR_UNKNOWN_COMMAND);
			break;
	}
}

int main(void) {
	link_init();
	link_suspend();
	clocks_init();
	cache_enable();
	watchdog_start();
	link_resume();
	flash_init((flash_host_t) { .get_time_ms = get_time_ms, .idle = protocol_report_busy });
	flash_ebu_mount_chips();
	frame_send(FRAME_OK, 0, NULL, 0);

	stopwatch_t idle_start = stopwatch_get();
	while (stopwatch_elapsed_ms(idle_start) < IDLE_EXIT_MS) {
		frame_t frame;
		watchdog_report_progress();
		if (frame_receive(&frame, FRAME_TIMEOUT_MS)) {
			link_confirm_speed();
			handle_frame(&frame);
			idle_start = stopwatch_get();
			command_read_prefetch();
		} else {
			link_restore_unconfirmed_speed();
		}
	}
	watchdog_halt();
}
