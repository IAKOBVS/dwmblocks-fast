int test_nfail;
#include "test/support/unit-blocks_disk-fixture.h"
#include "test/unit/blocks_disk/disk/test_b_fd_init.c"
#include "test/unit/blocks_disk/disk/test_b_mountpoint_getfd.c"
#include "test/unit/blocks_disk/disk/test_b_read_disk_usage_percent.c"
#include "test/unit/blocks_disk/disk/test_b_read_statvfs.c"
#include "test/unit/blocks_disk/disk/test_disk_writers.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_b_fd_init_test_blocks_disk_test_b_fd_init();
	case_test_b_mountpoint_getfd_test_blocks_disk_test_b_mountpoint_getfd();
	case_test_b_read_disk_usage_percent_test_blocks_disk_test_b_read_disk_usage_percent();
	case_test_b_read_statvfs_test_blocks_disk_test_b_read_statvfs();
	case_test_disk_writers_test_blocks_disk_test_disk_writers();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-blocks_disk");
	return failed ? 1 : 0;
}
