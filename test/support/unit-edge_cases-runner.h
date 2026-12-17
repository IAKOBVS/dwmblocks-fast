int test_nfail;
#include "test/support/unit-edge_cases-fixture.h"
#include "test/unit/edge_cases/edge_cases/test_consecutive_calls.c"
#include "test/unit/edge_cases/edge_cases/test_cpu_energy_wrap.c"
#include "test/unit/edge_cases/edge_cases/test_disk_valid_path.c"
#include "test/unit/edge_cases/edge_cases/test_empty_arg.c"
#include "test/unit/edge_cases/edge_cases/test_interval_modified.c"
#include "test/unit/edge_cases/edge_cases/test_null_arg.c"
#include "test/unit/edge_cases/edge_cases/test_proc_value_get.c"
#include "test/unit/edge_cases/edge_cases/test_procfs_iterator.c"
#include "test/unit/edge_cases/edge_cases/test_u_strtoull10.c"
#include "test/unit/edge_cases/edge_cases/test_utils_matrix.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	failed += case_test_consecutive_calls_test_edge_cases_test_consecutive_calls();
	failed += case_test_cpu_energy_wrap_test_edge_cases_test_cpu_energy_wrap();
	failed += case_test_disk_valid_path_test_edge_cases_test_disk_valid_path();
	failed += case_test_empty_arg_test_edge_cases_test_empty_arg();
	failed += case_test_interval_modified_test_edge_cases_test_interval_modified();
	failed += case_test_null_arg_test_edge_cases_test_null_arg();
	failed += case_test_proc_value_get_test_edge_cases_test_proc_value_get();
	failed += case_test_procfs_iterator_test_edge_cases_test_procfs_iterator();
	failed += case_test_u_strtoull10_test_edge_cases_test_u_strtoull10();
	failed += case_test_utils_matrix_test_edge_cases_test_utils_matrix();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-edge_cases");
	return failed ? 1 : 0;
}
