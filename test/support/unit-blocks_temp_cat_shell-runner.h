int test_nfail;
#include "test/support/unit-blocks_temp_cat_shell-fixture.h"
#include "test/unit/blocks_temp_cat_shell/cat/test_b_write_cat.c"
#include "test/unit/blocks_temp_cat_shell/cat/test_b_write_cat_asserts.c"
#include "test/unit/blocks_temp_cat_shell/shell/test_b_write_shell.c"
#include "test/unit/blocks_temp_cat_shell/temp/test_b_write_temp.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_b_write_cat_test_blocks_temp_cat_shell_test_b_write_cat();
	case_test_b_write_cat_asserts_test_blocks_temp_cat_shell_test_b_write_cat_asserts();
	case_test_b_write_shell_test_blocks_temp_cat_shell_test_b_write_shell();
	case_test_b_write_temp_test_blocks_temp_cat_shell_test_b_write_temp();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-blocks_temp_cat_shell");
	return failed ? 1 : 0;
}
