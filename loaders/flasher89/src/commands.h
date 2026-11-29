#pragma once

#include "frame.h"

void command_hello(const frame_t *frame);
void command_ping(const frame_t *frame);
void command_set_speed(const frame_t *frame);
void command_exit(const frame_t *frame);
void command_flash_info(const frame_t *frame);
void command_dump_cfi(const frame_t *frame);
void command_read(const frame_t *frame);
void command_read_prefetch(void);
void command_read_cancel_prefetch(void);
void command_hash(const frame_t *frame);
void command_blank_check(const frame_t *frame);
void command_search(const frame_t *frame);
void command_write_begin(const frame_t *frame);
void command_write_data(const frame_t *frame);
void command_write_end(const frame_t *frame);
