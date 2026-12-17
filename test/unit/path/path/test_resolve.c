/* Spec contracts: spec_path_sysfs_resolve */
static void case_test_resolve_test_path_test_resolve(void){
	printf("  [path 2] stale hwmon path resolves to malloc'd path      ... ");
	reset();
	const char *stale = "/sys/devices/platform/coretemp.0/hwmon/hwmon2/temp1_input";
	const char *resolved = "/sys/devices/platform/coretemp.0/hwmon/hwmon7/temp1_input";
	test_path_glob_result = resolved;
	char *got = path_sysfs_resolve(stale);
	TEST_CHECK_STR(got, resolved, "resolved path content");
	TEST_CHECK(got != stale, "resolved path is a new allocation");
	TEST_CHECK_STR(test_path_glob_pattern,
	               "/sys/devices/platform/coretemp.0/hwmon/hwmon[0-9]*/temp1_input",
	               "glob pattern replaces the hwmon number");
	TEST_CHECK_EQ(test_path_globfree_count, 1, "glob storage freed on match");
	free(got);
}
