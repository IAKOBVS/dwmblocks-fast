/* Spec contracts: spec_main */
#include <sys/time.h>

static void
rl_on_alarm(int signum)
{
	(void)signum;
}

/* read_line_timeout contract: newline termination, unread bytes kept,
 * wall-clock timeout, and EINTR retry. */
static void
case_test_read_line_timeout_test_integration_signals_test_read_line_timeout(void)
{
	char buf[16];
	int p[2];

	printf("  [signals 3] read_line_timeout: lines, leftover, timeout, EINTR  ... ");

	if (pipe(p) != 0) {
		TEST_CHECK(0, "pipe created");
		return;
	}
	TEST_CHECK_EQ(write(p[1], "abc\ndef\n", 8), 8, "seed pipe");

	int n1 = read_line_timeout(p[0], buf, sizeof(buf), 1000);
	TEST_CHECK_EQ(n1, 4, "first line length");
	TEST_CHECK_STR(buf, "abc\n", "first line content");

	/* The bytes after the first newline must still be readable. */
	int n2 = read_line_timeout(p[0], buf, sizeof(buf), 1000);
	TEST_CHECK_EQ(n2, 4, "second line length");
	TEST_CHECK_STR(buf, "def\n", "second line content (unread bytes kept)");

	/* A too-small buffer must not consume the rest of the line. */
	TEST_CHECK_EQ(write(p[1], "0123456789\n", 11), 11, "seed long line");
	int n5 = read_line_timeout(p[0], buf, 4, 1000);
	TEST_CHECK_EQ(n5, -1, "small buffer reports no complete line");
	TEST_CHECK_STR(buf, "012", "small buffer filled to capacity minus one");
	int n6 = read_line_timeout(p[0], buf, sizeof(buf), 1000);
	TEST_CHECK_EQ(n6, 8, "remainder of the line is intact");
	TEST_CHECK_STR(buf, "3456789\n", "no bytes lost across the small read");

	/* No data pending: must time out on the wall clock, not spin on
	 * CPU time (the old clock() implementation would never expire). */
	long t0 = rl_now_ms();
	int n3 = read_line_timeout(p[0], buf, sizeof(buf), 100);
	long dt = rl_now_ms() - t0;
	TEST_CHECK_EQ(n3, -1, "empty pipe times out");
	TEST_CHECK(dt >= 80 && dt <= 2000, "timeout measured on wall clock");

	/* A signal interrupting poll() must be retried, not treated as an
	 * error.  Unblock SIGALRM (the runner blocks everything by default)
	 * and fire it once, well before the deadline. */
	struct sigaction sa, old_sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = rl_on_alarm;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0; /* no SA_RESTART: poll() returns EINTR */
	TEST_CHECK_EQ(sigaction(SIGALRM, &sa, &old_sa), 0, "install SIGALRM handler");
	sigset_t alrm_set, old_set;
	sigemptyset(&alrm_set);
	sigaddset(&alrm_set, SIGALRM);
	TEST_CHECK_EQ(sigprocmask(SIG_UNBLOCK, &alrm_set, &old_set), 0, "unblock SIGALRM");

	struct itimerval timer = { .it_value = { .tv_sec = 0, .tv_usec = 50000 } };
	TEST_CHECK_EQ(setitimer(ITIMER_REAL, &timer, NULL), 0, "arm 50ms timer");
	t0 = rl_now_ms();
	int n4 = read_line_timeout(p[0], buf, sizeof(buf), 400);
	dt = rl_now_ms() - t0;
	TEST_CHECK_EQ(n4, -1, "EINTR is retried until deadline");
	TEST_CHECK(dt >= 300 && dt <= 2000, "EINTR did not abort the wait early");

	timer.it_value.tv_sec = 0;
	timer.it_value.tv_usec = 0;
	setitimer(ITIMER_REAL, &timer, NULL);
	sigprocmask(SIG_SETMASK, &old_set, NULL);
	sigaction(SIGALRM, &old_sa, NULL);

	close(p[0]);
	close(p[1]);
	printf("\n");
}
