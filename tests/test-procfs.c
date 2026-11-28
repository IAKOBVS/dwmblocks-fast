/* SPDX-License-Identifier: ISC */
/* tests/test-procfs.c — procfs/value/fs helper contract tests.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-procfs-bin tests/test-procfs.c
 * The fs mocks are included before procfs.c, so no host /proc state is read.
 */

#include "test-support.h"
#include "test-fs-mocks.h"

#include <limits.h>
#include <stdlib.h>

#define main procfs_production_main
#include "../blocks/procfs.c"
#undef main

static char testdir[] = "/tmp/dwmblocks-procfs-XXXXXX";

static const char *
fixture(const char *name)
{
	static char path[512];
	snprintf(path, sizeof(path), "%s/%s", testdir, name);
	return path;
}

static void
write_fixture(const char *name, const char *content)
{
	const char *path = fixture(name);
	int fd = test_fs_real_open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	if (fd < 0) {
		perror("fixture open");
		exit(2);
	}
	size_t len = strlen(content);
	if (write(fd, content, len) != (ssize_t)len) {
		perror("fixture write");
		exit(2);
	}
	close(fd);
}

/* spec_b_proc_iter_init / spec_b_proc_iter_next (P/B) */
static void
test_iterator(void)
{
	printf("  [procfs 1] iter_init / iter_next parse and skip rules    ... ");
	const char *data =
		"MemTotal:       16315212 kB\n"
		"NoDelimiterLine\n"
		"  WithSpaces   :   ValueWithSpaces   \n"
		"\n"
		"EmptyKey: \n"
		" : EmptyValue\n"
		"TrailingNoNewline: last";
	struct b_proc_iter iter;
	b_proc_iter_init(&iter, data, strlen(data));
	TEST_CHECK_EQ(iter.pos, data, "iter starts at buffer");
	TEST_CHECK_EQ(iter.end, data + strlen(data), "iter ends at buffer end");

	const char *k, *v;
	unsigned int kl, vl;
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "first pair");
	TEST_CHECK(kl == 8 && !memcmp(k, "MemTotal", 8), "MemTotal key");
	TEST_CHECK(vl == 11 && !memcmp(v, "16315212 kB", 11), "MemTotal value");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "spaced pair");
	TEST_CHECK(kl == 10 && !memcmp(k, "WithSpaces", 10), "trimmed key");
	TEST_CHECK(vl == 15 && !memcmp(v, "ValueWithSpaces", 15), "trimmed value");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "empty value pair");
	TEST_CHECK_EQ(vl, 0, "empty value length");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "empty key pair");
	TEST_CHECK_EQ(kl, 0, "empty key length");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 1, "trailing no newline");
	TEST_CHECK(vl == 4 && !memcmp(v, "last", 4), "trailing value without newline");
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 0, "end of iteration");

	b_proc_iter_init(&iter, "", 0);
	TEST_CHECK_EQ(b_proc_iter_next(&iter, &k, &kl, &v, &vl, ':'), 0, "zero length yields no pair");
}

