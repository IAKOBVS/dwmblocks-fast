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

#define NDEBUG 1
#define _GNU_SOURCE 1
#include "test-support.h"
#include "test-x11-mock.h"

#include <unistd.h>

static char test_output_captured[4096];
static size_t test_output_captured_len;
static int test_output_short_write;

#define write test_output_write

ssize_t
test_output_write(int fd, const void *buf, size_t count)
{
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
#include "../dwmblocks-fast.c"
#undef main
#include "test-engine-stubs.h"

static void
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

static void
output_reset(void)
{
	test_output_captured[0] = '\0';
	test_output_captured_len = 0;
	test_output_short_write = 0;
	x11_reset();
	test_engine_reset();
	g_getcmds_init();
	g_write_dst = G_WRITE_STATUSBAR;
	errno = 0;
}

static void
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
static void
test_status_get_slow(void)
{
	printf("  [output 1] g_status_get slow path / empty rows / bounds      ... ");
	output_reset();
	for (unsigned int i = 0; i < LEN(g_blocks); ++i) {
		B_PAD_LEFT(i) = "";
		B_PAD_RIGHT(i) = "|";
		memset(g_statusblocks[i], 0, sizeof(g_statusblocks[i]));
		B_STATUSBLOCKS_LEN(i) = 0;
	}
	const char *values[] = { "A", "", "BB" };
	for (unsigned int i = 0; i < LEN(values); ++i) {
		snprintf(g_statusblocks[i], sizeof(g_statusblocks[i]), "%s", values[i]);
		B_STATUSBLOCKS_LEN(i) = (unsigned char)strlen(values[i]);
	}
	g_status_start_idx = 0;
	g_status_changed = 2;
	g_status_changed_len = 0;
	g_status_str[0] = '\0';
	char *end = g_status_get(g_status_str);
	TEST_CHECK_STR(g_status_str, "A|BB|", "slow path composes only non-empty rows");
	TEST_CHECK(end == g_status_str + strlen(g_status_str),
	           "end pointer is the composed string terminator");
	TEST_CHECK_EQ(g_status_start_idx, (unsigned int)-1, "start index reset after build");
	TEST_CHECK(strlen(g_status_str) < G_STATUSLEN, "composed text fits status buffer");
}

/* spec_g_status_get P/B: single-change fast path reuses cached offsets. */
static void
test_status_get_fast(void)
{
	printf("  [output 2] g_status_get fast path for one same-length row    ... ");
	output_reset();
	setup_single_row("AB");
	(void)g_status_get(g_status_str);
	g_status_str_len = strlen(g_status_str);
	const unsigned int cached = g_status_idx[B_TOSTATUS(0)];

	unsigned int pi = B_TOSTATUS(0);
	g_statusblocks[pi][0] = 'X';
	g_statusblocks[pi][1] = 'Y';
	g_status_start_idx = pi;
	g_status_changed = 1;
	g_status_changed_len = 0;
	char *end = g_status_get(g_status_str);
	TEST_CHECK_STR(g_status_str, "XY", "fast path replaced the single changed row");
	TEST_CHECK(end == g_status_str + 2, "fast path end pointer");
	TEST_CHECK_EQ(g_status_idx[pi], cached, "cached offset reused on fast path");
	TEST_CHECK_EQ(g_status_start_idx, (unsigned int)-1, "start index reset on fast path");
}

/* spec_g_XStoreNameLen P/N/B: explicit length, failure, UTF-8, zero length. */
static void
test_xstore_name_len(void)
{
	printf("  [output 3] g_XStoreNameLen length/failure/UTF-8 boundaries    ... ");
	x11_reset();
	TEST_CHECK_EQ(g_XStoreNameLen(test_x11_fake_display, test_x11_fake_root,
	                              "abcdef", 3), 1, "store succeeds");
	TEST_CHECK_EQ(test_x11_change_count, 1, "one XChangeProperty call");
	TEST_CHECK_EQ(test_x11_change_len, 3, "explicit byte length used");
	TEST_CHECK_STR(test_x11_change_data, "abc", "only len bytes written");
	TEST_CHECK_EQ(test_x11_change_prop, XA_WM_NAME, "WM_NAME property");
	TEST_CHECK_EQ(test_x11_change_type, XA_STRING, "XA_STRING type");
	TEST_CHECK_EQ(test_x11_change_format, 8, "8-bit format");
	TEST_CHECK_EQ(test_x11_change_mode, PropModeReplace, "replace mode");

	x11_reset();
	test_x11_change_fail = 1;
	TEST_CHECK_EQ(g_XStoreNameLen(test_x11_fake_display, test_x11_fake_root,
	                              "x", 1), 0, "X failure returned to caller");

	x11_reset();
	TEST_CHECK_EQ(g_XStoreNameLen(test_x11_fake_display, test_x11_fake_root,
	                              "ignored", 0), 1, "zero-length store succeeds");
	TEST_CHECK_EQ(test_x11_change_len, 0, "zero-length property written");

	x11_reset();
	const char *utf8 = "📅x";
	TEST_CHECK_EQ(g_XStoreNameLen(test_x11_fake_display, test_x11_fake_root,
	                              utf8, (int)strlen(utf8)), 1, "UTF-8 store succeeds");
	TEST_CHECK_STR(test_x11_change_data, utf8, "UTF-8 bytes preserved");
}

/* spec_g_init_x11 P/N: caches display/screen/root, fails on NULL display. */
static void
test_init_x11(void)
{
	printf("  [output 4] g_init_x11 caches display and handles failure     ... ");
	x11_reset();
	g_dpy = NULL;
	g_screen = 0;
	g_win_root = 0;
	TEST_CHECK_EQ(g_init_x11(), 0, "display opens");
	TEST_CHECK_EQ(test_x11_open_count, 1, "exactly one XOpenDisplay call");
	TEST_CHECK(g_dpy == test_x11_fake_display, "display pointer cached");
	TEST_CHECK_EQ(g_screen, test_x11_screen, "default screen cached");
	TEST_CHECK_EQ(g_win_root, test_x11_fake_root, "root window cached");

	x11_reset();
	test_x11_open_fail = 1;
	g_dpy = NULL;
	TEST_CHECK_EQ(g_init_x11(), -1, "failed XOpenDisplay returns -1 via DIE");
	TEST_CHECK(g_dpy == NULL, "no display cached on failure");
}

/* spec_g_status_write_x11 P/N: store plus flush, X errors are not propagated. */
static void
test_status_write_x11(void)
{
	printf("  [output 5] g_status_write_x11 stores and flushes             ... ");
	x11_reset();
	g_dpy = test_x11_fake_display;
	g_win_root = test_x11_fake_root;
	g_status_write_x11("status", 6);
	TEST_CHECK_EQ(test_x11_change_count, 1, "WM_NAME written once");
	TEST_CHECK_EQ(test_x11_flush_count, 1, "display flushed once");
	TEST_CHECK_STR(test_x11_change_data, "status", "status bytes written");

	x11_reset();
	test_x11_change_fail = 1;
	g_status_write_x11("", 0);
	TEST_CHECK_EQ(test_x11_change_len, 0, "empty status writes zero bytes");
	TEST_CHECK_EQ(test_x11_flush_count, 1, "flush still runs after store error");
}

/* spec_g_status_write_stdout P/N/B: newline, empty string, short write. */
static void
test_status_write_stdout(void)
{
	printf("  [output 6] g_status_write_stdout newline / empty / short     ... ");
	output_reset();
	char mutable_status[16] = "hi";
	TEST_CHECK_EQ(g_status_write_stdout(mutable_status, 2), 0, "full stdout write succeeds");
	TEST_CHECK_STR(test_output_captured, "hi\n", "exact newline-terminated bytes");
	TEST_CHECK_EQ(test_output_captured_len, 3, "three bytes written");

	output_reset();
	char ignored_status[16] = "anything";
	TEST_CHECK_EQ(g_status_write_stdout(ignored_status, 0), 0, "empty status succeeds");
	TEST_CHECK_STR(test_output_captured, "\n", "empty status writes only newline");

	output_reset();
	char fail_status[16] = "abc";
	test_output_short_write = 1;
	TEST_CHECK_EQ(g_status_write_stdout(fail_status, 3), -1, "short write returns -1 via DIE");
	TEST_CHECK_EQ(test_output_captured_len, 0, "short write records no bytes");
}

/* spec_g_status_write P/N/B: dispatch, flag clearing, failure state. */
static void
test_status_write(void)
{
	printf("  [output 7] g_status_write dispatch / flags / failure         ... ");
	output_reset();
	setup_single_row("OK");
	TEST_CHECK_EQ(g_status_write(g_status_str), 0, "X11 dispatch succeeds");
	TEST_CHECK_EQ(test_x11_change_count, 1, "X11 sink used");
	TEST_CHECK_EQ(test_x11_change_len, 2, "composed length published");
	TEST_CHECK_STR(test_x11_change_data, "OK", "composed text published");
	TEST_CHECK_EQ(g_status_str_len, 2, "published length cached");
	TEST_CHECK_EQ(g_status_changed, 0, "change count cleared");
	TEST_CHECK_EQ(g_status_changed_len, 0, "length-change count cleared");

	output_reset();
	g_write_dst = G_WRITE_STDOUT;
	setup_single_row("OUT");
	TEST_CHECK_EQ(g_status_write(g_status_str), 0, "stdout dispatch succeeds");
	TEST_CHECK_STR(test_output_captured, "OUT\n", "stdout sink used");
	TEST_CHECK_EQ(test_x11_change_count, 0, "X11 sink skipped on stdout");
	TEST_CHECK_EQ(g_status_changed, 0, "change count cleared on stdout");

	output_reset();
	g_write_dst = (g_write_ty)99;
	setup_single_row("???");
	TEST_CHECK_EQ(g_status_write(g_status_str), 0, "unknown destination is ignored");
	TEST_CHECK_EQ(test_output_captured_len, 0, "unknown sink writes nothing");
	TEST_CHECK_EQ(g_status_changed, 0, "flags cleared even for unknown sink");

	output_reset();
	g_write_dst = G_WRITE_STDOUT;
	setup_single_row("FAIL");
	test_output_short_write = 1;
	TEST_CHECK_EQ(g_status_write(g_status_str), -1, "sink failure propagates");
	TEST_CHECK(g_status_changed != 0, "change count preserved on failure");
	TEST_CHECK(g_status_changed_len != 0, "length-change count preserved on failure");
}

int
main(void)
{
	printf("dwmblocks-fast output tests\n");
	printf("===========================\n\n");

	test_status_get_slow();
	test_status_get_fast();
	test_xstore_name_len();
	test_init_x11();
	test_status_write_x11();
	test_status_write_stdout();
	test_status_write();

	TEST_REPORT("output");
	return test_nfail ? 1 : 0;
}
