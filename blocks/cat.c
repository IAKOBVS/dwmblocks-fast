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

#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include "../macros.h"
#include "../utils.h"

/**
 * @anchor spec_b_write_cat
 * @brief Copy the first line of `filename` into a status row.
 *
 * @pre `filename` NUL-terminated; `dst` writable for `dst_size` bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity; zero means no work.
 * @param filename File to read.
 * @param interval Countdown (unused).
 * @return End pointer, `dst` for zero capacity, `?` after a failed read.
 * @post First line (or truncated prefix) NUL-terminated in `dst`.
 *
 * @par Side Effects:
 *   Opens/closes a file; prints/asserts on error via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop only; no globals.
 * @note Embedded NULs are not special; a short read leaves unused capacity intact.
 */

char *
b_write_cat(char *dst, unsigned int dst_size, const char *filename, unsigned short *interval)
{
	B_ASSERT(dst != NULL);
	B_ASSERT(filename != NULL);
	if (unlikely(dst_size == 0))
		return dst;
	const int fd = open(filename, O_RDONLY);
	if (unlikely(fd == -1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	int read_sz = read(fd, dst, dst_size - 1);
	if (unlikely(close(fd) == -1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	if (unlikely(read_sz == -1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	const char *nl = memchr(dst, '\n', read_sz);
	if (nl)
		read_sz = nl - dst;
	*(dst + read_sz) = '\0';
	(void)dst_size;
	(void)interval;
	return dst + read_sz;
}
