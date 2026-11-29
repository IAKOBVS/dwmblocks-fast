/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-temp-cat-shell.c — temp/cat/shell block contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-temp-cat-shell-bin tests/test-blocks-temp-cat-shell.c
 */

/* Spec contracts exercised here:
 * spec_B_TEMP_PLACEHOLDER spec_b_temp_format spec_b_write_temp_placeholder
 * spec_b_write_temp_internal spec_b_write_tempfd spec_b_write_tempfd_internal
 * spec_io_fileno
 */

#define NDEBUG 1
#define _GNU_SOURCE 1
#include "test-support.h"

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define open test_tcs_open
#define read test_tcs_read
#define pread test_tcs_pread
#define close test_tcs_close
#define popen test_tcs_popen
#define pclose test_tcs_pclose

static const char *test_tcs_file_text = "45000\n";
static const char *test_tcs_pipe_text = "shell output\nmore\n";
static int test_tcs_open_fail;
static int test_tcs_read_fail;
static int test_tcs_close_fail;
static int test_tcs_popen_fail;
static int test_tcs_fileno_fail;
static int test_tcs_pclose_fail;
static int test_tcs_open_calls;
static int test_tcs_read_calls;
static int test_tcs_pclose_calls;
static char test_tcs_last_cmd[64];
static FILE test_tcs_fake_stream;

int
test_tcs_open(const char *path, int flags, ...)
{
	va_list ap;
	va_start(ap, flags);
	va_end(ap);
	(void)path;
	(void)flags;
	++test_tcs_open_calls;
	if (test_tcs_open_fail) {
		errno = EACCES;
		return -1;
	}
	return 20;
}

ssize_t
test_tcs_read(int fd, void *buf, size_t n)
{
	++test_tcs_read_calls;
	if (test_tcs_read_fail) {
		errno = EIO;
		return -1;
	}
	const char *text = (fd == 99) ? test_tcs_pipe_text : test_tcs_file_text;
	size_t len = strlen(text);
	if (len > n)
		len = n;
	memcpy(buf, text, len);
	return (ssize_t)len;
}

ssize_t
test_tcs_pread(int fd, void *buf, size_t n, off_t off)
{
	(void)off;
	return test_tcs_read(fd, buf, n);
}

int
test_tcs_close(int fd)
{
	(void)fd;
	if (test_tcs_close_fail) {
		errno = EPIPE;
		return -1;
	}
	return 0;
}

FILE *
test_tcs_popen(const char *cmd, const char *mode)
{
	(void)mode;
	memset(test_tcs_last_cmd, 0, sizeof(test_tcs_last_cmd));
	snprintf(test_tcs_last_cmd, sizeof(test_tcs_last_cmd), "%s", cmd);
	if (test_tcs_popen_fail) {
		errno = ENOENT;
		return NULL;
	}
	return &test_tcs_fake_stream;
}

int
test_tcs_pclose(FILE *fp)
{
	(void)fp;
	++test_tcs_pclose_calls;
	if (test_tcs_pclose_fail) {
		errno = EPIPE;
		return -1;
	}
	return 0;
}

#include "../macros.h"

int
test_tcs_fileno(FILE *fp)
{
	(void)fp;
	if (test_tcs_fileno_fail) {
		errno = EBADF;
		return -1;
	}
	return 99;
}

#undef io_fileno
#define io_fileno(stream) test_tcs_fileno(stream)

#include "../blocks/temp.c"
#include "../blocks/cat.c"
#include "../blocks/shell.c"

static void
tcs_reset(void)
{
	test_tcs_file_text = "45000\n";
	test_tcs_pipe_text = "shell output\nmore\n";
	test_tcs_open_fail = 0;
	test_tcs_read_fail = 0;
	test_tcs_close_fail = 0;
	test_tcs_popen_fail = 0;
	test_tcs_fileno_fail = 0;
	test_tcs_pclose_fail = 0;
	test_tcs_open_calls = 0;
	test_tcs_read_calls = 0;
	test_tcs_pclose_calls = 0;
	test_tcs_last_cmd[0] = '\0';
	errno = 0;
}

