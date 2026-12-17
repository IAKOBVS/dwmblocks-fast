/* Spec contracts: spec_B_PAGE_SIZE spec_b_meminfo spec_b_meminfo_read spec_b_meminfo_sz spec_b_meminfo_time spec_b_ram_init spec_b_read_ram_usage_available spec_b_read_ram_usage_percent spec_b_write_ram_usage_ spec_b_write_ram_usage_available spec_b_write_ram_usage_percent spec_fd_ram */
static void case_test_b_read_ram_usage_available_test_blocks_ram_test_b_read_ram_usage_available(void){
	printf("  [ram 4] b_read_ram_usage_available KiB / missing key        ... ");
	ram_reset("MemTotal: 4096 kB\nMemAvailable: 2048 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_available(), 2048ULL * U_KIB,
	              "available KiB converted to bytes");

	ram_reset("MemTotal: 4096 kB\n");
	TEST_CHECK_EQ(b_read_ram_usage_available(), (unsigned long long)-1,
	              "missing key sentinel");
}
