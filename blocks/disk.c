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

#include <sys/statvfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>

#include "../macros.h"
#include "../utils.h"
#include "../dwmblocks-fast.h"

/**
 * @anchor spec_b_statvfs
 * @brief Cached `statvfs` result shared by disk blocks.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_read_statvfs; read by b_read_disk_usage_percent, b_write_disk_usage_free, b_write_disk_usage_percent.
 * @par Threading and Reentrancy:
 *   Main-loop global; not thread-safe.
 * @note Refreshed when the coarse second or mountpoint pointer changes.
 */

static struct statvfs b_statvfs;
/**
 * @anchor spec_b_mountpoint
 * @brief Pointer identity of the mountpoint used in the disk cache key.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_read_statvfs.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Equal strings at different addresses force a refresh.
 */

static const char *b_mountpoint;
/**
 * @anchor spec_b_statvfs_time
 * @brief Coarse-second generation for b_statvfs; initially `(unsigned)-1`.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_read_statvfs from `g_time`.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Within-second filesystem changes are not observed by disk blocks.
 */

static unsigned int b_statvfs_time = (unsigned int)-1;
/**
 * @anchor spec_b_mountpoint_root_fd
 * @brief Cached fd for the `/` mountpoint; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by b_fd_init via b_mountpoint_getfd.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Independent of b_mountpoint_home_fd; never closed explicitly.
 */

static int b_mountpoint_root_fd = -1;
/**
 * @anchor spec_b_mountpoint_home_fd
 * @brief Cached fd for the `/home` mountpoint; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by b_fd_init via b_mountpoint_getfd.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Other mountpoints use path-based `statvfs` instead.
 */

static int b_mountpoint_home_fd = -1;

/**
 * @anchor spec_b_fd_init
 * @brief Lazily open a mountpoint fd and store it through `fdp`.
 *
 * @pre `fdp` points to a writable int; `file` NUL-terminated.
 * @param file Mountpoint path.
 * @param fd_ptr In/out cached fd pointer.
 * @return Open fd or -1.
 * @post `*fd_ptr` may be changed from -1 to an open fd.
 *
 * @par Side Effects:
 *   Opens a file descriptor on first use.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A failed open leaves -1, so every call retries; the fd is never closed.
 */

static int
b_fd_init(const char *file, int *fdp)
{
	if (*fdp == -1)
		*fdp = open(file, O_RDONLY);
	return *fdp;
}

/**
 * @anchor spec_b_mountpoint_getfd
 * @brief Return the cached fd for `/` or `/home`, or a sentinel for other paths.
 *
 * @pre `mountpoint` NUL-terminated.
 * @param mountpoint Configured mountpoint.
 * @return fd > 0 cached fd, 0 unknown mountpoint, -1 open failure.
 * @post b_mountpoint_root_fd/b_mountpoint_home_fd may be set.
 *
 * @par Side Effects:
 *   Those of b_fd_init.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Comparison is exact; `/home/` falls back to path-based `statvfs`.
 */

static int
b_mountpoint_getfd(const char *mountpoint)
{
	if (!strcmp(mountpoint, "/"))
		return b_fd_init(mountpoint, &b_mountpoint_root_fd);
	else if (!strcmp(mountpoint, "/home"))
		return b_fd_init(mountpoint, &b_mountpoint_home_fd);
	return 0;
}

/**
 * @anchor spec_b_read_statvfs
 * @brief Return current filesystem statistics, cached by second and mountpoint.
 *
 * @pre `sfs` writable; `g_time` maintained by g_ticks_advance.
 * @param mountpoint Cache key and path.
 * @param sfs Output struct (normally b_statvfs).
 * @return 0 on success, -1 after DIE.
 * @post On success b_statvfs holds current stats and b_mountpoint/b_statvfs_time
 *       hold the cache key; on failure the key is left unstamped.
 *
 * @par Side Effects:
 *   Calls `statvfs`/`fstatvfs`; writes b_statvfs and, after success, b_mountpoint/b_statvfs_time; may print/assert via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop only; cache is not thread-safe.
 * @note The key uses pointer identity of `mountpoint`, so equal strings at
 *       different addresses force a refresh; two blocks using the same pointer
 *       in the same second share one snapshot. A failed read never updates the
 *       key, so the next call retries instead of serving stale data.
 */

