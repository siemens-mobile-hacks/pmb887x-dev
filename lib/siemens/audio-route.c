#include <pmb887x.h>
#include <string.h>
#include <stopwatch.h>
#include <gen/peripheral/pmic/D1094XX.h>

#include "audio-route.h"
#include "pasic.h"

#define AUDIO_ROUTE_VOLUME_STEP_MAX	15
#define SUPPLY_MICBIAS				18

#ifdef BOARD_AUDIO_SCRIPT
__asm__(
	".section .rodata.audio_route_script, \"a\"\n"
	".balign 4\n"
	"audio_route_script_words:\n"
	".incbin \"" SIEMENS_AUDIO_SCRIPT_DIR "/" BOARD_AUDIO_SCRIPT ".bin\"\n"
	"audio_route_script_words_end:\n"
	".previous\n"
);
extern const uint16_t audio_route_script_words[];
extern const uint16_t audio_route_script_words_end[];
#endif

enum pmb8876_selector {
	PMB8876_SELECTOR_ACTION = 2,
	PMB8876_SELECTOR_FORMAT = 3,
	PMB8876_SELECTOR_MMI_OPT = 4,
	PMB8876_SELECTOR_WIRED_ACC = 5,
	PMB8876_SELECTOR_BT_ACC = 6,
	PMB8876_SELECTOR_ASP = 7,
	PMB8876_SELECTOR_VOLUME = 9,
	PMB8876_SELECTOR_SM_VOICE = 10,
	PMB8876_SELECTOR_SAMPLE_CHN = 15,
};

enum pmb8875_selector {
	PMB8875_SELECTOR_WIRED_ACC = 1,
	PMB8875_SELECTOR_MMI_OPT = 4,
	PMB8875_SELECTOR_DL_DEST = 5,
	PMB8875_SELECTOR_DL_PCM0_S = 6,
	PMB8875_SELECTOR_UL_SOURCE = 7,
	PMB8875_SELECTOR_AUDIO_MODE = 8,
	PMB8875_SELECTOR_VOICE_MEMO = 9,
	PMB8875_SELECTOR_MIC_MUTE = 11,
	PMB8875_SELECTOR_VOL_SPEECH = 14,
	PMB8875_SELECTOR_VOL_PLAYER = 15,
	PMB8875_SELECTOR_SM_VOICE = 16,
	PMB8875_SELECTOR_SM_PCM0 = 17,
	PMB8875_SELECTOR_CHN_PCM0 = 19,
	PMB8875_SELECTOR_ASP = 20,
};

enum pmb8876_action {
	PMB8876_ACTION_PLAY_SPK,
	PMB8876_ACTION_PLAY_WIRED,
	PMB8876_ACTION_PLAY_BT_SCO,
	PMB8876_ACTION_RECORD = 6,
};

enum pmb8876_format {
	PMB8876_FORMAT_CALL = 1,
	PMB8876_FORMAT_AMR = 2,
	PMB8876_FORMAT_PCM0 = 10,
};

enum mmi_opt {
	MMI_OPT_STDD_HAND = 0,
	MMI_OPT_STD_HDSFRE = 2,
};

enum pmb8875_audio_mode {
	PMB8875_AUDIO_MODE_CALL = 1,
	PMB8875_AUDIO_MODE_RINGING = 3,
	PMB8875_AUDIO_MODE_VM_ONLY = 5,
};

enum pmb8875_sm_voice {
	PMB8875_SM_VOICE_VB08,
	PMB8875_SM_VOICE_VB16,
};

enum pmb8875_dl_dest {
	PMB8875_DL_DEST_SPEAKER = 1,
	PMB8875_DL_DEST_WIRE = 3,
};

#define PMB8876_ASP_QUERY			2
#define PMB8875_DL_PCM0_S_MP3_AAC	1
#define PMB8875_UL_SOURCE_INT_MIC	1
#define PMB8875_VOICE_MEMO_REC_AMR	1
#define PMB8875_MIC_MUTE_OFF		1
#define PMB8875_ASP_OFF				1
#define WIRED_ACC_HSET_ST			8
#define BT_ACC_HSET_BT				4

static const uint32_t SAMPLE_RATES_HZ[] = { 8000, 11025, 12000, 16000, 22050, 24000, 32000, 44100, 48000 };

static struct audio_script audio_route_script;
static struct audio_route_config audio_route_config;
static uint8_t audio_route_asp;

