#include <pmb887x.h>

#ifdef BOARD_GIMMICK_TYPE_S1D13732

#include "s1d/common/s1d.h"
#include "s1d13732-host.h"

const uint32_t s1d_memory_size = 0x70000;

void s1d13732_host_init(void) {
	GPIO_PIN(GPIO_CIF_MRST) = GPIO_PS_ALT | GPIO_IS_ALT3;
	GPIO_PIN(GPIO_CIF_CLK) = GPIO_PS_ALT | GPIO_OS_ALT0;
	GPIO_PIN(GPIO_CIF_MTSR) = GPIO_PS_ALT | GPIO_OS_ALT0;

	DIF_CLC = 1U << MOD_CLC_RMC_SHIFT;
	DIF_CON = 0;
	DIF_BR = 0;
	DIF_CON = DIF_CON_MS_MASTER | DIF_CON_HB_MSB | DIF_CON_PH_1 | DIF_CON_BM_16;
	DIF_CON |= DIF_CON_EN;
}

void s1d13732_host_select(bool selected) {
	gpio_set(GPIO_CIF_CS, !selected);
}

void s1d13732_host_send_word(uint16_t data) {
	DIF_TB = data;
	while ((DIF_CON & DIF_CON_BSY) != 0)
		;
}

static uint16_t exchange_word(uint16_t data) {
	s1d13732_host_send_word(data);
	return DIF_RB;
}

void s1d13732_host_send_command(uint16_t command) {
	gpio_set(GPIO_CIF_RS, false);
	s1d13732_host_send_word(command);
}

void s1d13732_host_send_data(uint16_t data) {
	gpio_set(GPIO_CIF_RS, true);
	s1d13732_host_send_word(data);
}

uint16_t s1d13732_host_exchange_command(uint16_t command) {
	gpio_set(GPIO_CIF_RS, false);
	return exchange_word(command);
}

uint16_t s1d13732_host_exchange_data(uint16_t data) {
	gpio_set(GPIO_CIF_RS, true);
	return exchange_word(data);
}

static void send_command_frame(uint16_t command) {
	s1d13732_host_select(true);
	s1d13732_host_send_command(command);
	s1d13732_host_select(false);
}

static void send_data_frame(uint16_t data) {
	s1d13732_host_select(true);
	s1d13732_host_send_data(data);
	s1d13732_host_select(false);
}

static uint16_t read_last_frame(void) {
	s1d13732_host_select(true);
	uint16_t value = s1d13732_host_exchange_command(S1D13732_COMMAND_READ_LAST);
	s1d13732_host_select(false);
	return value;
}

void s1d13732_register_write(uint16_t reg, uint16_t value) {
	send_command_frame(S1D13732_COMMAND_WRITE);
	send_data_frame(reg);
	send_data_frame(value);
}

uint16_t s1d13732_register_read(uint16_t reg) {
	send_command_frame(S1D13732_COMMAND_READ);
	send_data_frame(reg);
	send_data_frame(0);
	return read_last_frame();
}

void s1d13732_register_update(uint16_t reg, uint16_t clear, uint16_t set) {
	s1d13732_register_write(reg, (s1d13732_register_read(reg) & ~clear) | set);
}

void s1d13732_burst_write_start(uint16_t reg) {
	send_command_frame(S1D13732_COMMAND_WRITE);
	send_data_frame(reg);
	s1d13732_host_select(true);
	gpio_set(GPIO_CIF_RS, true);
}

void s1d13732_burst_write_stop(void) {
	s1d13732_host_select(false);
}

void s1d13732_burst_write(uint16_t reg, const uint16_t *data, uint32_t count) {
	s1d13732_burst_write_start(reg);
	for (uint32_t i = 0; i < count; i++)
		s1d13732_host_send_word(data[i]);
	s1d13732_burst_write_stop();
}

void s1d13732_burst_read(uint16_t reg, uint16_t *data, uint32_t count) {
	send_command_frame(S1D13732_COMMAND_READ);
	send_data_frame(reg);
	send_data_frame(0);

	if (count > 1) {
		s1d13732_host_select(true);
		for (uint32_t i = 0; i < count - 1; i++)
			data[i] = s1d13732_host_exchange_data(0);
		s1d13732_host_select(false);
	}
	data[count - 1] = read_last_frame();
}

/* Writing MEM_ADDR_0 latches the whole address, so MEM_ADDR_1 goes first. */
void s1d13732_memory_set_write_address(uint32_t address) {
	s1d13732_register_write(S1D13732_MEM_ADDR_1, address >> 16);
	s1d13732_register_write(S1D13732_MEM_ADDR_0, address & S1D13732_MEM_ADDR_0_VALUE);
}

void s1d13732_memory_set_read_address(uint32_t address) {
	s1d13732_register_write(S1D13732_MEM_ADDR_1, address >> 16);
	s1d13732_register_write(
		S1D13732_MEM_ADDR_0,
		(address & S1D13732_MEM_ADDR_0_VALUE) | S1D13732_MEM_ADDR_0_READ_WRITE_CYCLE
	);
}

void s1d13732_memory_write_start(uint32_t address) {
	s1d13732_memory_set_write_address(address);
	s1d13732_burst_write_start(S1D13732_MEM_PORT);
}

void s1d_memory_write(uint32_t address, const void *data, uint32_t size) {
	s1d13732_memory_set_write_address(address);
	s1d13732_burst_write(S1D13732_MEM_PORT, data, size / sizeof(uint16_t));
}

void s1d_memory_read(uint32_t address, void *data, uint32_t size) {
	s1d13732_memory_set_read_address(address);
	s1d13732_burst_read(S1D13732_MEM_PORT, data, size / sizeof(uint16_t));
}

static void send_bypass_frame(uint16_t frame) {
	s1d13732_host_select(false);
	s1d13732_host_select(true);
	s1d13732_host_send_command(frame);
	gpio_set(GPIO_CIF_RS, true);
	s1d13732_host_select(false);
}

void s1d13732_bypass_write_command(uint8_t command) {
	send_bypass_frame(S1D13732_COMMAND_BYPASS_COMMAND | (command << 4));
}

void s1d13732_bypass_write_data(uint8_t data) {
	send_bypass_frame(S1D13732_COMMAND_BYPASS_DATA | (data << 4));
}

void s1d13732_bypass_stream_start(void) {
	send_bypass_frame(S1D13732_COMMAND_BYPASS_STREAM);
}

void s1d13732_bypass_stream_stop(void) {
	s1d13732_host_send_command(S1D13732_COMMAND_BYPASS_STREAM);
	gpio_set(GPIO_CIF_RS, true);
}

#endif
