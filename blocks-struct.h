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

#ifndef BLOCKS_STRUCT_H
#	define BLOCKS_STRUCT_H 1

/**
 * @anchor spec_g_block_ty
 * @brief Descriptor for one status block: interval, signal, pads, writer, arg.
 *
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; no synchronization.
 * @note `interval` is in seconds; `signal` is a user index; `func` receives the
 *       shared 32-byte row buffer plus this `arg`.
 */

typedef struct {
	char *(*func)(char *dst, unsigned int dst_len, const char *arg, unsigned short *interval);
	const char *arg;
	const char *pad_left;
	const char *pad_right;
	unsigned short interval;
	const unsigned char signal;
	unsigned char internal_tostatus_idx;
} g_block_ty;

#endif /* BLOCKS_STRUCT_H */
