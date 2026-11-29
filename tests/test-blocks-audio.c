/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-audio.c — ALSA volume/mute and procfs card contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-audio-bin tests/test-blocks-audio.c
 */

/* Spec contracts exercised here:
 * spec_B_AUDIO_ALSA_CAPTURE spec_B_AUDIO_ALSA_PLAYBACK
 * spec_b_audio_alsa_cleanup spec_b_audio_alsa_cleanup_one
 * spec_b_audio_alsa_err spec_b_audio_alsa_init
 * spec_b_audio_alsa_init_internal spec_b_audio_alsa_mic
 * spec_b_audio_alsa_speaker spec_b_read_audio_alsa_muted
 * spec_b_read_audio_alsa_vol spec_b_read_mic_muted spec_b_read_mic_vol
 * spec_b_read_speaker_muted spec_b_read_speaker_vol
 */

#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-fs-mocks.h"

#include <alsa/asoundlib.h>
#include <alsa/asoundef.h>
#include <stdlib.h>
#include <sys/wait.h>

static int test_alsa_fail_step;
static int test_alsa_find_null;
static int test_alsa_events_ret;
static int test_alsa_get_ret;
static long test_alsa_min = 0;
static long test_alsa_max = 100;
static long test_alsa_curr = 50;
static int test_alsa_has_mute = 1;
static int test_alsa_switch = 1;
static char test_alsa_mixer_obj;
static char test_alsa_elem_obj;

int
snd_mixer_open(snd_mixer_t **mixer, int mode)
{
	(void)mode;
	if (test_alsa_fail_step == 1)
		return -EINVAL;
	*mixer = (snd_mixer_t *)&test_alsa_mixer_obj;
	return 0;
}

int
snd_mixer_close(snd_mixer_t *mixer)
{
	(void)mixer;
	return 0;
}

int
snd_mixer_attach(snd_mixer_t *mixer, const char *name)
{
	(void)mixer;
	(void)name;
	return (test_alsa_fail_step == 2) ? -ENODEV : 0;
}

int
snd_mixer_selem_register(snd_mixer_t *mixer, struct snd_mixer_selem_regopt *options, snd_mixer_class_t **classp)
{
	(void)mixer;
	(void)options;
	(void)classp;
	return (test_alsa_fail_step == 3) ? -ENOMEM : 0;
}

int
snd_mixer_load(snd_mixer_t *mixer)
{
	(void)mixer;
	return (test_alsa_fail_step == 4) ? -EIO : 0;
}

int
snd_mixer_selem_id_malloc(snd_mixer_selem_id_t **ptr)
{
	*ptr = malloc(sizeof(long));
	return (*ptr == NULL) ? -ENOMEM : 0;
}

void
snd_mixer_selem_id_free(snd_mixer_selem_id_t *obj)
{
	free(obj);
}

void
snd_mixer_selem_id_set_index(snd_mixer_selem_id_t *obj, unsigned int val)
{
	(void)obj;
	(void)val;
}

void
snd_mixer_selem_id_set_name(snd_mixer_selem_id_t *obj, const char *val)
{
	(void)obj;
	(void)val;
}

snd_mixer_elem_t *
snd_mixer_find_selem(snd_mixer_t *mixer, const snd_mixer_selem_id_t *id)
{
	(void)mixer;
	(void)id;
	return test_alsa_find_null ? NULL : (snd_mixer_elem_t *)&test_alsa_elem_obj;
}

int
snd_mixer_selem_get_playback_volume_range(snd_mixer_elem_t *elem, long *min, long *max)
{
	(void)elem;
	*min = test_alsa_min;
	*max = test_alsa_max;
	return 0;
}

int
snd_mixer_selem_get_capture_volume_range(snd_mixer_elem_t *elem, long *min, long *max)
{
	(void)elem;
	*min = test_alsa_min;
	*max = test_alsa_max;
	return 0;
}

int
snd_mixer_selem_has_playback_switch(snd_mixer_elem_t *elem)
{
	(void)elem;
	return test_alsa_has_mute;
}

int
snd_mixer_selem_has_capture_switch(snd_mixer_elem_t *elem)
{
	(void)elem;
	return test_alsa_has_mute;
}

int
snd_mixer_handle_events(snd_mixer_t *mixer)
{
	(void)mixer;
	return test_alsa_events_ret;
}

int
snd_mixer_selem_get_playback_volume(snd_mixer_elem_t *elem, snd_mixer_selem_channel_id_t channel, long *value)
{
	(void)elem;
	(void)channel;
	*value = test_alsa_curr;
	return test_alsa_get_ret;
}