static int
b_read_statvfs(const char *mountpoint, struct statvfs *sfs)
{
	if (g_time != b_statvfs_time || b_mountpoint != mountpoint) {
		int fd = b_mountpoint_getfd(mountpoint);
		if (unlikely(fd == 0)) {
			if (unlikely(statvfs(mountpoint, sfs) != 0))
				DIE(return -1);
		} else if (fd > 0) {
			if (unlikely(fstatvfs(fd, sfs) != 0))
				DIE(return -1);
		} else {
			DIE(return -1);
		}
		/* Stamp the cache key only after the read succeeded, so a
		 * failure is retried instead of returning stale data. */
		b_mountpoint = mountpoint;
		b_statvfs_time = g_time;
	}
	return 0;
}

/**
 * @anchor spec_b_read_disk_usage_percent
 * @brief Compute the used percentage of a mountpoint from `statvfs`.
 *
 * @pre Valid mountpoint.
 * @param mountpoint Filesystem path.
 * @return Percent used (0–100), or `(unsigned)-1` after DIE.
 * @post b_statvfs, b_mountpoint, b_statvfs_time possibly refreshed.
 *
 * @par Side Effects:
 *   Those of b_read_statvfs.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Uses `f_bfree`, not `f_bavail`, so reserved blocks count as used.
 */

unsigned int
b_read_disk_usage_percent(const char *mountpoint)
{
	if (unlikely(b_read_statvfs(mountpoint, &b_statvfs) != 0))
		DIE(return (unsigned int)-1);
	if (unlikely(b_statvfs.f_blocks == 0))
		return 0;
	const unsigned int percent = 100 - (unsigned int)(((long double)b_statvfs.f_bfree / (long double)b_statvfs.f_blocks) * (long double)100);
	return percent;
}

/**
 * @anchor spec_b_write_disk_usage_free
 * @brief Render human-readable free space for a mountpoint.
 *
 * @pre Valid mountpoint; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param mountpoint Filesystem path.
 * @param interval Countdown (unused).
 * @return End pointer, with `?` written after a failed read.
 * @post Humanized free bytes in `dst`.
 *
 * @par Side Effects:
 *   Those of b_read_statvfs.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Computes `f_bsize * f_bavail`; sub-kilobyte values print as raw bytes.
 */

char *
b_write_disk_usage_free(char *dst, unsigned int dst_size, const char *mountpoint, unsigned short *interval)
{
	if (unlikely(b_read_statvfs(mountpoint, &b_statvfs) != 0))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	(void)dst_size;
	(void)interval;
	return u_write_humanized(dst, b_statvfs.f_bsize * b_statvfs.f_bavail);
}

/**
 * @anchor spec_b_write_disk_usage_percent
 * @brief Render disk usage percent as decimal digits.
 *
 * @pre Valid mountpoint.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param mountpoint Filesystem path.
 * @param interval Countdown (unused).
 * @return End pointer, with `?` written after a failed read.
 * @post Decimal percent in `dst`.
 *
 * @par Side Effects:
 *   Those of b_read_statvfs/b_read_disk_usage_percent.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A zero-block filesystem renders `"0"`.
 */

char *
b_write_disk_usage_percent(char *dst, unsigned int dst_size, const char *mountpoint, unsigned short *interval)
{
	const unsigned int usage = b_read_disk_usage_percent(mountpoint);
	if (unlikely(usage == (unsigned int)-1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	char *p = dst;
	p = u_ulltoa_p(usage, p);
	(void)dst_size;
	(void)interval;
	return p;
}
