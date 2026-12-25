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

#include <assert.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>

#include "../macros.h"
#include "../utils.h"
#include "../blocks/temp.h"
#include "procfs.h"

#if USE_CFAN && USE_CFAN_BFS
#	include "binaryfs.h"
#endif

/**
 * @anchor spec_SIZE_T_MAX_DIGITS
 * @brief Decimal digit bound (20) for 64-bit RAPL counter reads.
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
 * @note Callers allocate `SIZE_T_MAX_DIGITS + 1` bytes for the NUL terminator.
 */

#define SIZE_T_MAX_DIGITS 20

/**
 * @anchor spec_fd_cpu_usage
 * @brief Cached fd for `/proc/stat`; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by b_read_cpu_usage; never closed explicitly.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Persists across SIGHUP restarts because b_init does not reset it.
 */

static int fd_cpu_usage = -1;
/**
 * @anchor spec_fd_cpu_usage_power
 * @brief Cached RAPL fd: -1 untried, -2 unavailable, >= 0 open.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Set by b_read_cpu_usage_power.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note -2 prevents repeated failed open attempts for missing RAPL files.
 */

static int fd_cpu_usage_power = -1;
#if USE_CFAN && USE_CFAN_BFS
/**
 * @anchor spec_b_cpu_temp_bfs
 * @brief binaryfs reader for the cfan CPU temperature counter.
 *
 * @pre Opened lazily by b_write_cpu_temp with bfs_reader_open.
 * @post Holds the mmap'd counter (whole degrees Celsius) once attached.
 *
 * @par Side Effects:
 *   Read via the non-blocking bfs_read_weak_seq; reattaches across restarts.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 */
static bfs_reader_ty b_cpu_temp_bfs;
static int b_cpu_temp_bfs_opened;
/* Heartbeat: seq is bumped by cfan every loop. */
static uint64_t b_cpu_temp_bfs_last_seq;
static unsigned int b_cpu_temp_bfs_stale_ticks;
#else
/**
 * @anchor spec_fd_cpu_temp
 * @brief Cached CPU temperature sensor fd; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by b_write_cpu_temp; read via b_write_tempfd.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note A failed open leaves -1 so the next tick retries with `"?"`.
 */

static int fd_cpu_temp = -1;
#endif

/* Single attempt; no startup sleep-retry loops (they froze the bar for
 * up to 10 s per missing file on machines without RAPL/temp sensors).
 * Missing files degrade to placeholder rendering instead. */
/**
 * @anchor spec_b_cpu_init
 * @brief Open a CPU/procfs sensor file exactly once.
 *
 * @pre `filename` NUL-terminated.
 * @param filename Procfs/sysfs path.
 * @return Open fd (>= 0), or -1 on failure.
 * @post Caller owns the fd on success.
 *
 * @par Side Effects:
 *   Opens a file descriptor; no diagnostics here.
 * @par Threading and Reentrancy:
 *   Main-loop only; fds stored in globals by callers.
 * @note Missing sensors degrade to placeholders in b_read_cpu_usage_power/b_write_cpu_temp rather than aborting.
 */

static int
b_cpu_init(const char *filename)
{
	return open(filename, O_RDONLY);
}

/**
 * @anchor spec_time_ty
 * @brief Seven `/proc/stat` jiffy counters plus derived totals.
 *
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; last is main-loop state.
 * @note `time` includes all seven counters; `cpu_time` excludes idle/iowait.
 */

typedef struct {
	unsigned long long user, nice, system, idle, iowait, irq, softirq;
	unsigned long long time;
	unsigned long long cpu_time;
} time_ty;
/**
 * @anchor spec_last_cpu
 * @brief Previous `/proc/stat` sample used by b_read_cpu_usage for delta computation.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_read_cpu_usage.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Zero-initialized, so the first reading is a lifetime average.
 */

static time_ty last;

