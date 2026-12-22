/* Spec contracts: spec_b_fd_init spec_b_mountpoint spec_b_mountpoint_getfd spec_b_mountpoint_home_fd spec_b_mountpoint_root_fd spec_b_read_disk_usage_percent spec_b_read_statvfs spec_b_statvfs spec_b_statvfs_time spec_b_write_disk_usage_ spec_b_write_disk_usage_free spec_b_write_disk_usage_percent */
static void case_test_disk_writers_test_blocks_disk_test_disk_writers(void){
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
	TEST_CHECK(b_write_disk_usage_percent(dst, sizeof(dst), "/tmp", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "percent writer degrades to ? after statvfs failure");
	disk_reset();
	test_fs_statvfs_fail = 1;
	test_fs_silent_fail = 1;
	TEST_CHECK(b_write_disk_usage_percent(dst, sizeof(dst), "/tmp", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "percent writer degrades to ? after silent statvfs failure");
	disk_reset();
	test_fs_statvfs_fail = 1;
	TEST_CHECK(b_write_disk_usage_free(dst, sizeof(dst), "/tmp", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "free writer degrades to ? after statvfs failure");
	disk_reset();
	test_fs_statvfs_fail = 1;
	test_fs_silent_fail = 1;
	TEST_CHECK(b_write_disk_usage_free(dst, sizeof(dst), "/tmp", &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "free writer degrades to ? after silent statvfs failure");
}
