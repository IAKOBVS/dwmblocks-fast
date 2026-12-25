/* Spec contracts: spec_SIZE_T_MAX_DIGITS spec_b_cpu_energy_diff spec_b_cpu_init spec_b_read_cpu_usage spec_b_read_cpu_usage_power spec_b_write_cpu_ spec_b_write_cpu_temp spec_b_write_cpu_usage spec_b_write_cpu_usage_power spec_energy_max_range spec_fd_cpu_temp spec_fd_cpu_usage spec_fd_cpu_usage_power spec_last_clock spec_last_cpu spec_last_energy */
static void case_test_cpu_writers_test_blocks_cpu_test_cpu_writers(void){
	printf("  [cpu 5] cpu writers usage / power / temp                     ... ");
	char dst[32];
	unsigned short interval = 5;

	cpu_reset();
	char *end = b_write_cpu_usage(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "75", "percent rendered");
	TEST_CHECK(end == dst + 2, "percent end pointer");
	TEST_CHECK_EQ(interval, 5, "interval untouched");

	cpu_reset();
	test_cpu_stat_text = "CPU  0 0 0 0 0 0 0\n";
	(void)b_write_cpu_usage(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "0", "zero percent rendered");

	cpu_reset();
	test_cpu_energy_text = "2000000000\n";
	test_cpu_clock.tv_sec = 1;
	end = b_write_cpu_usage_power(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "2000", "power above 999 uses general writer");
	TEST_CHECK(end == dst + 4, "power end pointer");

	cpu_reset();
	test_cpu_energy_text = "1000000\n";
	test_cpu_clock.tv_sec = 1;
	(void)b_write_cpu_usage_power(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "1", "single-digit power uses fast writer");

	cpu_reset();
	test_cpu_pread_fail_fd = 11;
	TEST_CHECK(b_write_cpu_usage_power(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	          "power read failure degrades to ? via DIE");

#if USE_CFAN && USE_CFAN_BFS
	cpu_reset();
	test_cpu_bfs_set(45);
	end = b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "45", "cfan temperature formatted");
	TEST_CHECK(end == dst + 2, "temp end pointer");
	test_cpu_bfs_set(67);
	int opens = test_cpu_open_count;
	(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "67", "updated CPU temperature read");
	TEST_CHECK_EQ(test_cpu_open_count, opens, "CPU bfs reader stays attached");
	TEST_CHECK_EQ(b_cpu_temp_bfs_opened, 1, "CPU reader opened once");

	cpu_reset();
	(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "missing cfan counter placeholder");

	cpu_reset();
	test_cpu_bfs_set(1000);
	(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "out-of-range CPU value placeholder");

	cpu_reset();
	test_cpu_bfs_set(0);
	(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "0", "zero CPU temperature formatted");

	cpu_reset();
	test_cpu_bfs_set(999);
	(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "999", "three-digit CPU temperature formatted");

	cpu_reset();
	(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "CPU counter absent before appearance");
	test_cpu_bfs_set(50);
	(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "50", "CPU reader recovers when counter appears");

	cpu_reset();
	test_cpu_bfs_set(45);
	(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "45", "fresh CPU heartbeat");
	for (unsigned int i = 1; i < USE_CFAN_BFS_STALE_TICKS; ++i)
		(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "45", "CPU heartbeat within grace");
	(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "stale CPU heartbeat placeholder");
	test_cpu_bfs_set(46);
	(void)b_write_cpu_temp(dst, sizeof(dst), TEST_CPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "46", "CPU heartbeat recovers on a new write");

	cpu_reset();
	(void)b_write_cpu_temp(dst, sizeof(dst), "", &interval);
	TEST_CHECK_STR(dst, "?", "invalid cfan bfs path placeholder");
#else
	cpu_reset();
	end = b_write_cpu_temp(dst, sizeof(dst), "/sys/cpu_temp", &interval);
	TEST_CHECK_STR(dst, "45", "millidegree sensor formatted");
	TEST_CHECK(end == dst + 2, "temp end pointer");
	int opens = test_cpu_open_count;
	(void)b_write_cpu_temp(dst, sizeof(dst), "/other/temp", &interval);
	TEST_CHECK_STR(dst, "45", "cached temp fd ignores later path");
	TEST_CHECK_EQ(test_cpu_open_count, opens, "temp fd opened once");

	cpu_reset();
#if USE_CFAN
	test_cpu_fail_open_path = "/tmp/cfan/temp_cpu";
#else
	test_cpu_fail_open_path = "/sys/cpu_temp";
#endif
	(void)b_write_cpu_temp(dst, sizeof(dst), "/sys/cpu_temp", &interval);
	TEST_CHECK_STR(dst, "?", "missing temp sensor placeholder");

	cpu_reset();
	test_cpu_temp_text = "1\n";
	(void)b_write_cpu_temp(dst, sizeof(dst), "/sys/cpu_temp", &interval);
	TEST_CHECK_STR(dst, "?", "short temp read placeholder");
#endif

	cpu_reset();
	test_cpu_fail_open_path = "/proc/stat";
	TEST_CHECK(b_write_cpu_usage(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	          "usage read failure degrades to ? via DIE");

	cpu_reset();
	test_cpu_fail_open_path = "/proc/stat";
	test_cpu_silent_fail = 1;
	TEST_CHECK(b_write_cpu_usage(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	          "usage read failure without errno degrades to ? via DIE");
}
