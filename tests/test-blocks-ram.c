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

#define NDEBUG 1
#include "test-support.h"
#include "test-fs-mocks.h"

#include <stdlib.h>

unsigned int g_time;

#include "../blocks/procfs.c"
#include "../blocks/ram.c"

static char ram_fixture_path[] = "/tmp/dwmblocks-ram-XXXXXX";
static int ram_fixture_created;

static void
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

static void
ram_reset(const char *content)
{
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
static void
test_b_ram_init(void)
{
	printf("  [ram 1] b_ram_init open / failure                            ... ");
	ram_reset("MemTotal: 1000 kB\n");
	int fd = b_ram_init("/proc/meminfo");
	TEST_CHECK(fd >= 0, "meminfo path opens");
	close(fd);

	test_fs_open_fail_errno = EACCES;
	TEST_CHECK_EQ(b_ram_init("/proc/meminfo"), -1, "open failure returns -1");
}

/* spec_b_meminfo_read P/B/N: one read per second, refresh, open failure. */
static void
test_b_meminfo_read(void)
{
	printf("  [ram 2] b_meminfo_read cache / refresh / failure             ... ");
	ram_reset("MemTotal: 1000 kB\nMemAvailable: 250 kB\n");
	TEST_CHECK_EQ(b_meminfo_read(b_meminfo, sizeof(b_meminfo)), 0, "first read succeeds");
	TEST_CHECK(test_fs_open_count >= 1, "meminfo opened");
	TEST_CHECK(strstr(b_meminfo, "MemTotal") != NULL, "snapshot cached");
	TEST_CHECK(b_meminfo_sz > 0, "snapshot length recorded");

	ram_write_fixture("MemTotal: 9999 kB\nMemAvailable: 1111 kB\n");
	TEST_CHECK_EQ(b_meminfo_read(b_meminfo, sizeof(b_meminfo)), 0, "cached read succeeds");
	TEST_CHECK(strstr(b_meminfo, "MemTotal: 1000") != NULL,
	           "same-second snapshot is reused");

	g_time = 1;
	TEST_CHECK_EQ(b_meminfo_read(b_meminfo, sizeof(b_meminfo)), 0, "new second succeeds");
	TEST_CHECK(strstr(b_meminfo, "MemTotal: 9999") != NULL,
	           "time change refreshes snapshot");

	ram_reset("MemTotal: 1 kB\n");
	test_fs_open_fail_errno = EACCES;
	TEST_CHECK_EQ(b_meminfo_read(b_meminfo, sizeof(b_meminfo)), -1,
	              "open failure returns -1 via DIE");
}

/* spec_b_read_ram_usage_percent P/N: exact key match and missing keys. */
static void
test_b_read_ram_usage_percent(void)
{
	printf("  [ram 3] b_read_ram_usage_percent math / missing keys         ... ");
	ram_reset("MemTotal: 1000 kB\nMemFree: 500 kB\nMemAvailable: 250 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), 75, "used percent from exact keys");

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 1000 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), 0, "fully available yields zero");

	ram_reset("MemTotal: 1000 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1, "missing MemAvailable fails");

	ram_reset("MemAvailable: 250 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1, "missing MemTotal fails");
}

/* spec_b_read_ram_usage_available P/N: KiB conversion and missing key. */
static void
test_b_read_ram_usage_available(void)
{
	printf("  [ram 4] b_read_ram_usage_available KiB / missing key        ... ");
	ram_reset("MemTotal: 4096 kB\nMemAvailable: 2048 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_available(), 2048ULL * U_KIB,
	              "available KiB converted to bytes");

	ram_reset("MemTotal: 4096 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_available(), (unsigned long long)-1,
	              "missing key sentinel");
}

/* spec_b_write_ram_usage_* P/N/B: rendered percent/humanized values. */
static void
test_ram_writers(void)
{
	printf("  [ram 5] ram writers percent / humanized / failures          ... ");
	char dst[32];
	unsigned short interval = 7;

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 250 kB\n");
	char *end = b_write_ram_usage_percent(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "75", "percent rendered");
	TEST_CHECK(end == dst + 2, "percent end pointer");
	TEST_CHECK_EQ(interval, 7, "interval untouched");

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 0 kB\n");
	(void)b_write_ram_usage_percent(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "100", "three-digit percent");

	ram_reset("MemTotal: 4096 kB\nMemAvailable: 2048 kB\n");
	end = b_write_ram_usage_available(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "2M", "available bytes humanized");
	TEST_CHECK(end == dst + 2, "available end pointer");

	ram_reset("MemTotal: 4096 kB\n");
	TEST_CHECK(b_write_ram_usage_percent(dst, sizeof(dst), NULL, &interval) == NULL,
	           "percent writer propagates failure");
	ram_reset("MemTotal: 4096 kB\n");
	TEST_CHECK(b_write_ram_usage_available(dst, sizeof(dst), NULL, &interval) == NULL,
	           "available writer propagates failure");
}

int
main(void)
{
	printf("dwmblocks-fast RAM block tests\n");
	printf("==============================\n\n");

	test_b_ram_init();
	test_b_meminfo_read();
	test_b_read_ram_usage_percent();
	test_b_read_ram_usage_available();
	test_ram_writers();

	if (ram_fixture_created)
		unlink(ram_fixture_path);
	TEST_REPORT("blocks-ram");
	return test_nfail ? 1 : 0;
}
