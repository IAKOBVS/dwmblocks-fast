/* Spec contracts: spec_b_obs_open_pid spec_b_obs_recording_pid spec_b_proc_iter spec_b_write_obs spec_b_write_obs_on spec_b_write_obs_recording spec_b_write_webcam_on */
static void case_test_b_write_webcam_on_test_blocks_proc_test_b_write_webcam_on(void){
	printf("  [proc 1] b_write_webcam_on match / no match / failure        ... ");
	char dst[32];
	unsigned short interval = 3;

	proc_reset();
	proc_write_modules("nvidia 1 0 - Live 0x0\nuvcvideo 2 0 - Live 0x0\n");
	char *end = b_write_webcam_on(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_WEBCAM_ON, "module match writes icon");
	TEST_CHECK(end == dst + strlen(ICON_WEBCAM_ON), "icon end pointer");
	TEST_CHECK_EQ(interval, 3, "interval untouched");

	proc_reset();
	dst[0] = '\0';
	(void)b_write_webcam_on(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "", "no match leaves dst empty");

	proc_reset();
	test_fs_open_fail_errno = EACCES;
	TEST_CHECK(b_write_webcam_on(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "read failure degrades to ? via DIE");

	proc_reset();
	test_fs_open_fail_errno = EACCES;
	test_fs_silent_fail = 1;
	TEST_CHECK(b_write_webcam_on(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "read failure without errno degrades to ? via DIE");
}