/**
 * @anchor spec_b_read_cpu_usage
 * @brief Compute CPU usage percent from `/proc/stat` jiffy counters.
 *
 * @pre `/proc/stat` readable; last initially zeroed.
 * @return Usage percent, 0 on degenerate cases, -1 on read/open failure.
 * @post fd_cpu_usage fd open; last holds the latest sample.
 *
 * @par Side Effects:
 *   Reads procfs; mutates fd_cpu_usage/last; may print/assert via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop only; shared sample state.
 * @note The first call compares against zero, producing a lifetime average;
 *       counter wrap is ignored.
 * @param void No parameters.
 */

static int
b_read_cpu_usage(void)
{
	if (unlikely(fd_cpu_usage == -1)) {
		fd_cpu_usage = b_cpu_init("/proc/stat");
		if (unlikely(fd_cpu_usage < 0))
			DIE(return -1);
	}
	char buf[B_PAGE_SIZE + 1];
	const unsigned int read_sz = b_proc_read_filefd(buf, sizeof(buf), fd_cpu_usage);
	if (unlikely(read_sz == (unsigned int)-1))
		DIE(return -1);
	time_ty curr;
	const char *p = buf;
	/* clang-format off */
	p += S_LEN("CPU  ");
	curr.user = u_strtoull10(p, &p); p += S_LEN(" ");
	curr.nice = u_strtoull10(p, &p); p += S_LEN(" ");
	curr.system = u_strtoull10(p, &p); p += S_LEN(" ");
	curr.idle = u_strtoull10(p, &p); p += S_LEN(" ");
	curr.iowait = u_strtoull10(p, &p); p += S_LEN(" ");
	curr.irq = u_strtoull10(p, &p); p += S_LEN(" ");
	curr.softirq = u_strtoull10(p, &p);
	/* clang-format on */
	curr.time = curr.user + curr.nice + curr.system + curr.idle + curr.iowait + curr.irq + curr.softirq;
	curr.cpu_time = curr.user + curr.nice + curr.system + curr.irq + curr.softirq;
	if (unlikely(curr.time == 0))
		return 0;
	const unsigned long long time_diff = curr.time - last.time;
	/* Two samples within the same jiffy: avoid dividing by zero. */
	if (unlikely(time_diff == 0)) {
		last = curr;
		return 0;
	}
	const int usage = (int)((long double)100 * ((long double)(curr.cpu_time - last.cpu_time) / (long double)time_diff));
	last = curr;
	return usage;
}

/**
 * @anchor spec_last_energy
 * @brief Previous RAPL energy counter value in microjoules.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_read_cpu_usage_power.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Paired with last_clock for power computation.
 */

static unsigned long long last_energy;
/**
 * @anchor spec_energy_max_range
 * @brief RAPL counter wrap point in microjoules.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_read_cpu_usage_power; read by b_cpu_energy_diff.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Zero would make wrap correction ineffective.
 */

static unsigned long long energy_max_range;
/**
 * @anchor spec_last_clock
 * @brief Previous CLOCK_MONOTONIC sample for RAPL power deltas.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_read_cpu_usage_power.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Nonpositive clock deltas produce 0 watts.
 */

static struct timespec last_clock;

/* Return energy consumed in uJ between two RAPL counter snapshots,
 * correcting for the wrap of the counter at max_range_uj.
 * Tested by tests/test-edge-cases.c. */
/**
 * @anchor spec_b_cpu_energy_diff
 * @brief Compute a RAPL energy delta with wrap correction.
 *
 * @pre `curr`, `prev` and `max_range_uj` use consistent microjoule units.
 * @param curr Current counter reading.
 * @param prev Previous counter reading.
 * @param max_range_uj Counter wrap point.
 * @return Energy delta in microjoules.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note With `max_range_uj == 0` a wrapped counter yields a negative modular
 *       result; theoretical overflow wraps modulo 2^64.
 */

unsigned long long
b_cpu_energy_diff(unsigned long long curr, unsigned long long prev, unsigned long long max_range_uj)
{
	return (curr >= prev) ? curr - prev : curr + max_range_uj - prev;
}