const struct audio_script *audio_route_get_script(void) {
#ifdef BOARD_AUDIO_SCRIPT
	if (audio_route_script.words == NULL) {
		size_t word_count = audio_route_script_words_end - audio_route_script_words;
		if (!audio_script_init(&audio_route_script, audio_route_script_words, word_count))
			return NULL;
	}
	return &audio_route_script;
#else
	return NULL;
#endif
}

static bool audio_route_selectors_set(uint8_t *selectors, const struct audio_route_config *config) {
	size_t rate_index = 0;
	while (rate_index < ARRAY_SIZE(SAMPLE_RATES_HZ) && SAMPLE_RATES_HZ[rate_index] != config->sample_rate_hz)
		rate_index++;
	if (rate_index == ARRAY_SIZE(SAMPLE_RATES_HZ))
		return false;

	bool is_record = config->scenario == AUDIO_ROUTE_MIC_RECORD;
	bool is_headset = config->scenario == AUDIO_ROUTE_HEADSET_MEDIA;
	bool is_earpiece = config->scenario == AUDIO_ROUTE_EARPIECE_CALL;
	bool is_bt = config->scenario == AUDIO_ROUTE_BT_CALL || config->scenario == AUDIO_ROUTE_BT_MEDIA;
	bool is_call = is_earpiece || config->scenario == AUDIO_ROUTE_SPEAKER_CALL || config->scenario == AUDIO_ROUTE_BT_CALL;
	memset(selectors, 0, AUDIO_SCRIPT_SELECTORS_MAX);
	if (audio_route_script.format == AUDIO_SCRIPT_FORMAT_PMB8876) {
		if (is_record) {
			selectors[PMB8876_SELECTOR_ACTION] = PMB8876_ACTION_RECORD;
			selectors[PMB8876_SELECTOR_FORMAT] = PMB8876_FORMAT_AMR;
		} else {
			if (is_bt) {
				selectors[PMB8876_SELECTOR_ACTION] = PMB8876_ACTION_PLAY_BT_SCO;
			} else if (is_headset) {
				selectors[PMB8876_SELECTOR_ACTION] = PMB8876_ACTION_PLAY_WIRED;
			} else {
				selectors[PMB8876_SELECTOR_ACTION] = PMB8876_ACTION_PLAY_SPK;
			}
			selectors[PMB8876_SELECTOR_FORMAT] = is_call ? PMB8876_FORMAT_CALL : PMB8876_FORMAT_PCM0;
		}
		selectors[PMB8876_SELECTOR_MMI_OPT] = is_earpiece ? MMI_OPT_STDD_HAND : MMI_OPT_STD_HDSFRE;
		selectors[PMB8876_SELECTOR_WIRED_ACC] = is_headset ? WIRED_ACC_HSET_ST : 0;
		selectors[PMB8876_SELECTOR_BT_ACC] = is_bt ? BT_ACC_HSET_BT : 0;
		selectors[PMB8876_SELECTOR_ASP] = audio_route_asp;
		selectors[PMB8876_SELECTOR_VOLUME] = config->volume_step;
		selectors[PMB8876_SELECTOR_SM_VOICE] = rate_index;
		selectors[PMB8876_SELECTOR_SAMPLE_CHN] = config->stereo;
	} else if (is_bt) {
		return false;
	} else if (is_record) {
		if (config->sample_rate_hz != 8000)
			return false;
		selectors[PMB8875_SELECTOR_MMI_OPT] = MMI_OPT_STDD_HAND;
		selectors[PMB8875_SELECTOR_UL_SOURCE] = PMB8875_UL_SOURCE_INT_MIC;
		selectors[PMB8875_SELECTOR_AUDIO_MODE] = PMB8875_AUDIO_MODE_VM_ONLY;
		selectors[PMB8875_SELECTOR_VOICE_MEMO] = PMB8875_VOICE_MEMO_REC_AMR;
		selectors[PMB8875_SELECTOR_MIC_MUTE] = PMB8875_MIC_MUTE_OFF;
		selectors[PMB8875_SELECTOR_VOL_PLAYER] = config->volume_step;
		selectors[PMB8875_SELECTOR_SM_VOICE] = PMB8875_SM_VOICE_VB08;
		selectors[PMB8875_SELECTOR_ASP] = PMB8875_ASP_OFF;
	} else if (is_call) {
		if (config->sample_rate_hz != 8000 && config->sample_rate_hz != 16000)
			return false;
		selectors[PMB8875_SELECTOR_MMI_OPT] = is_earpiece ? MMI_OPT_STDD_HAND : MMI_OPT_STD_HDSFRE;
		selectors[PMB8875_SELECTOR_DL_DEST] = PMB8875_DL_DEST_SPEAKER;
		selectors[PMB8875_SELECTOR_UL_SOURCE] = PMB8875_UL_SOURCE_INT_MIC;
		selectors[PMB8875_SELECTOR_AUDIO_MODE] = PMB8875_AUDIO_MODE_CALL;
		selectors[PMB8875_SELECTOR_MIC_MUTE] = PMB8875_MIC_MUTE_OFF;
		selectors[PMB8875_SELECTOR_VOL_SPEECH] = config->volume_step;
		selectors[PMB8875_SELECTOR_SM_VOICE] = config->sample_rate_hz == 8000 ? PMB8875_SM_VOICE_VB08 :
			PMB8875_SM_VOICE_VB16;
		selectors[PMB8875_SELECTOR_ASP] = PMB8875_ASP_OFF;
	} else {
		selectors[PMB8875_SELECTOR_WIRED_ACC] = is_headset ? WIRED_ACC_HSET_ST : 0;
		selectors[PMB8875_SELECTOR_DL_DEST] = is_headset ? PMB8875_DL_DEST_WIRE : PMB8875_DL_DEST_SPEAKER;
		selectors[PMB8875_SELECTOR_DL_PCM0_S] = PMB8875_DL_PCM0_S_MP3_AAC;
		selectors[PMB8875_SELECTOR_AUDIO_MODE] = PMB8875_AUDIO_MODE_RINGING;
		selectors[PMB8875_SELECTOR_MIC_MUTE] = PMB8875_MIC_MUTE_OFF;
		selectors[PMB8875_SELECTOR_VOL_PLAYER] = config->volume_step;
		selectors[PMB8875_SELECTOR_SM_PCM0] = rate_index;
		selectors[PMB8875_SELECTOR_CHN_PCM0] = config->stereo;
		selectors[PMB8875_SELECTOR_ASP] = PMB8875_ASP_OFF;
	}
	return true;
}

