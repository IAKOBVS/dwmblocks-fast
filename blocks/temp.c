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

#include "../macros.h"
#include "../utils.h"
#include "../config.h"

/**
 * @anchor spec_B_TEMP_PLACEHOLDER
 * @brief Single-character text (`?`) used when a temperature sensor fails.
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
 * @note Used by b_write_temp_placeholder/b_write_temp_internal; one byte keeps status layout stable without DIE.
 */

#define B_TEMP_PLACEHOLDER "?"

/* Render a placeholder instead of aborting: a missing or transiently
 * glitching sensor must not kill the statusbar. The block retries on
 * its next interval tick. */
/**
 * @anchor spec_b_write_temp_placeholder
 * @brief Write the single-character sensor placeholder into a status row.
 *
 * @pre `dst` writable for 2 bytes.
 * @param dst Output buffer.
 * @return `dst + 1` (pointer to the NUL).
 * @post `B_TEMP_PLACEHOLDER` written and terminated.
 *
 * @par Side Effects:
 *   Writes `dst`.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note One-byte text keeps status layout stable when a sensor is missing.
 */

static char *
b_write_temp_placeholder(char *dst)
{
	return u_stpcpy_len(dst, S_LITERAL(B_TEMP_PLACEHOLDER));
}

/* Format a raw sysfs milidegree read (e.g. "45000\n") in place:
 * strip the trailing newline and the three milidigits, NUL-terminate.
 * Short or failed reads degrade to the placeholder. */
/**
 * @anchor spec_b_temp_format
 * @brief Convert millidegree sensor text into whole-degree text in place.
 *
 * @pre `dst` contains at least `read_sz` readable bytes from a sensor.
 * @param dst Mutable sensor buffer.
 * @param read_sz Byte count returned by a read/pread call.
 * @return End pointer at the NUL, or the placeholder end.
 * @post `dst` holds whole degrees or `?`.
 *
 * @par Side Effects:
 *   Writes `dst`.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note `read_sz < 3` yields the placeholder; three bytes (`"000"`) yields an
 *       empty string; a read that is short after stripping the newline also
 *       yields the placeholder; negative temperatures are not handled.
 */

static char *
b_temp_format(char *dst, int read_sz)
{
	if (unlikely(read_sz < 3))
		return b_write_temp_placeholder(dst);
	/* Don't read the newline. */
	if (*(dst + read_sz - 1) == '\n')
		--read_sz;
	/* Don't read the milidegrees.  Re-check: stripping the newline may
	 * have left fewer bytes than the guard above allowed. */
	if (unlikely(read_sz < S_LEN("000")))
		return b_write_temp_placeholder(dst);
	read_sz -= S_LEN("000");
	*(dst + read_sz) = '\0';
	return dst + read_sz;
}

/**
 * @anchor spec_b_write_tempfd_internal
 * @brief Read seven sensor bytes from a cached fd and format them via b_temp_format.
 *
 * @pre `fd` open; `dst` writable for 8 bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param fd Open sensor fd.
 * @return b_temp_format's end pointer.
 * @post Temperature digits or `?` in `dst`.
 *
 * @par Side Effects:
 *   Reads the fd at offset 0 via `pread`.
 * @par Threading and Reentrancy:
 *   Reentrant; no globals.
 * @note A failed pread becomes `read_sz < 3` and therefore the placeholder;
 *       longer sensor values are truncated by the 7-byte read.
 */

static inline char *
b_write_tempfd_internal(char *dst, unsigned int dst_size, int fd)
{
	const int read_sz = pread(fd, dst, S_LEN("100") + S_LEN("000") + S_LEN("\n"), 0);
	(void)dst_size;
	return b_temp_format(dst, read_sz);
}

/**
 * @anchor spec_b_write_temp_internal
 * @brief Open, read and close a temperature file, formatting via b_temp_format.
 *
 * @pre `temp_file` NUL-terminated; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param temp_file Sensor path.
 * @return End pointer.
 * @post Temperature digits or `?` in `dst`; fd closed.
 *
 * @par Side Effects:
 *   Opens/reads/closes a sensor file.
 * @par Threading and Reentrancy:
 *   Main-loop only; reentrant in isolation.
 * @note Missing or transient sensors never abort; a close failure discards a
 *       valid read.
 */

char *
b_write_temp_internal(char *dst, unsigned int dst_size, const char *temp_file)
{
	const int fd = open(temp_file, O_RDONLY);
	if (unlikely(fd == -1))
		return b_write_temp_placeholder(dst);
	const int read_sz = read(fd, dst, S_LEN("100") + S_LEN("000") + S_LEN("\n"));
	if (unlikely(close(fd) == -1))
		return b_write_temp_placeholder(dst);
	if (unlikely(read_sz <= 3))
		return b_write_temp_placeholder(dst);
	(void)dst_size;
	return b_temp_format(dst, read_sz);
}

/**
 * @anchor spec_b_write_temp
 * @brief Standard block-writer wrapper around b_write_temp_internal.
 *
 * @pre As b_write_temp_internal.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param temp_file Sensor path.
 * @param interval Countdown (unused).
 * @return b_write_temp_internal's end pointer.
 * @post As b_write_temp_internal.
 *
 * @par Side Effects:
 *   Those of b_write_temp_internal.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note `interval` is intentionally unused; retries follow the configured cadence.
 */

char *
b_write_temp(char *dst, unsigned int dst_size, const char *temp_file, unsigned short *interval)
{
	char *p = dst;
	p = b_write_temp_internal(p, dst_size, temp_file);
	(void)dst_size;
	(void)interval;
	return p;
}

/**
 * @anchor spec_b_write_tempfd
 * @brief Standard block-writer wrapper around b_write_tempfd_internal.
 *
 * @pre As b_write_tempfd_internal.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param fd Open sensor fd.
 * @param interval Countdown (unused).
 * @return b_write_tempfd_internal's end pointer.
 * @post As b_write_tempfd_internal.
 *
 * @par Side Effects:
 *   Those of b_write_tempfd_internal.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Used by b_write_cpu_temp (CPU temp) and b_write_gpu_temp (nvspeed GPU temp).
 */

char *
b_write_tempfd(char *dst, unsigned int dst_size, int fd, unsigned short *interval)
{
	char *p = dst;
	p = b_write_tempfd_internal(p, dst_size, fd);
	(void)dst_size;
	(void)interval;
	return p;
}
