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
#include <dirent.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>

#include "../macros.h"
#include "../utils.h"
#include "procfs.h"

/* key: value */
/**
 * @anchor spec_value_get
 * @brief Locate a key followed by a delimiter in a length-delimited procfs buffer.
 *
 * @pre Buffers valid for their lengths; `key_len > 0`.
 * @param procfs_buf Start of the buffer.
 * @param procfs_buf_len Number of valid bytes.
 * @param key Key to locate.
 * @param key_len Length of `key`.
 * @param delimiter Byte expected after the key.
 * @return Pointer to the matching key position, or NULL.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Returns the key position, not the value; a key at the very end without
 *       a delimiter byte does not match.
 */

static char *
value_get(const char *procfs_buf, unsigned int procfs_buf_len, const char *key, unsigned int key_len, int delimiter)
{
	const char *value = procfs_buf;
	const char *const end = procfs_buf + procfs_buf_len;
	for (; end - value > (ptrdiff_t)key_len;) {
		if (!memcmp(value, key, key_len) && value[key_len] == delimiter)
			return (char *)value;
		value = memchr(value + 1, *key, (size_t)(end - value - 1));
		if (unlikely(value == NULL))
			break;
	}
	return NULL;
}

/**
 * @anchor spec_b_proc_value_get
 * @brief Return a pointer to the value following a key in a procfs buffer.
 *
 * @pre As value_get.
 * @param procfs_buf Start of the buffer.
 * @param procfs_buf_len Number of valid bytes.
 * @param key Key to locate.
 * @param key_len Length of `key`.
 * @param delimiter Byte after the key.
 * @return Pointer to the value start, or NULL.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note The returned text is not NUL-terminated; the caller must respect the
 *       buffer length.
 */

char *
b_proc_value_get(const char *procfs_buf, unsigned int procfs_buf_len, const char *key, unsigned int key_len, int delimiter)
{
	const char *value = value_get(procfs_buf, procfs_buf_len, key, key_len, delimiter);
	if (unlikely(value == NULL))
		return NULL;
	const char *const end = procfs_buf + procfs_buf_len;
	value += key_len;
	/* Skip space, bounded by the slice end rather than by a length
	 * measured from the buffer start. */
	for (; value < end && *value != ' '; ++value) {}
	return (char *)value;
}

/**
 * @anchor spec_b_proc_value_getull
 * @brief Parse an unsigned decimal value associated with a procfs key.
 *
 * @pre Value text is decimal digits or empty; buffer lengths are consistent.
 * @param procfs_buf Start of the buffer.
 * @param procfs_buf_len Number of valid bytes.
 * @param key Key to locate.
 * @param key_len Length of `key`.
 * @param delimiter Byte after the key.
 * @param space Character to skip before the value.
 * @return Parsed value, or `(unsigned long long)-1` when the key is missing.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note An empty value parses as 0; callers must distinguish the all-ones
 *       sentinel from a legitimate reading.
 */

unsigned long long
b_proc_value_getull(const char *procfs_buf, unsigned int procfs_buf_len, const char *key, unsigned int key_len, int delimiter, int space)
{
	const char *val = b_proc_value_get(procfs_buf, procfs_buf_len, key, key_len, delimiter);
	if (unlikely(val == NULL))
		return (unsigned long long)-1;
	const char *const end = procfs_buf + procfs_buf_len;
	/* val is in [procfs_buf, end]; skip the space run and never walk past
	 * the slice (an all-space value region used to underflow this length
	 * and read one byte out of bounds). */
	for (; val < end && *val == space; ++val) {}
	return u_strtoull10_len(val, end, NULL);
}

/**
 * @anchor spec_b_proc_read_filefd
 * @brief Read a procfs file from an already-open fd without moving its offset.
 *
 * @pre `fd` open and readable; `dst` writable for `dst_size` bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity.
 * @param fd Open file descriptor.
 * @return Bytes read, or `(unsigned)-1` on bad size or error.
 * @post `dst` NUL-terminated on success.
 *
 * @par Side Effects:
 *   Uses `pread` at offset 0; no global state.
 * @par Threading and Reentrancy:
 *   Reentrant; `pread` is safe on a shared fd.
 * @note No EINTR retry; an empty file returns 0 with `dst[0] = '\0'`.
 */

