/* SPDX-License-Identifier: ISC */
/* Copyright 2025-2026 James Tirta Halim <tirtajames45 at gmail dot com>
 * This file is part of dwmblocks-fast.
 *
 * Permission to use, copy, modify, and/or distribute this software
 * for any purpose with or without fee is hereby granted, provided that
 * the above copyright notice and this permission notice appear in all
 * copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL
 * WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE
 * AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR
 * CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM
 * LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT,
 * NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE. */

#include "../config.h"

#ifdef USE_ALSA
#	include <alsa/asoundlib.h>
#	include <alsa/asoundef.h>

#	include "../macros.h"

/**
 * @anchor spec_B_AUDIO_ALSA_PLAYBACK
 * @brief Direction selector value 1 for ALSA playback mixers.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; `#undef`ed at the end of `audio-alsa.c`.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Any other direction value triggers DIE in b_audio_alsa_init_internal/b_read_audio_alsa_vol/b_read_audio_alsa_muted.
 */

#	define B_AUDIO_ALSA_PLAYBACK 1
/**
 * @anchor spec_B_AUDIO_ALSA_CAPTURE
 * @brief Direction selector value 2 for ALSA capture mixers.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; `#undef`ed at the end of `audio-alsa.c`.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Pairs with B_AUDIO_ALSA_PLAYBACK in b_audio_alsa_ty/b_audio_alsa_init_internal/b_read_audio_alsa_vol/b_read_audio_alsa_muted.
 */

#	define B_AUDIO_ALSA_CAPTURE  2

/**
 * @anchor spec_b_audio_alsa_ty
 * @brief Per-device ALSA mixer state and volume cache.
 *
 * @details Holds card/selem names, handle, id, element, min/max/current volume,
 *          last `ret`, `init`, direction, mute capability and two unused fields.
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; main-loop use only.
 * @note `last_vol` and `last_muted` are written nowhere in current code.
 */

typedef struct {
	const char *card;
	const char *selem_name;
	snd_mixer_t *handle;
	snd_mixer_selem_id_t *sid;
	snd_mixer_elem_t *elem;
	long min_vol, max_vol, curr_vol;
	int ret;
	int init;
	int playback_or_capture;
	int has_mute;
	int last_vol;
	int last_muted;
} b_audio_alsa_ty;
/**
 * @anchor spec_b_audio_alsa_speaker
 * @brief Default ALSA speaker mixer state (card `"default"`, selem `"Master"`).
 *
 * @pre N/A (global object).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Mutated by b_audio_alsa_cleanup_one/b_audio_alsa_init_internal/b_read_audio_alsa_vol/b_read_audio_alsa_muted.
 * @par Threading and Reentrancy:
 *   Global mutable state; main-loop only.
 * @note Direction is B_AUDIO_ALSA_PLAYBACK; pointer and flag fields are zero-initialized.
 */

b_audio_alsa_ty b_audio_alsa_speaker = { .card = "default", .selem_name = "Master", .playback_or_capture = B_AUDIO_ALSA_PLAYBACK },
/**
 * @anchor spec_b_audio_alsa_mic
 * @brief Default ALSA mic mixer state (card `"default"`, selem `"Capture"`).
 *
 * @pre N/A (global object).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Mutated by b_audio_alsa_cleanup_one/b_audio_alsa_init_internal/b_read_audio_alsa_vol/b_read_audio_alsa_muted.
 * @par Threading and Reentrancy:
 *   Global mutable state; main-loop only.
 * @note Direction is B_AUDIO_ALSA_CAPTURE; mic and speaker initialize independently.
 */

                b_audio_alsa_mic = { .card = "default", .selem_name = "Capture", .playback_or_capture = B_AUDIO_ALSA_CAPTURE };

/**
 * @anchor spec_b_audio_alsa_cleanup_one
 * @brief Release ALSA mixer resources held by one mixer state.
 *
 * @pre `audio_alsa` points to an initialized or zeroed state.
 * @param audio_alsa Mixer state to clean.
 * @return void; no value.
 * @post `handle` and `sid` are NULL and `init == 0`.
 *
 * @par Side Effects:
 *   Closes the mixer handle and frees the selem id.
 * @par Threading and Reentrancy:
 *   Main-loop only; ALSA handles are not shared with handlers; safe to call twice.
 * @note Does not clear `elem` or cached volume/mute fields; invoked from b_audio_alsa_init_internal/b_read_audio_alsa_vol/b_read_audio_alsa_muted
 *       error paths.
 */

