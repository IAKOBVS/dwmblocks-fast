/* Spec contracts: spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN spec_G_STATUSLEN spec_compare_interval_and_signal spec_g_status_str spec_g_status_str_len spec_g_statusblocks */
static void case_test_status_builder_test_status_test_status_builder(void){
	printf("  [status 3] g_status_get slow path composes pads+rows  ... ");
	const unsigned int n = LEN(g_blocks);
	int ok = 1;

	/* Reset composer state. */
	for (unsigned int i = 0; i < n; ++i)
		B_STATUSBLOCKS_LEN(i) = 0;

	/* Two populated rows, deliberately not adjacent. */
	B_PAD_LEFT(1) = "<L1>";
	B_PAD_RIGHT(1) = "<R1>";
	memcpy(g_statusblocks[1], "AAA", 3);
	B_STATUSBLOCKS_LEN(1) = 3;

	B_PAD_LEFT(3) = "<L3>";
	B_PAD_RIGHT(3) = "<R3>";
	memcpy(g_statusblocks[3], "BB", 2);
	B_STATUSBLOCKS_LEN(3) = 2;

	g_status_start_idx = 1;
	g_status_changed_len = 0;
	g_status_changed = 2; /* != 1 -> force slow path */

	char *end = g_status_get(g_status_str);
	(void)end;
	char exp[sizeof(g_status_str)];
	exp[0] = '\0';
	strncat(exp, G_STATUS_PAD_LEFT, sizeof(exp) - 1);
	strncat(exp, "<L1>", sizeof(exp) - 1 - strlen(exp));
	strncat(exp, "AAA", sizeof(exp) - 1 - strlen(exp));
	strncat(exp, "<R1>", sizeof(exp) - 1 - strlen(exp));
	strncat(exp, "<L3>", sizeof(exp) - 1 - strlen(exp));
	strncat(exp, "BB", sizeof(exp) - 1 - strlen(exp));
	strncat(exp, "<R3>", sizeof(exp) - 1 - strlen(exp));
	strncat(exp, G_STATUS_PAD_RIGHT, sizeof(exp) - 1 - strlen(exp));

	CHECK(strcmp(g_status_str, exp) == 0, g_status_str);
	if (strcmp(g_status_str, exp) != 0) {
		char msg[128];
		snprintf(msg, sizeof(msg), "\"%s\" != \"%s\"", g_status_str, exp);
		CHECK(0, msg);
		ok = 0;
	}
	CHECK(strlen(g_status_str) < G_STATUSLEN, "status exceeds buffer");

	/* Empty rows must contribute nothing (rows 0,2 skipped).
	 * Populated rows contribute 4+3+4 and 4+2+4 bytes. */
	CHECK(strlen(g_status_str) == strlen(G_STATUS_PAD_LEFT) + 21 + strlen(G_STATUS_PAD_RIGHT),
	      "empty rows leaked output");

	if (ok && !test_nfail)
		printf("PASS\n");
	else
		printf("FAIL\n");
}
