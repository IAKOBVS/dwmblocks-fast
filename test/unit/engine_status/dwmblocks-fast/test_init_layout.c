/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_G_STATUSLEN spec_compare_interval_and_signal spec_g_status_str spec_g_status_str_len spec_g_statusblocks */
static void case_test_init_layout_test_status_test_init_layout(void){
	printf("  [status 2] g_getcmds_init: permutation + sort + OBS   ... ");
	const unsigned int n = LEN(g_blocks);

	/* Snapshot identity of every configured block (func+arg pair). */
	struct { char *(*f)(char *, unsigned int, const char *, unsigned short *); const char *a; unsigned short interval; } pre[LEN(g_blocks)];
	for (unsigned int i = 0; i < n; ++i) {
		pre[i].f = g_blocks[i].func;
		pre[i].a = g_blocks[i].arg;
		pre[i].interval = g_blocks[i].interval;
	}

	g_getcmds_init();

	int ok = 1;
	/* Intervals non-decreasing after sort (signal-only mapped to max). */
	for (unsigned int i = 1; i < n; ++i)
		if (B_INTERVAL(i) < B_INTERVAL(i - 1)) {
			CHECK(0, "intervals not sorted ascending");
			ok = 0;
			break;
		}

	/* B_TOSTATUS is a permutation and maps back to the original slot. */
	unsigned char seen[LEN(g_blocks)] = {0};
	for (unsigned int i = 0; i < n; ++i) {
		const unsigned char t = B_TOSTATUS(i);
		if (t >= n || seen[t]) {
			CHECK(0, "tostatus not a permutation");
			ok = 0;
			break;
		}
		seen[t] = 1;
		if (pre[t].f != g_blocks[i].func || pre[t].a != g_blocks[i].arg) {
			CHECK(0, "tostatus does not map back to the original block");
			ok = 0;
			break;
		}
		if (pre[t].interval == 0)
			CHECK(B_INTERVAL(i) == (unsigned short)-1,
			      "signal-only interval must map to max interval");
	}

#ifdef HAVE_PROCFS
	/* OBS constraint: recording block must come after on-block in
	 * iteration order so it can observe the open pid cache. */
	unsigned int i_on = n, i_rec = n;
	for (unsigned int i = 0; i < n; ++i) {
		if (B_FUNC(i) == b_write_obs_on)
			i_on = i;
		if (B_FUNC(i) == b_write_obs_recording)
			i_rec = i;
	}
	if (i_on < n && i_rec < n)
		CHECK(i_on < i_rec, "b_write_obs_on must precede b_write_obs_recording");
#endif

	if (ok && !test_nfail)
		printf("PASS\n");
	else
		printf("FAIL\n");
}
