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
#include <unistd.h>
#include <string.h>

#include "../macros.h"
#include "../utils.h"

#if defined HAVE_POPEN && defined HAVE_PCLOSE && defined HAVE_FILENO

/* Execute shell script. */
/**
 * @anchor spec_b_write_shell
 * @brief Run a shell command and copy its first output line into a status row.
 *
 * @pre `HAVE_POPEN`/`HAVE_PCLOSE`/`HAVE_FILENO`; `cmd` NUL-terminated; `dst_size > 0`.
 * @param dst Output buffer.
 * @param dst_size Capacity.
 * @param cmd Command passed to `popen(cmd, "r")`.
 * @param interval Countdown (unused).
 * @return End pointer at the inserted NUL, or `?` after a failed read.
 * @post First line of output NUL-terminated in `dst`.
 *
 * @par Side Effects:
 *   Forks a shell, waits via `pclose`, writes `dst`; may print/assert via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop only; `popen`/`pclose` are not async-signal-safe; no globals.
 * @note `dst_size == 0` would convert `-1` into a huge read count; configuration
 *       must supply a positive capacity (32 from g_getcmd/G_STATUSBLOCKLEN). Command exit status
 *       is not inspected beyond `pclose`'s return.
 */

char *
b_write_shell(char *dst, unsigned int dst_size, const char *cmd, unsigned short *interval)
{
	FILE *fp = popen(cmd, "r");
	if (unlikely(fp == NULL))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	const int fd = io_fileno(fp);
	if (unlikely(fd == -1)) {
		pclose(fp);
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	}
	const ssize_t read_sz = read(fd, dst, dst_size - 1);
	if (unlikely(pclose(fp) == -1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	if (unlikely(read_sz == -1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	/* Chop newline. */
	char *end = (char *)memchr(dst, '\n', (size_t)read_sz);
	/* Nul-terminate newline or end of string. */
	dst = end ? end : dst + read_sz;
	*dst = '\0';
	(void)interval;
	return dst;
}

#endif
