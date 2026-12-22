/* Spec contracts: spec_B_PAGE_SIZE spec_b_meminfo spec_b_meminfo_read spec_b_meminfo_sz spec_b_meminfo_time spec_b_ram_init spec_b_read_ram_usage_available spec_b_read_ram_usage_percent spec_b_write_ram_usage_ spec_b_write_ram_usage_available spec_b_write_ram_usage_percent spec_fd_ram */
static void case_test_b_read_ram_usage_percent_test_blocks_ram_test_b_read_ram_usage_percent(void){
	printf("  [ram 3] b_read_ram_usage_percent math / missing keys         ... ");
	ram_reset("MemTotal: 1000 kB\nMemFree: 500 kB\nMemAvailable: 250 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), 75, "used percent from exact keys");

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 1000 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), 0, "fully available yields zero");

	ram_reset("MemTotal: 0 kB\nMemAvailable: 250 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1, "zero MemTotal fails");

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 2000 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), 0,
	              "available above total clamps to zero");

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 0 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), 100, "no available ram yields 100");

	ram_reset("MemTotal: 1000 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1, "missing MemAvailable fails");

	ram_reset("MemTotal: 1000 kB\n");
	errno = EIO;
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1,
	              "missing MemAvailable with errno set");

	ram_reset("MemAvailable: 250 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1, "missing MemTotal fails");

	ram_reset("MemAvailable: 250 kB\n");
	errno = EIO;
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1,
	              "missing MemTotal with errno set");

	ram_reset("MemAvailable: 250 kB\nMemTotal: 1000 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), 75,
	              "MemTotal last stops the scan early");

	ram_reset("MemTotal: 1000 kB\n1234567890: 5 kB\n123456789012: 6 kB\nMemAvailable: 250 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), 75,
	              "same-length non-matching keys are ignored");

	ram_reset("MemT0tal: 1000 kB\nMemAvailable: 250 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1,
	              "key-length match with different bytes is ignored");

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 250 kB\n");
	fd_ram = 999;
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1, "memory read failure propagates");

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 250 kB\n");
	test_ram_pread_fail = 1;
	test_ram_pread_silent = 1;
	errno = 0;
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1,
	              "memory read failure without errno propagates");
}
