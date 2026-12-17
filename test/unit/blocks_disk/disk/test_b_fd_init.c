/* Spec contracts: spec_b_fd_init spec_b_mountpoint spec_b_mountpoint_getfd spec_b_mountpoint_home_fd spec_b_mountpoint_root_fd spec_b_read_disk_usage_percent spec_b_read_statvfs spec_b_statvfs spec_b_statvfs_time spec_b_write_disk_usage_ spec_b_write_disk_usage_free spec_b_write_disk_usage_percent */
static void case_test_b_fd_init_test_blocks_disk_test_b_fd_init(void){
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
