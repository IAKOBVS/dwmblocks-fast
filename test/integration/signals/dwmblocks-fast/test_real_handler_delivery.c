/* Spec contracts: spec_g_handler_sig spec_main */
static void case_test_real_handler_delivery_test_integration_signals_test_real_handler_delivery(void){
	printf("  [signals 1] real RT delivery to production handlers         ... ");
	signals_reset();
	g_getcmds_init();
	sigset_t saved_mask;
	TEST_CHECK_EQ(sigprocmask(SIG_SETMASK, NULL, &saved_mask), 0, "mask saved");
	TEST_CHECK_EQ(g_init_signals(), 0, "production handlers installed");
	TEST_CHECK_EQ(sigprocmask(SIG_UNBLOCK, &sigset_rt, NULL), 0, "RT signals unblocked for delivery");

	raise((int)SIGMINUS + 1);
	raise((int)SIGMINUS + 2);
	raise((int)SIGMINUS + 3);
	TEST_CHECK((g_signal_mask & (sig_atomic_t)(1u << 1)) != 0, "signal 1 bit set");
	TEST_CHECK((g_signal_mask & (sig_atomic_t)(1u << 2)) != 0, "signal 2 bit set");
	TEST_CHECK((g_signal_mask & (sig_atomic_t)(1u << 3)) != 0, "signal 3 bit set");
	TEST_CHECK_EQ(g_signal_mask & (sig_atomic_t)1u, 0, "reserved bit 0 stays clear");

	raise((int)SIGMINUS);
	TEST_CHECK_EQ(g_signal_mask & (sig_atomic_t)(1u << 1),
	              (sig_atomic_t)(1u << 1), "reserved signal preserves mask");
	restore_default_handlers();
	TEST_CHECK_EQ(sigprocmask(SIG_SETMASK, &saved_mask, NULL), 0, "signal mask restored");
}
