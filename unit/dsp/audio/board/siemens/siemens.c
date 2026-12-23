#include <pmb887x.h>

#ifdef BOARD_AUDIO_SCRIPT
#include <cpu.h>
#include <gpio.h>
#include <stopwatch.h>
#include <string.h>
#include <gen/dsp.h>
#include <gen/peripheral/pmic/D1094XX.h>
#include <siemens/audio-route.h>
#include <siemens/pasic.h>

#include "dsp/audio/board.h"
#include "dsp/audio/board/siemens/commands.h"
#include "dsp/audio/pcm.h"
#include "dsp/audio/recorder.h"
#include "dsp/dsp-hw.h"
#include "test.h"

#ifdef PMB8875
#define I2S_SAMPLE_RATE_HZ	8000
#define I2S_STEREO			false
#define PCM_PIPE			1
#else
#define I2S_SAMPLE_RATE_HZ	44100
#define I2S_STEREO			true
#define PCM_PIPE			2
#endif
#define AFE_SAMPLE_RATE_HZ	8000
#define BT_SAMPLE_RATE_HZ	8000
/*
 * The EL71 Add entry converts PCM to 32 kHz, which the 8 kHz AFE of a real EL71 plays four times too slow.
 * Its 32 kHz row bypasses the converter; the firmware itself selects the row of the real PCM rate (a0512e44).
 */
#define AFE_ADD_RATE_HZ		32000
#define PCM0_RESPONSE_FLAG	BIT(8)
#define RECORD_START_GAIN	0x7FFF
#define VM_PARAMS_WORDS		6
#define PCM_CONFIG_WORDS_MAX	8
#define HARDWARE_VOLUME_STEP	1

enum pcm_channel {
	PCM_CHANNEL_0,
	PCM_CHANNEL_1,
};

enum pcm_config_word {
	PCM_CONFIG_WORDS,
	PCM_CONFIG_ADDRESS,
	PCM_CONFIG_ACTIVE,
};

struct pcm_config {
	uint16_t args[PCM_CONFIG_WORDS_MAX];
	uint8_t count;
};

static const uint16_t PCM_COMMANDS[] = {
	[PCM_CHANNEL_0] = SIEMENS_AUDIO_COMMAND_DCONF_PCMA,
	[PCM_CHANNEL_1] = SIEMENS_AUDIO_COMMAND_USER_15,
};

#ifdef PMB8875
#define DCONF_2S_MODE_WORD	2
#define DCONF_2S_MODE_PLAY	3
#define DCONF_2S_WORDS		11

static uint16_t dconf_2s_profile[DCONF_2S_WORDS];
#else
/* DConf2S parameter words by profile mode, as the DSP 0801 dispatcher reads them. */
static const uint8_t DCONF_2S_WORDS[] = { 11, 11, 20, 20, 20, 16, 16, 25 };
#endif

/* The recorder start replaces the first DSetVmPar word. */
enum record_start_word {
	RECORD_WORD_FORMAT,
	RECORD_WORD_GAIN,
	RECORD_WORD_VM_PARAMS,
};

#define RECORD_START_WORDS	(RECORD_WORD_VM_PARAMS + VM_PARAMS_WORDS - 1)

static const uint16_t RECORD_STOP[] = { DSP_SIEMENS_VM_MODE_OFF };

static struct pcm_config pcm_configs[ARRAY_SIZE(PCM_COMMANDS)];
static uint16_t vm_params[VM_PARAMS_WORDS];
static bool output_stereo;
static bool afe_recording;

const char *audio_board_get_name(void) {
	return BOARD_NAME;
}