/* spec_value_get / spec_b_proc_value_get / spec_b_proc_value_getull */
static void
test_value_get(void)
{
	printf("  [procfs 2] value_get / getull key lookup and parse       ... ");
	const char *buf =
		"MemTotal:       16315212 kB\n"
		"MemFree:          821344 kB\n"
		"MemAvailable:    5671234 kB\n";
	const unsigned int len = strlen(buf);

	TEST_CHECK(value_get(buf, len, S_LITERAL("MemTotal"), ':') == buf,
	           "key at start");
	TEST_CHECK(value_get(buf, len, S_LITERAL("MemFree"), ':') != NULL,
	           "key in middle");
	TEST_CHECK(value_get(buf, len, S_LITERAL("MemAvailable"), ':') != NULL,
	           "late key found");
	TEST_CHECK(value_get(buf, len, S_LITERAL("Missing"), ':') == NULL,
	           "missing key returns NULL");
	TEST_CHECK(value_get("OnlyKey:\n", S_LEN("OnlyKey:\n"),
	                     S_LITERAL("OnlyKey"), ':') != NULL,
	           "delimiter at end of line");
	/* b_proc_value_get returns the delimiter/space run before the
	 * value; the first duplicate key wins. */
	const char *dup = "Key: 1\nKey: 2\n";
	char *got = b_proc_value_get(dup, strlen(dup), S_LITERAL("Key"), ':');
	TEST_CHECK(got != NULL && got[0] == ' ' && got[1] == '1',
	           "duplicate key lookup result");

	TEST_CHECK_EQ(b_proc_value_getull(buf, len, S_LITERAL("MemAvailable"),
	                                  ':', ' '), 5671234ULL, "late 64-bit value");
	TEST_CHECK_EQ(b_proc_value_getull(buf, len, S_LITERAL("MemTotal"),
	                                  ':', ' '), 16315212ULL, "leading spacing");
	TEST_CHECK_EQ(b_proc_value_getull("xx xx xx xx MemAvailable: 12345\n",
	                                  S_LEN("xx xx xx xx MemAvailable: 12345\n"),
	                                  S_LITERAL("MemAvailable"), ':', ' '),
	              12345ULL, "key after memchr jump");
	TEST_CHECK_EQ(b_proc_value_getull("a a a\n", S_LEN("a a a\n"),
	                                  S_LITERAL("Nope"), ' ', ' '),
	              (long long)-1, "missing key sentinel");
	TEST_CHECK_EQ(b_proc_value_getull("K: 18446744073709551615\n",
	                                  S_LEN("K: 18446744073709551615\n"),
	                                  S_LITERAL("K"), ':', ' '),
	              -1, "full-width value parsed (int view)");
}

/* spec_b_proc_read_filefd / spec_b_proc_read_file */
static void
test_file_reads(void)
{
	printf("  [procfs 3] read_filefd / read_file paths and short reads ... ");
	write_fixture("full.txt", "abcdef\n");
	write_fixture("empty.txt", "");

	int fd = test_fs_real_open(fixture("full.txt"), O_RDONLY, 0);
	TEST_CHECK(fd >= 0, "fixture fd");
	char buf[8];
	TEST_CHECK_EQ(b_proc_read_filefd(buf, sizeof(buf), fd), 7, "pread full file");
	TEST_CHECK_STR(buf, "abcdef\n", "pread NUL termination");
	close(fd);

	TEST_CHECK_EQ(b_proc_read_filefd(buf, sizeof(buf), -1), (unsigned int)-1,
	              "bad fd returns -1");
	TEST_CHECK_EQ(b_proc_read_filefd(buf, 0, 0), (unsigned int)-1,
	              "zero-size destination returns -1");

	TEST_CHECK_EQ(b_proc_read_file(buf, sizeof(buf), fixture("full.txt")), 7,
	              "read_file full");
	TEST_CHECK_STR(buf, "abcdef\n", "read_file content");
	TEST_CHECK_EQ(b_proc_read_file(buf, sizeof(buf), fixture("empty.txt")), 0,
	              "empty file reads zero bytes");
	TEST_CHECK_EQ(buf[0], '\0', "empty file NUL terminates");
	TEST_CHECK_EQ(b_proc_read_file(buf, 4, fixture("full.txt")), 3,
	              "truncate to dst_size-1");
	TEST_CHECK_STR(buf, "abc", "truncated content");
	TEST_CHECK_EQ(b_proc_read_file(buf, sizeof(buf), fixture("missing")),
	              (unsigned int)-1, "missing file returns -1");
}

/* spec_b_proc_pid_path (B) */
static void
test_pid_path(void)
{
	printf("  [procfs 4] pid_path zero/max pid and empty suffix        ... ");
	char buf[64];
	b_proc_pid_path(buf, 0, S_LITERAL("/comm"));
	TEST_CHECK_STR(buf, "/proc/0/comm", "pid 0 path");
	char expected[64];
	snprintf(expected, sizeof(expected), "/proc/%u/status", UINT_MAX);
	b_proc_pid_path(buf, UINT_MAX, S_LITERAL("/status"));
	TEST_CHECK_STR(buf, expected, "max pid path");
	b_proc_pid_path(buf, 42, "", 0);
	TEST_CHECK_STR(buf, "/proc/42", "empty suffix");
}

