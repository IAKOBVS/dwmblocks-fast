/* Spec contracts: spec_utc_off */
static int case_test_expect_boundaries_test_time_test_expect_boundaries(void){
	int before = test_nfail;
	char buf[32];
	printf("  [time 0] 12-hour oracle boundaries                     ... ");
	expect_time(buf, sizeof(buf), 0, 5);
	CHECK(strcmp(buf, "12:05 AM") == 0, "midnight oracle");
	expect_time(buf, sizeof(buf), 12, 0);
	CHECK(strcmp(buf, "12:00 PM") == 0, "noon oracle");
	expect_time(buf, sizeof(buf), 13, 45);
	CHECK(strcmp(buf, "1:45 PM") == 0, "afternoon oracle");
	expect_time(buf, sizeof(buf), 23, 59);
	CHECK(strcmp(buf, "11:59 PM") == 0, "late evening oracle");
	int failed = test_nfail - before;
	printf("%s\n", failed ? "FAIL" : "PASS");
	return failed;
}
