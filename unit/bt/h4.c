#include "hci.h"
#include "h4.h"
#include "test.h"

enum hcill_packet {
	HCILL_SLEEP_IND = 0x30,
	HCILL_SLEEP_ACK = 0x31,
	HCILL_WAKE_IND = 0x32,
	HCILL_WAKE_ACK = 0x33,
};

struct h4_acl_header {
	uint8_t type;
	uint16_t handle_flags;
	uint16_t length;
} __attribute__((packed));

_Static_assert(sizeof(struct h4_acl_header) == 5, "H4 ACL header");
_Static_assert(offsetof(struct hci_acl, data) == 4, "ACL data offset");

static stopwatch_t next_check;
static bool asleep;
static bool command_pending;
static uint8_t pending_type;

void h4_set_speed(uint32_t baud) {
	USART_CON(USART1) &= ~USART_CON_CON_R;
	usart_set_speed(USART1, baud);
	USART_CON(USART1) |= USART_CON_CON_R;
}

void h4_init(uint32_t baud) {
	next_check = stopwatch_get();
	command_pending = false;
	asleep = false;
	pending_type = 0;
	SCU_RST_REQ |= SCU_RST_REQ_USART1;
	SCU_RST_REQ &= ~SCU_RST_REQ_USART1;
	USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	USART_IMSC(USART1) = 0;
	USART_DMAE(USART1) = 0;
	USART_CON(USART1) = USART_CON_M_ASYNC_8BIT | USART_CON_FDE | USART_CON_REN | USART_CON_OEN | USART_CON_FEN;
	USART_RXFCON(USART1) = USART_RXFCON_RXFEN | USART_RXFCON_RXFFLU;
	USART_TXFCON(USART1) = USART_TXFCON_TXFEN | USART_TXFCON_TXFFLU;
	USART_FCCON(USART1) = USART_FCCON_CTSEN | USART_FCCON_RTSEN | USART_FCCON_RTS |
		(7 << USART_FCCON_RTS_TRIGGER_SHIFT);
	h4_set_speed(baud);
	USART_WHBCON(USART1) = USART_WHBCON_SETREN | USART_WHBCON_CLRFE | USART_WHBCON_CLROE;
}

static bool h4_write(const void *data, size_t size) {
	const uint8_t *bytes = data;
	stopwatch_t start = stopwatch_get();
	for (size_t i = 0; i < size; i++) {
		while (usart_get_tx_fifo_level(USART1) >= USART_FIFO_SIZE) {
			if (stopwatch_elapsed_ms(start) >= 200) {
				printf("# USART1 transmit timeout, CTS=%lu\n", USART_FCSTAT(USART1) & USART_FCSTAT_CTS);
				return false;
			}
			test_watchdog_serve();
		}
		USART_TXB(USART1) = bytes[i];
	}
	return true;
}

static bool h4_read(uint8_t *bytes, size_t size, stopwatch_t deadline) {
	stopwatch_t progress = stopwatch_get() + 400 * stopwatch_ticks_per_ms();
	for (size_t i = 0; i < size; i++) {
		bool waiting = false;
		while (!usart_get_rx_fifo_level(USART1)) {
			stopwatch_t now = stopwatch_get();
			if (now >= next_check || now >= deadline) {
				uint32_t errors = USART_CON(USART1) & (USART_CON_FE | USART_CON_OE);
				if (!test_check_invariant("USART1 stays free of framing errors and overruns", !errors))
					return false;
				next_check = now + 1000 * stopwatch_ticks_per_ms();
			}
			if (now >= deadline) {
				if (waiting)
					test_heartbeat_end();
				return false;
			}
			if (now >= progress) {
				if (!waiting)
					printf("# Waiting for Bluetooth controller ");
				waiting = true;
				test_heartbeat();
				progress = now + 400 * stopwatch_ticks_per_ms();
			}
			test_watchdog_serve();
		}
		if (waiting)
			test_heartbeat_end();
		if (USART_CON(USART1) & (USART_CON_FE | USART_CON_OE)) {
			printf("# USART1 framing error or overrun, CON=%08lX\n", USART_CON(USART1));
			return false;
		}
		bytes[i] = USART_RXB(USART1);
	}
	return true;
}

static bool hcill_handle(uint8_t type) {
	uint8_t ack;
	if (type == HCILL_SLEEP_IND && !asleep) {
		ack = HCILL_SLEEP_ACK;
	} else if (type == HCILL_WAKE_IND && asleep) {
		ack = HCILL_WAKE_ACK;
	} else {
		printf("# Unexpected HCILL token %02X\n", type);
		return false;
	}
	if (!h4_write(&ack, 1))
		return false;
	asleep = type == HCILL_SLEEP_IND;
	return true;
}

static bool hcill_read_sleep_ind(void) {
	uint8_t type;
	stopwatch_t deadline = stopwatch_get() + 200 * stopwatch_ticks_per_ms();
	if (pending_type || asleep || !h4_read(&type, 1, deadline))
		return false;
	return type == HCILL_SLEEP_IND;
}

bool h4_wait_sleep(void) {
	return hcill_read_sleep_ind() && hcill_handle(HCILL_SLEEP_IND);
}

