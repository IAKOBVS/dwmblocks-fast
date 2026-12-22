/* Spec contracts: spec_g_restart spec_g_signal_mask spec_g_status_changed spec_g_status_changed_len spec_g_status_cleanup spec_g_status_init spec_g_write_dst spec_main */
static void case_test_main_default_test_main_test_main_default(void){
	printf("  [main 1] default init / loop / cleanup                       ... ");
	main_reset();
	char *argv[] = { (char *)"dwmblocks-fast", NULL };
	TEST_CHECK_EQ(production_main(1, argv), EXIT_SUCCESS, "default run succeeds");
	TEST_CHECK_EQ(g_write_dst, G_WRITE_STATUSBAR, "default destination is statusbar");
	TEST_CHECK_EQ(test_x11_open_count, 1, "display opened once");
	TEST_CHECK_EQ(test_x11_change_count, 1, "status published once");
	TEST_CHECK_EQ(test_x11_flush_count, 1, "display flushed once");
	TEST_CHECK(test_main_sigaction_calls >= 3, "core signal handlers installed");
	TEST_CHECK(test_main_sigpipe_ignored, "SIGPIPE ignored");
	TEST_CHECK_EQ(test_x11_close_count, 1, "display closed on success");
}
