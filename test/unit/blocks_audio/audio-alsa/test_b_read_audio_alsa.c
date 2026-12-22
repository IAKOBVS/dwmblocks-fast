/* Spec contracts: spec_B_AUDIO_ALSA_CAPTURE spec_B_AUDIO_ALSA_PLAYBACK spec_b_audio_alsa_cleanup spec_b_audio_alsa_cleanup_one spec_b_audio_alsa_err spec_b_audio_alsa_init spec_b_audio_alsa_init_internal spec_b_audio_alsa_mic spec_b_audio_alsa_speaker spec_b_read_audio_alsa_ spec_b_read_audio_alsa_muted spec_b_read_audio_alsa_vol spec_b_read_mic_muted spec_b_read_mic_vol spec_b_read_speaker_muted spec_b_read_speaker_vol spec_b_write_mic_exists spec_b_write_mic_vol spec_b_write_speaker_vol */
#include <sys/mman.h>

static void audio_fatal_vol(void) { (void)b_read_speaker_vol(); }
static void audio_fatal_muted(void) { (void)b_read_speaker_muted(); }
static void audio_fatal_init_invalid(void) { (void)b_audio_alsa_init_internal(&b_audio_alsa_speaker, "default", 99); }

static void
audio_id_malloc_failure_closes_mixer(void)
{
	/* DIE aborts in this binary, so the child reports the close through
	 * shared memory: the mixer opened before the failed allocation must
	 * be closed on the error path. */
	int *shared = mmap(NULL, sizeof(*shared), PROT_READ | PROT_WRITE,
	                   MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	TEST_CHECK(shared != MAP_FAILED, "shared page mapped");
	if (shared == MAP_FAILED)
		return;
	*shared = 0;
	pid_t pid = fork();
	if (pid == 0) {
		test_gcov_abort_install();
		test_alsa_close_shared = shared;
		test_alsa_id_malloc_null = 1;
		(void)b_audio_alsa_init_internal(&b_audio_alsa_speaker, "default", 1);
		_exit(0);
	}
	int status;
	waitpid(pid, &status, 0);
	TEST_CHECK(WIFSIGNALED(status), "selem id allocation failure aborts in child");
	TEST_CHECK_EQ(*shared, 1, "mixer closed before abort");
	munmap(shared, sizeof(*shared));
}
static void case_test_b_read_audio_alsa_test_blocks_audio_test_b_read_audio_alsa(void){
	printf("  [audio 1] alsa read vol/mute init / values / edges           ... ");
	audio_reset();
	TEST_CHECK_EQ(b_read_speaker_vol(), 50, "speaker volume percent");
	TEST_CHECK_EQ(b_audio_alsa_speaker.init, 1, "speaker initialized");
	TEST_CHECK_EQ(b_read_speaker_muted(), 0, "unmuted switch reported");

	audio_reset();
	test_alsa_curr = 75;
	test_alsa_switch = 0;
	TEST_CHECK_EQ(b_read_mic_vol(), 75, "mic volume percent");
	TEST_CHECK_EQ(b_read_mic_muted(), 1, "zero switch means muted");

	audio_reset();
	test_alsa_has_mute = 0;
	TEST_CHECK_EQ(b_read_speaker_muted(), 0, "no switch reports unmuted");

	audio_reset();
	test_alsa_min = 20;
	test_alsa_max = 20;
	TEST_CHECK_EQ(b_read_speaker_vol(), 0, "degenerate range yields zero");

	audio_reset();
	test_alsa_find_null = 1;
	TEST_CHECK_EQ(b_read_speaker_vol(), -1, "missing selem fails init");
	TEST_CHECK_EQ(b_audio_alsa_speaker.init, 0, "failed init stays uninitialized");
	TEST_CHECK_EQ(b_read_speaker_muted(), -1, "mute read propagates init failure");

	audio_reset();
	b_audio_alsa_speaker.init = 1;
	b_audio_alsa_speaker.elem = (snd_mixer_elem_t *)&test_alsa_elem_obj;
	b_audio_alsa_speaker.handle = (snd_mixer_t *)&test_alsa_mixer_obj;
	b_audio_alsa_speaker.min_vol = 0;
	b_audio_alsa_speaker.max_vol = 100;
	test_alsa_get_ret = -EIO;
	/* DIE paths assert in debug builds; use a child for the fatal case. */
	audio_expect_abort(audio_fatal_vol);

	for (int step = 1; step <= 4; ++step) {
		audio_reset();
		test_alsa_fail_step = step;
		audio_expect_abort(audio_fatal_vol);
	}

	audio_reset();
	audio_id_malloc_failure_closes_mixer();

	audio_reset();
	test_alsa_id_malloc_null = 1;
	audio_expect_abort(audio_fatal_vol);

	audio_reset();
	b_audio_alsa_speaker.playback_or_capture = 99;
	audio_expect_abort(audio_fatal_init_invalid);

	audio_reset();
	b_audio_alsa_speaker.init = 1;
	b_audio_alsa_speaker.handle = (snd_mixer_t *)&test_alsa_mixer_obj;
	b_audio_alsa_speaker.elem = (snd_mixer_elem_t *)&test_alsa_elem_obj;
	test_alsa_events_ret = -1;
	audio_expect_abort(audio_fatal_vol);

	audio_reset();
	b_audio_alsa_speaker.init = 1;
	b_audio_alsa_speaker.handle = (snd_mixer_t *)&test_alsa_mixer_obj;
	b_audio_alsa_speaker.elem = (snd_mixer_elem_t *)&test_alsa_elem_obj;
	b_audio_alsa_speaker.playback_or_capture = 99;
	audio_expect_abort(audio_fatal_vol);

	audio_reset();
	b_audio_alsa_speaker.init = 1;
	b_audio_alsa_speaker.handle = (snd_mixer_t *)&test_alsa_mixer_obj;
	b_audio_alsa_speaker.elem = (snd_mixer_elem_t *)&test_alsa_elem_obj;
	b_audio_alsa_speaker.has_mute = 1;
	test_alsa_events_ret = -1;
	audio_expect_abort(audio_fatal_muted);

	audio_reset();
	b_audio_alsa_speaker.init = 1;
	b_audio_alsa_speaker.handle = (snd_mixer_t *)&test_alsa_mixer_obj;
	b_audio_alsa_speaker.elem = (snd_mixer_elem_t *)&test_alsa_elem_obj;
	b_audio_alsa_speaker.has_mute = 1;
	b_audio_alsa_speaker.playback_or_capture = 99;
	audio_expect_abort(audio_fatal_muted);

	audio_reset();
	b_audio_alsa_speaker.init = 1;
	b_audio_alsa_speaker.handle = (snd_mixer_t *)&test_alsa_mixer_obj;
	b_audio_alsa_speaker.elem = (snd_mixer_elem_t *)&test_alsa_elem_obj;
	b_audio_alsa_speaker.has_mute = 1;
	b_audio_alsa_speaker.playback_or_capture = 1;
	test_alsa_get_ret = -EIO;
	audio_expect_abort(audio_fatal_muted);
	b_audio_alsa_speaker.playback_or_capture = 1;
}
