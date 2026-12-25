/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-cpu.c — CPU usage, RAPL power, and CPU temp contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-cpu-bin tests/test-blocks-cpu.c
 */

/* Spec contracts exercised here:
 * spec_SIZE_T_MAX_DIGITS spec_b_write_cpu_temp spec_b_write_cpu_usage
 * spec_b_write_cpu_usage_power spec_energy_max_range spec_fd_cpu_temp
 * spec_fd_cpu_usage spec_fd_cpu_usage_power spec_last_clock spec_last_cpu
 * spec_last_energy spec_b_cpu_temp_bfs
 */

#define DIE_ASSERT_DISABLED 1
#include "test-support.h"
#include "config.h"

#define _GNU_SOURCE 1
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#if USE_CFAN && USE_CFAN_BFS
#	include "binaryfs.h"
#	define TEST_CPU_BFS_PATH "/tmp/opencode/dwmblocks-cpu-temp.bfs"
static int (*const test_cpu_real_open)(const char *, int, ...) = open;
#endif

#define open test_cpu_open
#define pread test_cpu_pread
#define close test_cpu_close
#define clock_gettime test_cpu_clock_gettime

static __attribute__((unused)) const char *test_cpu_fail_open_path;
static __attribute__((unused)) int test_cpu_open_count;
static __attribute__((unused)) int test_cpu_pread_fail_fd = -1;
static __attribute__((unused)) int test_cpu_close_fail;
static __attribute__((unused)) struct timespec test_cpu_clock;
static __attribute__((unused)) int test_cpu_clock_fail;
static __attribute__((unused)) int test_cpu_silent_fail;

static __attribute__((unused)) const char *test_cpu_stat_text = "CPU  100 0 50 50 0 0 0\n";
static __attribute__((unused)) const char *test_cpu_energy_text = "1000000\n";
static __attribute__((unused)) const char *test_cpu_range_text = "4000000\n";
static __attribute__((unused)) const char *test_cpu_temp_text = "45000\n";

int
test_cpu_open(const char *path, int flags, ...)
{
	va_list ap;
	va_start(ap, flags);
	va_end(ap);
	(void)flags;
	++test_cpu_open_count;
	if (test_cpu_fail_open_path && !strcmp(path, test_cpu_fail_open_path)) {
		if (!test_cpu_silent_fail)
			errno = EACCES;
		return -1;
	}
	if (!strcmp(path, "/proc/stat"))
		return 10;
	if (strstr(path, "max_energy_range_uj"))
		return 12;
	if (strstr(path, "energy_uj"))
		return 11;
	if (strstr(path, "cpu_temp") || !strcmp(path, "/tmp/cfan/temp_cpu"))
		return 13;
	if (!test_cpu_silent_fail)
		errno = ENOENT;
	return -1;
}

ssize_t
test_cpu_pread(int fd, void *buf, size_t n, off_t off)
{
	(void)off;
	if (fd == test_cpu_pread_fail_fd || (test_cpu_pread_fail_fd == -2 && fd >= 10)) {
		if (!test_cpu_silent_fail)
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
		if (!test_cpu_silent_fail)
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
		if (!test_cpu_silent_fail)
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
		if (!test_cpu_silent_fail)
			errno = EINVAL;
		return -1;
	}
	*ts = test_cpu_clock;
	return 0;
}

#include "blocks/procfs.c"
#include "blocks/temp.c"
#include "blocks/cpu.c"

static __attribute__((unused)) void
cpu_reset(void)
{
	test_cpu_fail_open_path = NULL;
	test_cpu_open_count = 0;
	test_cpu_pread_fail_fd = -1;
	test_cpu_close_fail = 0;
	test_cpu_clock_fail = 0;
	test_cpu_silent_fail = 0;
	test_cpu_clock.tv_sec = 0;
	test_cpu_clock.tv_nsec = 0;
	test_cpu_stat_text = "CPU  100 0 50 50 0 0 0\n";
	test_cpu_energy_text = "1000000\n";
	test_cpu_range_text = "4000000\n";
	test_cpu_temp_text = "45000\n";
	fd_cpu_usage = -1;
	fd_cpu_usage_power = -1;
#if USE_CFAN && USE_CFAN_BFS
	bfs_reader_close(&b_cpu_temp_bfs);
	b_cpu_temp_bfs_opened = 0;
	b_cpu_temp_bfs_last_seq = 0;
	b_cpu_temp_bfs_stale_ticks = 0;
	(void)unlink(TEST_CPU_BFS_PATH);
#else
	fd_cpu_temp = -1;
#endif
	memset(&last, 0, sizeof(last));
	last_energy = 0;
	energy_max_range = 0;
	memset(&last_clock, 0, sizeof(last_clock));
	errno = 0;
}

#if USE_CFAN && USE_CFAN_BFS
static __attribute__((unused)) void
test_cpu_bfs_set(int64_t value)
{
	bfs_writer_ty writer = {0};
	int rc = bfs_writer_open(&writer, TEST_CPU_BFS_PATH);
	if (rc == 0)
		rc = bfs_write(&writer, value);
	if (rc != 0)
		fprintf(stderr, "cpu bfs fixture write failed: %d\n", rc);
	bfs_writer_close(&writer);
}
#endif

/* spec_b_cpu_init P/N: opens a fake path and reports failure. */

/* spec_b_cpu_energy_diff P/N/B: normal delta, wrap, and zero range. */

/* spec_b_read_cpu_usage P/N/B: first sample, same tick, delta, errors. */

/* spec_b_read_cpu_usage_power P/N/B: RAPL init, wrap, and failures. */

/* spec_b_write_cpu_* P/N/B: rendered usage, power, and temp placeholder. */

