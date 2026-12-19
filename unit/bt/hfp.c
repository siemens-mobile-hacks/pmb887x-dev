#include <string.h>

#include "hfp.h"
#include "sdp.h"
#include "test.h"

#define AT_RESPONSE_SIZE 256
#define AT_TIMEOUT_MS 3000

/* Hands-Free service level connection without optional features: the Audio Gateway answers each command with OK. */
static const char *const SERVICE_LEVEL_COMMANDS[] = {
	"AT+BRSF=0\r",
	"AT+CIND=?\r",
	"AT+CIND?\r",
	"AT+CMER=3,0,0,1\r",
};

static bool hfp_execute(struct rfcomm_session *session, const char *command) {
	if (!rfcomm_write(session, command, strlen(command)))
		return false;

	char response[AT_RESPONSE_SIZE + 1];
	size_t length = 0;
	while (true) {
		size_t received;
		if (length + RFCOMM_FRAME_MTU > AT_RESPONSE_SIZE)
			return false;
		if (!rfcomm_read(session, response + length, RFCOMM_FRAME_MTU, &received, AT_TIMEOUT_MS))
			return false;
		length += received;
		response[length] = 0;
		if (strstr(response, "\r\nOK\r\n"))
			break;
		if (strstr(response, "ERROR")) {
			printf("# AG rejected %.*s\n", (int) strlen(command) - 1, command);
			return false;
		}
	}
	for (const char *line = response; *line;) {
		size_t line_length = strcspn(line, "\r\n");
		bool is_ok = line_length == 2 && !strncmp(line, "OK", 2);
		if (line_length && !is_ok)
			printf("# AG: %.*s\n", (int) line_length, line);
		line += line_length;
		line += strspn(line, "\r\n");
	}
	return true;
}

bool hfp_hf_connect(struct rfcomm_session *session) {
	for (size_t i = 0; i < ARRAY_SIZE(SERVICE_LEVEL_COMMANDS); i++) {
		if (!hfp_execute(session, SERVICE_LEVEL_COMMANDS[i]))
			return false;
	}
	return true;
}

bool hfp_hf_open(struct acl_link *link, struct rfcomm_session *session) {
	uint8_t pin[BT_HOST_REPLY_SIZE];
	USART_RXFCON(USART0) |= USART_RXFCON_RXFFLU;
	printf("# HOST-CMD: BEGIN\n# HOST-CMD: BT_PIN\n# HOST-CMD: END\n");
	if (!test_check("Host starts pairing with a one-time PIN", bt_read_host_reply(pin)))
		return false;
	if (!test_check("Pair with the host and switch encryption on", acl_accept_pairing(link, pin)))
		return false;

	uint8_t channel;
	if (!test_check("SDP finds the RFCOMM channel of the host Audio Gateway",
		sdp_find_rfcomm_channel(link, SDP_HANDSFREE_AUDIO_GATEWAY, &channel))) {
		return false;
	}
	printf("# Audio Gateway RFCOMM channel %u\n", channel);
	if (!test_check("Open the RFCOMM channel to the Audio Gateway", rfcomm_connect(session, link, channel)))
		return false;
	return test_check("Establish the HFP service level connection", hfp_hf_connect(session));
}