void
b_audio_alsa_cleanup_one(b_audio_alsa_ty *audio_alsa)
{
	if (audio_alsa->handle) {
		snd_mixer_close(audio_alsa->handle);
		audio_alsa->handle = NULL;
	}
	if (audio_alsa->sid) {
		snd_mixer_selem_id_free(audio_alsa->sid);
		audio_alsa->sid = NULL;
	}
	audio_alsa->init = 0;
}

/**
 * @anchor spec_b_audio_alsa_cleanup
 * @brief Clean both global ALSA mixer states.
 *
 * @pre b_audio_alsa_speaker/b_audio_alsa_mic exist (statically zeroed initially).
 * @return void; no value.
 * @post Speaker and mic mixer states are cleaned.
 *
 * @par Side Effects:
 *   Closes both mixers and frees both selem ids.
 * @par Threading and Reentrancy:
 *   Main-loop only; idempotent.
 * @note Calls b_audio_alsa_cleanup_one twice; used by b_audio_alsa_err and by ALSA failure paths.
 * @param void No parameters.
 */

void
b_audio_alsa_cleanup(void)
{
	b_audio_alsa_cleanup_one(&b_audio_alsa_speaker);
	b_audio_alsa_cleanup_one(&b_audio_alsa_mic);
}

/**
 * @anchor spec_b_audio_alsa_err
 * @brief Diagnose the last ALSA errors and clean up both mixers.
 *
 * @pre b_audio_alsa_speaker/b_audio_alsa_mic `ret` fields contain recent ALSA error codes.
 * @return void; no value.
 * @post Diagnostics emitted; both mixer states cleaned.
 *
 * @par Side Effects:
 *   Writes two lines to stderr; releases ALSA resources.
 * @par Threading and Reentrancy:
 *   Main-loop error path; uses `fprintf`, not signal-safe.
 * @note Prints both errors even when only one device failed; used through
 *       `DIE_DO(b_audio_alsa_err())`.
 * @param void No parameters.
 */

void
b_audio_alsa_err(void)
{
	fprintf(stderr, "alsa error (speaker): %s\n", snd_strerror(b_audio_alsa_speaker.ret));
	fprintf(stderr, "alsa error (mic): %s\n", snd_strerror(b_audio_alsa_mic.ret));
	b_audio_alsa_cleanup();
}

/**
 * @anchor spec_b_audio_alsa_init_internal
 * @brief Open and configure one ALSA mixer for playback or capture.
 *
 * @pre `audio_alsa` writable; `card` NUL-terminated; direction is B_AUDIO_ALSA_PLAYBACK or B_AUDIO_ALSA_CAPTURE.
 * @param audio_alsa Mixer state to initialize.
 * @param card ALSA card name.
 * @param playback_or_capture B_AUDIO_ALSA_PLAYBACK playback or B_AUDIO_ALSA_CAPTURE capture selector.
 * @return 0 on success; -1 when the selem is absent, direction is invalid, or
 *         a fatal error occurred.
 * @post On success `handle`, `sid`, `elem`, volume ranges, `has_mute` and `init`
 *       are populated.
 *
 * @par Side Effects:
 *   Opens ALSA resources; may print/assert through DIE and may call b_audio_alsa_cleanup_one/b_audio_alsa_err.
 * @par Threading and Reentrancy:
 *   Main-loop only; no locking around ALSA calls.
 * @note The direction check mixes the parameter for playback and the state field
 *       for capture; they agree in normal use. Failures after open do not leak
 *       because b_audio_alsa_err cleans both globals.
 */