unsigned int
b_proc_read_filefd(char *dst, unsigned int dst_size, int fd)
{
	if (unlikely(dst_size == 0))
		return (unsigned int)-1;
	const ssize_t read_sz = pread(fd, dst, dst_size - 1, 0);
	if (unlikely(read_sz == -1))
		return (unsigned int)-1;
	dst[read_sz] = '\0';
	return read_sz;
}

/**
 * @anchor spec_b_proc_read_file
 * @brief Open, read and close a procfs file into a bounded buffer.
 *
 * @pre `filename` NUL-terminated; `dst` writable for `dst_size` bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity.
 * @param filename File to read.
 * @return Bytes read, or `(unsigned)-1` on any failure.
 * @post `dst` NUL-terminated on success; fd closed.
 *
 * @par Side Effects:
 *   Opens/reads/closes a file.
 * @par Threading and Reentrancy:
 *   Reentrant; called from main-loop blocks.
 * @note A `close` failure discards successfully read data; no EINTR retry.
 */

unsigned int
b_proc_read_file(char *dst, unsigned int dst_size, const char *filename)
{
	if (unlikely(dst_size == 0))
		return (unsigned int)-1;
	const int fd = open(filename, O_RDONLY);
	if (unlikely(fd == -1))
		return (unsigned int)-1;
	const ssize_t read_sz = read(fd, dst, dst_size - 1);
	if (unlikely(read_sz == -1)) {
		close(fd);
		return (unsigned int)-1;
	}
	if (unlikely(close(fd) == -1))
		return (unsigned int)-1;
	dst[read_sz] = '\0';
	return read_sz;
}

/* Write /proc/[pid]/suffix (NUL-terminated) into dst. dst must fit
 * S_LEN("/proc/") + 10 digits + suffix_len + 1 bytes. */
/**
 * @anchor spec_b_proc_pid_path
 * @brief Build `/proc/<pid>/<suffix>` into a caller-provided buffer.
 *
 * @pre `dst` writable for `S_LEN("/proc/") + 10 + suffix_len + 1` bytes.
 * @param dst Output buffer.
 * @param pid Process id.
 * @param suffix Path suffix.
 * @param suffix_len Length of `suffix`.
 * @return void; no value.
 * @post NUL-terminated path written to `dst`.
 *
 * @par Side Effects:
 *   Writes `dst` only.
 * @par Threading and Reentrancy:
 *   Pure and reentrant; no globals.
 * @note `pid == 0` yields `/proc/0/...`; callers size digit space using
 *       `sizeof(unsigned int) * 3`.
 */

void
b_proc_pid_path(char *dst, unsigned int pid, const char *suffix, unsigned int suffix_len)
{
	char *e = u_stpcpy_len(dst, S_LITERAL("/proc/"));
	e = u_utoa_p(pid, e);
	u_stpcpy_len(e, suffix, suffix_len);
}

/**
 * @anchor spec_b_proc_name_match
 * @brief Compare a procfs comm/status buffer against a process name.
 *
 * @pre Buffer contains file contents with a trailing newline; lengths valid.
 * @param proc_buf Buffer contents.
 * @param proc_buf_sz Byte count.
 * @param proc_name Expected process name.
 * @param proc_name_len Length of `proc_name`.
 * @return 1 on match, 0 otherwise.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note With `HAVE_PROCFS_PID_COMM` an exact bytes-plus-newline comparison is
 *       used; otherwise `"Name:\t"` is searched and skipped.
 */

