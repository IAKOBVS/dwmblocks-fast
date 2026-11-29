/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-disk.c — disk/statvfs cache and writer contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-disk-bin tests/test-blocks-disk.c
 */

/* Spec contracts exercised here:
 * spec_b_mountpoint spec_b_mountpoint_home_fd spec_b_mountpoint_root_fd
 * spec_b_statvfs spec_b_statvfs_time spec_b_write_disk_usage_free
 * spec_b_write_disk_usage_percent
 */

#define NDEBUG 1
#include "test-support.h"
#include "test-fs-mocks.h"

unsigned int g_time;

#include "../blocks/disk.c"

static void
disk_reset(void)
{
	memset(&b_statvfs, 0, sizeof(b_statvfs));
	memset(&test_fs_statvfs_data, 0, sizeof(test_fs_statvfs_data));
	b_mountpoint = NULL;
	b_statvfs_time = (unsigned int)-1;
	b_mountpoint_root_fd = -1;
	b_mountpoint_home_fd = -1;
	test_fs_open_from = NULL;
	test_fs_open_to = NULL;
	test_fs_open_fail_errno = 0;
	test_fs_open_count = 0;
	test_fs_statvfs_fail = 0;
	test_fs_statvfs_calls = 0;
	g_time = 0;
	errno = 0;
}

/* spec_b_fd_init P/N/B: lazy open, failure retry, and caching. */
static void
test_b_fd_init(void)
{
	printf("  [disk 1] b_fd_init lazy open / failure / caching            ... ");
	disk_reset();
	int fd = -1;
	test_fs_open_fail_errno = EACCES;
	TEST_CHECK_EQ(b_fd_init("/dev/null", &fd), -1, "open failure returns -1");
	TEST_CHECK_EQ(fd, -1, "cached fd stays -1 on failure");

	disk_reset();
	test_fs_open_fail_errno = 0;
	fd = b_fd_init("/dev/null", &fd);
	TEST_CHECK(fd >= 0, "valid path opens");
	int calls = test_fs_open_count;
	TEST_CHECK_EQ(b_fd_init("/dev/null", &fd), fd, "cached fd returned");
	TEST_CHECK_EQ(test_fs_open_count, calls, "no reopen while cached");
}

/* spec_b_mountpoint_getfd P/N: exact match and unknown sentinel. */
static void
test_b_mountpoint_getfd(void)
{
	printf("  [disk 2] b_mountpoint_getfd exact matches / unknown         ... ");
	disk_reset();
	test_fs_open_from = "/";
	test_fs_open_to = "/dev/null";
	TEST_CHECK(b_mountpoint_getfd("/") >= 0, "root fd opens");
	TEST_CHECK_EQ(test_fs_open_count, 1, "root opened once");

	test_fs_open_from = "/home";
	TEST_CHECK(b_mountpoint_getfd("/home") >= 0, "home fd opens");
	TEST_CHECK_EQ(test_fs_open_count, 2, "home opened once");

	TEST_CHECK_EQ(b_mountpoint_getfd("/home/"), 0, "unknown mountpoint sentinel");
	TEST_CHECK_EQ(b_mountpoint_getfd("/tmp"), 0, "unsupported path sentinel");
	TEST_CHECK_EQ(test_fs_open_count, 2, "unknown paths never open");

	disk_reset();
	test_fs_open_from = "/";
	test_fs_open_to = "/dev/null";
	(void)b_mountpoint_getfd("/");
	int calls = test_fs_open_count;
	TEST_CHECK(b_mountpoint_getfd("/") >= 0, "cached root fd reused");
	TEST_CHECK_EQ(test_fs_open_count, calls, "cache prevents second open");
}

