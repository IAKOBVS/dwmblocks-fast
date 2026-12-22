/* SPDX-License-Identifier: ISC */
/* tests/test-main.c — argument parsing, init/loop/cleanup, and failure paths.
 *
 * DIE_ASSERT_DISABLED makes DIE's assert a no-op; TEST makes the mainloop run one pass.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-main-bin tests/test-main.c -lX11
 */

/* Spec contracts exercised here:
 * spec_g_restart spec_g_signal_mask spec_g_status_changed
 * spec_g_status_changed_len spec_g_status_cleanup spec_g_status_init
 * spec_g_write_dst
 */

#define DIE_ASSERT_DISABLED 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-clock-mocks.h"
#include "test-x11-mock.h"

#include <fcntl.h>
#include <glob.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static __attribute__((unused)) int test_main_sigaction_calls;
static __attribute__((unused)) int test_main_sigaction_fail;
static __attribute__((unused)) int test_main_sigaction_silent;
static __attribute__((unused)) int test_main_sigpipe_ignored;

#define sigaction(sig, act, old) test_main_sigaction((sig), (act), (old))

int
test_main_sigaction(int sig, const struct sigaction *act, struct sigaction *old)
{
	(void)old;
	++test_main_sigaction_calls;
	if (sig == SIGPIPE && act && act->sa_handler == SIG_IGN)
		test_main_sigpipe_ignored = 1;
	if (test_main_sigaction_fail) {
		if (!test_main_sigaction_silent)
			errno = EINVAL;
		return -1;
	}
	return 0;
}

static __attribute__((unused)) ssize_t test_main_write_ret = -2;
static __attribute__((unused)) int test_main_write_errno;
static __attribute__((unused)) int test_main_write_calls;
static ssize_t (*const test_main_real_write)(int, const void *, size_t) = write;

#define write test_main_write

ssize_t
test_main_write(int fd, const void *buf, size_t count)
{
	++test_main_write_calls;
	if (test_main_write_ret != -2) {
		errno = test_main_write_errno;
		return test_main_write_ret;
	}
	return test_main_real_write(fd, buf, count);
}

static __attribute__((unused)) int test_main_access_silent;
static __attribute__((unused)) int test_main_access_ret = -1;
static __attribute__((unused)) const char *test_main_glob_result;
static __attribute__((unused)) int test_main_glob_ret;
static __attribute__((unused)) int test_main_glob_count;
static __attribute__((unused)) int test_main_globfree_count;

#define access test_main_access
#define glob test_main_glob
#define globfree test_main_globfree

int
test_main_access(const char *path, int mode)
{
	(void)path;
	(void)mode;
	if (test_main_access_ret == 0)
		return 0;
	if (!test_main_access_silent)
		errno = ENOENT;
	return test_main_access_ret;
}

int
test_main_glob(const char *pattern, int flags, int (*errfunc)(const char *, int),
               glob_t *pglob)
{
	static char *paths[2];
	(void)pattern;
	(void)flags;
	(void)errfunc;
	++test_main_glob_count;
	if (test_main_glob_ret != 0)
		return test_main_glob_ret;
	paths[0] = (char *)test_main_glob_result;
	paths[1] = NULL;
	pglob->gl_pathv = paths;
	pglob->gl_pathc = 1;
	return 0;
}

void
test_main_globfree(glob_t *pglob)
{
	(void)pglob;
	++test_main_globfree_count;
}

#define main production_main
#include "dwmblocks-fast.c"
#undef main
#undef write
#include "test-engine-stubs.h"

static __attribute__((unused)) void
main_reset(void)
{
	test_engine_reset();
	g_write_dst = G_WRITE_STATUSBAR;
	g_signal_mask = 0;
	g_restart = 0;
	g_status_changed = 0;
	g_status_changed_len = 0;
	test_clock_ns = 0;
	test_clock_fail = 0;
	test_clock_gettime_calls = 0;
	test_pselect_calls = 0;
	test_pselect_eintr = 0;
	test_x11_open_count = 0;
	test_x11_open_fail = 0;
	test_x11_close_count = 0;
	test_x11_flush_count = 0;
	test_x11_change_count = 0;
	test_x11_change_fail = 0;
	test_main_sigaction_calls = 0;
	test_main_sigaction_fail = 0;
	test_main_sigaction_silent = 0;
	test_main_sigpipe_ignored = 0;
	test_main_write_ret = -2;
	test_main_write_errno = 0;
	test_main_write_calls = 0;
	test_main_access_silent = 0;
	test_main_access_ret = -1;
	test_main_glob_result = NULL;
	test_main_glob_ret = 0;
	test_main_glob_count = 0;
	test_main_globfree_count = 0;
	errno = 0;
}

/* spec_main P: default destination initializes, publishes, and cleans up. */

/* spec_main P/N: -p selects stdout, unknown args are ignored. */

/* spec_main N/B: init and loop failures propagate EXIT_FAILURE via DIE. */

