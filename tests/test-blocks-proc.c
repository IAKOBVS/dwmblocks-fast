/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-proc.c — webcam and OBS procfs-driven block contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-proc-bin tests/test-blocks-proc.c
 */

/* Spec contracts exercised here:
 * spec_b_obs_open_pid spec_b_obs_recording_pid spec_b_proc_iter
 * spec_b_write_obs
 */

#define NDEBUG 1
#include "test-support.h"
#include "test-fs-mocks.h"

#include <stdlib.h>

#include "../blocks/procfs.c"

#define b_proc_exist(...) test_proc_exist_stub(__VA_ARGS__)
#define b_proc_exist_at(...) test_proc_exist_at_stub(__VA_ARGS__)
#define b_proc_pid_path(...) test_proc_pid_path_stub(__VA_ARGS__)

static unsigned int test_proc_exist_result;
static int test_proc_exist_at_result = 1;
static int test_proc_exist_calls;
static int test_proc_exist_at_calls;
static char test_proc_last_path[64];
static char test_proc_last_name[32];

unsigned int
test_proc_exist_stub(const char *name, unsigned int name_len)
{
	++test_proc_exist_calls;
	memset(test_proc_last_name, 0, sizeof(test_proc_last_name));
	if (name_len >= sizeof(test_proc_last_name))
		name_len = sizeof(test_proc_last_name) - 1;
	memcpy(test_proc_last_name, name, name_len);
	return test_proc_exist_result;
}

int
test_proc_exist_at_stub(const char *name, unsigned int name_len, const char *path)
{
	++test_proc_exist_at_calls;
	memset(test_proc_last_name, 0, sizeof(test_proc_last_name));
	if (name_len >= sizeof(test_proc_last_name))
		name_len = sizeof(test_proc_last_name) - 1;
	memcpy(test_proc_last_name, name, name_len);
	snprintf(test_proc_last_path, sizeof(test_proc_last_path), "%s", path);
	return test_proc_exist_at_result;
}

void
test_proc_pid_path_stub(char *dst, unsigned int pid, const char *suffix, unsigned int suffix_len)
{
	char *p = u_stpcpy_len(dst, S_LITERAL("/proc/"));
	p = u_utoa_p(pid, p);
	p = u_stpcpy_len(p, suffix, suffix_len);
	*p = '\0';
	(void)suffix_len;
	snprintf(test_proc_last_path, sizeof(test_proc_last_path), "%s", dst);
}

#include "../blocks/obs.c"
#include "../blocks/webcam.c"

static char proc_fixture_path[] = "/tmp/dwmblocks-proc-XXXXXX";
static int proc_fixture_created;

static void
proc_write_modules(const char *content)
{
	if (!proc_fixture_created) {
		int fd = mkstemp(proc_fixture_path);
		if (fd < 0) {
			fprintf(stderr, "cannot create proc fixture\n");
			exit(2);
		}
		close(fd);
		proc_fixture_created = 1;
	}
	int fd = test_fs_real_open(proc_fixture_path, O_WRONLY | O_TRUNC, 0);
	if (fd < 0) {
		fprintf(stderr, "cannot open proc fixture\n");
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
proc_reset(void)
{
	proc_write_modules("nvidia 123456 0 - Live 0x0\n");
	test_fs_open_from = "/proc/modules";
	test_fs_open_to = proc_fixture_path;
	test_fs_open_fail_errno = 0;
	test_fs_open_count = 0;
	test_proc_exist_result = 0;
	test_proc_exist_at_result = 1;
	test_proc_exist_calls = 0;
	test_proc_exist_at_calls = 0;
	test_proc_last_path[0] = '\0';
	test_proc_last_name[0] = '\0';
	b_obs_open_pid = 0;
	b_obs_recording_pid = 0;
	errno = 0;
}

/* spec_b_write_webcam_on P/N/B: module match, no match, read failure. */
static void
test_b_write_webcam_on(void)
{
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
	TEST_CHECK(b_write_webcam_on(dst, sizeof(dst), NULL, &interval) == NULL,
	           "read failure returns NULL via DIE");
}

/* spec_b_write_obs_on P/N/B: discovery, cache, error propagation. */
static void
test_b_write_obs_on(void)
{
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
	TEST_CHECK(b_write_obs_on(dst, sizeof(dst), NULL, &interval) == NULL,
	           "discovery failure returns NULL");

	proc_reset();
	b_obs_open_pid = 4242;
	test_proc_exist_at_result = -1;
	TEST_CHECK(b_write_obs_on(dst, sizeof(dst), NULL, &interval) == NULL,
	           "validation failure returns NULL via DIE");
}

/* spec_b_write_obs_recording P/N: order constraint and recording icons. */
static void
test_b_write_obs_recording(void)
{
	printf("  [proc 3] b_write_obs_recording order / cache / icons         ... ");
	char dst[32];
	unsigned short interval = 0;

	proc_reset();
	b_obs_open_pid = 7;
	char *end = b_write_obs_recording(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_OBS_RECORDING_OFF, "absent recording off icon");
	TEST_CHECK(end == dst, "off recording end pointer");
	TEST_CHECK_EQ(interval, INTERVAL_OBS_RECORDING,
	              "recording keeps polling while OBS is open");
	TEST_CHECK_STR(test_proc_last_name, "obs-ffmpeg-mux", "recording process name");

	proc_reset();
	test_proc_exist_result = 99;
	end = b_write_obs_recording(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, ICON_OBS_RECORDING_ON, "recording on icon");
	TEST_CHECK(end == dst + strlen(ICON_OBS_RECORDING_ON), "on end pointer");
	TEST_CHECK_EQ(b_obs_recording_pid, 99, "recording pid cached");
	TEST_CHECK_EQ(interval, INTERVAL_OBS_RECORDING, "recording interval restored");
}

int
main(void)
{
	printf("dwmblocks-fast proc-driven block tests\n");
	printf("======================================\n\n");

	test_b_write_webcam_on();
	test_b_write_obs_on();
	test_b_write_obs_recording();

	if (proc_fixture_created)
		unlink(proc_fixture_path);
	TEST_REPORT("blocks-proc");
	return test_nfail ? 1 : 0;
}
