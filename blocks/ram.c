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

#ifdef HAVE_PROCFS
/* #ifdef HAVE_SYSINFO */
/* #include <sys/sysinfo.h> */

#	include <stdio.h>
#	include <fcntl.h>

#	include "../macros.h"
#	include "../utils.h"
#	include "../dwmblocks-fast.h"
#	include "procfs.h"

/**
 * @anchor spec_fd_ram
 * @brief Cached `/proc/meminfo` fd; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by b_meminfo_read; never closed.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Open failure is fatal in b_meminfo_read.
 */

static int fd_ram = -1;
/**
 * @anchor spec_b_meminfo
 * @brief `B_PAGE_SIZE + 1` byte cache of `/proc/meminfo` contents.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_meminfo_read; read by b_read_ram_usage_percent/b_read_ram_usage_available.
 * @par Threading and Reentrancy:
 *   Main-loop global; not thread-safe.
 * @note Readers search only b_meminfo_sz bytes, so stale tail bytes are never parsed.
 */

static char b_meminfo[B_PAGE_SIZE + 1];
/**
 * @anchor spec_b_meminfo_time
 * @brief Coarse-second generation for b_meminfo; initially `(unsigned)-1`.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_meminfo_read from `g_time`.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Both RAM blocks reuse one snapshot within the same second.
 */

static unsigned int b_meminfo_time = (unsigned int)-1;
/**
 * @anchor spec_b_meminfo_sz
 * @brief Byte count of the most recent b_meminfo read.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_meminfo_read.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Both RAM readers use it as the search length.
 */

static unsigned int b_meminfo_sz;

/**
 * @anchor spec_b_ram_init
 * @brief Open `/proc/meminfo` exactly once.
 *
 * @pre `filename` NUL-terminated.
 * @param filename Meminfo path.
 * @return Open fd or -1.
 * @post Caller owns the fd on success.
 *
 * @par Side Effects:
 *   Opens a file descriptor.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Unlike b_cpu_init, b_meminfo_read treats open failure as fatal via DIE.
 */

static int
b_ram_init(const char *filename)
{
	int fd = open(filename, O_RDONLY);
	if (unlikely(fd < 0))
		return -1;
	return fd;
}

/**
 * @anchor spec_b_meminfo_read
 * @brief Refresh and cache a `/proc/meminfo` snapshot once per coarse second.
 *
 * @pre `meminfo` writable for `meminfo_sz` bytes; `g_time` maintained.
 * @param meminfo Output buffer.
 * @param meminfo_sz Capacity.
 * @return 0 on success, -1 after DIE.
 * @post On success, fd_ram fd and b_meminfo/b_meminfo_time/b_meminfo_sz cache
 *       updated; a failed read leaves b_meminfo_time unchanged so the next call
 *       retries.
 *
 * @par Side Effects:
 *   Reads procfs and mutates globals; may print/assert via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop only; cache is not thread-safe.
 * @note Two RAM blocks in the same second share one snapshot; the fd is never
 *       closed.
 */

static int
b_meminfo_read(char *meminfo, unsigned int meminfo_sz)
{
	B_ASSERT(meminfo != NULL);
	B_ASSERT(meminfo_sz <= sizeof(b_meminfo));
	if (g_time != b_meminfo_time) {
		if (unlikely(fd_ram == -1)) {
			fd_ram = b_ram_init("/proc/meminfo");
			if (unlikely(fd_ram < 0))
				DIE(return -1);
		}
		b_meminfo_sz = b_proc_read_filefd(meminfo, meminfo_sz, fd_ram);
		if (unlikely(b_meminfo_sz == (unsigned int)-1))
			DIE(return -1);
		B_ASSERT(b_meminfo_sz < meminfo_sz);
		b_meminfo_time = g_time;
	}
	return 0;
}

/**
 * @anchor spec_b_read_ram_usage_percent
 * @brief Compute used RAM percent from `MemTotal` and `MemAvailable`.
 *
 * @pre `/proc/meminfo` readable.
 * @return Percent used, or -1 after DIE.
 * @post b_meminfo, b_meminfo_time, b_meminfo_sz possibly updated.
 *
 * @par Side Effects:
 *   Those of b_meminfo_read.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Exact key lengths prevent matching `MemAvailable` as `MemTotal`;
 *       `MemTotal == 0` fails like a missing key; the percent is clamped to
 *       0..100 for inconsistent values.
 * @param void No parameters.
 */

