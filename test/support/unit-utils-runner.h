int test_nfail;
#include "test/support/unit-utils-fixture.h"
#include "test/unit/utils/utils/test_asserts.c"
#include "test/unit/utils/utils/test_copy.c"
#include "test/unit/utils/utils/test_fixed_width.c"
#include "test/unit/utils/utils/test_humanize.c"
#include "test/unit/utils/utils/test_isdigit.c"
#include "test/unit/utils/utils/test_macros.c"
#include "test/unit/utils/utils/test_parse.c"
#include "test/unit/utils/utils/test_strstr_len.c"
#include "test/unit/utils/utils/test_ulltoa.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_asserts_test_utils_test_asserts();
	case_test_copy_test_utils_test_copy();
	case_test_fixed_width_test_utils_test_fixed_width();
	case_test_humanize_test_utils_test_humanize();
	case_test_isdigit_test_utils_test_isdigit();
	case_test_macros_test_utils_test_macros();
	case_test_parse_test_utils_test_parse();
	case_test_strstr_len_test_utils_test_strstr_len();
	case_test_ulltoa_test_utils_test_ulltoa();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-utils");
	return failed ? 1 : 0;
}
