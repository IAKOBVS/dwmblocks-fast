/* Spec contracts: spec_SIZE_T_MAX_DIGITS spec_b_cpu_energy_diff spec_b_cpu_init spec_b_read_cpu_usage spec_b_read_cpu_usage_power spec_b_write_cpu_ spec_b_write_cpu_temp spec_b_write_cpu_usage spec_b_write_cpu_usage_power spec_energy_max_range spec_fd_cpu_temp spec_fd_cpu_usage spec_fd_cpu_usage_power spec_last_clock spec_last_cpu spec_last_energy */
static void case_test_b_cpu_init_test_blocks_cpu_test_b_cpu_init(void){
	printf("  [cpu 1] b_cpu_init open / failure                            ... ");
	cpu_reset();
	TEST_CHECK_EQ(b_cpu_init("/proc/stat"), 10, "known path opens");
	TEST_CHECK_EQ(test_cpu_open_count, 1, "one open recorded");

	test_cpu_fail_open_path = "/proc/stat";
	TEST_CHECK_EQ(b_cpu_init("/proc/stat"), -1, "failed open returns -1");
}
