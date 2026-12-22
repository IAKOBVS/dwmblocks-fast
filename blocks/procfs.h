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

#ifndef B_PROCFS_H
#	define B_PROCFS_H 1

#	include "../macros.h"

/* ../blocks/procfs.c */

/**
 * @anchor spec_B_PAGE_SIZE
 * @brief 4096-byte bound for procfs read buffers.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Larger procfs files are truncated; matches on later pages can be missed.
 */

#define B_PAGE_SIZE 4096

int
b_proc_exist_at(const char *proc_name, unsigned int proc_name_len, const char *pid_status_path);
unsigned int
b_proc_exist(const char *proc_name, unsigned int proc_name_len);
unsigned int
b_proc_read_file(char *dst, unsigned int dst_size, const char *filename);
unsigned int
b_proc_read_filefd(char *dst, unsigned int dst_size, int fd);
char *
b_proc_value_get(const char *procfs_buf, unsigned int procfs_buf_len, const char *key, unsigned int key_len, int delimiter);
unsigned long long
b_proc_value_getull(const char *procfs_buf, unsigned int procfs_buf_len, const char *key, unsigned int key_len, int delimiter, int space);
void
b_proc_pid_path(char *dst, unsigned int pid, const char *suffix, unsigned int suffix_len);

/**
 * @anchor spec_b_proc_iter
 * @brief Borrowed `[pos, end)` range for iterating procfs-style lines.
 *
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; reentrant per instance.
 * @note The struct does not own the backing buffer; it must outlive iteration.
 */

struct b_proc_iter {
	const char *pos;
	const char *end;
};

/**
 * @anchor spec_b_proc_iter_init
 * @brief Initialize a procfs line iterator over a borrowed buffer.
 *
 * @pre `iter` writable; `buf` readable for `len` bytes.
 * @param iter Iterator to initialize.
 * @param buf Start of the borrowed buffer.
 * @param len Number of valid bytes.
 * @return void; no value.
 * @post `iter->pos == buf` and `iter->end == buf + len`.
 *
 * @par Side Effects:
 *   Writes the two iterator fields.
 * @par Threading and Reentrancy:
 *   Pure and reentrant per iterator instance.
 * @note `len == 0` creates an empty range; b_proc_iter_next then returns 0 immediately.
 */

static ATTR_INLINE void
b_proc_iter_init(struct b_proc_iter *iter, const char *buf, unsigned int len)
{
	B_ASSERT(iter != NULL);
	B_ASSERT(buf != NULL);
	iter->pos = buf;
	iter->end = buf + len;
}

int
b_proc_iter_next(struct b_proc_iter *iter, const char **key, unsigned int *key_len, const char **val, unsigned int *val_len, int delimiter);

#endif /* B_PROCFS_H */
