/* SPDX-License-Identifier: ISC */
/* Monotonic-clock and pselect seams for scheduler tests.
 *
 * Include before the production translation unit so its clock_gettime()
 * and pselect() calls bind to these deterministic fakes.
 */

#ifndef TEST_CLOCK_MOCKS_H
#define TEST_CLOCK_MOCKS_H 1

#include <errno.h>
#include <signal.h>
#include <string.h>
#include <sys/select.h>
#include <time.h>

static unsigned long long test_clock_ns;
static int test_clock_fail;
static int test_clock_gettime_calls;
static int test_pselect_calls;
static int test_pselect_eintr;
static struct timespec test_pselect_last_timeout;
static sigset_t test_pselect_last_mask;
static int test_pselect_have_mask;

#define clock_gettime test_clock_gettime
#define pselect test_pselect

int
test_clock_gettime(clockid_t id, struct timespec *ts)
{
	++test_clock_gettime_calls;
	if (test_clock_fail || id != CLOCK_MONOTONIC) {
		errno = EINVAL;
		return -1;
	}
	ts->tv_sec = (time_t)(test_clock_ns / 1000000000ULL);
	ts->tv_nsec = (long)(test_clock_ns % 1000000000ULL);
	return 0;
}

int
test_pselect(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
             const struct timespec *timeout, const sigset_t *sigmask)
{
	(void)nfds;
	(void)readfds;
	(void)writefds;
	(void)exceptfds;
	++test_pselect_calls;
	if (timeout != NULL)
		test_pselect_last_timeout = *timeout;
	if (sigmask != NULL) {
		test_pselect_last_mask = *sigmask;
		test_pselect_have_mask = 1;
	}
	if (test_pselect_eintr) {
		errno = EINTR;
		return -1;
	}
	test_clock_ns += (unsigned long long)timeout->tv_sec * 1000000000ULL +
	                  (unsigned long long)timeout->tv_nsec;
	return 0;
}

#endif /* TEST_CLOCK_MOCKS_H */