bool h4_wait_peer_wake(void) {
	uint8_t type;
	stopwatch_t deadline = stopwatch_get() + (stopwatch_t) 6500 * stopwatch_ticks_per_ms();
	if (!asleep || !h4_read(&type, 1, deadline))
		return false;
	return type == HCILL_WAKE_IND && hcill_handle(type);
}

bool h4_request_wake(bool allow_peer_wake) {
	if (!asleep || pending_type)
		return false;
	if (!allow_peer_wake && usart_get_rx_fifo_level(USART1))
		return false;
	stopwatch_t deadline = stopwatch_get() + 200 * stopwatch_ticks_per_ms();
	uint8_t wake = HCILL_WAKE_IND;
	uint8_t type;
	if (!h4_write(&wake, 1) || !h4_read(&type, 1, deadline))
		return false;
	if (type != HCILL_WAKE_ACK)
		return allow_peer_wake && hcill_handle(type);
	asleep = false;
	return true;
}

static bool h4_wake(void) {
	stopwatch_t deadline = stopwatch_get() + 200 * stopwatch_ticks_per_ms();
	while (!pending_type && usart_get_rx_fifo_level(USART1)) {
		uint8_t type;
		if (stopwatch_get() >= deadline || !h4_read(&type, 1, deadline))
			return false;
		if (type == HCI_EVENT_PKT || type == HCI_ACLDATA_PKT) {
			pending_type = type;
			return !asleep;
		}
		if (!hcill_handle(type))
			return false;
	}
	return !asleep || h4_request_wake(true);
}

bool hci_send_acl(uint16_t handle_flags, const void *data, uint16_t length) {
	if (!h4_wake())
		return false;
	struct h4_acl_header header = { HCI_ACLDATA_PKT, handle_flags, length };
	return h4_write(&header, sizeof(header)) && h4_write(data, length);
}

static bool h4_write_command(uint16_t opcode, const void *params, uint8_t length) {
	struct h4_command header = { HCI_COMMAND_PKT, opcode, length };
	if (!h4_write(&header, sizeof(header)) || !h4_write(params, length))
		return false;
	if (opcode != HCI_OP_HOST_NUM_COMPL_PKTS)
		command_pending = true;
	return true;
}

bool hci_send(uint16_t opcode, const void *params, uint8_t length) {
	return h4_wake() && h4_write_command(opcode, params, length);
}

bool h4_send_before_sleep_ack(uint16_t opcode) {
	if (!hcill_read_sleep_ind())
		return false;
	if (!h4_write_command(opcode, NULL, 0))
		return false;
	pending_type = HCILL_SLEEP_IND;
	return true;
}

static bool hcill_resume_command(stopwatch_t deadline) {
	/* BRF6150 on EL71 ignores an immediate WAKE_IND after Reset collides with SLEEP_IND.
	 * After 10 ms it returns Command Complete without WAKE_ACK. */
	stopwatch_t wake = stopwatch_get() + 10 * stopwatch_ticks_per_ms();
	if (wake >= deadline)
		return true;
	uint8_t type;
	if (!h4_read(&type, 1, wake)) {
		stopwatch_t now = stopwatch_get();
		if (now < wake || now >= deadline)
			return false;
		uint8_t request = HCILL_WAKE_IND;
		if (!h4_write(&request, 1) || !h4_read(&type, 1, deadline))
			return false;
		if (type == HCILL_WAKE_ACK) {
			asleep = false;
			return true;
		}
	}
	if (type == HCI_EVENT_PKT || type == HCI_ACLDATA_PKT) {
		asleep = false;
		pending_type = type;
		return true;
	}
	return hcill_handle(type);
}

enum hci_packet_type hci_receive_packet(struct hci_event *event, struct hci_acl *acl, stopwatch_t deadline) {
	while (stopwatch_get() < deadline) {
		uint8_t type = pending_type;
		pending_type = 0;
		if (!type && !h4_read(&type, 1, deadline))
			return stopwatch_get() >= deadline ? HCI_RX_IDLE : HCI_RX_ERROR;
		if (type == HCI_EVENT_PKT) {
			if (!h4_read(&event->code, 1, deadline) || !h4_read(&event->length, 1, deadline))
				return HCI_RX_ERROR;
			if (!h4_read(event->data, event->length, deadline))
				return HCI_RX_ERROR;
			if (event->code == HCI_EV_CMD_COMPLETE || event->code == HCI_EV_CMD_STATUS)
				command_pending = false;
			return HCI_EVENT;
		}
		if (type == HCI_ACLDATA_PKT) {
			if (!acl || !h4_read((uint8_t *) acl, offsetof(struct hci_acl, data), deadline))
				return HCI_RX_ERROR;
			if (acl->length > sizeof(acl->data) || !h4_read(acl->data, acl->length, deadline))
				return HCI_RX_ERROR;
			return HCI_ACL;
		}
		if (!hcill_handle(type))
			return HCI_RX_ERROR;
		if (asleep && command_pending && !hcill_resume_command(deadline))
			return HCI_RX_ERROR;
	}
	return HCI_RX_IDLE;
}
