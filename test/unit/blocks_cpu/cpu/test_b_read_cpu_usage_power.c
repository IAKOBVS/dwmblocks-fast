/* Spec contracts: spec_SIZE_T_MAX_DIGITS spec_b_cpu_energy_diff spec_b_cpu_init spec_b_read_cpu_usage spec_b_read_cpu_usage_power spec_b_write_cpu_ spec_b_write_cpu_temp spec_b_write_cpu_usage spec_b_write_cpu_usage_power spec_energy_max_range spec_fd_cpu_temp spec_fd_cpu_usage spec_fd_cpu_usage_power spec_last_clock spec_last_cpu spec_last_energy */
static void case_test_b_read_cpu_usage_power_test_blocks_cpu_test_b_read_cpu_usage_power(void){
	printf("  [cpu 4] b_read_cpu_usage_power init / wrap / failures        ... ");
	cpu_reset();
	test_cpu_clock.tv_sec = 1;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 1, "first RAPL sample in whole watts");
	TEST_CHECK_EQ(energy_max_range, 4000000, "max range cached");

	test_cpu_energy_text = "3000000\n";
	test_cpu_clock.tv_sec = 2;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 2, "energy delta converted to watts");

	test_cpu_energy_text = "500000\n";
	test_cpu_clock.tv_sec = 3;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 1, "wrapped counter corrected");

	cpu_reset();
	test_cpu_fail_open_path = "/sys/class/powercap/intel-rapl/intel-rapl:0/energy_uj";
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 0, "missing RAPL degrades to zero");
	TEST_CHECK_EQ(fd_cpu_usage_power, -2, "unavailable sentinel recorded");
	int opens = test_cpu_open_count;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 0, "unavailable remains zero");
	TEST_CHECK_EQ(test_cpu_open_count, opens, "no retry after unavailable sentinel");

	cpu_reset();
	test_cpu_fail_open_path = "/sys/class/powercap/intel-rapl/intel-rapl:0/max_energy_range_uj";
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 0, "missing range degrades to zero");
	TEST_CHECK_EQ(fd_cpu_usage_power, -2, "range failure marks unavailable");

	cpu_reset();
	test_cpu_pread_fail_fd = 11;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), -1, "energy read failure returns -1");

	cpu_reset();
	test_cpu_pread_fail_fd = 11;
	test_cpu_silent_fail = 1;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), -1,
	              "energy read failure without errno returns -1");

	cpu_reset();
	test_cpu_clock_fail = 1;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), -1, "clock failure returns -1");

	cpu_reset();
	test_cpu_clock_fail = 1;
	test_cpu_silent_fail = 1;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), -1,
	              "clock failure without errno returns -1");

	cpu_reset();
	test_cpu_close_fail = 1;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), -1, "range close failure returns -1");

	cpu_reset();
	test_cpu_close_fail = 1;
	test_cpu_silent_fail = 1;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), -1,
	              "range close failure without errno returns -1");

	cpu_reset();
	test_cpu_pread_fail_fd = 12;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 0, "range read failure degrades to zero");
	TEST_CHECK_EQ(fd_cpu_usage_power, -2, "range read failure marks unavailable");

	cpu_reset();
	test_cpu_clock.tv_sec = 1;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 1, "first sample establishes baseline");
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 0, "same-tick sample avoids division by zero");
	test_cpu_clock.tv_sec = 0;
	TEST_CHECK_EQ(b_read_cpu_usage_power(), 0, "backwards clock avoids division by zero");
}
