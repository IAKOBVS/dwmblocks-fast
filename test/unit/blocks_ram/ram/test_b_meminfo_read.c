/* Spec contracts: spec_B_PAGE_SIZE spec_b_meminfo spec_b_meminfo_read spec_b_meminfo_sz spec_b_meminfo_time spec_b_ram_init spec_b_read_ram_usage_available spec_b_read_ram_usage_percent spec_b_write_ram_usage_ spec_b_write_ram_usage_available spec_b_write_ram_usage_percent spec_fd_ram */
static void case_test_b_meminfo_read_test_blocks_ram_test_b_meminfo_read(void){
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

	ram_reset("MemTotal: 1 kB\n");
	test_fs_open_fail_errno = EACCES;
	test_fs_silent_fail = 1;
	TEST_CHECK_EQ(b_meminfo_read(b_meminfo, sizeof(b_meminfo)), -1,
	              "open failure without errno returns -1 via DIE");

	ram_reset("MemTotal: 1 kB\n");
	fd_ram = 999;
	TEST_CHECK_EQ(b_meminfo_read(b_meminfo, sizeof(b_meminfo)), -1,
	              "read failure returns -1 via DIE");

	ram_reset("MemTotal: 1 kB\n");
	test_ram_pread_fail = 1;
	test_ram_pread_silent = 1;
	errno = 0;
	TEST_CHECK_EQ(b_meminfo_read(b_meminfo, sizeof(b_meminfo)), -1,
	              "read failure without errno returns -1 via DIE");
}
