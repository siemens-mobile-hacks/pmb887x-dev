#include <pmb887x.h>
#include <string.h>

#include "audio-script.h"

#define AUDIO_SCRIPT_HEADER_WORDS	0x1B
#define AUDIO_SCRIPT_DSET_SCAL_STEP	6
#define AUDIO_SCRIPT_DSET_SCAL_WORDS	(2 * AUDIO_SCRIPT_DSET_SCAL_STEP)

#define AUDIO_SCRIPT_WORD_COUNT		GENMASK(5, 0)
#define AUDIO_SCRIPT_WORD_ABSOLUTE	BIT(6)
#define AUDIO_SCRIPT_WORD_PACKED	BIT(7)
#define AUDIO_SCRIPT_WORD_OPCODE_SHIFT	9
#define AUDIO_SCRIPT_BRANCH_ITEMS_SHIFT	10
#define AUDIO_SCRIPT_BRANCH_LENGTH	GENMASK(9, 0)

#define AUDIO_SCRIPT_JTAB_GROUP_SHIFT	13
#define AUDIO_SCRIPT_JTAB_INDEX_STEP	0x100
#define AUDIO_SCRIPT_JTAB_BANK_SHIFT	7

static const char *const OPCODE_NAMES[] = {
	[AUDIO_SCRIPT_OP_NO_CMD] = "NoCmd",
	[AUDIO_SCRIPT_OP_POST_FILT] = "PostFilt",
	[AUDIO_SCRIPT_OP_SESSION_VOLUME] = "SetVol",
	[AUDIO_SCRIPT_OP_ASET_AMP_G] = "ASetAmpG",
	[AUDIO_SCRIPT_OP_ACTRL_PP_AM] = "ACtrlPPAm",
	[AUDIO_SCRIPT_OP_ACCK_CTRL] = "ACckCtrl",
	[AUDIO_SCRIPT_OP_ASWIT_MUX] = "ASwitMux",
	[AUDIO_SCRIPT_OP_ASET_ADC_SR] = "ASetAdcSR",
	[AUDIO_SCRIPT_OP_ASET_DAC_SR] = "ASetDacSR",
	[AUDIO_SCRIPT_OP_ACON_MODE_S] = "AConModeS",
	[AUDIO_SCRIPT_OP_ASET_MUX_I] = "ASetMuxI",
	[AUDIO_SCRIPT_OP_AMONO_CTRL] = "AMonoCtrl",
	[AUDIO_SCRIPT_OP_AST_CTRL] = "AStCtrl",
	[AUDIO_SCRIPT_OP_AADC_CTRL] = "AAdcCtrl",
	[AUDIO_SCRIPT_OP_ADAC_CTRL] = "ADacCtrl",
	[AUDIO_SCRIPT_OP_ASET_VOLT] = "ASetVolt",
	[AUDIO_SCRIPT_OP_AI2S_RX_C] = "AI2S_RX_C",
	[AUDIO_SCRIPT_OP_AI2S_TX_C] = "AI2S_TX_C",
	[AUDIO_SCRIPT_OP_DSET_LEVELS] = "DSetLevels",
	[AUDIO_SCRIPT_OP_DCONF_AUX] = "DConfAux",
	[AUDIO_SCRIPT_OP_DSET_VM_PAR] = "DSetVmPar",
	[AUDIO_SCRIPT_OP_DCONF_VB_SY] = "DConfVBSy",
	[AUDIO_SCRIPT_OP_DCONF_2S] = "DConf2S",
	[AUDIO_SCRIPT_OP_DSET_VOL] = "DSetVol",
	[AUDIO_SCRIPT_OP_DSET_SCAL] = "DSetScal",
	[AUDIO_SCRIPT_OP_DSET_MIC_M] = "DSetMicM",
	[AUDIO_SCRIPT_OP_DCONF_JTAB] = "DConfJTab",
	[AUDIO_SCRIPT_OP_DCONF_LIB] = "DConfLib",
	[AUDIO_SCRIPT_OP_DCONF_PCM_A] = "DConfPcmA",
	[AUDIO_SCRIPT_OP_DUSER_14] = "DUser14",
	[AUDIO_SCRIPT_OP_DUSER_15] = "DUser15",
	[AUDIO_SCRIPT_OP_WAIT_MS] = "WaitMS",
	[AUDIO_SCRIPT_OP_EXT_LS_MIC] = "ExtLSMic",
	[AUDIO_SCRIPT_OP_EXIT] = "Exit",
	[AUDIO_SCRIPT_OP_JTAB_RESET] = "JTabReset",
	[AUDIO_SCRIPT_OP_EXT_LS] = "ExtLS",
	[AUDIO_SCRIPT_OP_EXT_MIC] = "ExtMic",
	[AUDIO_SCRIPT_OP_JTAB_BANK] = "JTabBank",
	[AUDIO_SCRIPT_OP_ASP_QUERY] = "Op37",
	[AUDIO_SCRIPT_OP_AUDIO_MUTE] = "AudioMute",
	[AUDIO_SCRIPT_OP_NOP] = "Op39",
	[AUDIO_SCRIPT_OP_DAFE_VRX1] = "DAFE_VRX1",
	[AUDIO_SCRIPT_OP_DAFE_VRX2] = "DAFE_VRX2",
	[AUDIO_SCRIPT_OP_DAFE_VTX] = "DAFE_VTX",
	[AUDIO_SCRIPT_OP_DAFE_RING] = "DAFE_RING",
	[AUDIO_SCRIPT_OP_CALL_FUN_T] = "CallFunT",
	[AUDIO_SCRIPT_OP_CALL_SUB_C] = "CallSubC",
};