static bool audio_route_pmic_execute(const struct audio_script_command *command) {
	const uint16_t *args = command->args;

	switch (command->opcode) {
		case AUDIO_SCRIPT_OP_ASET_AMP_G:
			return pasic_amplifier_gain_set(args[0], args[1]);
		case AUDIO_SCRIPT_OP_ACTRL_PP_AM:
			return pasic_push_pull_set(args[0], args[1] == 1, args[2]);
		case AUDIO_SCRIPT_OP_ACCK_CTRL:
			return pasic_click_configure(args[0], args[1], args[2]);
		case AUDIO_SCRIPT_OP_ASWIT_MUX:
			return pasic_switch_mux_set(args[0], args[1]);
		case AUDIO_SCRIPT_OP_ASET_ADC_SR:
			return pasic_adc_sample_rate_set(args[0]);
		case AUDIO_SCRIPT_OP_ASET_DAC_SR:
			return pasic_dac_sample_rate_set(args[0]);
		case AUDIO_SCRIPT_OP_ASET_VOLT:
			return args[0] == SUPPLY_MICBIAS && pasic_micbias_set(args[1] != 0);
		case AUDIO_SCRIPT_OP_ACON_MODE_S:
			return pasic_register_write(D1094XX_STEREO_MODE, args[0]);
		case AUDIO_SCRIPT_OP_ASET_MUX_I:
			return pasic_register_write(D1094XX_MUX_INPUT, args[0]);
		case AUDIO_SCRIPT_OP_AMONO_CTRL:
			return pasic_register_write(D1094XX_MONO_CONTROL, args[0]);
		case AUDIO_SCRIPT_OP_AST_CTRL:
			return pasic_register_write(D1094XX_STEREO_CONTROL, args[0]);
		case AUDIO_SCRIPT_OP_AADC_CTRL:
			return pasic_register_write(D1094XX_ADC_CONTROL, args[0]);
		case AUDIO_SCRIPT_OP_ADAC_CTRL:
			return pasic_register_write(D1094XX_DAC_CONTROL, args[0]);
		case AUDIO_SCRIPT_OP_AI2S_RX_C:
			return pasic_register_write(D1094XX_I2S_RX_CONTROL, args[0]);
		case AUDIO_SCRIPT_OP_AI2S_TX_C:
			return pasic_register_write(D1094XX_I2S_TX_CONTROL, args[0]);
		default:
			return false;
	}
}

