/* SPDX-License-Identifier: ISC */
/* tests/test-path.c — path_sysfs_resolve glob/regex/access contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-path-bin tests/test-path.c
 */

#define _GNU_SOURCE 1
#include "test-support.h"

#include <errno.h>
#include <glob.h>
#include <regex.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *test_path_existing;
static const char *test_path_glob_result;
static int test_path_glob_ret;
static char test_path_glob_pattern[8192];
static int test_path_glob_count;
static int test_path_globfree_count;

#define access test_path_access
#define glob test_path_glob
#define globfree test_path_globfree

int
test_path_access(const char *path, int mode)
{
	(void)mode;
	if (test_path_existing && !strcmp(path, test_path_existing))
		return 0;
	errno = ENOENT;
	return -1;
}

int
test_path_glob(const char *pattern, int flags,
               int (*errfunc)(const char *, int), glob_t *pglob)
{
	static char *paths[2];
	(void)flags;
	(void)errfunc;
	++test_path_glob_count;
	snprintf(test_path_glob_pattern, sizeof(test_path_glob_pattern), "%s", pattern);
	if (test_path_glob_ret == GLOB_NOMATCH || test_path_glob_ret != 0)
		return test_path_glob_ret;
	paths[0] = (char *)test_path_glob_result;
	paths[1] = NULL;
	pglob->gl_pathv = paths;
	pglob->gl_pathc = 1;
	return 0;
}

void
test_path_globfree(glob_t *pglob)
{
	(void)pglob;
	++test_path_globfree_count;
}

#include "../path.h"

static void
reset(void)
{
	test_path_existing = NULL;
	test_path_glob_result = NULL;
	test_path_glob_ret = 0;
	test_path_glob_pattern[0] = '\0';
	test_path_glob_count = 0;
	test_path_globfree_count = 0;
	errno = 0;
}

/* spec_path_sysfs_resolve P: file already exists. */
static void
test_existing(void)
{
	printf("  [path 1] existing file returns the original pointer      ... ");
	reset();
	test_path_existing = "/sys/devices/platform/coretemp.0/hwmon/hwmon2/temp1_input";
	char *got = path_sysfs_resolve(test_path_existing);
	TEST_CHECK(got == test_path_existing, "existing path is returned unchanged");
	TEST_CHECK_EQ(test_path_glob_count, 0, "glob not called for existing path");
}

/* spec_path_sysfs_resolve P/N/B: stale hwmon path glob rewrite. */
static void
test_resolve(void)
{
	printf("  [path 2] stale hwmon path resolves to malloc'd path      ... ");
	reset();
	const char *stale = "/sys/devices/platform/coretemp.0/hwmon/hwmon2/temp1_input";
	const char *resolved = "/sys/devices/platform/coretemp.0/hwmon/hwmon7/temp1_input";
	test_path_glob_result = resolved;
	char *got = path_sysfs_resolve(stale);
	TEST_CHECK_STR(got, resolved, "resolved path content");
	TEST_CHECK(got != stale, "resolved path is a new allocation");
	TEST_CHECK_STR(test_path_glob_pattern,
	               "/sys/devices/platform/coretemp.0/hwmon/hwmon[0-9]*/temp1_input",
	               "glob pattern replaces the hwmon number");
	TEST_CHECK_EQ(test_path_globfree_count, 1, "glob storage freed on match");
	free(got);
}

/* spec_path_sysfs_resolve N: no match and glob error. */
static void
test_failures(void)
{
	printf("  [path 3] no match / glob error / non-sys path            ... ");
	reset();
	test_path_glob_ret = GLOB_NOMATCH;
	TEST_CHECK(path_sysfs_resolve("/sys/devices/platform/foo.0/hwmon/hwmon2/temp1_input") == NULL,
	           "GLOB_NOMATCH returns NULL");
	TEST_CHECK_EQ(test_path_globfree_count, 1, "glob storage freed on no match");

	reset();
	test_path_glob_ret = GLOB_NOSPACE;
	TEST_CHECK(path_sysfs_resolve("/sys/devices/platform/foo.0/hwmon/hwmon2/temp1_input") == NULL,
	           "glob error returns NULL");
	TEST_CHECK_EQ(test_path_globfree_count, 0, "glob storage not freed on glob error");

	reset();
	TEST_CHECK(path_sysfs_resolve("/tmp/not-a-sysfs-file") == NULL,
	           "non-sys path does not match the rewrite pattern");
	TEST_CHECK_EQ(test_path_glob_count, 0, "non-sys path skips glob");
	TEST_CHECK(path_sysfs_resolve("/sys/devices") == NULL,
	           "malformed sysfs path does not match");
}

/* spec_path_sysfs_resolve B: long leaf name stays inside the buffer. */
static void
test_long_leaf(void)
{
	printf("  [path 4] long leaf name is preserved in glob pattern     ... ");
	reset();
	char long_leaf[192];
	memset(long_leaf, 'a', sizeof(long_leaf) - 1);
	long_leaf[sizeof(long_leaf) - 1] = '\0';
	char stale[512];
	snprintf(stale, sizeof(stale), "/sys/devices/platform/foo.0/hwmon/hwmon2/%s", long_leaf);
	char expected[768];
	snprintf(expected, sizeof(expected), "/sys/devices/platform/foo.0/hwmon/hwmon[0-9]*/%s", long_leaf);
	test_path_glob_result = "/sys/devices/platform/foo.0/hwmon/hwmon9/longleaf";
	char *got = path_sysfs_resolve(stale);
	TEST_CHECK_STR(test_path_glob_pattern, expected, "long pattern is intact");
	TEST_CHECK_STR(got, "/sys/devices/platform/foo.0/hwmon/hwmon9/longleaf",
	               "resolved long path");
	free(got);
}

int
main(void)
{
	printf("dwmblocks-fast path resolver tests\n");
	printf("==================================\n\n");

	test_existing();
	test_resolve();
	test_failures();
	test_long_leaf();

	TEST_REPORT("path");
	return test_nfail ? 1 : 0;
}
