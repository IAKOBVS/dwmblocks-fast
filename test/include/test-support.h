/* SPDX-License-Identifier: ISC */
/* Shared assertions for the standalone tests/test-*.c suites. */

#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H 1

#include <stdio.h>
#include <string.h>

extern int test_nfail;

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

#endif /* TEST_SUPPORT_H */
