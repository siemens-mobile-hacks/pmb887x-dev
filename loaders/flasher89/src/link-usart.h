#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <pmb887x.h>

void link_usart_suspend(void);
void link_usart_resume(void);
bool link_usart_read(uint8_t *bytes, uint32_t size, stopwatch_t idle_timeout);
void link_usart_continue_tx(void);
void link_usart_flush(void);
void link_usart_set_speed(uint32_t baud_rate);
void link_usart_confirm_speed(void);
void link_usart_restore_unconfirmed_speed(void);
