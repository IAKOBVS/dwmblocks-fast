int test_nfail;
#include "test/support/unit-time_tz-fixture.h"
#include "test/unit/time_tz/time/case_afternoon.c"
#include "test/unit/time_tz/time/case_date_content.c"
#include "test/unit/time_tz/time/case_midnight.c"
#include "test/unit/time_tz/time/case_noon.c"
#include "test/unit/time_tz/time/test_expect_boundaries.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	failed += run_isolated(case_case_afternoon_test_time_case_afternoon);
	failed += run_isolated(case_case_date_content_test_time_case_date_content);
	failed += run_isolated(case_case_midnight_test_time_case_midnight);
	failed += run_isolated(case_case_noon_test_time_case_noon);
	failed += case_test_expect_boundaries_test_time_test_expect_boundaries();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-time_tz");
	return failed ? 1 : 0;
}