bool audio_board_configure_clocks(void) {
#ifdef PMB8875
	CGU_OSC |= CGU_OSC_PLL_POWER_UP;
	stopwatch_t start = stopwatch_get();
	while ((CGU_STAT & CGU_STAT_LOCK) == 0) {
		if (stopwatch_elapsed_ms(start) >= 100)
			return false;
		test_watchdog_serve();
	}
	CGU_OSC |= CGU_OSC_PLL_BYPASS_N;
	CGU_CON2 = (CGU_CON2 & ~(CGU_CON2_DSP_CLKSEL | CGU_CON2_MS_CLKSEL)) |
		CGU_CON2_DSP_CLKSEL_PLL | CGU_CON2_MS_CLKSEL_PLL;
	stopwatch_update();

	printf("# Audio clocks: PLL=%lu Hz, DSP=%lu Hz, mixed-signal=%lu Hz\n",
		cpu_get_pll_freq(), cpu_get_dsp_freq(), cpu_get_ms_freq());
	return cpu_get_pll_freq() == 104000000 &&
		cpu_get_dsp_freq() == 104000000 && cpu_get_ms_freq() == 104000000;
#else
	uint32_t pll_mask = CGU_OSC_NDIV | CGU_OSC_MDIV |
		CGU_OSC_PLL_POWER_UP | CGU_OSC_PLL_BYPASS_N;
	uint32_t osc = (CGU_OSC & ~pll_mask) | (3 << CGU_OSC_NDIV_SHIFT);

	CGU_CON1 &= ~(CGU_CON1_AHB_CLKSEL | CGU_CON1_FSYS_CLKSEL);
	CGU_OSC = osc;
	CGU_OSC = osc | CGU_OSC_PLL_POWER_UP;
	stopwatch_t start = stopwatch_get();
	while ((CGU_STAT & CGU_STAT_LOCK) == 0) {
		if (stopwatch_elapsed_ms(start) >= 100)
			return false;
		test_watchdog_serve();
	}
	CGU_OSC = osc | CGU_OSC_PLL_POWER_UP | CGU_OSC_PLL_BYPASS_N;
	if (cpu_get_pll_freq() != 104000000)
		return false;

	CGU_CON0 = (CGU_CON0 & ~CGU_CON0_PHASE1_CONFIG) |
		(0x0B << CGU_CON0_PHASE1_CONFIG_SHIFT);
	CGU_OSC |= CGU_OSC_PHASE1_POWER_UP | CGU_OSC_PHASE1_BYPASS_N;
	CGU_CON2 = (CGU_CON2 & ~(CGU_CON2_MS_CLKSEL | CGU_CON2_DSP_CLKSEL)) |
		CGU_CON2_MS_CLKSEL_PLL | CGU_CON2_DSP_CLKSEL_PHASE1;
	stopwatch_update();

	printf("# Audio clocks: PLL=%lu Hz, fSYS=%lu Hz, DSP=%lu Hz\n",
		cpu_get_pll_freq(), cpu_get_sys_freq(), cpu_get_dsp_freq());
	return cpu_get_dsp_freq() == 138666666;
#endif
}

bool audio_board_has_mask_rom(uint16_t mask_id) {
	const struct audio_script *script = audio_route_get_script();
	return script != NULL && audio_script_get_mask_rom(script) == mask_id;
}

uint32_t audio_output_get_rate_hz(enum audio_output output) {
	switch (output) {
		case AUDIO_OUTPUT_I2S:
			return I2S_SAMPLE_RATE_HZ;
		case AUDIO_OUTPUT_AFE:
			return AFE_SAMPLE_RATE_HZ;
		case AUDIO_OUTPUT_BT:
			return BT_SAMPLE_RATE_HZ;
	}
	return 0;
}

static bool pcm_command_execute(enum pcm_channel channel, uint16_t active) {
	struct pcm_config *config = &pcm_configs[channel];
	uint16_t args[PCM_CONFIG_WORDS_MAX];

	memcpy(args, config->args, sizeof(args));
	args[PCM_CONFIG_ACTIVE] = active;
	return dsp_siemens_cmd_exec(PCM_PIPE, PCM_COMMANDS[channel], args, config->count);
}

static bool pcm_configure(enum pcm_channel channel, const struct audio_script_command *command) {
	struct pcm_config *config = &pcm_configs[channel];

	if (command->count <= PCM_CONFIG_ACTIVE || command->count > PCM_CONFIG_WORDS_MAX)
		return false;
	memcpy(config->args, command->args, command->count * sizeof(command->args[0]));
	config->count = command->count;
#ifdef PMB8875
	return pcm_command_execute(channel, config->args[PCM_CONFIG_ACTIVE]);
#else
	return pcm_command_execute(channel, 0);
#endif
}

