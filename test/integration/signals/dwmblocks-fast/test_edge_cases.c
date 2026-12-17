/* Spec contracts: spec_G_SIGNAL_MAX spec_g_signal_mask spec_sigset_rt */
static int case_test_edge_cases_test_stress_test_edge_cases(void){
	int stress_failed = 0;
	struct sigaction stress_sa;
	memset(&stress_sa, 0, sizeof(stress_sa));
	stress_sa.sa_handler = stress_handler_signal;
	stress_sa.sa_flags   = SA_RESTART;
	sigfillset(&stress_sa.sa_mask);

	stress_unblock_rt_signals();
	int max_valid = SIGRTMAX - SIGRTMIN;

	printf("  [test 4a] signal index 0 (reserved) ignored               ... ");
	sigaction(stress_SIGPLUS + 0, &stress_sa, NULL);
	stress_g_signal_mask = 0;
	raise(stress_SIGPLUS + 0);
	sig_atomic_t mask4 = stress_read_and_clear_mask();
	if (mask4 & (1u << 0)) {
		printf("FAIL (mask=0x%lx, expected no bit 0)\n", (unsigned long)mask4);
		++stress_failed;
	} else {
		printf("PASS\n");
	}

	if (max_valid >= 1) {
		int top = (max_valid < stress_G_SIGNAL_MAX) ? max_valid : stress_G_SIGNAL_MAX;
		sigaction(stress_SIGPLUS + top, &stress_sa, NULL);

		printf("  [test 4b] signal index %d (top of RT range) accepted    ... ", top);
		stress_g_signal_mask = 0;
		raise(stress_SIGPLUS + top);
		mask4 = stress_read_and_clear_mask();
		if (!(mask4 & (1u << top))) {
			printf("FAIL (mask=0x%lx, expected bit %d)\n", (unsigned long)mask4, top);
			++stress_failed;
		} else {
			printf("PASS\n");
		}
	}

	return stress_failed;
}
