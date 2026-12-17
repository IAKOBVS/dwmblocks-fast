int test_nfail;
#include "test/support/unit-procfs-fixture.h"
#include "test/unit/procfs/procfs/test_file_reads.c"
#include "test/unit/procfs/procfs/test_iterator.c"
#include "test/unit/procfs/procfs/test_name_match.c"
#include "test/unit/procfs/procfs/test_pid_path.c"
#include "test/unit/procfs/procfs/test_proc_exist.c"
#include "test/unit/procfs/procfs/test_value_get.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	if (!mkdtemp(testdir)) {
		perror("mkdtemp");
		return 2;
	}
	case_test_file_reads_test_procfs_test_file_reads();
	case_test_iterator_test_procfs_test_iterator();
	case_test_name_match_test_procfs_test_name_match();
	case_test_pid_path_test_procfs_test_pid_path();
	case_test_proc_exist_test_procfs_test_proc_exist();
	case_test_value_get_test_procfs_test_value_get();
	unlink(fixture("full.txt"));
	unlink(fixture("empty.txt"));
	unlink(fixture("match.comm"));
	unlink(fixture("other.comm"));
	unlink(fixture("status.txt"));
	unlink(fixture("pid17.comm"));
	unlink(fixture("pid23.comm"));
	rmdir(testdir);
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-procfs");
	return failed ? 1 : 0;
}