#ifdef PMB8875
/* The CX75 player (a096ef1c) starts PCM0 by repeating the route's DConf2S profile in play mode. */
static bool pcm0_start(void) {
	uint16_t profile[DCONF_2S_WORDS];

	memcpy(profile, dconf_2s_profile, sizeof(profile));
	profile[DCONF_2S_MODE_WORD] = DCONF_2S_MODE_PLAY;
	return dsp_siemens_cmd_exec(1, SIEMENS_AUDIO_COMMAND_DCONF_2S, profile, ARRAY_SIZE(profile));
}
#else
static bool pcm0_start(void) {
	return pcm_command_execute(PCM_CHANNEL_0, pcm_configs[PCM_CHANNEL_0].args[PCM_CONFIG_ACTIVE]);
}
#endif

static bool dsp_script_command_execute(const struct audio_script_command *command) {
	const uint16_t *args = command->args;

	switch (command->opcode) {
		case AUDIO_SCRIPT_OP_DCONF_AUX:
			return dsp_siemens_cmd_exec(2, SIEMENS_AUDIO_COMMAND_DCONF_AUX, args, command->count);
#ifdef PMB8875
		case AUDIO_SCRIPT_OP_DCONF_2S:
			if (command->count < DCONF_2S_WORDS)
				return false;
			memcpy(dconf_2s_profile, args, sizeof(dconf_2s_profile));
			return dsp_siemens_cmd_exec(1, SIEMENS_AUDIO_COMMAND_DCONF_2S, args, DCONF_2S_WORDS);
#else
		case AUDIO_SCRIPT_OP_DCONF_2S: {
			uint8_t mode = args[1] & 0xF;
			if (mode >= ARRAY_SIZE(DCONF_2S_WORDS))
				return false;
			return dsp_siemens_cmd_exec(1, SIEMENS_AUDIO_COMMAND_DCONF_2S, args, DCONF_2S_WORDS[mode]);
		}
#endif
		case AUDIO_SCRIPT_OP_DCONF_PCM_A:
			return pcm_configure(PCM_CHANNEL_0, command);
		case AUDIO_SCRIPT_OP_DUSER_15:
			return pcm_configure(PCM_CHANNEL_1, command);
		case AUDIO_SCRIPT_OP_DUSER_14:
			return dsp_siemens_cmd_exec(2, SIEMENS_AUDIO_COMMAND_USER_14, args, command->count);
		/* The firmware keeps DSetVmPar for the recorders instead of sending it (a04ad2bc). */
		case AUDIO_SCRIPT_OP_DSET_VM_PAR:
			if (command->count != VM_PARAMS_WORDS)
				return false;
			memcpy(vm_params, args, sizeof(vm_params));
			return true;
		case AUDIO_SCRIPT_OP_DAFE_VRX1:
		case AUDIO_SCRIPT_OP_DAFE_VRX2:
		case AUDIO_SCRIPT_OP_DAFE_VTX:
		case AUDIO_SCRIPT_OP_DAFE_RING: {
			uint16_t afe_register = 3 + (command->opcode - AUDIO_SCRIPT_OP_DAFE_VRX1);
			const uint16_t UPDATE[] = { afe_register, args[0], args[1] };
			return dsp_siemens_cmd_exec(1, SIEMENS_AUDIO_COMMAND_UPDATE_AFE, UPDATE, ARRAY_SIZE(UPDATE));
		}
		default:
			return dsp_siemens_cmd_exec(1, command->opcode, args, command->count);
	}
}

static void route_trace(const struct audio_script_command *command, enum audio_route_command_result result) {
	static const char *const RESULTS[] = {
		[AUDIO_ROUTE_COMMAND_EXECUTED] = "",
		[AUDIO_ROUTE_COMMAND_SKIPPED] = " (skipped)",
		[AUDIO_ROUTE_COMMAND_FAILED] = " (failed)",
	};

	printf("# Audio route: %s", audio_script_get_opcode_name(command->opcode));
	for (size_t i = 0; i < command->count; i++)
		printf(" %04X", command->args[i]);
	printf("%s\n", RESULTS[result]);
}

static const char *route_status_get_name(enum audio_route_status status) {
	switch (status) {
		case AUDIO_ROUTE_STATUS_OK:
			return "ok";
		case AUDIO_ROUTE_STATUS_NO_SCRIPT:
			return "the board has no routing script";
		case AUDIO_ROUTE_STATUS_NO_PMIC:
			return "no supported PASIC";
		case AUDIO_ROUTE_STATUS_UNSUPPORTED:
			return "the script does not support the scenario";
		case AUDIO_ROUTE_STATUS_COMMAND_FAILED:
			return "a script command failed";
		case AUDIO_ROUTE_STATUS_CORRUPT_SCRIPT:
			return "the script is corrupt";
	}
	return "unknown";
}

