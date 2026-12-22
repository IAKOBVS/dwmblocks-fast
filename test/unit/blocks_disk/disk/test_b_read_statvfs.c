/* Spec contracts: spec_b_fd_init spec_b_mountpoint spec_b_mountpoint_getfd spec_b_mountpoint_home_fd spec_b_mountpoint_root_fd spec_b_read_disk_usage_percent spec_b_read_statvfs spec_b_statvfs spec_b_statvfs_time spec_b_write_disk_usage_ spec_b_write_disk_usage_free spec_b_write_disk_usage_percent */
static void case_test_b_read_statvfs_test_blocks_disk_test_b_read_statvfs(void){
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
	test_fs_open_fail_errno = EACCES;
	test_fs_silent_fail = 1;
	TEST_CHECK_EQ(b_read_statvfs("/", &b_statvfs), -1,
	              "fd open failure without errno returns -1");

	disk_reset();
	test_fs_statvfs_fail = 1;
	TEST_CHECK_EQ(b_read_statvfs("/tmp", &b_statvfs), -1, "statvfs failure returns -1");
	test_fs_statvfs_fail = 0;
	test_fs_statvfs_data.f_blocks = 42;
	TEST_CHECK_EQ(b_read_statvfs("/tmp", &b_statvfs), 0, "retry after failure succeeds");
	TEST_CHECK_EQ(test_fs_statvfs_calls, 2, "failure did not stamp the cache");
	TEST_CHECK_EQ(b_statvfs.f_blocks, 42, "retry copies fresh data");

	disk_reset();
	test_fs_statvfs_fail = 1;
	test_fs_silent_fail = 1;
	TEST_CHECK_EQ(b_read_statvfs("/tmp", &b_statvfs), -1,
	              "statvfs failure without errno returns -1");

	disk_reset();
	test_fs_statvfs_fail = 1;
	TEST_CHECK_EQ(b_read_statvfs("/", &b_statvfs), -1, "fstatvfs failure returns -1");

	disk_reset();
	test_fs_statvfs_fail = 1;
	test_fs_silent_fail = 1;
	TEST_CHECK_EQ(b_read_statvfs("/", &b_statvfs), -1,
	              "fstatvfs failure without errno returns -1");
}
