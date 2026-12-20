/* Spec contracts: spec_b_fd_init spec_b_mountpoint spec_b_mountpoint_getfd spec_b_mountpoint_home_fd spec_b_mountpoint_root_fd spec_b_read_disk_usage_percent spec_b_read_statvfs spec_b_statvfs spec_b_statvfs_time spec_b_write_disk_usage_ spec_b_write_disk_usage_free spec_b_write_disk_usage_percent */
static void case_test_b_read_disk_usage_percent_test_blocks_disk_test_b_read_disk_usage_percent(void){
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

	disk_reset();
	test_fs_statvfs_fail = 1;
	test_fs_silent_fail = 1;
	TEST_CHECK_EQ(b_read_disk_usage_percent("/tmp"), (unsigned int)-1,
	              "statvfs failure without errno sentinel");
}
