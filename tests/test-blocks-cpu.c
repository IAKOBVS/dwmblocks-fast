/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-cpu.c — CPU usage, RAPL power, and CPU temp contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-cpu-bin tests/test-blocks-cpu.c
 */

/* Spec contracts exercised here:
 * spec_SIZE_T_MAX_DIGITS spec_b_write_cpu_temp spec_b_write_cpu_usage
 * spec_b_write_cpu_usage_power spec_energy_max_range spec_fd_cpu_temp
 * spec_fd_cpu_usage spec_fd_cpu_usage_power spec_last_clock spec_last_cpu
 * spec_last_energy
 */

#define NDEBUG 1
#include "test-support.h"

#define _GNU_SOURCE 1
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define open test_cpu_open
#define pread test_cpu_pread
#define close test_cpu_close
#define clock_gettime test_cpu_clock_gettime

static const char *test_cpu_fail_open_path;
static int test_cpu_open_count;
static int test_cpu_pread_fail_fd = -1;
static int test_cpu_close_fail;
static struct timespec test_cpu_clock;
static int test_cpu_clock_fail;

static const char *test_cpu_stat_text = "CPU  100 0 50 50 0 0 0\n";
static const char *test_cpu_energy_text = "1000000\n";
static const char *test_cpu_range_text = "4000000\n";
static const char *test_cpu_temp_text = "45000\n";

int
test_cpu_open(const char *path, int flags, ...)
{
	va_list ap;
	va_start(ap, flags);
	va_end(ap);
	(void)flags;
	++test_cpu_open_count;
	if (test_cpu_fail_open_path && !strcmp(path, test_cpu_fail_open_path)) {
		errno = EACCES;
		return -1;
	}
	if (!strcmp(path, "/proc/stat"))
		return 10;
	if (strstr(path, "max_energy_range_uj"))
		return 12;
	if (strstr(path, "energy_uj"))
		return 11;
	if (strstr(path, "cpu_temp"))
		return 13;
	errno = ENOENT;
	return -1;
}

ssize_t
test_cpu_pread(int fd, void *buf, size_t n, off_t off)
{
	(void)off;
	if (fd == test_cpu_pread_fail_fd || (test_cpu_pread_fail_fd == -2 && fd >= 10)) {
		errno = EIO;
		return -1;
	}
	const char *text;
	switch (fd) {
	case 10:
		text = test_cpu_stat_text;
		break;
	case 11:
		text = test_cpu_energy_text;
		break;
	case 12:
		text = test_cpu_range_text;
		break;
	case 13:
		text = test_cpu_temp_text;
		break;
	default:
		errno = EBADF;
		return -1;
	}
	size_t len = strlen(text);
	if (len > n)
		len = n;
	memcpy(buf, text, len);
	return (ssize_t)len;
}

int
test_cpu_close(int fd)
{
	(void)fd;
	if (test_cpu_close_fail) {
		errno = EPIPE;
		return -1;
	}
	return 0;
}

int
test_cpu_clock_gettime(clockid_t id, struct timespec *ts)
{
	(void)id;
	if (test_cpu_clock_fail) {
		errno = EINVAL;
		return -1;
	}
	*ts = test_cpu_clock;
	return 0;
}

#include "../blocks/procfs.c"
#include "../blocks/temp.c"
#include "../blocks/cpu.c"

static void
cpu_reset(void)
{
	test_cpu_fail_open_path = NULL;
	test_cpu_open_count = 0;
	test_cpu_pread_fail_fd = -1;
	test_cpu_close_fail = 0;
	test_cpu_clock_fail = 0;
	test_cpu_clock.tv_sec = 0;
	test_cpu_clock.tv_nsec = 0;
	test_cpu_stat_text = "CPU  100 0 50 50 0 0 0\n";
	test_cpu_energy_text = "1000000\n";
	test_cpu_range_text = "4000000\n";
	test_cpu_temp_text = "45000\n";
	fd_cpu_usage = -1;
	fd_cpu_usage_power = -1;
	fd_cpu_temp = -1;
	memset(&last, 0, sizeof(last));
	last_energy = 0;
	energy_max_range = 0;
	memset(&last_clock, 0, sizeof(last_clock));
	errno = 0;
}

/* spec_b_cpu_init P/N: opens a fake path and reports failure. */
static void
test_b_cpu_init(void)
{
	printf("  [cpu 1] b_cpu_init open / failure                            ... ");
	cpu_reset();
	TEST_CHECK_EQ(b_cpu_init("/proc/stat"), 10, "known path opens");
	TEST_CHECK_EQ(test_cpu_open_count, 1, "one open recorded");

	test_cpu_fail_open_path = "/proc/stat";
	TEST_CHECK_EQ(b_cpu_init("/proc/stat"), -1, "failed open returns -1");
}

/* spec_b_cpu_energy_diff P/N/B: normal delta, wrap, and zero range. */
static void
test_b_cpu_energy_diff(void)
{
	printf("  [cpu 2] b_cpu_energy_diff normal / wrap / zero range         ... ");
	TEST_CHECK_EQ(b_cpu_energy_diff(900, 400, 1000), 500, "ordinary delta");
	TEST_CHECK_EQ(b_cpu_energy_diff(100, 900, 1000), 200, "wrap correction");
	TEST_CHECK_EQ(b_cpu_energy_diff(100, 99, 0), 1, "zero range with no wrap");
}

