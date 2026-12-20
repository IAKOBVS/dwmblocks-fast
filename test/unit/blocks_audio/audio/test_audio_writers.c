/* Spec contracts: spec_B_AUDIO_ALSA_CAPTURE spec_B_AUDIO_ALSA_PLAYBACK spec_b_audio_alsa_cleanup spec_b_audio_alsa_cleanup_one spec_b_audio_alsa_err spec_b_audio_alsa_init spec_b_audio_alsa_init_internal spec_b_audio_alsa_mic spec_b_audio_alsa_speaker spec_b_read_audio_alsa_ spec_b_read_audio_alsa_muted spec_b_read_audio_alsa_vol spec_b_read_mic_muted spec_b_read_mic_vol spec_b_read_speaker_muted spec_b_read_speaker_vol spec_b_write_mic_exists spec_b_write_mic_vol spec_b_write_speaker_vol */
static void case_test_audio_writers_test_blocks_audio_test_audio_writers(void){
	printf("  [audio 2] speaker/mic writers icons / retry intervals        ... ");
	char dst[32];
	unsigned short interval = 0;

	audio_reset();
	char *end = b_write_speaker_vol(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_AUDIO_SPEAKER_ON " 50", "unmuted speaker text");
	TEST_CHECK(end == dst + strlen(ICON_AUDIO_SPEAKER_ON " 50"), "speaker end pointer");

	audio_reset();
	test_alsa_switch = 0;
	(void)b_write_speaker_vol(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_AUDIO_SPEAKER_OFF " 50", "muted speaker text");

	audio_reset();
	dst[0] = '\0';
	test_alsa_find_null = 1;
	(void)b_write_speaker_vol(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "", "speaker init failure leaves empty");
	TEST_CHECK_EQ(interval, 60, "speaker retry interval");

	audio_reset();
	interval = 0;
	end = b_write_mic_vol(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_AUDIO_MIC_ON " 50", "unmuted mic text");
	TEST_CHECK(end == dst + strlen(ICON_AUDIO_MIC_ON " 50"), "mic end pointer");

	audio_reset();
	test_alsa_switch = 0;
	(void)b_write_mic_vol(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_AUDIO_MIC_OFF " 50", "muted mic text");
	TEST_CHECK_EQ(interval, 4, "mic muted interval");

	audio_reset();
	dst[0] = '\0';
	interval = 0;
	test_alsa_find_null = 1;
	(void)b_write_mic_vol(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "", "mic init failure leaves empty");
	TEST_CHECK_EQ(interval, 4, "mic retry interval");

	audio_reset();
	test_alsa_has_mute = 0;
	test_alsa_min = 50;
	test_alsa_max = 100;
	test_alsa_curr = 0;
	interval = 0;
	(void)b_write_speaker_vol(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_EQ(interval, 60, "negative speaker volume sets retry");

	audio_reset();
	test_alsa_has_mute = 0;
	test_alsa_min = 50;
	test_alsa_max = 100;
	test_alsa_curr = 0;
	interval = 0;
	(void)b_write_mic_vol(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_EQ(interval, 4, "negative mic volume sets retry");
}
