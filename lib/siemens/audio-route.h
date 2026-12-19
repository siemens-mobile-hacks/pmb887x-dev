#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "audio-script.h"

enum audio_route_scenario {
	AUDIO_ROUTE_SPEAKER_MEDIA,
	AUDIO_ROUTE_HEADSET_MEDIA,
	AUDIO_ROUTE_EARPIECE_CALL,
	AUDIO_ROUTE_SPEAKER_CALL,
	AUDIO_ROUTE_MIC_RECORD,
	AUDIO_ROUTE_BT_CALL,
	AUDIO_ROUTE_BT_MEDIA,
};

enum audio_route_status {
	AUDIO_ROUTE_STATUS_OK,
	AUDIO_ROUTE_STATUS_NO_SCRIPT,
	AUDIO_ROUTE_STATUS_NO_PMIC,
	AUDIO_ROUTE_STATUS_UNSUPPORTED,
	AUDIO_ROUTE_STATUS_COMMAND_FAILED,
	AUDIO_ROUTE_STATUS_CORRUPT_SCRIPT,
};

enum audio_route_command_result {
	AUDIO_ROUTE_COMMAND_EXECUTED,
	AUDIO_ROUTE_COMMAND_SKIPPED,
	AUDIO_ROUTE_COMMAND_FAILED,
};

typedef bool (*audio_route_dsp_execute_t)(const struct audio_script_command *command);
typedef void (*audio_route_trace_t)(
	const struct audio_script_command *command,
	enum audio_route_command_result result
);

struct audio_route_config {
	enum audio_route_scenario scenario;
	uint8_t volume_step;
	uint32_t sample_rate_hz;
	bool stereo;
	audio_route_dsp_execute_t dsp_execute;
	audio_route_trace_t trace;
};

const struct audio_script *audio_route_get_script(void);
uint8_t audio_route_get_max_volume_step(const struct audio_route_config *config);
enum audio_route_status audio_route_open(const struct audio_route_config *config);
enum audio_route_status audio_route_add_media(uint32_t sample_rate_hz);
enum audio_route_status audio_route_set_volume(uint8_t volume_step);
enum audio_route_status audio_route_close(void);