/* spec_b_read_cpu_usage P/N/B: first sample, same tick, delta, errors. */
static void
test_b_read_cpu_usage(void)
{
	printf("  [cpu 3] b_read_cpu_usage samples / zero diff / errors        ... ");
	cpu_reset();
	TEST_CHECK_EQ(b_read_cpu_usage(), 75, "first call is lifetime average");
	TEST_CHECK_EQ(fd_cpu_usage, 10, "proc stat fd cached");
	TEST_CHECK_EQ(b_read_cpu_usage(), 0, "identical sample yields zero");

	test_cpu_stat_text = "CPU  250 0 0 150 0 0 0\n";
	TEST_CHECK_EQ(b_read_cpu_usage(), 50, "delta computed from previous sample");

	cpu_reset();
	test_cpu_stat_text = "CPU  0 0 0 0 0 0 0\n";
	TEST_CHECK_EQ(b_read_cpu_usage(), 0, "zero total time yields zero");

	cpu_reset();
	test_cpu_fail_open_path = "/proc/stat";
	TEST_CHECK_EQ(b_read_cpu_usage(), -1, "open failure returns -1 via DIE");

	cpu_reset();
	test_cpu_pread_fail_fd = 10;
	TEST_CHECK_EQ(b_read_cpu_usage(), -1, "read failure returns -1 via DIE");
}

/* spec_b_read_cpu_usage_power P/N/B: RAPL init, wrap, and failures. */
static void
test_b_read_cpu_usage_power(void)
{
	printf("  [cpu 4] b_read_cpu_usage_power init / wrap / failures        ... ");
	cpu_reset();
	test_cpu_clock.tv_sec = 1;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 1, "first RAPL sample in whole watts");
	TEST_CHECK_EQ(energy_max_range, 4000000, "max range cached");

	test_cpu_energy_text = "3000000\n";
	test_cpu_clock.tv_sec = 2;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 2, "energy delta converted to watts");

	test_cpu_energy_text = "500000\n";
	test_cpu_clock.tv_sec = 3;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 1, "wrapped counter corrected");

	cpu_reset();
	test_cpu_fail_open_path = "/sys/class/powercap/intel-rapl/intel-rapl:0/energy_uj";
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 0, "missing RAPL degrades to zero");
	TEST_CHECK_EQ(fd_cpu_usage_power, -2, "unavailable sentinel recorded");
	int opens = test_cpu_open_count;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 0, "unavailable remains zero");
	TEST_CHECK_EQ(test_cpu_open_count, opens, "no retry after unavailable sentinel");

	cpu_reset();
	test_cpu_fail_open_path = "/sys/class/powercap/intel-rapl/intel-rapl:0/max_energy_range_uj";
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 0, "missing range degrades to zero");
	TEST_CHECK_EQ(fd_cpu_usage_power, -2, "range failure marks unavailable");

	cpu_reset();
	test_cpu_pread_fail_fd = 11;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), -1, "energy read failure returns -1");

	cpu_reset();
	test_cpu_clock_fail = 1;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), -1, "clock failure returns -1");

	cpu_reset();
	test_cpu_close_fail = 1;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), -1, "range close failure returns -1");
}

/* spec_b_write_cpu_* P/N/B: rendered usage, power, and temp placeholder. */
static void
test_cpu_writers(void)
{
	printf("  [cpu 5] cpu writers usage / power / temp                     ... ");
	char dst[32];
	unsigned short interval = 5;

	cpu_reset();
	char *end = b_write_cpu_usage(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "75", "percent rendered");
	TEST_CHECK(end == dst + 2, "percent end pointer");
	TEST_CHECK_EQ(interval, 5, "interval untouched");

	cpu_reset();
	test_cpu_stat_text = "CPU  0 0 0 0 0 0 0\n";
	(void)b_write_cpu_usage(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "0", "zero percent rendered");

	cpu_reset();
	test_cpu_energy_text = "2000000000\n";
	test_cpu_clock.tv_sec = 1;
	end = b_write_cpu_usage_power(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "2000", "power above 999 uses general writer");
	TEST_CHECK(end == dst + 4, "power end pointer");

	cpu_reset();
	test_cpu_energy_text = "1000000\n";
	test_cpu_clock.tv_sec = 1;
	(void)b_write_cpu_usage_power(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "1", "single-digit power uses fast writer");

	cpu_reset();
	end = b_write_cpu_temp(dst, sizeof(dst), "/sys/cpu_temp", &interval);
	TEST_CHECK_STR(dst, "45", "millidegree sensor formatted");
	TEST_CHECK(end == dst + 2, "temp end pointer");
	int opens = test_cpu_open_count;
	(void)b_write_cpu_temp(dst, sizeof(dst), "/other/temp", &interval);
	TEST_CHECK_STR(dst, "45", "cached temp fd ignores later path");
	TEST_CHECK_EQ(test_cpu_open_count, opens, "temp fd opened once");

	cpu_reset();
	test_cpu_fail_open_path = "/sys/cpu_temp";
	(void)b_write_cpu_temp(dst, sizeof(dst), "/sys/cpu_temp", &interval);
	TEST_CHECK_STR(dst, "?", "missing temp sensor placeholder");

	cpu_reset();
	test_cpu_temp_text = "1\n";
	(void)b_write_cpu_temp(dst, sizeof(dst), "/sys/cpu_temp", &interval);
	TEST_CHECK_STR(dst, "?", "short temp read placeholder");
}

int
main(void)
{
	printf("dwmblocks-fast CPU block tests\n");
	printf("==============================\n\n");

	test_b_cpu_init();
	test_b_cpu_energy_diff();
	test_b_read_cpu_usage();
	test_b_read_cpu_usage_power();
	test_cpu_writers();

	TEST_REPORT("blocks-cpu");
	return test_nfail ? 1 : 0;
}