static bool route_open(enum audio_route_scenario scenario, uint32_t sample_rate_hz, bool stereo) {
	struct audio_route_config config = {
		.scenario = scenario,
		.sample_rate_hz = sample_rate_hz,
		.stereo = stereo,
		.dsp_execute = dsp_script_command_execute,
		.trace = route_trace,
	};
	uint8_t max_step = audio_route_get_max_volume_step(&config);
	config.volume_step = test_is_qemu() ? max_step : HARDWARE_VOLUME_STEP;
	printf("# Audio route: %s script, volume step %u of %u\n",
		BOARD_AUDIO_SCRIPT, config.volume_step, max_step);

	output_stereo = stereo;
	memset(pcm_configs, 0, sizeof(pcm_configs));
	memset(vm_params, 0, sizeof(vm_params));
	enum audio_route_status status = audio_route_open(&config);
	uint8_t identification = 0;
	pasic_register_read(D1094XX_IDENTIFICATION, &identification);
	printf("# Audio route: PASIC identification %02X, %s\n", identification, route_status_get_name(status));
	return status == AUDIO_ROUTE_STATUS_OK;
}

static void i2s_pins_configure(void) {
	gpio_init_output(GPIO_I2S2_CLK0, GPIO_OS_ALT0, GPIO_PS_ALT, false,
		GPIO_PPEN_PUSHPULL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OUTPUT_ENABLED);
#ifdef PMB8875
	gpio_init_input(GPIO_I2S2_RX, GPIO_IS_ALT0, GPIO_PS_ALT, GPIO_PDPU_PULLUP, GPIO_ENAQ_OFF);
#else
	gpio_init_input(GPIO_I2S2_RX, GPIO_IS_ALT0, GPIO_PS_ALT, GPIO_PDPU_PULLUP, GPIO_ENAQ_ON);
#endif
	gpio_init_output(GPIO_I2S2_TX, GPIO_OS_ALT0, GPIO_PS_ALT, false,
		GPIO_PPEN_PUSHPULL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OUTPUT_ENABLED);
	gpio_init_output(GPIO_I2S2_WA0, GPIO_OS_ALT0, GPIO_PS_ALT, false,
		GPIO_PPEN_PUSHPULL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OUTPUT_ENABLED);
#ifndef PMB8875
	gpio_init_output(GPIO_I2S2_CLK1, GPIO_OS_ALT0, GPIO_PS_ALT, false,
		GPIO_PPEN_PUSHPULL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OUTPUT_ENABLED);
	gpio_init_output(GPIO_I2S2_WA1, GPIO_OS_ALT0, GPIO_PS_ALT, false,
		GPIO_PPEN_PUSHPULL, GPIO_PDPU_PULLUP, GPIO_ENAQ_OUTPUT_ENABLED);
#endif
}

static bool i2s_route_open(void) {
	i2s_pins_configure();
	return route_open(AUDIO_ROUTE_SPEAKER_MEDIA, I2S_SAMPLE_RATE_HZ, I2S_STEREO);
}

static void afe_power_up(void) {
	ADC_CLC = (1 << MOD_CLC_RMC_SHIFT) | MOD_CLC_EDIS;
	ADC_ANA_CTRL |= ADC_ANA_CTRL_BG_PWUP;
	stopwatch_usleep_wd(150);
}

static void afe_power_down(void) {
	ADC_ANA_CTRL &= ~ADC_ANA_CTRL_BG_PWUP;
	ADC_CLC = MOD_CLC_DISR;
}

static bool afe_route_open(void) {
	afe_power_up();
	if (!route_open(AUDIO_ROUTE_SPEAKER_CALL, AFE_SAMPLE_RATE_HZ, false))
		return false;

	enum audio_route_status status = audio_route_add_media(AFE_ADD_RATE_HZ);
	printf("# Audio route: media added, %s\n", route_status_get_name(status));
	return status == AUDIO_ROUTE_STATUS_OK;
}

