/* Spec contracts: spec_G_SIGNAL_MAX spec_g_signal_mask spec_sigset_rt */
static int case_test_rapid_resignal_test_stress_test_rapid_resignal(void){
	return stress_run_forkkill("3", 50, 1);
}