/**
 * @anchor spec_b_read_cpu_usage_power
 * @brief Estimate package power in watts from RAPL counters.
 *
 * @pre `HAVE_POWERCAP` and capability for RAPL files.
 * @return Whole watts, 0 when unavailable or on same-tick calls, -1 only on fatal
 *         clock/read errors.
 * @post fd_cpu_usage_power encodes fd state (-1 untried, -2 unavailable, >= 0 open); last_energy/energy_max_range/
 *       last_clock updated.
 *
 * @par Side Effects:
 *   Opens/reads up to two RAPL files; mutates globals.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Missing RAPL degrades to 0 rather than aborting; the first sample has a
 *       zero baseline and may be inflated.
 * @param void No parameters.
 */

static int
b_read_cpu_usage_power(void)
{
	if (unlikely(fd_cpu_usage_power == -1)) {
		fd_cpu_usage_power = b_cpu_init("/sys/class/powercap/intel-rapl/intel-rapl:0/energy_uj");
		if (unlikely(fd_cpu_usage_power < 0)) {
			fd_cpu_usage_power = -2;
			return 0;
		}
		const int fd_range = b_cpu_init("/sys/class/powercap/intel-rapl/intel-rapl:0/max_energy_range_uj");
		if (unlikely(fd_range < 0)) {
			close(fd_cpu_usage_power);
			fd_cpu_usage_power = -2;
			return 0;
		}
		char rbuf[SIZE_T_MAX_DIGITS + 1];
		const unsigned int rsz = b_proc_read_filefd(rbuf, sizeof(rbuf), fd_range);
		if (unlikely(rsz == (unsigned int)-1)) {
			close(fd_range);
			close(fd_cpu_usage_power);
			fd_cpu_usage_power = -2;
			return 0;
		}
		const char *unused_range;
		energy_max_range = u_strtoull10(rbuf, &unused_range);
		if (unlikely(close(fd_range) == -1))
			DIE(return -1);
	}
	if (unlikely(fd_cpu_usage_power == -2))
		return 0;
	char buf[SIZE_T_MAX_DIGITS + 1];
	const unsigned int read_sz = b_proc_read_filefd(buf, sizeof(buf), fd_cpu_usage_power);
	if (unlikely(read_sz == (unsigned int)-1))
		DIE(return -1);
	const char *unused;
	struct timespec curr_clock;
	if (unlikely(clock_gettime(CLOCK_MONOTONIC, &curr_clock) != 0))
		DIE(return -1);
	const unsigned long long curr_energy = u_strtoull10(buf, &unused);
	const double clock_diff = (double)(curr_clock.tv_sec - last_clock.tv_sec) + (double)(curr_clock.tv_nsec - last_clock.tv_nsec) / 1000000000;
	const unsigned long long energy_diff = b_cpu_energy_diff(curr_energy, last_energy, energy_max_range);
	last_energy = curr_energy;
	last_clock = curr_clock;
	/* Avoid dividing by zero when called twice within the same tick. */
	if (unlikely(clock_diff <= 0))
		return 0;
	return (int)((double)energy_diff / (clock_diff * 1000000.0));
}

/**
 * @anchor spec_b_write_cpu_usage
 * @brief Render CPU usage percent as 1–3 decimal digits.
 *
 * @pre `/proc/stat` available; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return End pointer, with `?` written after a failed read.
 * @post Decimal percent written.
 *
 * @par Side Effects:
 *   Those of b_read_cpu_usage.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A -1 result from b_read_cpu_usage is fatal; values above 999 would assert in u_utoa_le3_p.
 */

