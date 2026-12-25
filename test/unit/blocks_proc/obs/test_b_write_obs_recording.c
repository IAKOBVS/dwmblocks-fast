/* Spec contracts: spec_b_obs_open_pid spec_b_obs_recording_pid spec_b_proc_iter spec_b_write_obs spec_b_write_obs_on spec_b_write_obs_recording spec_b_write_webcam_on */
static void case_test_b_write_obs_recording_test_blocks_proc_test_b_write_obs_recording(void){
	printf("  [proc 3] b_write_obs_recording order / cache / icons         ... ");
	char dst[32];
	unsigned short interval = 0;

	proc_reset();
	b_obs_open_pid = 7;
	char *end = b_write_obs_recording(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_OBS_RECORDING_OFF, "absent recording off icon");
	TEST_CHECK(end == dst, "off recording end pointer");
	TEST_CHECK_EQ(interval, (unsigned short)-1,
	              "absent recording stops polling even while OBS is open");
	TEST_CHECK_STR(test_proc_last_name, "obs-ffmpeg-mux", "recording process name");

	proc_reset();
	test_proc_exist_result = 99;
	end = b_write_obs_recording(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_OBS_RECORDING_ON, "recording on icon");
	TEST_CHECK(end == dst + strlen(ICON_OBS_RECORDING_ON), "on end pointer");
	TEST_CHECK_EQ(b_obs_recording_pid, 99, "recording pid cached");
	TEST_CHECK_EQ(interval, INTERVAL_OBS_RECORDING, "recording interval restored");

	proc_reset();
	interval = 0;
	(void)b_write_obs_recording(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_EQ(interval, (unsigned short)-1,
	              "closed OBS stops polling");

	proc_reset();
	b_obs_recording_pid = 5;
	test_proc_exist_at_result = -1;
	errno = EIO;
	TEST_CHECK(b_write_obs_recording(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "cached pid read failure degrades to ? via DIE");

	proc_reset();
	b_obs_open_pid = 0;
	interval = 0;
	(void)b_write_obs_recording(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_EQ(interval, (unsigned short)-1,
	              "recording lookup stops polling when OBS is closed");
}
