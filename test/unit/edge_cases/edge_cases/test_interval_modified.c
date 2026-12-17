/* Spec contracts: spec_DIE */
static int case_test_interval_modified_test_edge_cases_test_interval_modified(void){
	char buf[64] = {0};
	unsigned short interval = 999;

	printf("  [edge 3] b_write_time sets interval to < 90 sec       ... ");
	b_write_time(buf, sizeof(buf), NULL, &interval);
	CHECK(interval <= 90, "expected interval <= 90");
	CHECK(interval > 0, "expected interval > 0");
	if (interval > 0 && interval <= 90)
		printf("PASS (interval=%u)\n", (unsigned int)interval);
	else
		printf("FAIL\n");
	return 0;
}