int
b_proc_name_match(const char *proc_buf, unsigned int proc_buf_sz, const char *proc_name, unsigned int proc_name_len)
{
#ifdef HAVE_PROCFS_PID_COMM
	if (proc_buf_sz - 1 == proc_name_len)
		return !memcmp(proc_buf, proc_name, proc_name_len) && *(proc_buf + proc_name_len) == '\n';
	return 0;
#else
	const char *p = u_strstr_len(proc_buf, proc_buf_sz, S_LITERAL("Name:\t"));
	if (p) {
		p += S_LEN("Name:\t");
		proc_buf_sz -= S_LEN("Name:\t");
		if (proc_buf_sz > proc_name_len && !memcmp(p, proc_name, proc_name_len) && *(p + proc_name_len) == '\n')
			return 1;
	}
	return 0;
#endif
}

/**
 * @anchor spec_b_proc_exist_at
 * @brief Check a specific `/proc/<pid>` status path for a process name.
 *
 * @pre Path NUL-terminated; procfs mounted.
 * @param proc_name Expected process name.
 * @param proc_name_len Length of `proc_name`.
 * @param pid_status_path Status/comm path to inspect.
 * @return 1 on match, 0 absent/unreadable, -1 on ENOMEM.
 * @post No globals changed.
 *
 * @par Side Effects:
 *   Opens, reads and closes a file.
 * @par Threading and Reentrancy:
 *   Reentrant; main-loop only.
 * @note Read errors are treated as "process vanished"; ENOMEM is the only
 *       fatal open result; the close return is ignored.
 */

int
b_proc_exist_at(const char *proc_name, unsigned int proc_name_len, const char *pid_status_path)
{
	char buf[B_PAGE_SIZE + 1];
	if (unlikely(sizeof(buf) == 0))
		return -1;
	errno = 0;
	const int fd = open(pid_status_path, O_RDONLY);
	if (fd == -1) {
		if (likely(errno != ENOMEM))
			return 0;
		return -1;
	}
	const ssize_t read_sz = read(fd, buf, sizeof(buf) - 1);
	(void)close(fd);
	/* Process may have disappeared between open() and read();
	 * treat that as "not found", not as a fatal error. */
	if (unlikely(read_sz == -1))
		return 0;
	buf[read_sz] = '\0';
	return b_proc_name_match(buf, (unsigned int)read_sz, proc_name, proc_name_len);
}

/**
 * @anchor spec_b_proc_iter_next
 * @brief Yield the next `key`/`value` line from a procfs-style buffer.
 *
 * @pre `iter` initialized by b_proc_iter_init; output pointers non-NULL; buffer stable.
 * @param iter In/out iterator.
 * @param key Out: borrowed key pointer.
 * @param key_len Out: key length.
 * @param val Out: borrowed value pointer.
 * @param val_len Out: value length.
 * @param delimiter Byte separating key from value.
 * @return 1 when a line was produced, 0 at end.
 * @post `iter->pos` advanced; outputs describe the current line.
 *
 * @par Side Effects:
 *   Mutates the iterator and out parameters.
 * @par Threading and Reentrancy:
 *   No globals; reentrant per iterator instance.
 * @note Lines without a delimiter are skipped; empty key/value lines are
 *       returned with length 0; returned pointers borrow the input buffer.
 */

