/* Spec contracts: spec_G_SIGNAL_MAX spec_g_signal_mask spec_sigset_rt */
static int case_test_signal_delivery_test_stress_test_signal_delivery(void){
	struct sigaction stress_sa;
	memset(&stress_sa, 0, sizeof(stress_sa));
	stress_sa.sa_handler = stress_handler_signal;
	stress_sa.sa_flags   = SA_RESTART;
	sigfillset(&stress_sa.sa_mask);

	printf("  [test 1] signal delivery (single signal)                 ... ");

	stress_unblock_rt_signals();
	for (int sig = stress_SIGPLUS + 1; sig <= stress_SIGPLUS + 4; ++sig)
		sigaction(sig, &stress_sa, NULL);

	stress_g_signal_mask = 0;
	raise(stress_SIGPLUS + 3);

	sig_atomic_t mask = stress_read_and_clear_mask();
	if (!(mask & (1u << 3))) {
		printf("FAIL (mask=0x%lx, expected bit 3)\n", (unsigned long)mask);
		return 1;
	}
	printf("PASS\n");

	printf("  [test 1b] bitmask accumulation (two signals)             ... ");
	stress_g_signal_mask = 0;
	raise(stress_SIGPLUS + 1);
	raise(stress_SIGPLUS + 4);
	mask = stress_read_and_clear_mask();
	if (!(mask & (1u << 1)) || !(mask & (1u << 4))) {
		printf("FAIL (mask=0x%lx, expected bits 1 and 4)\n", (unsigned long)mask);
		return 1;
	}
	printf("PASS\n");

	printf("  [test 1c] signal index 0 (reserved) ignored               ... ");
	sigaction(stress_SIGPLUS + 0, &stress_sa, NULL);
	stress_g_signal_mask = 0;
	raise(stress_SIGPLUS + 0);
	mask = stress_read_and_clear_mask();
	if (mask & (1u << 0)) {
		printf("FAIL (mask=0x%lx, expected no bit 0)\n", (unsigned long)mask);
		return 1;
	}
	printf("PASS\n");

	return 0;
}
