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

#ifndef B_TEMP_H
#	define B_TEMP_H 1

#	include "../macros.h"

#	ifdef HAVE_PROCFS

/* ../blocks/temp.c */

/**
 * @anchor spec_b_read_temp
 * @brief Declaration for a temperature reader with no implementation in scope.
 *
 * @pre N/A (no definition); if implemented, `temp_file` must name a sensor path.
 * @param temp_file Nominal sensor path (declaration only).
 * @return Declared `int`; no observed behavior.
 * @post N/A.
 *
 * @par Side Effects:
 *   None today; linking any caller would fail.
 * @par Threading and Reentrancy:
 *   No implementation to characterize.
 * @note FLAG: declaration exists at `blocks/temp.h:29` but no definition exists;
 *       do not invent behavior. This contract is for traceability only.
 */

int
b_read_temp(const char *temp_file);
char *
b_write_temp_internal(char *dst, unsigned int dst_size, const char *temp_file);
char *
b_write_temp(char *dst, unsigned int dst_size, const char *temp_file, unsigned short *interval);
char *
b_write_tempfd(char *dst, unsigned int dst_size, int fd, unsigned short *interval);

#	endif /* HAVE_PROCFS */

#endif /* B_TEMP_H */
