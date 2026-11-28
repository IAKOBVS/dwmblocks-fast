/* SPDX-License-Identifier: ISC */
/* tests/test-integration-stdout.c — end-to-end stdout status-line contract.
 *
 * NDEBUG makes DIE's assert a no-op; TEST makes the mainloop run one pass.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-integration-stdout-bin tests/test-integration-stdout.c -lX11
 */

#define NDEBUG 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-clock-mocks.h"
#include "test-x11-mock.h"

#include <signal.h>
#include <stdlib.h>
#include <unistd.h>

static int test_stdout_sigaction_calls;

#define sigaction(sig, act, old) test_stdout_sigaction((sig), (act), (old))

int
test_stdout_sigaction(int sig, const struct sigaction *act, struct sigaction *old)
{
	(void)sig;
	(void)act;
	(void)old;
	++test_stdout_sigaction_calls;
	return 0;
}

#define main production_main
#include "../dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

/* spec_main stdout integration: one -p run emits one complete status line. */
static void
test_stdout_line(void)
{
	printf("  [stdout 1] -p emits one structured status line               ... ");
	test_engine_reset();
	g_write_dst = G_WRITE_STATUSBAR;
	test_clock_ns = 0;
	test_clock_fail = 0;
	test_x11_open_fail = 0;
	test_x11_change_count = 0;
	test_stdout_sigaction_calls = 0;

	char *argv[] = { (char *)"dwmblocks-fast", (char *)"-p", NULL };
	int saved = dup(STDOUT_FILENO);
	int pipefd[2];
	TEST_CHECK(pipe(pipefd) == 0, "pipe created");
	fflush(stdout);
	TEST_CHECK(dup2(pipefd[1], STDOUT_FILENO) == STDOUT_FILENO, "stdout redirected");
	close(pipefd[1]);
	int rc = production_main(2, argv);
	fflush(stdout);
	dup2(saved, STDOUT_FILENO);
	close(saved);

	char out[2048];
	ssize_t n = read(pipefd[0], out, sizeof(out) - 1);
	close(pipefd[0]);
	if (n < 0)
		n = 0;
	out[n] = '\0';

	char expected[512];
	char *p = expected;
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		snprintf(p, sizeof(expected) - (size_t)(p - expected), "b%u", i);
		p += strlen(p);
	}
	*p++ = '\n';
	*p = '\0';

	TEST_CHECK_EQ(rc, EXIT_SUCCESS, "run succeeds");
	TEST_CHECK_EQ(g_write_dst, G_WRITE_STDOUT, "stdout destination selected");
	TEST_CHECK_STR(out, expected, "exact deterministic status line");
	TEST_CHECK_EQ(test_x11_change_count, 0, "no X property update");
	TEST_CHECK(test_stdout_sigaction_calls >= 3, "signals initialized");
	size_t len = strlen(out);
	TEST_CHECK(len > 0 && out[len - 1] == '\n', "line ends with newline");
	for (size_t i = 0; i + 1 < len; ++i)
		TEST_CHECK(out[i] != '\0', "no embedded NUL before newline");
}

int
main(void)
{
	printf("dwmblocks-fast stdout integration tests\n");
	printf("=======================================\n\n");

	test_stdout_line();

	TEST_REPORT("integration-stdout");
	return test_nfail ? 1 : 0;
}
