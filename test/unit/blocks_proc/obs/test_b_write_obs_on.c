/* Spec contracts: spec_b_obs_open_pid spec_b_obs_recording_pid spec_b_proc_iter spec_b_write_obs spec_b_write_obs_on spec_b_write_obs_recording spec_b_write_webcam_on */
static void case_test_b_write_obs_on_test_blocks_proc_test_b_write_obs_on(void){
	printf("  [proc 2] b_write_obs_on discover / cache / errors            ... ");
	char dst[32];
	unsigned short interval = 0;

	proc_reset();
	char *end = b_write_obs_on(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_OBS_OFF, "absent OBS writes off icon");
	TEST_CHECK(end == dst, "off icon end pointer");
	TEST_CHECK_EQ(interval, (unsigned short)-1, "absent stops polling");
	TEST_CHECK_EQ(test_proc_exist_calls, 1, "proc scan attempted once");
	TEST_CHECK_STR(test_proc_last_name, "obs", "searched name");

	proc_reset();
	test_proc_exist_result = 4242;
	end = b_write_obs_on(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_OBS_ON, "discovered OBS writes on icon");
	TEST_CHECK(end == dst + strlen(ICON_OBS_ON), "on icon end pointer");
	TEST_CHECK_EQ(interval, INTERVAL_OBS_ON, "running interval restored");
	TEST_CHECK_EQ(b_obs_open_pid, 4242, "pid cached");

	proc_reset();
	b_obs_open_pid = 4242;
	end = b_write_obs_on(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_OBS_ON, "cached pid still valid");
	TEST_CHECK_EQ(test_proc_exist_calls, 0, "cached path skips discovery");
	TEST_CHECK_EQ(test_proc_exist_at_calls, 1, "cached pid validated");
	TEST_CHECK(strstr(test_proc_last_path, "/proc/4242/") != NULL,
	           "validation path includes cached pid");

	proc_reset();
	b_obs_open_pid = 4242;
	test_proc_exist_at_result = 0;
	(void)b_write_obs_on(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_OBS_OFF, "stale pid writes off icon");
	TEST_CHECK_EQ(b_obs_open_pid, 0, "stale pid cleared");
	TEST_CHECK_EQ(interval, (unsigned short)-1, "stale pid stops polling");

	proc_reset();
	test_proc_exist_result = (unsigned int)-1;
	TEST_CHECK(b_write_obs_on(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "discovery failure degrades to ?");

	proc_reset();
	b_obs_open_pid = 4242;
	test_proc_exist_at_result = -1;
	TEST_CHECK(b_write_obs_on(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "validation failure degrades to ? via DIE");
}
