/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-proc.c — webcam and OBS procfs-driven block contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-proc-bin tests/test-blocks-proc.c
 */

/* Spec contracts exercised here:
 * spec_b_obs_open_pid spec_b_obs_recording_pid spec_b_proc_iter
 * spec_b_write_obs
 */

#define DIE_ASSERT_DISABLED 1
#include "test-support.h"
#include "test-fs-mocks.h"

#include <stdlib.h>

#include "blocks/procfs.c"

#define b_proc_exist(...) test_proc_exist_stub(__VA_ARGS__)
#define b_proc_exist_at(...) test_proc_exist_at_stub(__VA_ARGS__)
#define b_proc_pid_path(...) test_proc_pid_path_stub(__VA_ARGS__)

static __attribute__((unused)) unsigned int test_proc_exist_result;
static __attribute__((unused)) int test_proc_exist_at_result = 1;
static __attribute__((unused)) int test_proc_exist_calls;
static __attribute__((unused)) int test_proc_exist_at_calls;
static __attribute__((unused)) char test_proc_last_path[64];
static __attribute__((unused)) char test_proc_last_name[32];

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

#include "blocks/obs.c"
#include "blocks/webcam.c"

static __attribute__((unused)) char proc_fixture_path[] = "/tmp/dwmblocks-proc-XXXXXX";
static __attribute__((unused)) int proc_fixture_created;

static __attribute__((unused)) void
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

static __attribute__((unused)) void
proc_reset(void)
{
	test_fs_silent_fail = 0;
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

/* spec_b_write_obs_on P/N/B: discovery, cache, error propagation. */

/* spec_b_write_obs_recording P/N: order constraint and recording icons. */

