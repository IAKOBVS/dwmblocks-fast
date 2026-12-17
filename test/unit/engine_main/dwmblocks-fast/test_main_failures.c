/* Spec contracts: spec_g_restart spec_g_signal_mask spec_g_status_changed spec_g_status_changed_len spec_g_status_cleanup spec_g_status_init spec_g_write_dst spec_main */
static void case_test_main_failures_test_main_test_main_failures(void){
	printf("  [main 3] init / loop failures                                ... ");
	main_reset();
	test_x11_open_fail = 1;
	char *argv[] = { (char *)"dwmblocks-fast", NULL };
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE, "X init failure returns failure");
	TEST_CHECK_EQ(test_x11_close_count, 0, "failed init skips cleanup");

	main_reset();
	unsigned int idx = 16;
	test_engine_writers[idx].return_null = 1;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE, "renderer failure returns failure");
	TEST_CHECK_EQ(test_x11_close_count, 0, "failed loop skips cleanup");

	main_reset();
	test_main_sigaction_fail = 1;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE, "signal init failure returns failure");
}
