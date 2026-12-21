/* SPDX-License-Identifier: ISC */
/* Shared assertions for the standalone tests/test-*.c suites. */

#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H 1

#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern int test_nfail;

/* Coverage harness: flush gcov counters from short-lived children that
 * abort() or _Exit() before normal atexit processing would write them.
 * COVERAGE is defined only by the coverage build in build.py. */
#ifdef COVERAGE
extern void __gcov_dump(void);

static __attribute__((unused)) void
test_gcov_dump(void)
{
	__gcov_dump();
}
#else
static __attribute__((unused)) void
test_gcov_dump(void)
{
}
#endif

static __attribute__((unused)) void
test_gcov_abort_handler(int sig)
{
	test_gcov_dump();
	signal(sig, SIG_DFL);
	raise(sig);
}

static __attribute__((unused)) void
test_gcov_abort_install(void)
{
	signal(SIGABRT, test_gcov_abort_handler);
}

#define TEST_CHECK(cond, msg) do {                                             \
	if (!(cond)) {                                                             \
		fprintf(stderr, "  FAIL  %s:%d: %s\n", __FILE__, __LINE__, (msg));   \
		++test_nfail;                                                          \
	}                                                                          \
} while (0)

#define TEST_CHECK_EQ(got, want, label) do {                                   \
	const long long test_got_ = (long long)(got);                              \
	const long long test_want_ = (long long)(want);                            \
	if (test_got_ != test_want_) {                                             \
		fprintf(stderr, "  FAIL  %s:%d: %s: got %lld, want %lld\n",           \
		        __FILE__, __LINE__, (label), test_got_, test_want_);          \
		++test_nfail;                                                          \
	}                                                                          \
} while (0)

#define TEST_CHECK_STR(got, want, label) do {                                  \
	const char *test_got_ = (got);                                             \
	const char *test_want_ = (want);                                           \
	if (test_got_ == NULL || test_want_ == NULL ||                             \
	    strcmp(test_got_, test_want_) != 0) {                                  \
		fprintf(stderr, "  FAIL  %s:%d: %s: got \"%s\", want \"%s\"\n",       \
		        __FILE__, __LINE__, (label),                                 \
		        test_got_ ? test_got_ : "(null)",                            \
		        test_want_ ? test_want_ : "(null)");                         \
		++test_nfail;                                                          \
	}                                                                          \
} while (0)

#define TEST_REPORT(name) do {                                                 \
	printf("\n%s: %s (%d failure%s)\n", (name),                               \
	       test_nfail ? "FAIL" : "PASS", test_nfail,                          \
	       test_nfail == 1 ? "" : "s");                                       \
	fflush(stdout);                                                            \
} while (0)

/* Run a statement in a forked child and require that it dies from abort().
 * Used for B_ASSERT precondition failures: the assertion must not be
 * weakened, but its failing branch still needs coverage.  The child flushes
 * gcov counters first so coverage builds record the executed branches. */
#define TEST_EXPECT_ABORT(label, ...) do {                                      \
	const pid_t test_abort_pid_ = fork();                                      \
	if (test_abort_pid_ == 0) {                                                \
		test_gcov_abort_install();                                            \
		__VA_ARGS__;                                                         \
		_exit(0);                                                            \
	}                                                                         \
	int test_abort_status_ = 0;                                                \
	waitpid(test_abort_pid_, &test_abort_status_, 0);                          \
	TEST_CHECK(WIFSIGNALED(test_abort_status_) &&                              \
	               WTERMSIG(test_abort_status_) == SIGABRT,                    \
	           (label));                                                      \
} while (0)

#endif /* TEST_SUPPORT_H */