/* spec_b_read_statvfs P/N/B: time/pointer cache and error paths. */
static void
test_b_read_statvfs(void)
{
	printf("  [disk 3] b_read_statvfs cache keys and failures              ... ");
	disk_reset();
	test_fs_statvfs_data.f_blocks = 100;
	TEST_CHECK_EQ(b_read_statvfs("/tmp", &b_statvfs), 0, "statvfs succeeds");
	TEST_CHECK_EQ(test_fs_statvfs_calls, 1, "first read calls statvfs");
	TEST_CHECK_EQ(b_statvfs.f_blocks, 100, "data copied");
	TEST_CHECK_EQ(b_read_statvfs("/tmp", &b_statvfs), 0, "cached read succeeds");
	TEST_CHECK_EQ(test_fs_statvfs_calls, 1, "same second/pointer is cached");

	g_time = 1;
	test_fs_statvfs_data.f_blocks = 200;
	TEST_CHECK_EQ(b_read_statvfs("/tmp", &b_statvfs), 0, "new second refreshes");
	TEST_CHECK_EQ(test_fs_statvfs_calls, 2, "time change forces refresh");
	TEST_CHECK_EQ(b_statvfs.f_blocks, 200, "refreshed data copied");

	char other[] = "/tmp";
	TEST_CHECK_EQ(b_read_statvfs(other, &b_statvfs), 0, "same text, new pointer");
	TEST_CHECK_EQ(test_fs_statvfs_calls, 3, "pointer identity forces refresh");

	disk_reset();
	test_fs_statvfs_data.f_blocks = 7;
	TEST_CHECK_EQ(b_read_statvfs("/", &b_statvfs), 0, "known mountpoint succeeds");
	TEST_CHECK_EQ(test_fs_statvfs_calls, 1, "fstatvfs used for known fd");

	disk_reset();
	test_fs_open_fail_errno = EACCES;
	TEST_CHECK_EQ(b_read_statvfs("/", &b_statvfs), -1, "fd open failure returns -1");

	disk_reset();
	test_fs_statvfs_fail = 1;
	TEST_CHECK_EQ(b_read_statvfs("/tmp", &b_statvfs), -1, "statvfs failure returns -1");
}

/* spec_b_read_disk_usage_percent P/N/B: percent math and zero blocks. */
static void
test_b_read_disk_usage_percent(void)
{
	printf("  [disk 4] b_read_disk_usage_percent math / zero / failure     ... ");
	disk_reset();
	test_fs_statvfs_data.f_blocks = 100;
	test_fs_statvfs_data.f_bfree = 25;
	TEST_CHECK_EQ(b_read_disk_usage_percent("/tmp"), 75, "used percent from f_bfree");

	disk_reset();
	TEST_CHECK_EQ(b_read_disk_usage_percent("/tmp"), 0, "zero blocks yields zero percent");

	disk_reset();
	test_fs_statvfs_data.f_blocks = 3;
	test_fs_statvfs_data.f_bfree = 3;
	TEST_CHECK_EQ(b_read_disk_usage_percent("/tmp"), 0, "empty filesystem yields zero");

	disk_reset();
	test_fs_statvfs_fail = 1;
	TEST_CHECK_EQ(b_read_disk_usage_percent("/tmp"), (unsigned int)-1,
	              "statvfs failure sentinel");
}

/* spec_b_write_disk_usage_* P/N/B: rendering and failure propagation. */
static void
test_disk_writers(void)
{
	printf("  [disk 5] disk writers percent / humanized / failures         ... ");
	char dst[32];
	unsigned short interval = 9;

	disk_reset();
	test_fs_statvfs_data.f_blocks = 100;
	test_fs_statvfs_data.f_bfree = 37;
	char *end = b_write_disk_usage_percent(dst, sizeof(dst), "/tmp", &interval);
	TEST_CHECK_STR(dst, "63", "percent rendered");
	TEST_CHECK(end == dst + 2, "percent end pointer");
	TEST_CHECK_EQ(interval, 9, "interval untouched");

	disk_reset();
	char *zero_end = b_write_disk_usage_percent(dst, sizeof(dst), "/tmp", &interval);
	TEST_CHECK_STR(dst, "0", "zero-block filesystem renders 0");
	TEST_CHECK(zero_end == dst + 1, "zero end pointer");

	disk_reset();
	test_fs_statvfs_data.f_bsize = 1024;
	test_fs_statvfs_data.f_bavail = 2048;
	end = b_write_disk_usage_free(dst, sizeof(dst), "/tmp", &interval);
	TEST_CHECK_STR(dst, "2M", "free bytes humanized");
	TEST_CHECK(end == dst + 2, "humanized end pointer");

	disk_reset();
	test_fs_statvfs_data.f_bsize = 1;
	test_fs_statvfs_data.f_bavail = 512;
	(void)b_write_disk_usage_free(dst, sizeof(dst), "/tmp", &interval);
	TEST_CHECK_STR(dst, "512", "sub-KiB bytes printed raw");

	disk_reset();
	test_fs_statvfs_fail = 1;
	TEST_CHECK(b_write_disk_usage_percent(dst, sizeof(dst), "/tmp", &interval) == NULL,
	           "percent writer propagates statvfs failure");
	disk_reset();
	test_fs_statvfs_fail = 1;
	TEST_CHECK(b_write_disk_usage_free(dst, sizeof(dst), "/tmp", &interval) == NULL,
	           "free writer propagates statvfs failure");
}

int
main(void)
{
	printf("dwmblocks-fast disk block tests\n");
	printf("===============================\n\n");

	test_b_fd_init();
	test_b_mountpoint_getfd();
	test_b_read_statvfs();
	test_b_read_disk_usage_percent();
	test_disk_writers();

	TEST_REPORT("blocks-disk");
	return test_nfail ? 1 : 0;
}
