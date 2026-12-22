/* SPDX-License-Identifier: ISC */
/* tests/test-integration-stdout.c — end-to-end stdout status-line contract.
 *
 * DIE_ASSERT_DISABLED makes DIE's assert a no-op; TEST makes the mainloop run one pass.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-integration-stdout-bin tests/test-integration-stdout.c -lX11
 */

#define DIE_ASSERT_DISABLED 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-clock-mocks.h"
#include "test-x11-mock.h"

#include <signal.h>
#include <stdlib.h>
#include <unistd.h>

static __attribute__((unused)) int test_stdout_sigaction_calls;
static __attribute__((unused)) int test_stdout_sigpipe_ignored;
static int (*const test_stdout_real_sigaction)(int, const struct sigaction *, struct sigaction *) = sigaction;

#define sigaction(sig, act, old) test_stdout_sigaction((sig), (act), (old))

int
test_stdout_sigaction(int sig, const struct sigaction *act, struct sigaction *old)
{
	++test_stdout_sigaction_calls;
	if (sig == SIGPIPE && act && act->sa_handler == SIG_IGN) {
		test_stdout_sigpipe_ignored = 1;
		return test_stdout_real_sigaction(sig, act, old);
	}
	return 0;
}

#define main production_main
#include "dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

/* spec_main stdout integration: one -p run emits one complete status line. */

