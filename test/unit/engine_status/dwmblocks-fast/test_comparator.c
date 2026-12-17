/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_G_STATUSLEN spec_compare_interval_and_signal spec_g_status_str spec_g_status_str_len spec_g_statusblocks */
static void case_test_comparator_test_status_test_comparator(void){
	printf("  [status 1] compare_interval_and_signal ordering       ... ");
	g_block_ty v[] = {
		{ .interval = 30, .signal = 5 },
		{ .interval = 2,  .signal = 0 },
		{ .interval = 30, .signal = 1 },
		{ .interval = 65535, .signal = 0 },
	};
	qsort(v, 4, sizeof(v[0]), compare_interval_and_signal);
	CHECK(v[0].interval == 2, "smallest interval first");
	CHECK(v[1].interval == 30 && v[1].signal == 1, "interval tie broken by signal");
	CHECK(v[2].interval == 30 && v[2].signal == 5, "interval tie broken by signal");
	CHECK(v[3].interval == 65535, "largest interval last");
	if (!test_nfail)
		printf("PASS\n");
	else
		printf("FAIL\n");
}