static enum audio_route_command_result audio_route_command_execute(const struct audio_script_command *command) {
	bool is_pmic = command->opcode >= AUDIO_SCRIPT_OP_ASET_AMP_G && command->opcode <= AUDIO_SCRIPT_OP_AI2S_TX_C;
	if (is_pmic)
		return audio_route_pmic_execute(command) ? AUDIO_ROUTE_COMMAND_EXECUTED : AUDIO_ROUTE_COMMAND_FAILED;

	bool is_filter_set = command->opcode >= AUDIO_SCRIPT_OP_FILTER_SET_FIRST &&
		command->opcode <= AUDIO_SCRIPT_OP_FILTER_SET_LAST;
	if (is_filter_set)
		return AUDIO_ROUTE_COMMAND_SKIPPED;

	switch (command->opcode) {
		case AUDIO_SCRIPT_OP_WAIT_MS:
			stopwatch_usleep_wd(command->args[0] * 1000);
			return AUDIO_ROUTE_COMMAND_EXECUTED;
		case AUDIO_SCRIPT_OP_DCONF_AUX:
		case AUDIO_SCRIPT_OP_DCONF_VB_SY:
		case AUDIO_SCRIPT_OP_DSET_VM_PAR:
		case AUDIO_SCRIPT_OP_DCONF_2S:
		case AUDIO_SCRIPT_OP_DSET_VOL:
		case AUDIO_SCRIPT_OP_DSET_SCAL:
		case AUDIO_SCRIPT_OP_DSET_MIC_M:
		case AUDIO_SCRIPT_OP_DCONF_JTAB:
		case AUDIO_SCRIPT_OP_DCONF_LIB:
		case AUDIO_SCRIPT_OP_DCONF_PCM_A:
		case AUDIO_SCRIPT_OP_DUSER_14:
		case AUDIO_SCRIPT_OP_DUSER_15:
		case AUDIO_SCRIPT_OP_DAFE_VRX1:
		case AUDIO_SCRIPT_OP_DAFE_VRX2:
		case AUDIO_SCRIPT_OP_DAFE_VTX:
		case AUDIO_SCRIPT_OP_DAFE_RING:
			if (audio_route_config.dsp_execute == NULL)
				return AUDIO_ROUTE_COMMAND_SKIPPED;
			return audio_route_config.dsp_execute(command) ? AUDIO_ROUTE_COMMAND_EXECUTED : AUDIO_ROUTE_COMMAND_FAILED;
		case AUDIO_SCRIPT_OP_DSET_LEVELS:
		case AUDIO_SCRIPT_OP_EXT_LS_MIC:
		case AUDIO_SCRIPT_OP_EXT_LS:
		case AUDIO_SCRIPT_OP_EXT_MIC:
		case AUDIO_SCRIPT_OP_POST_FILT:
		case AUDIO_SCRIPT_OP_SESSION_VOLUME:
		case AUDIO_SCRIPT_OP_AUDIO_MUTE:
		case AUDIO_SCRIPT_OP_NOP:
			return AUDIO_ROUTE_COMMAND_SKIPPED;
		default:
			return AUDIO_ROUTE_COMMAND_FAILED;
	}
}

static void audio_route_trace(
	const struct audio_script_command *command,
	enum audio_route_command_result result
) {
	if (audio_route_config.trace != NULL)
		audio_route_config.trace(command, result);
}

static enum audio_route_status audio_route_entry_execute(
	const struct audio_route_config *config,
	enum audio_script_entry entry
) {
	struct audio_script_run run;
	struct audio_script_command command;

	if (!audio_route_selectors_set(run.selectors, config))
		return AUDIO_ROUTE_STATUS_UNSUPPORTED;

	enum audio_script_status status = audio_script_start(&run, &audio_route_script, entry);
	while (status == AUDIO_SCRIPT_STATUS_OK) {
		status = audio_script_next(&run, &command);
		if (status != AUDIO_SCRIPT_STATUS_OK)
			break;

		enum audio_route_command_result result = audio_route_command_execute(&command);
		audio_route_trace(&command, result);
		if (result == AUDIO_ROUTE_COMMAND_FAILED)
			return AUDIO_ROUTE_STATUS_COMMAND_FAILED;
	}

	switch (status) {
		case AUDIO_SCRIPT_STATUS_END:
			return AUDIO_ROUTE_STATUS_OK;
		case AUDIO_SCRIPT_STATUS_EXIT:
			audio_route_trace(&command, AUDIO_ROUTE_COMMAND_FAILED);
			return AUDIO_ROUTE_STATUS_UNSUPPORTED;
		case AUDIO_SCRIPT_STATUS_UNSUPPORTED:
			return AUDIO_ROUTE_STATUS_UNSUPPORTED;
		default:
			return AUDIO_ROUTE_STATUS_CORRUPT_SCRIPT;
	}
}

