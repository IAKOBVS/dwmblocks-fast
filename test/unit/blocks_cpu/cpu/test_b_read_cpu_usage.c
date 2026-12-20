/* Spec contracts: spec_SIZE_T_MAX_DIGITS spec_b_cpu_energy_diff spec_b_cpu_init spec_b_read_cpu_usage spec_b_read_cpu_usage_power spec_b_write_cpu_ spec_b_write_cpu_temp spec_b_write_cpu_usage spec_b_write_cpu_usage_power spec_energy_max_range spec_fd_cpu_temp spec_fd_cpu_usage spec_fd_cpu_usage_power spec_last_clock spec_last_cpu spec_last_energy */
static void case_test_b_read_cpu_usage_test_blocks_cpu_test_b_read_cpu_usage(void){
	printf("  [cpu 3] b_read_cpu_usage samples / zero diff / errors        ... ");
	cpu_reset();
	TEST_CHECK_EQ(b_read_cpu_usage(), 75, "first call is lifetime average");
	TEST_CHECK_EQ(fd_cpu_usage, 10, "proc stat fd cached");
	TEST_CHECK_EQ(b_read_cpu_usage(), 0, "identical sample yields zero");

	test_cpu_stat_text = "CPU  250 0 0 150 0 0 0\n";
	TEST_CHECK_EQ(b_read_cpu_usage(), 50, "delta computed from previous sample");

	cpu_reset();
	test_cpu_stat_text = "CPU  0 0 0 0 0 0 0\n";
	TEST_CHECK_EQ(b_read_cpu_usage(), 0, "zero total time yields zero");

	cpu_reset();
	test_cpu_fail_open_path = "/proc/stat";
	TEST_CHECK_EQ(b_read_cpu_usage(), -1, "open failure returns -1 via DIE");

	cpu_reset();
	test_cpu_fail_open_path = "/proc/stat";
	test_cpu_silent_fail = 1;
	TEST_CHECK_EQ(b_read_cpu_usage(), -1,
	              "open failure without errno returns -1 via DIE");

	cpu_reset();
	test_cpu_pread_fail_fd = 10;
	TEST_CHECK_EQ(b_read_cpu_usage(), -1, "read failure returns -1 via DIE");

	cpu_reset();
	test_cpu_pread_fail_fd = 10;
	test_cpu_silent_fail = 1;
	TEST_CHECK_EQ(b_read_cpu_usage(), -1,
	              "read failure without errno returns -1 via DIE");
}
