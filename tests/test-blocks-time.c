/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-time.c — deterministic time/date block contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-time-bin tests/test-blocks-time.c
 */

/* spec_g_tm_block: cached tm storage is used by the deterministic writers. */

#define NDEBUG 1
#define _GNU_SOURCE 1
#include "test-support.h"

#include <time.h>

static time_t test_time_now_value;
static int test_time_now_calls;
static int test_time_now_fail;
static int test_time_localtime_fail;
static int test_time_localtime_calls;
static int test_time_gmtime_fail;
static int test_time_gmtime_calls;
static time_t test_time_gmtime_arg;
static struct tm test_time_local_tm;
static struct tm test_time_gm_tm;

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

#define main time_block_main
#include "../blocks/time.c"
#undef main

#define NS_PER_SEC 1000000000ULL

static void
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
static void
test_b_time_init(void)
{
	printf("  [timeblk 1] b_time_init offset / failure / negative offset    ... ");
	time_reset();
	test_time_local_tm.tm_gmtoff = 7200;
	TEST_CHECK_EQ(b_time_init(), 7200, "east offset returned");
	TEST_CHECK_EQ(test_time_now_calls, 1, "clock sampled once");
	TEST_CHECK_EQ(test_time_localtime_calls, 1, "localtime called once");

	time_reset();
	test_time_now_fail = 1;
	TEST_CHECK_EQ(b_time_init(), -1, "time failure returns -1");

	time_reset();
	test_time_localtime_fail = 1;
	TEST_CHECK_EQ(b_time_init(), -1, "localtime failure returns -1");

	time_reset();
	test_time_local_tm.tm_gmtoff = -3600;
	TEST_CHECK_EQ(b_time_init(), -3600, "west offset returned");
}

/* spec_b_read_time P/N/B: offset caching and time adjustment. */
static void
test_b_read_time(void)
{
	printf("  [timeblk 2] b_read_time caches offset and adjusts clock      ... ");
	time_reset();
	test_time_now_value = 5000;
	test_time_local_tm.tm_gmtoff = 3600;
	test_time_gm_tm.tm_hour = 7;
	struct tm *tm = b_read_time();
	TEST_CHECK(tm == &g_tm, "shared tm returned");
	TEST_CHECK_EQ(tm->tm_hour, 7, "gmtime result copied");
	TEST_CHECK_EQ(utc_off, 3600, "offset cached");
	TEST_CHECK_EQ(test_time_gmtime_arg, 8600, "clock adjusted by offset");
	int localtime_calls = test_time_localtime_calls;

	test_time_local_tm.tm_gmtoff = 9999;
	test_time_now_value = 6000;
	(void)b_read_time();
	TEST_CHECK_EQ(utc_off, 3600, "cached offset is reused");
	TEST_CHECK_EQ(test_time_localtime_calls, localtime_calls,
	              "localtime not called again after caching");
	TEST_CHECK_EQ(test_time_gmtime_arg, 9600, "new sample uses cached offset");

	time_reset();
	test_time_localtime_fail = 1;
	TEST_CHECK(b_read_time() == NULL, "offset failure returns NULL");

	time_reset();
	test_time_local_tm.tm_gmtoff = 3600;
	(void)b_read_time();
	test_time_now_fail = 1;
	TEST_CHECK(b_read_time() == NULL, "clock failure after cache returns NULL");

	time_reset();
	test_time_local_tm.tm_gmtoff = 3600;
	test_time_gmtime_fail = 1;
	TEST_CHECK(b_read_time() == NULL, "gmtime_r failure returns NULL");
}

/* spec_b_write_time P/N/B: 12-hour conversion and minute alignment. */
static void
test_b_write_time(void)
{
	printf("  [timeblk 3] b_write_time 12h boundaries / interval           ... ");
	char dst[32];
	unsigned short interval;

	time_reset();
	test_time_local_tm.tm_gmtoff = 0;
	test_time_gm_tm.tm_hour = 0;
	test_time_gm_tm.tm_min = 5;
	test_time_gm_tm.tm_sec = 10;
	char *end = b_write_time(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "12:05 AM", "midnight renders 12 AM");
	TEST_CHECK(end == dst + strlen(dst), "end pointer after time text");
	TEST_CHECK_EQ(interval, 50, "next-minute interval");

	time_reset();
	test_time_gm_tm.tm_hour = 12;
	test_time_gm_tm.tm_min = 0;
	test_time_gm_tm.tm_sec = 0;
	(void)b_write_time(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "12:00 PM", "noon renders 12 PM");
	TEST_CHECK_EQ(interval, 60, "second zero yields 60-second interval");

	time_reset();
	test_time_gm_tm.tm_hour = 13;
	test_time_gm_tm.tm_min = 59;
	test_time_gm_tm.tm_sec = 59;
	(void)b_write_time(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "1:59 PM", "afternoon renders 1 PM");
	TEST_CHECK_EQ(interval, 1, "last second of minute");

	time_reset();
	test_time_gmtime_fail = 1;
	TEST_CHECK(b_write_time(dst, sizeof(dst), NULL, &interval) == NULL,
	           "reader failure returns NULL via DIE");
}

/* spec_b_write_date P/N/B: content, clamp, and wide year. */
static void
test_b_write_date(void)
{
	printf("  [timeblk 4] b_write_date oracle / clamp / wide year          ... ");
	char dst[64];
	unsigned short interval;

	time_reset();
	test_time_local_tm.tm_gmtoff = 0;
	test_time_gm_tm.tm_wday = 0;
	test_time_gm_tm.tm_mday = 1;
	test_time_gm_tm.tm_mon = 0;
	test_time_gm_tm.tm_year = 126;
	test_time_gm_tm.tm_hour = 10;
	test_time_gm_tm.tm_min = 30;
	test_time_gm_tm.tm_sec = 15;
	char *end = b_write_date(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "Sun, 1 Jan 2026", "date content");
	TEST_CHECK(end == dst + strlen(dst), "end pointer after date text");
	TEST_CHECK_EQ(interval, 48584, "seconds until midnight");

	time_reset();
	test_time_gm_tm.tm_hour = 0;
	test_time_gm_tm.tm_min = 0;
	test_time_gm_tm.tm_sec = 0;
	(void)b_write_date(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_EQ(interval, (unsigned short)-1, "long wait clamps to USHRT_MAX");

	time_reset();
	test_time_gm_tm.tm_year = 8100;
	(void)b_write_date(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "Sun, 0 Jan 10000", "five-digit year prints fully");

	time_reset();
	test_time_gmtime_fail = 1;
	TEST_CHECK(b_write_date(dst, sizeof(dst), NULL, &interval) == NULL,
	           "reader failure returns NULL via DIE");
}

int
main(void)
{
	(void)NS_PER_SEC;
	printf("dwmblocks-fast time block tests\n");
	printf("===============================\n\n");

	test_b_time_init();
	test_b_read_time();
	test_b_write_time();
	test_b_write_date();

	TEST_REPORT("blocks-time");
	return test_nfail ? 1 : 0;
}