int
snd_mixer_selem_get_capture_volume(snd_mixer_elem_t *elem, snd_mixer_selem_channel_id_t channel, long *value)
{
	(void)elem;
	(void)channel;
	*value = test_alsa_curr;
	return test_alsa_get_ret;
}

int
snd_mixer_selem_get_playback_switch(snd_mixer_elem_t *elem, snd_mixer_selem_channel_id_t channel, int *value)
{
	(void)elem;
	(void)channel;
	*value = test_alsa_switch;
	return test_alsa_get_ret;
}

int
snd_mixer_selem_get_capture_switch(snd_mixer_elem_t *elem, snd_mixer_selem_channel_id_t channel, int *value)
{
	(void)elem;
	(void)channel;
	*value = test_alsa_switch;
	return test_alsa_get_ret;
}

const char *
snd_strerror(int errnum)
{
	(void)errnum;
	return "fake alsa error";
}

#include "../blocks/procfs.c"
#include "../blocks/audio-alsa.c"
#include "../blocks/audio.c"

static char audio_fixture_path[] = "/tmp/dwmblocks-audio-XXXXXX";
static int audio_fixture_created;

static void
audio_write_cards(const char *content)
{
	if (!audio_fixture_created) {
		int fd = mkstemp(audio_fixture_path);
		if (fd < 0) {
			fprintf(stderr, "cannot create audio fixture\n");
			exit(2);
		}
		close(fd);
		audio_fixture_created = 1;
	}
	int fd = test_fs_real_open(audio_fixture_path, O_WRONLY | O_TRUNC, 0);
	if (fd < 0) {
		fprintf(stderr, "cannot open audio fixture\n");
		exit(2);
	}
	size_t len = strlen(content);
	if (write(fd, content, len) != (ssize_t)len) {
		fprintf(stderr, "short fixture write\n");
		exit(2);
	}
	close(fd);
}

static void
audio_reset(void)
{
	test_alsa_fail_step = 0;
	test_alsa_find_null = 0;
	test_alsa_events_ret = 0;
	test_alsa_get_ret = 0;
	test_alsa_min = 0;
	test_alsa_max = 100;
	test_alsa_curr = 50;
	test_alsa_has_mute = 1;
	test_alsa_switch = 1;
	b_audio_alsa_speaker.init = 0;
	b_audio_alsa_speaker.handle = NULL;
	b_audio_alsa_speaker.sid = NULL;
	b_audio_alsa_speaker.elem = NULL;
	b_audio_alsa_speaker.min_vol = 0;
	b_audio_alsa_speaker.max_vol = 0;
	b_audio_alsa_speaker.ret = 0;
	b_audio_alsa_speaker.has_mute = 0;
	b_audio_alsa_mic.init = 0;
	b_audio_alsa_mic.handle = NULL;
	b_audio_alsa_mic.sid = NULL;
	b_audio_alsa_mic.elem = NULL;
	b_audio_alsa_mic.min_vol = 0;
	b_audio_alsa_mic.max_vol = 0;
	b_audio_alsa_mic.ret = 0;
	b_audio_alsa_mic.has_mute = 0;
	audio_write_cards("0 [PCH]: HDA Intel PCH, ALC269VC Analog\n");
	test_fs_open_from = "/proc/asound/cards";
	test_fs_open_to = audio_fixture_path;
	test_fs_open_fail_errno = 0;
	test_fs_open_count = 0;
	errno = 0;
}

/* spec_b_read_audio_alsa_* P/N/B: initialize, read, mute, and degenerate range. */
static void
test_b_read_audio_alsa(void)
{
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
	pid_t pid = fork();
	if (pid == 0) {
		(void)b_read_speaker_vol();
		_exit(0);
	}
	int status;
	waitpid(pid, &status, 0);
	TEST_CHECK(WIFSIGNALED(status), "fatal ALSA read aborts in child");
}

/* spec_b_write_speaker_vol / spec_b_write_mic_vol P/N: rendered text and retry. */
static void
test_audio_writers(void)
{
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
}

/* spec_b_write_mic_exists P/N/B: card substring match and read failure. */
static void
test_b_write_mic_exists(void)
{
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
		(void)b_write_mic_exists(dst, sizeof(dst), "ALC269VC", &interval);
		_exit(0);
	}
	int status;
	waitpid(pid, &status, 0);
	TEST_CHECK(WIFSIGNALED(status), "read failure aborts via DIE in child");
}

int
main(void)
{
	printf("dwmblocks-fast audio block tests\n");
	printf("================================\n\n");

	test_b_read_audio_alsa();
	test_audio_writers();
	test_b_write_mic_exists();

	if (audio_fixture_created)
		unlink(audio_fixture_path);
	TEST_REPORT("blocks-audio");
	return test_nfail ? 1 : 0;
}