static int
b_read_ram_usage_percent(void)
{
	if (unlikely(b_meminfo_read(b_meminfo, sizeof(b_meminfo)) == -1))
		DIE(return -1);
	unsigned long long total = (unsigned long long)-1;
	unsigned long long avail = (unsigned long long)-1;
	struct b_proc_iter iter;
	b_proc_iter_init(&iter, b_meminfo, b_meminfo_sz);
	const char *key, *val;
	unsigned int key_len, val_len;
	unsigned int remaining = 2;
	while (b_proc_iter_next(&iter, &key, &key_len, &val, &val_len, ':')) {
		if (key_len == S_LEN("MemTotal") && !memcmp(key, "MemTotal", S_LEN("MemTotal"))) {
			total = u_strtoull10_len(val, val + val_len, NULL);
			--remaining;
			if (remaining == 0)
				break;
		} else if (key_len == S_LEN("MemAvailable") && !memcmp(key, "MemAvailable", S_LEN("MemAvailable"))) {
			avail = u_strtoull10_len(val, val + val_len, NULL);
			--remaining;
			if (remaining == 0)
				break;
		}
	}
	if (unlikely(total == (unsigned long long)-1))
		DIE(return -1);
	if (unlikely(avail == (unsigned long long)-1))
		DIE(return -1);
	if (unlikely(total == 0))
		DIE(return -1);
	const long double avail_frac = (long double)avail / (long double)total;
	if (avail_frac >= 1)
		return 0;
	if (avail_frac <= 0)
		return 100;
	return 100 - (int)(avail_frac * (long double)100);
}

/**
 * @anchor spec_b_read_ram_usage_available
 * @brief Return available RAM in bytes from `MemAvailable`.
 *
 * @pre `/proc/meminfo` readable.
 * @return Available bytes, or `(unsigned long long)-1` after DIE.
 * @post Those of b_meminfo_read.
 *
 * @par Side Effects:
 *   Those of b_meminfo_read.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Searches only b_meminfo_sz bytes so stale tail bytes from an earlier
 *       snapshot are ignored; KiB conversion uses `U_KIB`.
 * @param void No parameters.
 */

static unsigned long long
b_read_ram_usage_available(void)
{
	if (unlikely(b_meminfo_read(b_meminfo, sizeof(b_meminfo)) == -1))
		DIE(return (unsigned long long)-1);
	const unsigned long long avail = b_proc_value_getull(b_meminfo, b_meminfo_sz, S_LITERAL("MemAvailable"), ':', ' ');
	if (unlikely(avail == (unsigned long long)-1))
		DIE(return (unsigned long long)-1);
	/* Values are in KiB. */
	return avail * U_KIB;
}

/**
 * @anchor spec_b_write_ram_usage_percent
 * @brief Render RAM usage percent as 1–3 decimal digits.
 *
 * @pre `/proc/meminfo` available; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return End pointer, with `?` written after a failed read.
 * @post Decimal percent written.
 *
 * @par Side Effects:
 *   Those of b_read_ram_usage_percent.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Values above 999 would assert in u_utoa_le3_p, which cannot occur for a percent.
 */

char *
b_write_ram_usage_percent(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	const int usage = b_read_ram_usage_percent();
	if (unlikely(usage == -1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	char *p = dst;
	p = u_utoa_le3_p((unsigned int)usage, p);
	(void)dst_size;
	(void)unused;
	(void)interval;
	return p;
}

/**
 * @anchor spec_b_write_ram_usage_available
 * @brief Render available RAM as a humanized byte count.
 *
 * @pre As b_read_ram_usage_available; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return End pointer, with `?` written after a failed read.
 * @post Humanized available bytes in `dst`.
 *
 * @par Side Effects:
 *   Those of b_read_ram_usage_available.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Sub-kilobyte values print raw bytes; meminfo never produces them.
 */

char *
b_write_ram_usage_available(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	unsigned long long usage = b_read_ram_usage_available();
	if (unlikely(usage == (unsigned long long)-1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	(void)dst_size;
	(void)unused;
	(void)interval;
	return u_write_humanized(dst, usage);
}

#endif
