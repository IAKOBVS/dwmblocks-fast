/* Spec contracts: spec_G_SIGNAL_MAX spec_g_signal_mask spec_sigset_rt */
static int case_test_fork_kill_stress_test_stress_test_fork_kill_stress(void){
	return stress_run_forkkill("2", 100, 0);
}
