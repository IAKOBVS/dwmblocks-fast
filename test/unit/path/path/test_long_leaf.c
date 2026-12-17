/* Spec contracts: spec_path_sysfs_resolve */
static void case_test_long_leaf_test_path_test_long_leaf(void){
	printf("  [path 4] long leaf name is preserved in glob pattern     ... ");
	reset();
	char long_leaf[192];
	memset(long_leaf, 'a', sizeof(long_leaf) - 1);
	long_leaf[sizeof(long_leaf) - 1] = '\0';
	char stale[512];
	snprintf(stale, sizeof(stale), "/sys/devices/platform/foo.0/hwmon/hwmon2/%s", long_leaf);
	char expected[768];
	snprintf(expected, sizeof(expected), "/sys/devices/platform/foo.0/hwmon/hwmon[0-9]*/%s", long_leaf);
	test_path_glob_result = "/sys/devices/platform/foo.0/hwmon/hwmon9/longleaf";
	char *got = path_sysfs_resolve(stale);
	TEST_CHECK_STR(test_path_glob_pattern, expected, "long pattern is intact");
	TEST_CHECK_STR(got, "/sys/devices/platform/foo.0/hwmon/hwmon9/longleaf",
	               "resolved long path");
	free(got);
}