/* spec_b_write_temp P/N: formatting, placeholders, and fd cache path. */
static void
test_b_write_temp(void)
{
	printf("  [tcs 1] b_write_temp format / placeholder / failures         ... ");
	char dst[16];
	unsigned short interval = 4;

	tcs_reset();
	char *end = b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "45", "millidegrees formatted");
	TEST_CHECK(end == dst + 2, "temp end pointer");

	tcs_reset();
	test_tcs_open_fail = 1;
	(void)b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "?", "open failure placeholder");

	tcs_reset();
	test_tcs_read_fail = 1;
	(void)b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "?", "read failure placeholder");

	tcs_reset();
	test_tcs_close_fail = 1;
	(void)b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "?", "close failure placeholder");

	tcs_reset();
	test_tcs_file_text = "1\n";
	(void)b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "?", "short read placeholder");

	tcs_reset();
	test_tcs_file_text = "000\n";
	end = b_write_temp(dst, sizeof(dst), "/sys/temp", &interval);
	TEST_CHECK_STR(dst, "", "zero millidegrees yields empty digits");
	TEST_CHECK(end == dst, "zero end pointer");

	tcs_reset();
	memset(dst, 0, sizeof(dst));
	end = b_write_tempfd(dst, sizeof(dst), 20, &interval);
	TEST_CHECK_STR(dst, "45", "cached fd formatted");
	TEST_CHECK(end == dst + 2, "fd end pointer");
}

/* spec_b_write_cat P/N/B: first line, zero capacity, truncation, failures. */
static void
test_b_write_cat(void)
{
	printf("  [tcs 2] b_write_cat line / zero / truncate / failures        ... ");
	char dst[32];
	unsigned short interval = 6;

	tcs_reset();
	test_tcs_file_text = "hello world\nsecond line\n";
	char *end = b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval);
	TEST_CHECK_STR(dst, "hello world", "first line copied");
	TEST_CHECK(end == dst + 11, "newline replaced by NUL");
	TEST_CHECK_EQ(interval, 6, "interval untouched");

	tcs_reset();
	test_tcs_file_text = "abc";
	(void)b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval);
	TEST_CHECK_STR(dst, "abc", "unterminated file copied");

	tcs_reset();
	int opens = test_tcs_open_calls;
	TEST_CHECK(b_write_cat(dst, 0, "/tmp/cat", &interval) == dst, "zero capacity returns dst");
	TEST_CHECK_EQ(test_tcs_open_calls, opens, "zero capacity opens nothing");

	tcs_reset();
	test_tcs_file_text = "abcdef\n";
	(void)b_write_cat(dst, 4, "/tmp/cat", &interval);
	TEST_CHECK_STR(dst, "abc", "read truncated to capacity minus one");

	tcs_reset();
	test_tcs_open_fail = 1;
	TEST_CHECK(b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval) == NULL,
	           "open failure returns NULL via DIE");

	tcs_reset();
	test_tcs_read_fail = 1;
	TEST_CHECK(b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval) == NULL,
	           "read failure returns NULL via DIE");

	tcs_reset();
	test_tcs_close_fail = 1;
	TEST_CHECK(b_write_cat(dst, sizeof(dst), "/tmp/cat", &interval) == NULL,
	           "close failure returns NULL via DIE");
}

/* spec_b_write_shell P/N/B: command output and popen/fileno/read/pclose errors. */
static void
test_b_write_shell(void)
{
	printf("  [tcs 3] b_write_shell output / failures                      ... ");
	char dst[32];
	unsigned short interval = 9;

	tcs_reset();
	char *end = b_write_shell(dst, sizeof(dst), "echo hi", &interval);
	TEST_CHECK_STR(dst, "shell output", "first output line copied");
	TEST_CHECK(end == dst + 12, "newline replaced by NUL");
	TEST_CHECK_STR(test_tcs_last_cmd, "echo hi", "command forwarded");
	TEST_CHECK_EQ(test_tcs_pclose_calls, 1, "pipe closed once");
	TEST_CHECK_EQ(interval, 9, "interval untouched");

	tcs_reset();
	test_tcs_pipe_text = "abc";
	(void)b_write_shell(dst, sizeof(dst), "printf abc", &interval);
	TEST_CHECK_STR(dst, "abc", "unterminated output copied");

	tcs_reset();
	test_tcs_popen_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) == NULL,
	           "popen failure returns NULL via DIE");

	tcs_reset();
	test_tcs_fileno_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) == NULL,
	           "fileno failure returns NULL via DIE");
	TEST_CHECK_EQ(test_tcs_pclose_calls, 1, "fileno failure closes pipe");

	tcs_reset();
	test_tcs_pclose_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) == NULL,
	           "pclose failure returns NULL via DIE");

	tcs_reset();
	test_tcs_read_fail = 1;
	TEST_CHECK(b_write_shell(dst, sizeof(dst), "false", &interval) == NULL,
	           "read failure returns NULL via DIE");
}

int
main(void)
{
	printf("dwmblocks-fast temp/cat/shell block tests\n");
	printf("=========================================\n\n");

	test_b_write_temp();
	test_b_write_cat();
	test_b_write_shell();

	TEST_REPORT("blocks-temp-cat-shell");
	return test_nfail ? 1 : 0;
}
