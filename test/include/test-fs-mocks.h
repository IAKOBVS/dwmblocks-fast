/* SPDX-License-Identifier: ISC */
/* Filesystem seams for standalone block tests.
 *
 * Include this header BEFORE the production .c under test.  It redirects
 * open/opendir/readdir/closedir/statvfs/fstatvfs to deterministic fakes so
 * tests never depend on the host's /proc, /sys, or mount table.
 */

#ifndef TEST_FS_MOCKS_H
#define TEST_FS_MOCKS_H 1

#define _GNU_SOURCE 1

#if defined(__GNUC__)
#define TEST_FS_UNUSED __attribute__((__unused__))
#else
#define TEST_FS_UNUSED
#endif

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <unistd.h>

static const char *test_fs_open_from;
static const char *test_fs_open_to;
static int test_fs_open_fail_errno;
static int test_fs_open_count;

static const char *test_fs_dir_entries[16];
static int test_fs_dir_index;
static int test_fs_opendir_fail;
static int test_fs_readdir_fail_errno;
static int test_fs_opendir_count;
static int test_fs_closedir_count;
static int test_fs_closedir_fail;
static int test_fs_close_fail;
static int test_fs_silent_fail;

static struct statvfs test_fs_statvfs_data;
static int test_fs_statvfs_fail;
static int test_fs_statvfs_calls;

static int (*const test_fs_real_close)(int) = close;

#define open test_fs_open
#define opendir test_fs_opendir
#define readdir test_fs_readdir
#define closedir test_fs_closedir
#define close test_fs_close
#define statvfs(path, buf) test_fs_statvfs((path), (buf))
#define fstatvfs(fd, buf) test_fs_fstatvfs((fd), (buf))

int
test_fs_close(int fd)
{
	if (test_fs_close_fail) {
		if (!test_fs_silent_fail)
			errno = EIO;
		return -1;
	}
	return test_fs_real_close(fd);
}

int
test_fs_open(const char *path, int flags, ...)
{
	va_list ap;
	va_start(ap, flags);
	const mode_t mode = (mode_t)va_arg(ap, int);
	va_end(ap);
	++test_fs_open_count;
	if (test_fs_open_fail_errno) {
		if (!test_fs_silent_fail)
			errno = test_fs_open_fail_errno;
		return -1;
	}
	if (test_fs_open_from && !strcmp(path, test_fs_open_from))
		path = test_fs_open_to;
	return (int)syscall(SYS_openat, AT_FDCWD, path, flags, mode);
}

static char test_fs_fake_dir;

DIR *
test_fs_opendir(const char *path)
{
	(void)path;
	++test_fs_opendir_count;
	if (test_fs_opendir_fail) {
		if (!test_fs_silent_fail)
			errno = EACCES;
		return NULL;
	}
	test_fs_dir_index = 0;
	return (DIR *)&test_fs_fake_dir;
}

struct dirent *
test_fs_readdir(DIR *dir)
{
	static struct dirent ent;
	(void)dir;
	if (test_fs_readdir_fail_errno) {
		if (!test_fs_silent_fail)
			errno = test_fs_readdir_fail_errno;
		return NULL;
	}
	const char *name = test_fs_dir_entries[test_fs_dir_index];
	if (name == NULL)
		return NULL;
	memset(&ent, 0, sizeof(ent));
	strncpy(ent.d_name, name, sizeof(ent.d_name) - 1);
	++test_fs_dir_index;
	return &ent;
}

int
test_fs_closedir(DIR *dir)
{
	(void)dir;
	++test_fs_closedir_count;
	if (test_fs_closedir_fail) {
		if (!test_fs_silent_fail)
			errno = EIO;
		return -1;
	}
	return 0;
}

int
test_fs_statvfs(const char *path, struct statvfs *buf)
{
	(void)path;
	++test_fs_statvfs_calls;
	if (test_fs_statvfs_fail) {
		if (!test_fs_silent_fail)
			errno = EIO;
		return -1;
	}
	*buf = test_fs_statvfs_data;
	return 0;
}

int
test_fs_fstatvfs(int fd, struct statvfs *buf)
{
	(void)fd;
	++test_fs_statvfs_calls;
	if (test_fs_statvfs_fail) {
		if (!test_fs_silent_fail)
			errno = EIO;
		return -1;
	}
	*buf = test_fs_statvfs_data;
	return 0;
}

/* Call after including the production source when real open() is needed. */
static int TEST_FS_UNUSED
test_fs_real_open(const char *path, int flags, mode_t mode)
{
	return (int)syscall(SYS_openat, AT_FDCWD, path, flags, mode);
}

#endif /* TEST_FS_MOCKS_H */