char *
b_write_cpu_usage(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	char *p = dst;
	const int usage = b_read_cpu_usage();
	if (unlikely(usage == -1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	if (unlikely(usage <= -1))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	p = u_utoa_le3_p((unsigned int)usage, p);
	(void)dst_size;
	(void)unused;
	(void)interval;
	return p;
}

/**
 * @anchor spec_b_write_cpu_usage_power
 * @brief Render package power in watts, allowing more than three digits.
 *
 * @pre `dst` writable for up to 21 bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return End pointer, with `?` written when the RAPL read fails.
 * @post Decimal watts written.
 *
 * @par Side Effects:
 *   Those of b_read_cpu_usage_power.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Uses u_utoa_le3_p below 1000 W and u_ulltoa_p otherwise; a -1 from
 *       b_read_cpu_usage_power is fatal (it would otherwise become UINT_MAX).
 */

char *
b_write_cpu_usage_power(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	char *p = dst;
	const int usage = b_read_cpu_usage_power();
	if (unlikely(usage < 0))
		DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
	/* Watts are unbounded (>999 W on HEDT under load): use the
	 * general writer, not the 3-digit fast path. */
	if (likely(usage < 1000))
		p = u_utoa_le3_p(usage, p);
	else
		p = u_utoa_p(usage, p);
	(void)dst_size;
	(void)unused;
	(void)interval;
	return p;
}

/**
 * @anchor spec_b_write_cpu_temp
 * @brief Render CPU temperature via cfan binaryfs, legacy cfan text, or sysfs.
 *
 * @pre `temp_file` NUL-terminated; the selected IPC input or HAVE_SYSFS is available.
 * @param dst Output buffer.
 * @param dst_size Capacity forwarded to b_write_tempfd.
 * @param temp_file cfan counter/text path or sysfs sensor path.
 * @param interval Countdown forwarded to b_write_tempfd.
 * @return End pointer with temperature digits or `?`.
 * @post Temperature digits or `?` in `dst`; reader/fd state may be updated.
 *
 * @par Side Effects:
 *   Opens/maps the cfan counter or opens/reads a sensor fd; never aborts on a
 *   missing cfan counter.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note With USE_CFAN_BFS the value is read non-blockingly with
 *       bfs_read_weak_seq and `?` is rendered when unavailable or stale
 *       (unchanged seq for USE_CFAN_BFS_STALE_TICKS renders). Without it the
 *       legacy cfan text path is `/tmp/cfan/temp_cpu`; otherwise `temp_file`
 *       is the sysfs path and is cached after the first successful open.
 */

char *
b_write_cpu_temp(char *dst, unsigned int dst_size, const char *temp_file, unsigned short *interval)
{
#if USE_CFAN && USE_CFAN_BFS
	int64_t value;
	uint64_t seq;
	if (unlikely(!b_cpu_temp_bfs_opened)) {
		/* Single attempt; a missing counter renders a placeholder and
		 * retries on the next tick. */
		if (unlikely(bfs_reader_open(&b_cpu_temp_bfs, temp_file) != 0))
			return u_stpcpy_len(dst, S_LITERAL("?"));
		b_cpu_temp_bfs_opened = 1;
	}
	if (unlikely(!bfs_read_weak_seq(&b_cpu_temp_bfs, &value, &seq)))
		return u_stpcpy_len(dst, S_LITERAL("?"));
	if (seq == b_cpu_temp_bfs_last_seq) {
		if (++b_cpu_temp_bfs_stale_ticks >= USE_CFAN_BFS_STALE_TICKS)
			return u_stpcpy_len(dst, S_LITERAL("?"));
	} else {
		b_cpu_temp_bfs_last_seq = seq;
		b_cpu_temp_bfs_stale_ticks = 0;
	}
	if (unlikely(value < 0) || unlikely(value > 999))
		return u_stpcpy_len(dst, S_LITERAL("?"));
	(void)dst_size;
	(void)interval;
	return u_utoa_le3_p((unsigned int)value, dst);
#else
#	if USE_CFAN
	temp_file = "/tmp/cfan/temp_cpu";
#	endif
	if (unlikely(fd_cpu_temp == -1)) {
		fd_cpu_temp = b_cpu_init(temp_file);
		if (unlikely(fd_cpu_temp < 0))
			/* Missing sensor: placeholder now, retry open next tick. */
			return u_stpcpy_len(dst, S_LITERAL("?"));
	}
	(void)temp_file;
	return b_write_tempfd(dst, dst_size, fd_cpu_temp, interval);
#endif
}
