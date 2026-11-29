/* SPDX-License-Identifier: ISC */
/* tests/test-main.c — argument parsing, init/loop/cleanup, and failure paths.
 *
 * NDEBUG makes DIE's assert a no-op; TEST makes the mainloop run one pass.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-main-bin tests/test-main.c -lX11
 */

/* Spec contracts exercised here:
 * spec_g_restart spec_g_signal_mask spec_g_status_changed
 * spec_g_status_changed_len spec_g_status_cleanup spec_g_status_init
 * spec_g_write_dst
 */

#define NDEBUG 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-clock-mocks.h"
#include "test-x11-mock.h"

#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static int test_main_sigaction_calls;
static int test_main_sigaction_fail;

#define sigaction(sig, act, old) test_main_sigaction((sig), (act), (old))

int
test_main_sigaction(int sig, const struct sigaction *act, struct sigaction *old)
{
	(void)sig;
	(void)act;
	(void)old;
	++test_main_sigaction_calls;
	if (test_main_sigaction_fail) {
		errno = EINVAL;
		return -1;
	}
	return 0;
}

#define main production_main
#include "../dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

static void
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
	errno = 0;
}

/* spec_main P: default destination initializes, publishes, and cleans up. */
static void
test_main_default(void)
{
	printf("  [main 1] default init / loop / cleanup                       ... ");
	main_reset();
	char *argv[] = { (char *)"dwmblocks-fast", NULL };
	TEST_CHECK_EQ(production_main(1, argv), EXIT_SUCCESS, "default run succeeds");
	TEST_CHECK_EQ(g_write_dst, G_WRITE_STATUSBAR, "default destination is statusbar");
	TEST_CHECK_EQ(test_x11_open_count, 1, "display opened once");
	TEST_CHECK_EQ(test_x11_change_count, 1, "status published once");
	TEST_CHECK_EQ(test_x11_flush_count, 1, "display flushed once");
	TEST_CHECK(test_main_sigaction_calls >= 3, "core signal handlers installed");
	TEST_CHECK_EQ(test_x11_close_count, 1, "display closed on success");
}

/* spec_main P/N: -p selects stdout, unknown args are ignored. */
static void
test_main_args(void)
{
	printf("  [main 2] -p stdout / unknown args ignored                    ... ");
	main_reset();
	char *argv[] = { (char *)"dwmblocks-fast", (char *)"-p", NULL };
	int saved = dup(STDOUT_FILENO);
	int pipefd[2];
	TEST_CHECK(pipe(pipefd) == 0, "stdout pipe created");
	fflush(stdout);
	TEST_CHECK(dup2(pipefd[1], STDOUT_FILENO) == STDOUT_FILENO, "stdout redirected");
	close(pipefd[1]);
	int rc = production_main(2, argv);
	fflush(stdout);
	dup2(saved, STDOUT_FILENO);
	close(saved);
	char out[512];
	ssize_t n = read(pipefd[0], out, sizeof(out) - 1);
	close(pipefd[0]);
	if (n < 0)
		n = 0;
	out[n] = '\0';
	TEST_CHECK_EQ(rc, EXIT_SUCCESS, "-p run succeeds");
	TEST_CHECK_EQ(g_write_dst, G_WRITE_STDOUT, "-p selects stdout");
	TEST_CHECK(strlen(out) > 0, "status text written to stdout");
	TEST_CHECK_EQ(test_x11_change_count, 0, "no X property update in stdout mode");

	main_reset();
	char *unknown[] = { (char *)"dwmblocks-fast", (char *)"--bogus", (char *)"extra", NULL };
	TEST_CHECK_EQ(production_main(3, unknown), EXIT_SUCCESS, "unknown args ignored");
	TEST_CHECK_EQ(g_write_dst, G_WRITE_STATUSBAR, "unknown args keep statusbar destination");
}

/* spec_main N/B: init and loop failures propagate EXIT_FAILURE via DIE. */
static void
test_main_failures(void)
{
	printf("  [main 3] init / loop failures                                ... ");
	main_reset();
	test_x11_open_fail = 1;
	char *argv[] = { (char *)"dwmblocks-fast", NULL };
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE, "X init failure returns failure");
	TEST_CHECK_EQ(test_x11_close_count, 0, "failed init skips cleanup");

	main_reset();
	unsigned int idx = 16;
	test_engine_writers[idx].return_null = 1;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE, "renderer failure returns failure");
	TEST_CHECK_EQ(test_x11_close_count, 0, "failed loop skips cleanup");

	main_reset();
	test_main_sigaction_fail = 1;
	TEST_CHECK_EQ(production_main(1, argv), EXIT_FAILURE, "signal init failure returns failure");
}

int
main(void)
{
	printf("dwmblocks-fast main tests\n");
	printf("=========================\n\n");

	test_main_default();
	test_main_args();
	test_main_failures();

	TEST_REPORT("main");
	return test_nfail ? 1 : 0;
}
