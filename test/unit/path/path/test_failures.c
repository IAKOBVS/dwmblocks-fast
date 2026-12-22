/* Spec contracts: spec_path_sysfs_resolve */
static void case_test_failures_test_path_test_failures(void){
	printf("  [path 3] no match / glob error / non-sys path            ... ");
	reset();
	test_path_glob_ret = GLOB_NOMATCH;
	TEST_CHECK(path_sysfs_resolve("/sys/devices/platform/foo.0/hwmon/hwmon2/temp1_input") == NULL,
	           "GLOB_NOMATCH returns NULL");
	TEST_CHECK_EQ(test_path_globfree_count, 1, "glob storage freed on no match");

	reset();
	test_path_glob_ret = GLOB_NOSPACE;
	TEST_CHECK(path_sysfs_resolve("/sys/devices/platform/foo.0/hwmon/hwmon2/temp1_input") == NULL,
	           "glob error returns NULL");
	TEST_CHECK_EQ(test_path_globfree_count, 1, "glob storage freed on glob error");

	reset();
	test_path_glob_ret = GLOB_ABORTED;
	TEST_CHECK(path_sysfs_resolve("/sys/devices/platform/foo.0/hwmon/hwmon2/temp1_input") == NULL,
	           "glob aborted returns NULL");
	TEST_CHECK_EQ(test_path_globfree_count, 1, "glob storage freed on glob abort");

	reset();
	TEST_CHECK(path_sysfs_resolve("/tmp/not-a-sysfs-file") == NULL,
	           "non-sys path does not match the rewrite pattern");
	TEST_CHECK_EQ(test_path_glob_count, 0, "non-sys path skips glob");
	TEST_CHECK(path_sysfs_resolve("/sys/devices") == NULL,
	           "malformed sysfs path does not match");
}
/* Spec contracts: spec_path_sysfs_resolve */
static void case_test_failures_regcomp_test_path_test_failures_regcomp(void){
	printf("  [path 5] regcomp / allocation failures                  ... ");
	reset();
	test_path_regcomp_fail = 1;
	TEST_CHECK(path_sysfs_resolve("/sys/devices/platform/foo.0/hwmon/hwmon2/temp1_input") == NULL,
	           "regcomp failure returns NULL");
	TEST_CHECK_EQ(test_path_glob_count, 0, "regcomp failure skips glob");

	reset();
	test_path_glob_result = "/sys/devices/platform/foo.0/hwmon/hwmon7/temp1_input";
	test_path_malloc_fail = 1;
	TEST_CHECK(path_sysfs_resolve("/sys/devices/platform/foo.0/hwmon/hwmon2/temp1_input") == NULL,
	           "allocation failure returns NULL");
	TEST_CHECK_EQ(test_path_globfree_count, 1, "glob storage freed after allocation failure");
}
