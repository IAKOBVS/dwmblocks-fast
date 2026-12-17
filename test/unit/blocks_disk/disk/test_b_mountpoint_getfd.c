/* Spec contracts: spec_b_fd_init spec_b_mountpoint spec_b_mountpoint_getfd spec_b_mountpoint_home_fd spec_b_mountpoint_root_fd spec_b_read_disk_usage_percent spec_b_read_statvfs spec_b_statvfs spec_b_statvfs_time spec_b_write_disk_usage_ spec_b_write_disk_usage_free spec_b_write_disk_usage_percent */
static void case_test_b_mountpoint_getfd_test_blocks_disk_test_b_mountpoint_getfd(void){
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
