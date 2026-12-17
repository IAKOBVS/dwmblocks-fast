/* Spec contracts: spec_DIE */
static int case_test_empty_arg_test_edge_cases_test_empty_arg(void){
	char buf[64] = {0};
	unsigned short interval = 0;

	printf("  [edge 2] empty-string arg on b_write_date            ... ");
	char *end = b_write_date(buf, sizeof(buf), "", &interval);
	CHECK(end != NULL, "expected non-NULL return");
	CHECK(end > buf, "expected data written");
	if (end != NULL && end > buf)
		printf("PASS\n");
	else
		printf("FAIL\n");
	return 0;
}