static const int8_t PMB8876_ENTRY_INDEXES[] = {
	[AUDIO_SCRIPT_ENTRY_OPEN] = 0,
	[AUDIO_SCRIPT_ENTRY_CLOSE] = 1,
	[AUDIO_SCRIPT_ENTRY_ADD] = 2,
	[AUDIO_SCRIPT_ENTRY_REMOVE] = 3,
	[AUDIO_SCRIPT_ENTRY_SET_VOLUME] = 4,
};

static const int8_t PMB8875_ENTRY_INDEXES[] = {
	[AUDIO_SCRIPT_ENTRY_OPEN] = 0,
	[AUDIO_SCRIPT_ENTRY_CLOSE] = 1,
	[AUDIO_SCRIPT_ENTRY_ADD] = -1,
	[AUDIO_SCRIPT_ENTRY_REMOVE] = -1,
	[AUDIO_SCRIPT_ENTRY_SET_VOLUME] = 2,
};

static const int8_t PMB8875_SINGLE_HWID_ENTRY_INDEXES[] = {
	[AUDIO_SCRIPT_ENTRY_OPEN] = 0,
	[AUDIO_SCRIPT_ENTRY_CLOSE] = 1,
	[AUDIO_SCRIPT_ENTRY_ADD] = -1,
	[AUDIO_SCRIPT_ENTRY_REMOVE] = -1,
	[AUDIO_SCRIPT_ENTRY_SET_VOLUME] = -1,
};

const char *audio_script_get_opcode_name(enum audio_script_opcode opcode) {
	if (opcode >= ARRAY_SIZE(OPCODE_NAMES) || OPCODE_NAMES[opcode] == NULL)
		return "Unknown";
	return OPCODE_NAMES[opcode];
}

static bool audio_script_is_pmb8876(const uint16_t *words) {
	return words[0x15] == 2 && (words[0x17] == 1 || words[0x17] == 2) && words[0x18] == 4;
}

static bool audio_script_is_pmb8875(const uint16_t *words) {
	return words[0x13] == 3 && words[0x15] == 3 && (words[0x16] == 5 || words[0x16] == 0xA);
}

static bool audio_script_is_pmb8875_single_hwid(const uint16_t *words) {
	return words[0x11] == 3 && words[0x13] == 3 && words[0x14] == 8;
}

bool audio_script_init(struct audio_script *script, const uint16_t *words, size_t word_count) {
	if (word_count < AUDIO_SCRIPT_HEADER_WORDS)
		return false;

	script->hwid_count = 2;
	if (audio_script_is_pmb8876(words)) {
		script->format = AUDIO_SCRIPT_FORMAT_PMB8876;
	} else if (audio_script_is_pmb8875(words)) {
		script->format = AUDIO_SCRIPT_FORMAT_PMB8875;
	} else if (audio_script_is_pmb8875_single_hwid(words)) {
		script->format = AUDIO_SCRIPT_FORMAT_PMB8875;
		script->hwid_count = 1;
	} else {
		return false;
	}
	script->words = words;
	script->word_count = word_count;
	return true;
}

static size_t audio_script_get_mask_rom_index(const struct audio_script *script) {
	return 1 + script->hwid_count;
}

uint16_t audio_script_get_mask_rom(const struct audio_script *script) {
	return script->words[audio_script_get_mask_rom_index(script)];
}

