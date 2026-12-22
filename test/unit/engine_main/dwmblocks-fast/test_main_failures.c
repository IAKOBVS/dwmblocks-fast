/* Spec contracts: spec_g_restart spec_g_signal_mask spec_g_status_changed spec_g_status_changed_len spec_g_status_cleanup spec_g_status_init spec_g_write_dst spec_main */
static void case_test_main_failures_test_main_test_main_failures(void){
	printf("  [main 3] init / loop failures                                ... ");
	main_reset();
	test_x11_open_fail = 1;
	char *argv[] = { (char *)"dwmblocks-fast", NULL };
	errno = EIO;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE, "X init failure returns failure");
	TEST_CHECK_EQ(test_x11_close_count, 0, "failed init skips cleanup");

	main_reset();
	test_x11_open_fail = 1;
	test_main_access_silent = 1;
	errno = 0;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE,
	              "X init failure without errno returns failure");

	main_reset();
	unsigned int idx = 16;
	test_engine_writers[idx].return_null = 1;
	errno = EIO;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE, "renderer failure returns failure");
	TEST_CHECK_EQ(test_x11_close_count, 0, "failed loop skips cleanup");

	main_reset();
	test_engine_writers[idx].return_null = 1;
	errno = 0;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE,
	              "renderer failure without errno returns failure");

	main_reset();
	test_main_sigaction_fail = 1;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE, "signal init failure returns failure");

	main_reset();
	test_main_sigaction_fail = 1;
	test_main_sigaction_silent = 1;
	errno = 0;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE,
	              "signal init failure without errno returns failure");

	main_reset();
	g_blocks[0].arg = (char *)"/sys/devices/platform/x/hwmon/hwmon0/temp1_input";
	test_main_glob_ret = GLOB_NOMATCH;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE,
	              "unresolvable sysfs path fails init");
	TEST_CHECK_EQ(test_main_globfree_count, 1, "glob storage freed on no match");

	main_reset();
	g_blocks[0].arg = (char *)"/sys/devices/platform/x/hwmon/hwmon0/temp1_input";
	test_main_access_silent = 1;
	test_main_glob_ret = GLOB_NOMATCH;
	errno = 0;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE,
	              "unresolvable sysfs path without errno fails init");
	TEST_CHECK_EQ(test_main_globfree_count, 1, "glob storage freed without errno");

	main_reset();
	g_blocks[0].arg = (char *)"/sys/devices/platform/x/hwmon/hwmon0/temp1_input";
	g_blocks[1].arg = (char *)"/tmp/not-a-sysfs-path";
	test_main_access_ret = 0;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_SUCCESS,
	              "existing sysfs path is kept");

	main_reset();
	g_blocks[0].arg = (char *)"/sys/devices/platform/x/hwmon/hwmon0/temp1_input";
	test_main_glob_result = "/sys/devices/platform/x/hwmon/hwmon7/temp1_input";
	TEST_CHECK_EQ(production_main(1, argv), EXIT_SUCCESS,
	              "resolved sysfs path is adopted");
	int resolved = 0;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i)
		if (g_blocks[i].arg && !strcmp(g_blocks[i].arg, test_main_glob_result))
			resolved = 1;
	TEST_CHECK(resolved, "resolved path replaces the block argument");
}
