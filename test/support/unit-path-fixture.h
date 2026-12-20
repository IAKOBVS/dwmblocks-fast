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

static __attribute__((unused)) const char *test_path_existing;
static __attribute__((unused)) const char *test_path_glob_result;
static __attribute__((unused)) int test_path_glob_ret;
static __attribute__((unused)) char test_path_glob_pattern[8192];
static __attribute__((unused)) int test_path_glob_count;
static __attribute__((unused)) int test_path_globfree_count;
static __attribute__((unused)) int test_path_regcomp_fail;
static __attribute__((unused)) int test_path_malloc_fail;
static int (*const test_path_real_regcomp)(regex_t *, const char *, int) = regcomp;
static void *(*const test_path_real_malloc)(size_t) = malloc;

#define access test_path_access
#define glob test_path_glob
#define globfree test_path_globfree
#define regcomp test_path_regcomp
#define malloc test_path_malloc

int
test_path_regcomp(regex_t *regex, const char *pattern, int flags)
{
	if (test_path_regcomp_fail) {
		errno = ENOMEM;
		return -1;
	}
	return test_path_real_regcomp(regex, pattern, flags);
}

void *
test_path_malloc(size_t size)
{
	if (test_path_malloc_fail)
		return NULL;
	return test_path_real_malloc(size);
}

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

#include "path.h"

static __attribute__((unused)) void
reset(void)
{
	test_path_existing = NULL;
	test_path_glob_result = NULL;
	test_path_glob_ret = 0;
	test_path_glob_pattern[0] = '\0';
	test_path_glob_count = 0;
	test_path_globfree_count = 0;
	test_path_regcomp_fail = 0;
	test_path_malloc_fail = 0;
	errno = 0;
}

/* spec_path_sysfs_resolve P: file already exists. */

/* spec_path_sysfs_resolve P/N/B: stale hwmon path glob rewrite. */

/* spec_path_sysfs_resolve N: no match and glob error. */

/* spec_path_sysfs_resolve B: long leaf name stays inside the buffer. */

