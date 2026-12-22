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
#include "procfs.h"

#ifdef USE_ALSA
#	include "../blocks/audio-alsa.h"
#	include "../utils.h"
#	include "../config.h"

/**
 * @anchor spec_b_write_speaker_vol
 * @brief Render speaker icon and volume into one status row.
 *
 * @pre `dst` has 32 writable bytes; `interval` writable; ALSA configured.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused; g_getcmd/G_STATUSBLOCKLEN guarantee 32 bytes).
 * @param unused Block argument (unused).
 * @param interval In/out retry countdown.
 * @return End pointer; may equal `dst` on error.
 * @post Speaker text written, or buffer left empty; `interval` may become 60.
 *
 * @par Side Effects:
 *   Reads ALSA mixer state; may initialize mixers or emit diagnostics.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note `muted == -1` and volume-read failure both set a 60-second retry;
 *       muted-with-empty-off-icon still writes a space before the volume.
 */

char *
b_write_speaker_vol(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	char *p = dst;
	(void)dst_size;
	const int muted = b_read_speaker_muted();
	if (likely(!muted)) {
		p = u_stpcpy_len(p, S_LITERAL(ICON_AUDIO_SPEAKER_ON));
	} else {
		if (unlikely(muted == -1)) {
			*interval = 60;
			return dst;
		}
		p = u_stpcpy_len(p, S_LITERAL(ICON_AUDIO_SPEAKER_OFF));
	}
	*p++ = ' ';
	int vol = b_read_speaker_vol();
	if (unlikely(vol < 0)) {
		*interval = 60;
		return dst;
	}
	p = u_utoa_le3_p((unsigned int)vol, p);
	(void)unused;
	return p;
}

/**
 * @anchor spec_b_write_mic_vol
 * @brief Render microphone icon and volume into one status row.
 *
 * @pre `dst` has 32 writable bytes; `interval` writable; ALSA configured.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out retry countdown.
 * @return End pointer; may equal `dst` on error.
 * @post Mic text written, or buffer left empty; `interval` may become 4.
 *
 * @par Side Effects:
 *   Reads/initializes ALSA mic state.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Volume path adds a leading space only on success; an empty off-icon
 *       leaves the muted buffer empty.
 */

char *
b_write_mic_vol(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	char *p = dst;
	const int muted = b_read_mic_muted();
	if (!muted) {
		p = u_stpcpy_len(p, S_LITERAL(ICON_AUDIO_MIC_ON));
	} else {
		*interval = 4;
		if (unlikely(muted == -1))
			return dst;
		if (S_LEN(ICON_AUDIO_MIC_OFF) == 0)
			return dst;
		p = u_stpcpy_len(p, S_LITERAL(ICON_AUDIO_MIC_OFF));
	}
	int vol = b_read_mic_vol();
	if (unlikely(vol < 0)) {
		*interval = 4;
		return dst;
	}
	*p++ = ' ';
	p = u_utoa_le3_p((unsigned int)vol, p);
	(void)dst_size;
	(void)unused;
	return p;
}

#endif

/**
 * @anchor spec_b_write_mic_exists
 * @brief Emit `name` only when it appears in `/proc/asound/cards`.
 *
 * @pre `name` NUL-terminated; `dst` writable for `strlen(name) + 1` bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param name Card name to search for.
 * @param interval Countdown (unused).
 * @return End pointer after the name, `dst` when absent, `?` after a failed read.
 * @post `dst` contains `name` only on a match.
 *
 * @par Side Effects:
 *   Opens and reads a procfs file; fatal on read failure.
 * @par Threading and Reentrancy:
 *   Main-loop only; no globals.
 * @note Matching is a substring search via u_strstr_len, not an exact card match;
 *       `(void)dst_size`/`(void)interval` are unreachable after `return`.
 */

char *
b_write_mic_exists(char *dst, unsigned int dst_size, const char *name, unsigned short *interval)
{
	char buf[B_PAGE_SIZE + 1];
	unsigned int read_sz = b_proc_read_file(buf, sizeof(buf), "/proc/asound/cards");
	if (unlikely(read_sz == (unsigned int)-1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	const size_t name_len = strlen(name);
	if (u_strstr_len(buf, read_sz, name, name_len))
		return u_stpcpy_len(dst, name, name_len);
	else
		return dst;
	(void)dst_size;
	(void)interval;
}