static size_t audio_script_get_selector_count(const struct audio_script *script) {
	return script->format == AUDIO_SCRIPT_FORMAT_PMB8876 ? 16 : 22;
}

static enum audio_script_status audio_script_enter(struct audio_script_run *run, size_t pc) {
	const struct audio_script *script = run->script;

	if (run->depth == AUDIO_SCRIPT_DEPTH_MAX || pc >= script->word_count)
		return AUDIO_SCRIPT_STATUS_CORRUPT;

	uint16_t header = script->words[pc++];
	size_t selector = header >> AUDIO_SCRIPT_WORD_OPCODE_SHIFT;
	if (selector >= audio_script_get_selector_count(script))
		return AUDIO_SCRIPT_STATUS_UNSUPPORTED;

	uint8_t value = selector != 0 ? run->selectors[selector] : 0;
	if (selector != 0 && value >= (header & AUDIO_SCRIPT_WORD_COUNT))
		return AUDIO_SCRIPT_STATUS_UNSUPPORTED;

	for (uint8_t i = 0; i < value; i++) {
		if (pc >= script->word_count)
			return AUDIO_SCRIPT_STATUS_CORRUPT;
		uint16_t branch = script->words[pc];
		pc += (branch >> AUDIO_SCRIPT_BRANCH_ITEMS_SHIFT) != 0 ? (branch & AUDIO_SCRIPT_BRANCH_LENGTH) : 1;
	}
	if (pc >= script->word_count)
		return AUDIO_SCRIPT_STATUS_CORRUPT;

	struct audio_script_frame *frame = &run->stack[run->depth++];
	frame->remaining = script->words[pc] >> AUDIO_SCRIPT_BRANCH_ITEMS_SHIFT;
	frame->pc = pc + 1;
	return AUDIO_SCRIPT_STATUS_OK;
}

static const int8_t *audio_script_get_entry_indexes(const struct audio_script *script) {
	if (script->format == AUDIO_SCRIPT_FORMAT_PMB8876)
		return PMB8876_ENTRY_INDEXES;
	return script->hwid_count == 1 ? PMB8875_SINGLE_HWID_ENTRY_INDEXES : PMB8875_ENTRY_INDEXES;
}

enum audio_script_status audio_script_start(
	struct audio_script_run *run,
	const struct audio_script *script,
	enum audio_script_entry entry
) {
	int8_t entry_index = audio_script_get_entry_indexes(script)[entry];
	if (entry_index < 0)
		return AUDIO_SCRIPT_STATUS_UNSUPPORTED;

	run->script = script;
	run->depth = 0;
	run->jtab_bank = 0;
	run->asp_query = 0;
	memset(run->jtab_indices, 0, sizeof(run->jtab_indices));
	size_t entry_base = audio_script_get_mask_rom_index(script) + 1 + AUDIO_SCRIPT_DSET_SCAL_WORDS;
	return audio_script_enter(run, script->words[entry_base + entry_index]);
}

