/* Spec contracts: spec_path_sysfs_resolve */
static void case_test_existing_test_path_test_existing(void){
	printf("  [path 1] existing file returns the original pointer      ... ");
	reset();
	test_path_existing = "/sys/devices/platform/coretemp.0/hwmon/hwmon2/temp1_input";
	char *got = path_sysfs_resolve(test_path_existing);
	TEST_CHECK(got == test_path_existing, "existing path is returned unchanged");
	TEST_CHECK_EQ(test_path_glob_count, 0, "glob not called for existing path");
}
