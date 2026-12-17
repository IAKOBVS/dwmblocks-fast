/* Spec contracts: spec_SIZE_T_MAX_DIGITS spec_b_cpu_energy_diff spec_b_cpu_init spec_b_read_cpu_usage spec_b_read_cpu_usage_power spec_b_write_cpu_ spec_b_write_cpu_temp spec_b_write_cpu_usage spec_b_write_cpu_usage_power spec_energy_max_range spec_fd_cpu_temp spec_fd_cpu_usage spec_fd_cpu_usage_power spec_last_clock spec_last_cpu spec_last_energy */
static void case_test_b_cpu_energy_diff_test_blocks_cpu_test_b_cpu_energy_diff(void){
	printf("  [cpu 2] b_cpu_energy_diff normal / wrap / zero range         ... ");
	TEST_CHECK_EQ(b_cpu_energy_diff(900, 400, 1000), 500, "ordinary delta");
	TEST_CHECK_EQ(b_cpu_energy_diff(100, 900, 1000), 200, "wrap correction");
	TEST_CHECK_EQ(b_cpu_energy_diff(100, 99, 0), 1, "zero range with no wrap");
}
