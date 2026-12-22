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

#include <assert.h>
#include <fcntl.h>
#include <unistd.h>

#include "../macros.h"
#include "../utils.h"
#include "../config.h"
#include "procfs.h"

/* ../blocks/webcam.h */

#ifdef HAVE_PROCFS

/**
 * @anchor spec_b_write_webcam_on
 * @brief Emit the webcam icon when `uvcvideo` appears in `/proc/modules`.
 *
 * @pre procfs mounted; `dst` writable for the icon; `HAVE_PROCFS`.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return End pointer, with `?` written after a failed read.
 * @post Icon written only on a match.
 *
 * @par Side Effects:
 *   Reads `/proc/modules`.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note The 4 KiB read may truncate large module lists; matching is substring
 *       based via u_strstr_len.
 */

char *
b_write_webcam_on(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	char buf[B_PAGE_SIZE + 1];
	const unsigned int read_sz = b_proc_read_file(buf, sizeof(buf), "/proc/modules");
	if (unlikely(read_sz == (unsigned int)-1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	if (u_strstr_len(buf, (size_t)read_sz, S_LITERAL("uvcvideo")))
		dst = u_stpcpy_len(dst, S_LITERAL(ICON_WEBCAM_ON));
	(void)dst_size;
	(void)interval;
	(void)unused;
	return dst;
}

#endif
