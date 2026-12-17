/* Spec contracts: spec_B_PAGE_SIZE spec_b_meminfo spec_b_meminfo_read spec_b_meminfo_sz spec_b_meminfo_time spec_b_ram_init spec_b_read_ram_usage_available spec_b_read_ram_usage_percent spec_b_write_ram_usage_ spec_b_write_ram_usage_available spec_b_write_ram_usage_percent spec_fd_ram */
static void case_test_b_ram_init_test_blocks_ram_test_b_ram_init(void){
	printf("  [ram 1] b_ram_init open / failure                            ... ");
	ram_reset("MemTotal: 1000 kB\n");
	int fd = b_ram_init("/proc/meminfo");
	TEST_CHECK(fd >= 0, "meminfo path opens");
	close(fd);

	test_fs_open_fail_errno = EACCES;
	TEST_CHECK_EQ(b_ram_init("/proc/meminfo"), -1, "open failure returns -1");
}
