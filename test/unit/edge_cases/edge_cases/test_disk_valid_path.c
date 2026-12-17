/* Spec contracts: spec_DIE */
static int case_test_disk_valid_path_test_edge_cases_test_disk_valid_path(void){
	char buf[64] = {0};
	unsigned short interval = 0;

	printf("  [edge 4] b_write_disk_usage_percent valid path (\"/\")    ... ");
	char *end = b_write_disk_usage_percent(buf, sizeof(buf), "/", &interval);
	CHECK(end != NULL, "expected non-NULL return");
	CHECK(end > buf, "expected data written");
	CHECK(strlen(buf) > 0 && strlen(buf) <= 3, "expected short percent string");
	if (end != NULL && end > buf)
		printf("PASS (wrote \"%s\")\n", buf);
	else
		printf("FAIL\n");
	return 0;
}
