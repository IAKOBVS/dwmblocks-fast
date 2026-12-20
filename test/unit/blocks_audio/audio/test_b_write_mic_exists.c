/* Spec contracts: spec_B_AUDIO_ALSA_CAPTURE spec_B_AUDIO_ALSA_PLAYBACK spec_b_audio_alsa_cleanup spec_b_audio_alsa_cleanup_one spec_b_audio_alsa_err spec_b_audio_alsa_init spec_b_audio_alsa_init_internal spec_b_audio_alsa_mic spec_b_audio_alsa_speaker spec_b_read_audio_alsa_ spec_b_read_audio_alsa_muted spec_b_read_audio_alsa_vol spec_b_read_mic_muted spec_b_read_mic_vol spec_b_read_speaker_muted spec_b_read_speaker_vol spec_b_write_mic_exists spec_b_write_mic_vol spec_b_write_speaker_vol */
static void case_test_b_write_mic_exists_test_blocks_audio_test_b_write_mic_exists(void){
	printf("  [audio 3] b_write_mic_exists match / miss / failure          ... ");
	char dst[32];
	unsigned short interval = 1;

	audio_reset();
	char *end = b_write_mic_exists(dst, sizeof(dst), "ALC269VC", &interval);
	TEST_CHECK_STR(dst, "ALC269VC", "card name copied");
	TEST_CHECK(end == dst + 8, "name end pointer");

	audio_reset();
	(void)b_write_mic_exists(dst, sizeof(dst), "NoSuchCard", &interval);
	TEST_CHECK_STR(dst, "ALC269VC", "miss leaves buffer unchanged");

	audio_reset();
	dst[0] = '\0';
	test_fs_open_fail_errno = EACCES;
	pid_t pid = fork();
	if (pid == 0) {
		test_gcov_abort_install();
		(void)b_write_mic_exists(dst, sizeof(dst), "ALC269VC", &interval);
		_exit(0);
	}
	int status;
	waitpid(pid, &status, 0);
	TEST_CHECK(WIFSIGNALED(status), "read failure aborts via DIE in child");

	audio_reset();
	dst[0] = '\0';
	test_fs_open_fail_errno = EACCES;
	test_fs_silent_fail = 1;
	errno = 0;
	pid = fork();
	if (pid == 0) {
		test_gcov_abort_install();
		(void)b_write_mic_exists(dst, sizeof(dst), "ALC269VC", &interval);
		_exit(0);
	}
	waitpid(pid, &status, 0);
	TEST_CHECK(WIFSIGNALED(status), "read failure without errno aborts via DIE in child");
}
