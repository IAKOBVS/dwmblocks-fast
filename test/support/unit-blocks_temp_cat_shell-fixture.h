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

#define DIE_ASSERT_DISABLED 1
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

static __attribute__((unused)) const char *test_tcs_file_text = "45000\n";
static __attribute__((unused)) const char *test_tcs_pipe_text = "shell output\nmore\n";
static __attribute__((unused)) int test_tcs_open_fail;
static __attribute__((unused)) int test_tcs_read_fail;
static __attribute__((unused)) int test_tcs_close_fail;
static __attribute__((unused)) int test_tcs_popen_fail;
static __attribute__((unused)) int test_tcs_fileno_fail;
static __attribute__((unused)) int test_tcs_pclose_fail;
static __attribute__((unused)) int test_tcs_silent_fail;
static __attribute__((unused)) int test_tcs_open_calls;
static __attribute__((unused)) int test_tcs_read_calls;
static __attribute__((unused)) int test_tcs_pclose_calls;
static __attribute__((unused)) char test_tcs_last_cmd[64];
static __attribute__((unused)) FILE test_tcs_fake_stream;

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
		if (!test_tcs_silent_fail)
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
		if (!test_tcs_silent_fail)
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
		if (!test_tcs_silent_fail)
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
		if (!test_tcs_silent_fail)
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
		if (!test_tcs_silent_fail)
			errno = EPIPE;
		return -1;
	}
	return 0;
}

#include "macros.h"

int
test_tcs_fileno(FILE *fp)
{
	(void)fp;
	if (test_tcs_fileno_fail) {
		if (!test_tcs_silent_fail)
			errno = EBADF;
		return -1;
	}
	return 99;
}

#undef io_fileno
#define io_fileno(stream) test_tcs_fileno(stream)

#include "blocks/temp.c"
#include "blocks/cat.c"
#include "blocks/shell.c"

static __attribute__((unused)) void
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
	test_tcs_silent_fail = 0;
	test_tcs_open_calls = 0;
	test_tcs_read_calls = 0;
	test_tcs_pclose_calls = 0;
	test_tcs_last_cmd[0] = '\0';
	errno = 0;
}

/* spec_b_write_temp P/N: formatting, placeholders, and fd cache path. */

/* spec_b_write_cat P/N/B: first line, zero capacity, truncation, failures. */

/* spec_b_write_shell P/N/B: command output and popen/fileno/read/pclose errors. */

