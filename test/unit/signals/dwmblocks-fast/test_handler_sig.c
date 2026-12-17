/* Spec contracts: spec_B_SIGNAL spec_DIE spec_G_SIGNAL_MAX spec_SIGMINUS spec_g_handler_restart spec_g_handler_sig spec_g_handler_sig_dummy spec_g_handler_term spec_g_init_signals spec_g_restart spec_g_sig_block spec_g_sigaction spec_g_signal_mask spec_sigset_empty spec_sigset_rt */
static void case_test_handler_sig_test_signals_test_handler_sig(void){
	printf("  [signals 1] g_handler_sig accumulates valid user bits         ... ");
	signal_reset();
	g_handler_sig((int)SIGMINUS + 1);
	g_handler_sig((int)SIGMINUS + 2);
	g_handler_sig((int)SIGMINUS);
	g_handler_sig((int)SIGMINUS + G_SIGNAL_MAX);
	g_handler_sig((int)SIGMINUS + G_SIGNAL_MAX + 1);
	g_handler_sig((int)SIGMINUS - 1);
	TEST_CHECK(g_signal_mask & (sig_atomic_t)(1u << 1), "bit 1 set");
	TEST_CHECK(g_signal_mask & (sig_atomic_t)(1u << 2), "bit 2 set");
	TEST_CHECK(g_signal_mask & (sig_atomic_t)(1u << G_SIGNAL_MAX), "max bit set");
	TEST_CHECK(!(g_signal_mask & 1), "reserved bit 0 ignored");
	TEST_CHECK_EQ(g_signal_mask,
	              (sig_atomic_t)((1u << 1) | (1u << 2) | (1u << G_SIGNAL_MAX)),
	              "no out-of-range or negative bits set");

	g_handler_sig((int)SIGMINUS + 3);
	TEST_CHECK(g_signal_mask & (sig_atomic_t)(1u << 3), "third signal accumulates");
}
