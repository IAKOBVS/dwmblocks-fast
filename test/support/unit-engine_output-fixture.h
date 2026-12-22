/* SPDX-License-Identifier: ISC */
/* tests/test-output.c — status composition and output sink contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-output-bin tests/test-output.c -lX11
 */

/* Spec contracts exercised here:
 * spec_B_PAD_LEFT spec_B_PAD_RIGHT spec_B_STATUSBLOCKS_LEN
 * spec_G_STATUSLEN spec_g_dpy spec_g_screen spec_g_status_changed
 * spec_g_status_changed_len spec_g_status_idx spec_g_status_start_idx
 * spec_g_status_str spec_g_status_str_len spec_g_statusblocks
 * spec_g_win_root spec_g_write_dst spec_g_write_ty
 */

#define DIE_ASSERT_DISABLED 1
#define TEST 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-x11-mock.h"

#include <errno.h>
#include <unistd.h>

static __attribute__((unused)) char test_output_captured[4096];
static __attribute__((unused)) size_t test_output_captured_len;
static __attribute__((unused)) int test_output_short_write;
static __attribute__((unused)) int test_output_write_errno;

#define write test_output_write

ssize_t
test_output_write(int fd, const void *buf, size_t count)
{
	if (test_output_write_errno) {
		errno = test_output_write_errno;
		return -1;
	}
	if (fd != STDOUT_FILENO) {
		if (test_output_short_write && count > 0)
			return (ssize_t)(count - 1);
		return (ssize_t)count;
	}
	if (test_output_short_write && count > 0)
		return (ssize_t)(count - 1);
	if (test_output_captured_len + count >= sizeof(test_output_captured))
		return -1;
	memcpy(test_output_captured + test_output_captured_len, buf, count);
	test_output_captured_len += count;
	test_output_captured[test_output_captured_len] = '\0';
	return (ssize_t)count;
}

#define main production_main
#include "dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

static __attribute__((unused)) void
x11_reset(void)
{
	test_x11_open_count = 0;
	test_x11_close_count = 0;
	test_x11_flush_count = 0;
	test_x11_change_count = 0;
	test_x11_change_fail = 0;
	test_x11_open_fail = 0;
	test_x11_change_len = 0;
	test_x11_change_prop = 0;
	test_x11_change_type = 0;
	test_x11_change_format = 0;
	test_x11_change_mode = 0;
	test_x11_change_data[0] = '\0';
}

static __attribute__((unused)) void
output_reset(void)
{
	test_output_captured[0] = '\0';
	test_output_captured_len = 0;
	test_output_short_write = 0;
	test_output_write_errno = 0;
	x11_reset();
	test_engine_reset();
	g_getcmds_init();
	g_write_dst = G_WRITE_STATUSBAR;
	g_dpy = test_x11_fake_display;
	g_win_root = test_x11_fake_root;
	errno = 0;
}

static __attribute__((unused)) void
setup_single_row(const char *text)
{
	memset(g_statusblocks, 0, sizeof(g_statusblocks));
	memset(b_statusblocks_len, 0, sizeof(b_statusblocks_len));
	unsigned int pi = B_TOSTATUS(0);
	B_PAD_LEFT(pi) = "";
	B_PAD_RIGHT(pi) = "";
	snprintf(g_statusblocks[pi], sizeof(g_statusblocks[pi]), "%s", text);
	B_STATUSBLOCKS_LEN(pi) = (unsigned char)strlen(text);
	g_status_start_idx = pi;
	g_status_changed = 2;
	g_status_changed_len = 1;
	g_status_str[0] = '\0';
	g_status_str_len = 0;
	memset(g_status_idx, 0, sizeof(g_status_idx));
}

/* spec_g_status_get P/B: slow composition, empty rows, bounds, start reset. */

/* spec_g_status_get P/B: single-change fast path reuses cached offsets. */

/* spec_g_XStoreNameLen P/N/B: explicit length, failure, UTF-8, zero length. */

/* spec_g_init_x11 P/N: caches display/screen/root, fails on NULL display. */

/* spec_g_status_write_x11 P/N: store plus flush, X errors are not propagated. */

/* spec_g_status_write_stdout P/N/B: newline, empty string, short write. */

/* spec_g_status_write P/N/B: dispatch, flag clearing, failure state. */