/* spec_b_proc_name_match / spec_b_proc_exist_at */
static void
test_name_match(void)
{
	printf("  [procfs 5] name_match / exist_at comm + status files     ... ");
	write_fixture("match.comm", "obs\n");
	write_fixture("other.comm", "chrome\n");
	write_fixture("status.txt", "Name:\tobs\nState:\tS\n");

#ifdef HAVE_PROCFS_PID_COMM
	TEST_CHECK_EQ(b_proc_name_match("obs\n", S_LEN("obs\n"), S_LITERAL("obs")), 1,
	              "exact comm match");
	TEST_CHECK_EQ(b_proc_name_match("obs-ffmpeg\n", S_LEN("obs-ffmpeg\n"),
	                                S_LITERAL("obs")), 0,
	              "prefix-only comm does not match");
	TEST_CHECK_EQ(b_proc_name_match("obs", S_LEN("obs"), S_LITERAL("obs")), 0,
	              "missing newline does not match");
#else
	TEST_CHECK_EQ(b_proc_name_match("Name:\tobs\n", S_LEN("Name:\tobs\n"),
	                                S_LITERAL("obs")), 1, "status name match");
	TEST_CHECK_EQ(b_proc_name_match("Name:\tother\n", S_LEN("Name:\tother\n"),
	                                S_LITERAL("obs")), 0, "status non-match");
#endif
	TEST_CHECK_EQ(b_proc_exist_at(S_LITERAL("obs"), fixture("match.comm")), 1,
	              "exist_at matching file");
	TEST_CHECK_EQ(b_proc_exist_at(S_LITERAL("obs"), fixture("other.comm")), 0,
	              "exist_at non-matching file");
	TEST_CHECK_EQ(b_proc_exist_at(S_LITERAL("obs"), fixture("missing")), 0,
	              "missing pid file is not found");

	test_fs_open_fail_errno = ENOMEM;
	TEST_CHECK_EQ(b_proc_exist_at(S_LITERAL("obs"), fixture("match.comm")), -1,
	              "ENOMEM open error propagates");
	test_fs_open_fail_errno = 0;
}

/* spec_b_proc_exist — fake /proc directory + remapped pid files */
static void
test_proc_exist(void)
{
	printf("  [procfs 6] exist scans numeric pids and skips junk       ... ");
	test_fs_dir_entries[0] = "17";
	test_fs_dir_entries[1] = "self";
	test_fs_dir_entries[2] = "23";
	test_fs_dir_entries[3] = NULL;

	write_fixture("pid17.comm", "obs\n");
	write_fixture("pid23.comm", "other\n");
	test_fs_open_from = "/proc/17/comm";
#ifndef HAVE_PROCFS_PID_COMM
	test_fs_open_from = "/proc/17/status";
#endif
	test_fs_open_to = fixture("pid17.comm");
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), 17, "matching pid found");

	test_fs_open_from = "/proc/23/comm";
#ifndef HAVE_PROCFS_PID_COMM
	test_fs_open_from = "/proc/23/status";
#endif
	test_fs_open_to = fixture("pid23.comm");
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), 0, "no match returns 0");

	test_fs_opendir_fail = 1;
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), (unsigned int)-1,
	              "opendir failure returns -1");
	test_fs_opendir_fail = 0;

	test_fs_readdir_fail_errno = EBADF;
	TEST_CHECK_EQ(b_proc_exist(S_LITERAL("obs")), (unsigned int)-1,
	              "readdir EBADF returns -1");
	test_fs_readdir_fail_errno = 0;
	test_fs_open_from = NULL;
	test_fs_open_to = NULL;
}

int
main(void)
{
	if (!mkdtemp(testdir)) {
		perror("mkdtemp");
		return 2;
	}
	printf("dwmblocks-fast procfs contract tests\n");
	printf("====================================\n\n");

	test_iterator();
	test_value_get();
	test_file_reads();
	test_pid_path();
	test_name_match();
	test_proc_exist();

	unlink(fixture("full.txt"));
	unlink(fixture("empty.txt"));
	unlink(fixture("match.comm"));
	unlink(fixture("other.comm"));
	unlink(fixture("status.txt"));
	unlink(fixture("pid17.comm"));
	unlink(fixture("pid23.comm"));
	rmdir(testdir);

	TEST_REPORT("procfs");
	return test_nfail ? 1 : 0;
}
