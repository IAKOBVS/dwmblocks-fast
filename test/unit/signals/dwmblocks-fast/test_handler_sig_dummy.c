/* Spec contracts: spec_B_SIGNAL spec_DIE spec_G_SIGNAL_MAX spec_SIGMINUS spec_g_handler_restart spec_g_handler_sig spec_g_handler_sig_dummy spec_g_handler_term spec_g_init_signals spec_g_restart spec_g_sig_block spec_g_sigaction spec_g_signal_mask spec_sigset_empty spec_sigset_rt */
static void case_test_handler_sig_dummy_test_signals_test_handler_sig_dummy(void){
#if HAVE_RT_SIGNALS
	printf("  [signals 3] g_handler_sig_dummy formats positive/negative    ... ");
	int fds[2];
	TEST_CHECK_EQ(pipe(fds), 0, "stderr pipe created");
	int saved = dup(STDERR_FILENO);
	TEST_CHECK_EQ(dup2(fds[1], STDERR_FILENO), STDERR_FILENO, "stderr redirected");
	close(fds[1]);
	g_handler_sig_dummy(7);
	g_handler_sig_dummy(-3);
	TEST_CHECK_EQ(dup2(saved, STDERR_FILENO), STDERR_FILENO, "stderr restored");
	close(saved);
	char buf[256];
	ssize_t n = read(fds[0], buf, sizeof(buf) - 1);
	close(fds[0]);
	if (n > 0)
		buf[n] = '\0';
	else
		buf[0] = '\0';
	TEST_CHECK(strstr(buf, "unknown signal: 7\n") != NULL, "positive signum formatted");
	TEST_CHECK(strstr(buf, "unknown signal: -4294967293\n") != NULL,
	           "negative signum is prefixed but magnitude is cast to unsigned");
#else
	printf("  [signals 3] g_handler_sig_dummy skipped (no RT signals)      ... ");
#endif
}