static enum audio_script_status audio_route_entry_scan(
	struct audio_script_run *run,
	const struct audio_route_config *config,
	enum audio_script_entry entry
) {
	struct audio_script_command command;

	if (!audio_route_selectors_set(run->selectors, config))
		return AUDIO_SCRIPT_STATUS_UNSUPPORTED;

	enum audio_script_status status = audio_script_start(run, &audio_route_script, entry);
	while (status == AUDIO_SCRIPT_STATUS_OK)
		status = audio_script_next(run, &command);
	return status;
}

static bool audio_route_asp_select(void) {
	struct audio_script_run run;

	audio_route_asp = PMB8876_ASP_QUERY;
	enum audio_script_status status = audio_route_entry_scan(&run, &audio_route_config, AUDIO_SCRIPT_ENTRY_SET_VOLUME);
	audio_route_asp = status == AUDIO_SCRIPT_STATUS_END && run.asp_query == 0 ? PMB8876_ASP_QUERY : 0;
	return status != AUDIO_SCRIPT_STATUS_CORRUPT;
}

uint8_t audio_route_get_max_volume_step(const struct audio_route_config *config) {
	struct audio_route_config probe = *config;
	struct audio_script_run run;

	if (audio_route_get_script() == NULL)
		return 0;
	for (probe.volume_step = AUDIO_ROUTE_VOLUME_STEP_MAX; probe.volume_step > 0; probe.volume_step--) {
		if (audio_route_entry_scan(&run, &probe, AUDIO_SCRIPT_ENTRY_OPEN) == AUDIO_SCRIPT_STATUS_END)
			break;
	}
	return probe.volume_step;
}

enum audio_route_status audio_route_open(const struct audio_route_config *config) {
	if (audio_route_get_script() == NULL)
		return AUDIO_ROUTE_STATUS_NO_SCRIPT;
	if (!pasic_init())
		return AUDIO_ROUTE_STATUS_NO_PMIC;

	audio_route_config = *config;
	audio_route_asp = 0;
	if (audio_route_script.format == AUDIO_SCRIPT_FORMAT_PMB8876 && !audio_route_asp_select())
		return AUDIO_ROUTE_STATUS_CORRUPT_SCRIPT;

	enum audio_route_status status = audio_route_entry_execute(&audio_route_config, AUDIO_SCRIPT_ENTRY_CLOSE);
	if (status != AUDIO_ROUTE_STATUS_OK)
		return status;
	return audio_route_entry_execute(&audio_route_config, AUDIO_SCRIPT_ENTRY_OPEN);
}

enum audio_route_status audio_route_add_media(uint32_t sample_rate_hz) {
	struct audio_route_config media = audio_route_config;

	media.sample_rate_hz = sample_rate_hz;
	if (media.scenario == AUDIO_ROUTE_BT_CALL) {
		media.scenario = AUDIO_ROUTE_BT_MEDIA;
	} else if (media.scenario != AUDIO_ROUTE_HEADSET_MEDIA) {
		media.scenario = AUDIO_ROUTE_SPEAKER_MEDIA;
	}
	return audio_route_entry_execute(&media, AUDIO_SCRIPT_ENTRY_ADD);
}

enum audio_route_status audio_route_set_volume(uint8_t volume_step) {
	uint8_t previous_step = audio_route_config.volume_step;

	audio_route_config.volume_step = volume_step;
	enum audio_route_status status = audio_route_entry_execute(&audio_route_config, AUDIO_SCRIPT_ENTRY_SET_VOLUME);
	if (status != AUDIO_ROUTE_STATUS_OK)
		audio_route_config.volume_step = previous_step;
	return status;
}

enum audio_route_status audio_route_close(void) {
	return audio_route_entry_execute(&audio_route_config, AUDIO_SCRIPT_ENTRY_CLOSE);
}
