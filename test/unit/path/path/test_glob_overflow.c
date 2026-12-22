/* Spec contracts: spec_path_sysfs_resolve */
static void case_test_glob_overflow_test_path_test_glob_overflow(void){
	printf("  [path 6] overlong glob pattern is rejected              ... ");
	reset();
	{
		char overlong[5120];
		const char *prefix = "/sys/devices/platform/foo.0/hwmon/hwmon2/";
		size_t plen = strlen(prefix);
		memcpy(overlong, prefix, plen);
		memset(overlong + plen, 'a', sizeof(overlong) - plen - 1);
		overlong[sizeof(overlong) - 1] = '\0';
		test_path_glob_result = "/sys/devices/platform/foo.0/hwmon/hwmon9/temp1_input";
		TEST_CHECK(path_sysfs_resolve(overlong) == NULL, "overlong pattern returns NULL");
		TEST_CHECK_EQ(test_path_glob_count, 0, "glob is never reached");
	}

	printf("  [path 7] in-bounds long leaf still resolves             ... ");
	reset();
	{
		char leaf[4000];
		memset(leaf, 'b', sizeof(leaf) - 1);
		leaf[sizeof(leaf) - 1] = '\0';
		char inbounds[4096];
		snprintf(inbounds, sizeof(inbounds), "/sys/devices/platform/foo.0/hwmon/hwmon2/%s", leaf);
		test_path_glob_result = "/sys/devices/platform/foo.0/hwmon/hwmon9/temp1_input";
		char *got = path_sysfs_resolve(inbounds);
		TEST_CHECK(got != NULL, "in-bounds pattern resolves");
		TEST_CHECK(test_path_glob_pattern[0] != '\0', "glob pattern filled");
		free(got);
	}
}
