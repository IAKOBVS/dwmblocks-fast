/* Spec contracts: spec_G_SIGNAL_MAX spec_g_signal_mask spec_sigset_rt */
static int case_test_reset_rt_handlers_test_stress_test_reset_rt_handlers(void){
	struct sigaction stress_sa;
	memset(&stress_sa, 0, sizeof(stress_sa));
	stress_sa.sa_handler = stress_handler_signal;
	stress_sa.sa_flags = SA_RESTART;
	sigfillset(&stress_sa.sa_mask);

	printf("  [test 0] stress_reset_rt_handlers restores SIG_DFL              ... ");
	for (int sig = (int)SIGRTMIN; sig <= (int)SIGRTMAX; ++sig)
		if (sigaction(sig, &stress_sa, NULL) != 0) {
			printf("FAIL (install)\n");
			return 1;
		}
	stress_reset_rt_handlers();
	for (int sig = (int)SIGRTMIN; sig <= (int)SIGRTMAX; ++sig) {
		struct sigaction stress_cur;
		memset(&stress_cur, 0, sizeof(stress_cur));
		if (sigaction(sig, NULL, &stress_cur) != 0 || stress_cur.sa_handler != SIG_DFL) {
			printf("FAIL (signal %d still handled)\n", sig);
			return 1;
		}
	}
	printf("PASS\n");
	return 0;
}
