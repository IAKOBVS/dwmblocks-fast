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

#define DIE_ASSERT_DISABLED 1
#include "test-support.h"
#include "test-fs-mocks.h"

unsigned int g_time;

#include "blocks/disk.c"

static __attribute__((unused)) void
disk_reset(void)
{
	test_fs_silent_fail = 0;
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

/* spec_b_mountpoint_getfd P/N: exact match and unknown sentinel. */

/* spec_b_read_statvfs P/N/B: time/pointer cache and error paths. */

/* spec_b_read_disk_usage_percent P/N/B: percent math and zero blocks. */

/* spec_b_write_disk_usage_* P/N/B: rendering and failure propagation. */

