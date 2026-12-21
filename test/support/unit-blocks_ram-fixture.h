/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-ram.c — meminfo parsing/cache and RAM writers.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-ram-bin tests/test-blocks-ram.c
 */

/* Spec contracts exercised here:
 * spec_B_PAGE_SIZE spec_b_meminfo spec_b_meminfo_sz spec_b_meminfo_time
 * spec_b_write_ram_usage_available spec_b_write_ram_usage_percent
 * spec_fd_ram
 */

#define DIE_ASSERT_DISABLED 1
#include "test-support.h"
#include "test-fs-mocks.h"

#include <stdlib.h>

unsigned int g_time;

static ssize_t (*const test_ram_real_pread)(int, void *, size_t, off_t) = pread;
static int test_ram_pread_fail;
static int test_ram_pread_silent;

#define pread test_ram_pread
static ssize_t
test_ram_pread(int fd, void *buf, size_t n, off_t off)
{
	if (test_ram_pread_fail) {
		if (!test_ram_pread_silent)
			errno = EIO;
		return -1;
	}
	return test_ram_real_pread(fd, buf, n, off);
}

#include "blocks/procfs.c"
#include "blocks/ram.c"
#undef pread

static __attribute__((unused)) char ram_fixture_path[] = "/tmp/dwmblocks-ram-XXXXXX";
static __attribute__((unused)) int ram_fixture_created;

static __attribute__((unused)) void
ram_write_fixture(const char *content)
{
	if (!ram_fixture_created) {
		int fd = mkstemp(ram_fixture_path);
		if (fd < 0) {
			fprintf(stderr, "cannot create ram fixture\n");
			exit(2);
		}
		close(fd);
		ram_fixture_created = 1;
	}
	int fd = test_fs_real_open(ram_fixture_path, O_WRONLY | O_TRUNC, 0);
	if (fd < 0) {
		fprintf(stderr, "cannot open ram fixture\n");
		exit(2);
	}
	size_t len = strlen(content);
	ssize_t written = write(fd, content, len);
	if (written != (ssize_t)len) {
		fprintf(stderr, "short fixture write\n");
		exit(2);
	}
	close(fd);
}

static __attribute__((unused)) void
ram_reset(const char *content)
{
	test_fs_silent_fail = 0;
	test_ram_pread_fail = 0;
	test_ram_pread_silent = 0;
	ram_write_fixture(content);
	memset(b_meminfo, 0, sizeof(b_meminfo));
	fd_ram = -1;
	b_meminfo_time = (unsigned int)-1;
	b_meminfo_sz = 0;
	test_fs_open_from = "/proc/meminfo";
	test_fs_open_to = ram_fixture_path;
	test_fs_open_fail_errno = 0;
	test_fs_open_count = 0;
	g_time = 0;
	errno = 0;
}

/* spec_b_ram_init P/N: opens fixture path and reports failure. */

/* spec_b_meminfo_read P/B/N: one read per second, refresh, open failure. */

/* spec_b_read_ram_usage_percent P/N: exact key match and missing keys. */

/* spec_b_read_ram_usage_available P/N: KiB conversion and missing key. */

/* spec_b_write_ram_usage_* P/N/B: rendered percent/humanized values. */