int
b_audio_alsa_init_internal(b_audio_alsa_ty *audio_alsa, const char *card, int playback_or_capture)
{
	audio_alsa->ret = snd_mixer_open(&audio_alsa->handle, 0);
	if (unlikely(audio_alsa->ret != 0)) {
		DIE_DO(b_audio_alsa_err());
		return -1;
	}
	audio_alsa->ret = snd_mixer_attach(audio_alsa->handle, card);
	if (unlikely(audio_alsa->ret != 0)) {
		DIE_DO(b_audio_alsa_err());
		return -1;
	}
	audio_alsa->ret = snd_mixer_selem_register(audio_alsa->handle, NULL, NULL);
	if (unlikely(audio_alsa->ret != 0)) {
		DIE_DO(b_audio_alsa_err());
		return -1;
	}
	audio_alsa->ret = snd_mixer_load(audio_alsa->handle);
	if (unlikely(audio_alsa->ret != 0)) {
		DIE_DO(b_audio_alsa_err());
		return -1;
	}
	snd_mixer_selem_id_malloc(&audio_alsa->sid);
	if (audio_alsa->sid == NULL) {
		/* The mixer is already open; close it before failing. */
		b_audio_alsa_cleanup_one(audio_alsa);
		DIE(return -1);
	}
	snd_mixer_selem_id_set_index(audio_alsa->sid, 0);
	snd_mixer_selem_id_set_name(audio_alsa->sid, audio_alsa->selem_name);
	audio_alsa->elem = snd_mixer_find_selem(audio_alsa->handle, audio_alsa->sid);
	if (audio_alsa->elem == NULL) {
		b_audio_alsa_cleanup_one(audio_alsa);
		return -1;
	}
	if (playback_or_capture == B_AUDIO_ALSA_PLAYBACK) {
		snd_mixer_selem_get_playback_volume_range(audio_alsa->elem, &audio_alsa->min_vol, &audio_alsa->max_vol);
		audio_alsa->has_mute = snd_mixer_selem_has_playback_switch(audio_alsa->elem);
	} else if (audio_alsa->playback_or_capture == B_AUDIO_ALSA_CAPTURE) {
		snd_mixer_selem_get_capture_volume_range(audio_alsa->elem, &audio_alsa->min_vol, &audio_alsa->max_vol);
		audio_alsa->has_mute = snd_mixer_selem_has_capture_switch(audio_alsa->elem);
	} else {
		DIE(return -1);
	}
	audio_alsa->init = 1;
	return 0;
}

/**
 * @anchor spec_b_audio_alsa_init
 * @brief Initialize a mixer state using its own configured card and direction.
 *
 * @pre `audio_alsa->card` and `audio_alsa->playback_or_capture` are set.
 * @param audio_alsa Mixer state to initialize.
 * @return b_audio_alsa_init_internal's result.
 * @post As b_audio_alsa_init_internal.
 *
 * @par Side Effects:
 *   Those of b_audio_alsa_init_internal.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note No override is possible at call time; b_audio_alsa_speaker/b_audio_alsa_mic provide the defaults.
 */

int
b_audio_alsa_init(b_audio_alsa_ty *audio_alsa)
{
	return b_audio_alsa_init_internal(audio_alsa, audio_alsa->card, audio_alsa->playback_or_capture);
}

/* Volume in percent (0-100), or -1 on failure. Callers must treat
 * any negative value as an error, never as a volume level. */
/**
 * @anchor spec_b_read_audio_alsa_vol
 * @brief Read the front-left volume percentage from one ALSA mixer.
 *
 * @pre Mixer state is valid or initializable.
 * @param audio_alsa Mixer state.
 * @return Percent 0..100, 0 for a degenerate range, -1 if init failed; negative
 *         results beyond -1 indicate an error path.
 * @post `curr_vol` and `ret` updated; `init` may become 1.
 *
 * @par Side Effects:
 *   Handles ALSA events and reads mixer state; may clean up via b_audio_alsa_err.
 * @par Threading and Reentrancy:
 *   Main-loop only; no locking.
 * @note Uses integer truncation; values above 100 are not clamped; `max_vol ==
 *       min_vol` avoids division by zero.
 */

int
b_read_audio_alsa_vol(b_audio_alsa_ty *audio_alsa)
{
	if (unlikely(audio_alsa->init == 0))
		if (unlikely(b_audio_alsa_init(audio_alsa) != 0))
			return -1;
	audio_alsa->ret = snd_mixer_handle_events(audio_alsa->handle);
	if (audio_alsa->ret < 0) {
		DIE_DO(b_audio_alsa_err());
		return -1;
	}
	if (audio_alsa->playback_or_capture == B_AUDIO_ALSA_PLAYBACK)
		audio_alsa->ret = snd_mixer_selem_get_playback_volume(audio_alsa->elem, SND_MIXER_SCHN_FRONT_LEFT, &audio_alsa->curr_vol);
	else if (audio_alsa->playback_or_capture == B_AUDIO_ALSA_CAPTURE)
		audio_alsa->ret = snd_mixer_selem_get_capture_volume(audio_alsa->elem, SND_MIXER_SCHN_FRONT_LEFT, &audio_alsa->curr_vol);
	else
		DIE(return -1);
	if (unlikely(audio_alsa->ret != 0)) {
		DIE_DO(b_audio_alsa_err());
		return -1;
	}
	if (unlikely(audio_alsa->max_vol == audio_alsa->min_vol))
		return 0;
	const int percent = (int)((double)100 * ((double)(audio_alsa->curr_vol - audio_alsa->min_vol) / (double)(audio_alsa->max_vol - audio_alsa->min_vol)));
	return percent;
}