int
b_proc_iter_next(struct b_proc_iter *iter, const char **key, unsigned int *key_len, const char **val, unsigned int *val_len, int delimiter)
{
	B_ASSERT(iter != NULL);
	B_ASSERT(key != NULL && key_len != NULL);
	B_ASSERT(val != NULL && val_len != NULL);
	B_ASSERT(iter->pos <= iter->end);
	while (iter->pos < iter->end) {
		const char *line_start = iter->pos;
		const char *line_end = memchr(line_start, '\n', iter->end - line_start);
		if (line_end == NULL) {
			line_end = iter->end;
			iter->pos = iter->end;
		} else {
			iter->pos = line_end + 1;
		}
		B_ASSERT(line_end >= line_start && line_end <= iter->end);
		B_ASSERT(iter->pos <= iter->end);

		const char *delim_pos = memchr(line_start, delimiter, line_end - line_start);
		if (delim_pos == NULL)
			continue;

		const char *k_start = line_start;
		const char *k_end = delim_pos;
		while (k_start < k_end && (*k_start == ' ' || *k_start == '\t' || *k_start == '\r'))
			k_start++;
		while (k_end > k_start && (*(k_end - 1) == ' ' || *(k_end - 1) == '\t' || *(k_end - 1) == '\r'))
			k_end--;

		const char *v_start = delim_pos + 1;
		const char *v_end = line_end;
		while (v_start < v_end && (*v_start == ' ' || *v_start == '\t' || *v_start == '\r'))
			v_start++;
		while (v_end > v_start && (*(v_end - 1) == ' ' || *(v_end - 1) == '\t' || *(v_end - 1) == '\r'))
			v_end--;

		B_ASSERT(k_start >= line_start && k_end <= line_end);
		B_ASSERT(v_start >= delim_pos + 1 && v_end <= line_end);
		*key = k_start;
		*key_len = (unsigned int)(k_end - k_start);
		*val = v_start;
		*val_len = (unsigned int)(v_end - v_start);
		return 1;
	}
	B_ASSERT(iter->pos == iter->end);
	return 0;
}

/**
 * @anchor spec_b_proc_exist
 * @brief Scan `/proc` numerically for a process with the given name.
 *
 * @pre procfs mounted; `proc_name` non-NUL-terminated length given.
 * @param proc_name Expected process name.
 * @param proc_name_len Length of `proc_name`.
 * @return Matching PID (>0), 0 not found, `(unsigned)-1` on error.
 * @post The `/proc` directory is closed on every return path.
 *
 * @par Side Effects:
 *   Opens/reads `/proc` and closes the directory.
 * @par Threading and Reentrancy:
 *   Reentrant; main-loop only.
 * @note The first matching PID wins. `errno` is cleared before each `readdir`
 *       so errno set by the pid-file opens on ordinary misses cannot be
 *       mistaken for a directory error; any errno left after the loop is a
 *       real `readdir` failure and returns `(unsigned)-1`.
 */

unsigned int
b_proc_exist(const char *proc_name, unsigned int proc_name_len)
{
	/* Construct path: /proc/[pid]/(status|comm). */
#ifdef HAVE_PROCFS_PID_COMM
	char fname[S_LEN("/proc/") + sizeof(unsigned int) * 3 + S_LEN("/comm") + 1];
#else
	char fname[S_LEN("/proc/") + sizeof(unsigned int) * 3 + S_LEN("/status") + 1];
#endif
	/* Open /proc/ */
	DIR *dp = opendir("/proc/");
	if (unlikely(dp == NULL))
		return (unsigned int)-1;
	struct dirent *ep;
	for (;;) {
		/* Clear errno before each readdir: the body opens pid files and
		 * sets errno on ordinary misses. */
		errno = 0;
		ep = readdir(dp);
		if (ep == NULL)
			break;
		/* Enter /proc/[pid] */
		if (*(ep->d_name) == '.' || !u_isdigit(*(ep->d_name)))
			continue;
		const unsigned int pid = u_atou10(ep->d_name);
#ifdef HAVE_PROCFS_PID_COMM
		b_proc_pid_path(fname, pid, S_LITERAL("/comm"));
#else
		b_proc_pid_path(fname, pid, S_LITERAL("/status"));
#endif
		const int ret = b_proc_exist_at(proc_name, proc_name_len, fname);
		if (unlikely(ret == -1)) {
			closedir(dp);
			return (unsigned int)-1;
		}
		if (ret) {
			/* Close before returning: the match path used to leak
			 * the /proc directory handle on every hit. */
			closedir(dp);
			return pid;
		}
	}
	/* Only a readdir failure leaves errno set here (it is cleared before
	 * each call), so any nonzero value is a real error, not a miss. */
	if (unlikely(errno != 0)) {
		closedir(dp);
		return (unsigned int)-1;
	}
	if (unlikely(closedir(dp) == -1))
		return (unsigned int)-1;
	return 0;
}
