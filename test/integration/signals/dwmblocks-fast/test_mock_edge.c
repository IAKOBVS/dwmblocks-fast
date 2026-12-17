/* Spec contracts: spec_G_SIGNAL_MAX spec_g_signal_mask spec_sigset_rt */
static int case_test_mock_edge_test_stress_test_mock_edge(void){
	int stress_failed = 0;

	printf("  [test 5a] signal=99 (above max) – early return            ... ");
	if (stress_mock_getcmds_sig(99) != 0) {
		printf("FAIL\n");
		++stress_failed;
	} else {
		printf("PASS\n");
	}

	printf("  [test 5b] signal=1  (valid)      – matches block 0        ... ");
	if (stress_mock_getcmds_sig(1) != 1) {
		printf("FAIL\n");
		++stress_failed;
	} else {
		printf("PASS\n");
	}

	printf("  [test 5c] signal=0  (timer-only) – no match (no sig 0 blk) ... ");
	if (stress_mock_getcmds_sig(0) != 0) {
		printf("FAIL\n");
		++stress_failed;
	} else {
		printf("PASS\n");
	}

	return stress_failed;
}