/**
 * @anchor spec_b_read_audio_alsa_muted
 * @brief Read the front-left mute switch from one ALSA mixer.
 *
 * @pre Mixer state is valid or initializable.
 * @param audio_alsa Mixer state.
 * @return 1 when muted, 0 when unmuted or without a switch, -1 on init failure.
 * @post `ret` updated; `init` may become 1.
 *
 * @par Side Effects:
 *   Handles ALSA events and reads the switch; may clean up via b_audio_alsa_err.
 * @par Threading and Reentrancy:
 *   Main-loop only; no locking.
 * @note ALSA switch value 0 means muted; devices without a mute switch always
 *       report unmuted.
 */

int
b_read_audio_alsa_muted(b_audio_alsa_ty *audio_alsa)
{
	if (unlikely(audio_alsa->init == 0))
		if (unlikely(b_audio_alsa_init(audio_alsa) != 0))
			return -1;
	if (audio_alsa->has_mute) {
		audio_alsa->ret = snd_mixer_handle_events(audio_alsa->handle);
		if (unlikely(audio_alsa->ret < 0)) {
			DIE_DO(b_audio_alsa_err());
			return -1;
		}
		int i = 1;
		if (audio_alsa->playback_or_capture == B_AUDIO_ALSA_PLAYBACK)
			audio_alsa->ret = snd_mixer_selem_get_playback_switch(audio_alsa->elem, SND_MIXER_SCHN_FRONT_LEFT, &i);
		else if (audio_alsa->playback_or_capture == B_AUDIO_ALSA_CAPTURE)
			audio_alsa->ret = snd_mixer_selem_get_capture_switch(audio_alsa->elem, SND_MIXER_SCHN_FRONT_LEFT, &i);
		else
			DIE(return -1);
		if (unlikely(audio_alsa->ret != 0)) {
			DIE_DO(b_audio_alsa_err());
			return -1;
		}
		return !i;
	}
	return 0;
}

/**
 * @anchor spec_b_read_mic_vol
 * @brief Read microphone volume from b_audio_alsa_mic.
 *
 * @pre b_audio_alsa_mic available or initializable.
 * @return b_read_audio_alsa_vol's result.
 * @post As b_read_audio_alsa_vol for the mic state.
 *
 * @par Side Effects:
 *   Those of b_read_audio_alsa_vol.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Mic and speaker states initialize independently.
 * @param void No parameters.
 */

int
b_read_mic_vol(void)
{
	return b_read_audio_alsa_vol(&b_audio_alsa_mic);
}

/**
 * @anchor spec_b_read_speaker_vol
 * @brief Read speaker volume from b_audio_alsa_speaker.
 *
 * @pre b_audio_alsa_speaker available or initializable.
 * @return b_read_audio_alsa_vol's result.
 * @post As b_read_audio_alsa_vol for the speaker state.
 *
 * @par Side Effects:
 *   Those of b_read_audio_alsa_vol.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Shares no initialization state with the mic.
 * @param void No parameters.
 */

int
b_read_speaker_vol(void)
{
	return b_read_audio_alsa_vol(&b_audio_alsa_speaker);
}

/**
 * @anchor spec_b_read_mic_muted
 * @brief Read microphone mute state from b_audio_alsa_mic.
 *
 * @pre b_audio_alsa_mic available or initializable.
 * @return b_read_audio_alsa_muted's result.
 * @post As b_read_audio_alsa_muted for the mic state.
 *
 * @par Side Effects:
 *   Those of b_read_audio_alsa_muted.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A device without a mute switch reports unmuted.
 * @param void No parameters.
 */

int
b_read_mic_muted(void)
{
	return b_read_audio_alsa_muted(&b_audio_alsa_mic);
}

/**
 * @anchor spec_b_read_speaker_muted
 * @brief Read speaker mute state from b_audio_alsa_speaker.
 *
 * @pre b_audio_alsa_speaker available or initializable.
 * @return b_read_audio_alsa_muted's result.
 * @post As b_read_audio_alsa_muted for the speaker state.
 *
 * @par Side Effects:
 *   Those of b_read_audio_alsa_muted.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A device without a mute switch reports unmuted.
 * @param void No parameters.
 */

int
b_read_speaker_muted(void)
{
	return b_read_audio_alsa_muted(&b_audio_alsa_speaker);
}

#	undef B_AUDIO_ALSA_PLAYBACK
#	undef B_AUDIO_ALSA_CAPTURE

#endif
