/* Spec contracts: spec_B_PAGE_SIZE spec_b_meminfo spec_b_meminfo_read spec_b_meminfo_sz spec_b_meminfo_time spec_b_ram_init spec_b_read_ram_usage_available spec_b_read_ram_usage_percent spec_b_write_ram_usage_ spec_b_write_ram_usage_available spec_b_write_ram_usage_percent spec_fd_ram */
static void case_test_b_read_ram_usage_percent_test_blocks_ram_test_b_read_ram_usage_percent(void){
	printf("  [ram 3] b_read_ram_usage_percent math / missing keys         ... ");
	ram_reset("MemTotal: 1000 kB\nMemFree: 500 kB\nMemAvailable: 250 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), 75, "used percent from exact keys");

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 1000 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), 0, "fully available yields zero");

	ram_reset("MemTotal: 1000 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1, "missing MemAvailable fails");

	ram_reset("MemAvailable: 250 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_percent(), -1, "missing MemTotal fails");
}