static enum audio_script_status audio_script_decode(
	struct audio_script_run *run,
	struct audio_script_frame *frame,
	struct audio_script_command *command
) {
	const struct audio_script *script = run->script;
	const uint16_t *words = script->words;
	size_t word_count = script->word_count;

	if (frame->pc >= word_count)
		return AUDIO_SCRIPT_STATUS_CORRUPT;

	uint16_t word = words[frame->pc++];
	bool packed = (word & AUDIO_SCRIPT_WORD_PACKED) != 0;
	size_t count = word & AUDIO_SCRIPT_WORD_COUNT;
	size_t data_words = packed ? (count + 1) / 2 : count;
	size_t fixed = frame->pc;
	if (frame->pc + data_words > word_count)
		return AUDIO_SCRIPT_STATUS_CORRUPT;
	frame->pc += data_words;

	size_t variable = fixed + 1;
	uint32_t override_mask = 0;
	if ((word >> AUDIO_SCRIPT_WORD_OPCODE_SHIFT) == AUDIO_SCRIPT_OP_CALL_FUN_T) {
		if (data_words == 0)
			return AUDIO_SCRIPT_STATUS_CORRUPT;
		fixed = words[fixed];
		if (fixed + 3 > word_count)
			return AUDIO_SCRIPT_STATUS_CORRUPT;
		override_mask = ((uint32_t) words[fixed] << 16) | words[fixed + 1];
		word = words[fixed + 2];
		fixed += 3;
		count = word & AUDIO_SCRIPT_WORD_COUNT;
	}
	if (count >= AUDIO_SCRIPT_ARGS_MAX)
		return AUDIO_SCRIPT_STATUS_CORRUPT;

	*command = (struct audio_script_command) {
		.opcode = word >> AUDIO_SCRIPT_WORD_OPCODE_SHIFT,
		.count = count,
	};
	uint16_t *args = command->args;
	for (size_t i = 0; i < count; i++) {
		bool is_override = (override_mask & BIT(i)) != 0;
		size_t *source = is_override ? &variable : &fixed;
		if (*source >= word_count || (is_override && *source >= frame->pc))
			return AUDIO_SCRIPT_STATUS_CORRUPT;

		uint16_t data = words[*source];
		if (!packed) {
			args[i] = data;
			(*source)++;
		} else if ((i & 1) == 0) {
			args[i] = data >> 8;
		} else {
			args[i] = data & 0xFF;
			(*source)++;
		}
	}

	switch (command->opcode) {
		case AUDIO_SCRIPT_OP_DSET_SCAL: {
			if (count != 1 || args[0] > 1)
				return AUDIO_SCRIPT_STATUS_CORRUPT;
			size_t index = audio_script_get_mask_rom_index(script) + 1 + args[0] * AUDIO_SCRIPT_DSET_SCAL_STEP;
			args[0] = words[index];
			args[1] = words[index + 1];
			command->count = 2;
			break;
		}
		case AUDIO_SCRIPT_OP_JTAB_RESET:
			if (count != 1)
				return AUDIO_SCRIPT_STATUS_CORRUPT;
			memset(run->jtab_indices, 0, sizeof(run->jtab_indices));
			command->opcode = AUDIO_SCRIPT_OP_DCONF_JTAB;
			args[1] = args[0];
			args[0] = 1;
			command->count = 2;
			break;
		case AUDIO_SCRIPT_OP_JTAB_BANK:
			if (count != 1 || args[0] > 1)
				return AUDIO_SCRIPT_STATUS_CORRUPT;
			run->jtab_bank = args[0] << AUDIO_SCRIPT_JTAB_BANK_SHIFT;
			break;
		case AUDIO_SCRIPT_OP_DCONF_JTAB: {
			if (count == 0)
				return AUDIO_SCRIPT_STATUS_CORRUPT;
			size_t group = args[0] >> AUDIO_SCRIPT_JTAB_GROUP_SHIFT;
			bool absolute = (word & AUDIO_SCRIPT_WORD_ABSOLUTE) != 0;
			memmove(&args[1], &args[0], count * sizeof(args[0]));
			args[0] = absolute ? (uint16_t) -count : count;
			args[1] += run->jtab_bank;
			if (!absolute) {
				args[1] += run->jtab_indices[group];
				run->jtab_indices[group] += AUDIO_SCRIPT_JTAB_INDEX_STEP;
			}
			command->count++;
			break;
		}
		default:
			break;
	}
	return AUDIO_SCRIPT_STATUS_OK;
}

enum audio_script_status audio_script_next(struct audio_script_run *run, struct audio_script_command *command) {
	while (run->depth != 0) {
		struct audio_script_frame *frame = &run->stack[run->depth - 1];
		if (frame->remaining == 0) {
			run->depth--;
			continue;
		}
		frame->remaining--;

		enum audio_script_status status = audio_script_decode(run, frame, command);
		if (status != AUDIO_SCRIPT_STATUS_OK)
			return status;

		switch (command->opcode) {
			case AUDIO_SCRIPT_OP_CALL_SUB_C:
				if (command->count != 1)
					return AUDIO_SCRIPT_STATUS_CORRUPT;
				status = audio_script_enter(run, command->args[0]);
				if (status != AUDIO_SCRIPT_STATUS_OK)
					return status;
				break;
			case AUDIO_SCRIPT_OP_NO_CMD:
			case AUDIO_SCRIPT_OP_JTAB_BANK:
				break;
			case AUDIO_SCRIPT_OP_ASP_QUERY:
				if (command->count != 1)
					return AUDIO_SCRIPT_STATUS_CORRUPT;
				run->asp_query = command->args[0];
				break;
			case AUDIO_SCRIPT_OP_EXIT:
				return AUDIO_SCRIPT_STATUS_EXIT;
			default:
				return AUDIO_SCRIPT_STATUS_OK;
		}
	}
	return AUDIO_SCRIPT_STATUS_END;
}
