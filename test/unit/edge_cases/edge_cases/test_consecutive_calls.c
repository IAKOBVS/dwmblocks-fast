/* Spec contracts: spec_DIE */
static int case_test_consecutive_calls_test_edge_cases_test_consecutive_calls(void){
	char buf1[64] = {0};
	char buf2[64] = {0};
	unsigned short interval = 0;

	printf("  [edge 5] two calls within same minute yield same data   ... ");
	for (int attempt = 0; attempt < 4; ++attempt) {
		b_write_time(buf1, sizeof(buf1), NULL, &interval);
		b_write_time(buf2, sizeof(buf2), NULL, &interval);
		/* Avoid a minute boundary between the two sampled writes. */
		if ((time(NULL) % 60) <= 56)
			break;
		sleep(1);
	}
	CHECK(memcmp(buf1, buf2, sizeof(buf1)) == 0, "expected identical output");
	if (memcmp(buf1, buf2, sizeof(buf1)) == 0)
		printf("PASS\n");
	else
		printf("FAIL\n");
	return 0;
}