/* As with a Bluetooth headset in a call: the voice band goes to the PCM interface and PCM0 is mixed into it. */
static bool bt_route_open(void) {
	if (!route_open(AUDIO_ROUTE_BT_CALL, BT_SAMPLE_RATE_HZ, false))
		return false;

	enum audio_route_status status = audio_route_add_media(BT_SAMPLE_RATE_HZ);
	printf("# Audio route: media added, %s\n", route_status_get_name(status));
	return status == AUDIO_ROUTE_STATUS_OK;
}

bool audio_output_configure(enum audio_output output) {
	bool opened = false;
	switch (output) {
		case AUDIO_OUTPUT_I2S:
			opened = i2s_route_open();
			break;
		case AUDIO_OUTPUT_AFE:
			opened = afe_route_open();
			break;
		case AUDIO_OUTPUT_BT:
			opened = bt_route_open();
			break;
	}
	return opened && pcm_configs[PCM_CHANNEL_0].args[PCM_CONFIG_ACTIVE] != 0;
}

bool audio_output_play(
	enum audio_output output,
	const struct dsp_audio_pcm *pcm,
	size_t total_frames,
	size_t *frames_played
) {
	const struct pcm_config *config = &pcm_configs[PCM_CHANNEL_0];

	*frames_played = 0;
	if (pcm->sample_count == 0)
		return false;
	if (pcm->sample_rate_hz != audio_output_get_rate_hz(output))
		return false;
	if (total_frames == 0)
		return false;

	const struct pcm_shared_ring RING = {
		.buffer = dsp_hw_shared_memory + (config->args[PCM_CONFIG_ADDRESS] - TEAK_SHARED_RAM_BASE),
		.buffer_word_count = config->args[PCM_CONFIG_WORDS],
		.channel_count = output_stereo ? 2 : 1,
		.source_frame_step = 1,
		.response_flag = PCM0_RESPONSE_FLAG,
		.request_timeout_ms = 1000,
		.start = pcm0_start,
	};
	if (!pcm_shared_ring_play(&RING, pcm, total_frames))
		return false;

	*frames_played = total_frames;
	return true;
}

bool audio_output_stop(enum audio_output output) {
	bool stopped = pcm_command_execute(PCM_CHANNEL_0, 0);
	bool closed = audio_route_close() == AUDIO_ROUTE_STATUS_OK;

	if (output == AUDIO_OUTPUT_AFE)
		afe_power_down();
	return stopped && closed;
}

static bool input_route_open(enum audio_input input) {
	if (input == AUDIO_INPUT_BT)
		return route_open(AUDIO_ROUTE_BT_CALL, DSP_RECORDER_SAMPLE_RATE_HZ, false);
#ifdef BOARD_MICROPHONE_PINS_A_MICP1
	afe_power_up();
	afe_recording = true;
#else
	i2s_pins_configure();
#endif
	return route_open(AUDIO_ROUTE_MIC_RECORD, DSP_RECORDER_SAMPLE_RATE_HZ, false);
}

bool audio_input_start(enum audio_input input, const struct dsp_recorder *recorder) {
	if (!input_route_open(input))
		return false;

	uint16_t start[RECORD_START_WORDS] = {
		[RECORD_WORD_FORMAT] = recorder->vm_mode,
		[RECORD_WORD_GAIN] = RECORD_START_GAIN,
	};
	memcpy(&start[RECORD_WORD_VM_PARAMS], &vm_params[1], (VM_PARAMS_WORDS - 1) * sizeof(vm_params[0]));
	printf("# Recorder start: DConfAux");
	for (size_t i = 0; i < ARRAY_SIZE(start); i++)
		printf(" %04X", start[i]);
	printf("\n");
	dsp_recorder_reset(recorder);
	return dsp_siemens_cmd_exec(2, SIEMENS_AUDIO_COMMAND_DCONF_AUX, start, ARRAY_SIZE(start));
}

bool audio_input_stop(void) {
	bool stopped = dsp_siemens_cmd_exec(2, SIEMENS_AUDIO_COMMAND_DCONF_AUX, RECORD_STOP, ARRAY_SIZE(RECORD_STOP));
	bool closed = audio_route_close() == AUDIO_ROUTE_STATUS_OK;

	if (afe_recording)
		afe_power_down();
	afe_recording = false;
	return stopped && closed;
}
#endif
