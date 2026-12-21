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

#include <time.h>
#include <assert.h>

#include "../macros.h"
#include "../utils.h"

/**
 * @anchor spec_utc_off
 * @brief Cached local UTC offset in seconds; -1 means "not computed".
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_read_time from b_time_init; read by b_read_time.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Captured once, so DST transitions are not reflected later.
 */

static time_t utc_off = -1;

/**
 * @anchor spec_b_time_init
 * @brief Determine the local UTC offset once at startup.
 *
 * @pre `time`/`localtime` available; `TZ` set as desired.
 * @return UTC offset in seconds, or -1 on failure.
 * @post No globals written by this function.
 *
 * @par Side Effects:
 *   Reads the system clock and timezone.
 * @par Threading and Reentrancy:
 *   Uses non-thread-safe `localtime`; called once from the main loop.
 * @note -1 is also a theoretical valid offset, so failure and offset conflate;
 *       b_read_time caches whichever value is returned.
 * @param void No parameters.
 */

time_t
b_time_init(void)
{
	const time_t t = time(NULL);
	if (t == (time_t)-1)
		return -1;
	const struct tm *tm = localtime(&t);
	if (unlikely(tm == NULL))
		return -1;
	return tm->tm_gmtoff;
}

/**
 * @anchor spec_g_tm_block
 * @brief Shared `struct tm` result buffer for both time blocks.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by b_read_time; read by b_write_time/b_write_date.
 * @par Threading and Reentrancy:
 *   Main-loop global; not thread-safe.
 * @note b_write_time and b_write_date in the same tick each call b_read_time and overwrite this buffer.
 */

static struct tm g_tm;

/**
 * @anchor spec_b_read_time
 * @brief Fill the shared `struct tm` with local time using the cached offset.
 *
 * @pre `g_tm` writable; utc_off initially -1.
 * @return Pointer to g_tm, or NULL on failure.
 * @post utc_off cached; g_tm filled.
 *
 * @par Side Effects:
 *   Reads clock; mutates utc_off/g_tm.
 * @par Threading and Reentrancy:
 *   `gmtime_r` is thread-safe, but g_tm is shared; main-loop only.
 * @note A fixed offset means DST transitions during a long-running process are
 *       not reflected; `time_t` addition may overflow in extreme cases.
 * @param void No parameters.
 */

static struct tm *
b_read_time(void)
{
	if (unlikely(utc_off == -1)) {
		utc_off = b_time_init();
		if (utc_off == -1)
			return NULL;
	}
	time_t t = time(NULL);
	if (unlikely(t == (time_t)-1))
		return NULL;
	t += utc_off;
	return gmtime_r(&t, &g_tm);
}

/* TODO: optimize, cache time formatting */
/* Format: 9:00 PM */
/**
 * @anchor spec_b_write_time
 * @brief Render a 12-hour clock and align the next update to the minute.
 *
 * @pre `dst` writable for about 9 bytes; `interval` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out countdown, set to seconds until the next minute.
 * @return End pointer, or NULL after DIE.
 * @post Time text written; `interval` set.
 *
 * @par Side Effects:
 *   Those of b_read_time; writes `dst` and `interval`.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Hour 0 becomes 12 AM and hour 12 becomes 12 PM; `tm_sec == 0` yields
 *       interval 60, overriding g_blocks's configured 59.
 */

char *
b_write_time(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	B_ASSERT(dst != NULL);
	B_ASSERT(interval != NULL);
	const struct tm *tm = b_read_time();
	if (unlikely(tm == NULL))
		DIE(return NULL);
	unsigned int h = (unsigned int)tm->tm_hour;
	char meridiem;
	char *p = dst;
	/* Convert to 12-hour clock. 0:00 is 12 AM, 12:00 is 12 PM. */
	if (h >= 12) {
		meridiem = 'P';
		if (h > 12)
			h -= 12;
	} else {
		meridiem = 'A';
		if (h == 0)
			h = 12;
	}
	/* Write hour */
	p = u_utoa_le2_p(h, p);
	/* Write : */
	*p++ = ':';
	/* Write minutes */
	if (tm->tm_min < 10) {
		/* One digit */
		*p++ = '0';
		*p++ = tm->tm_min + '0';
	} else {
		/* Two digits */
		*p++ = (tm->tm_min / 10) + '0';
		*p++ = (tm->tm_min % 10) + '0';
	}
	*p++ = ' ';
	/* AM or PM */
	*p++ = meridiem;
	*p++ = 'M';
	*p = '\0';
	/* Set next update for when minute changes. */
	*interval = (unsigned short)(60 - tm->tm_sec);
	(void)dst_size;
	(void)unused;
	return p;
}

/**
 * @anchor spec_b_write_date
 * @brief Render weekday, day, month and year, and align to midnight.
 *
 * @pre As b_write_time.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out countdown, clamped to 65535.
 * @return End pointer, or NULL after DIE.
 * @post Date text written; `interval` clamped.
 *
 * @par Side Effects:
 *   Those of b_read_time; writes `dst` and `interval`.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note The unsigned-short clamp means waits longer than 65535 seconds are
 *       split; years beyond 9999 print more digits via u_utoa_p.
 */

char *
b_write_date(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	const struct tm *tm = b_read_time();
	if (unlikely(tm == NULL))
		DIE(return NULL);
	char *p = dst;
	const char *days[] = {
		"Sun, ",
		"Mon, ",
		"Tue, ",
		"Wed, ",
		"Thu, ",
		"Fri, ",
		"Sat, ",
	};
	/* Write week day */
	p = u_stpcpy_len(p, days[tm->tm_wday], S_LEN("Day, "));
	/* Write month day */
	p = u_utoa_le2_p((unsigned int)tm->tm_mday, p);
	*p++ = ' ';
	const char *mons[] = {
		"Jan ",
		"Feb ",
		"Mar ",
		"Apr ",
		"May ",
		"Jun ",
		"Jul ",
		"Aug ",
		"Sep ",
		"Oct ",
		"Nov ",
		"Dec "
	};
	/* Write month */
	p = u_stpcpy_len(p, mons[tm->tm_mon], S_LEN("Mon "));
	/* Write year */
	p = u_utoa_p((unsigned int)tm->tm_year + 1900, p);
	/* Set next update for when the day changes. Max is 86399 s which
	 * exceeds unsigned short; clamp instead of wrapping (a wrapped
	 * value made the date re-run every ~5.8 h). */
	const unsigned int secs = ((23 - tm->tm_hour) * 3600) + ((59 - tm->tm_min) * 60) + (59 - tm->tm_sec);
	*interval = (unsigned short)MIN(secs, (unsigned int)(unsigned short)-1);
	(void)dst_size;
	(void)unused;
	return p;
}
