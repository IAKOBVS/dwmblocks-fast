int test_nfail;
#include "test/support/unit-path-fixture.h"
#include "test/unit/path/path/test_existing.c"
#include "test/unit/path/path/test_failures.c"
#include "test/unit/path/path/test_glob_overflow.c"
#include "test/unit/path/path/test_long_leaf.c"
#include "test/unit/path/path/test_resolve.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_existing_test_path_test_existing();
	case_test_failures_test_path_test_failures();
	case_test_failures_regcomp_test_path_test_failures_regcomp();
	case_test_glob_overflow_test_path_test_glob_overflow();
	case_test_long_leaf_test_path_test_long_leaf();
	case_test_resolve_test_path_test_resolve();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-path");
	return failed ? 1 : 0;
}
