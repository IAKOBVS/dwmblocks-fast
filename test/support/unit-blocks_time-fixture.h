/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-time.c — deterministic time/date block contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-time-bin tests/test-blocks-time.c
 */

/* spec_g_tm_block: cached tm storage is used by the deterministic writers. */

#define DIE_ASSERT_DISABLED 1
#define _GNU_SOURCE 1
#include "test-support.h"

#include <time.h>

static __attribute__((unused)) time_t test_time_now_value;
static __attribute__((unused)) int test_time_now_calls;
static __attribute__((unused)) int test_time_now_fail;
static __attribute__((unused)) int test_time_localtime_fail;
static __attribute__((unused)) int test_time_localtime_calls;
static __attribute__((unused)) int test_time_gmtime_fail;
static __attribute__((unused)) int test_time_gmtime_calls;
static __attribute__((unused)) time_t test_time_gmtime_arg;
static __attribute__((unused)) struct tm test_time_local_tm;
static __attribute__((unused)) struct tm test_time_gm_tm;

#define time test_time_now
#define localtime test_time_localtime
#define gmtime_r test_time_gmtime_r

time_t
test_time_now(time_t *out)
{
	(void)out;
	++test_time_now_calls;
	if (test_time_now_fail)
		return (time_t)-1;
	return test_time_now_value;
}

struct tm *
test_time_localtime(const time_t *t)
{
	(void)t;
	++test_time_localtime_calls;
	if (test_time_localtime_fail)
		return NULL;
	return &test_time_local_tm;
}

struct tm *
test_time_gmtime_r(const time_t *t, struct tm *result)
{
	++test_time_gmtime_calls;
	test_time_gmtime_arg = *t;
	if (test_time_gmtime_fail)
		return NULL;
	*result = test_time_gm_tm;
	return result;
}

#define main production_main
#include "blocks/time.c"
#undef main

#define NS_PER_SEC 1000000000ULL

static __attribute__((unused)) void
time_reset(void)
{
	test_time_now_value = 1000;
	test_time_now_calls = 0;
	test_time_now_fail = 0;
	test_time_localtime_fail = 0;
	test_time_localtime_calls = 0;
	test_time_gmtime_fail = 0;
	test_time_gmtime_calls = 0;
	test_time_gmtime_arg = 0;
	memset(&test_time_local_tm, 0, sizeof(test_time_local_tm));
	memset(&test_time_gm_tm, 0, sizeof(test_time_gm_tm));
	test_time_local_tm.tm_gmtoff = 0;
	utc_off = -1;
	errno = 0;
}

/* spec_b_time_init P/N/B: offset source and failure conflation. */

/* spec_b_read_time P/N/B: offset caching and time adjustment. */

/* spec_b_write_time P/N/B: 12-hour conversion and minute alignment. */

/* spec_b_write_date P/N/B: content, clamp, and wide year. */

