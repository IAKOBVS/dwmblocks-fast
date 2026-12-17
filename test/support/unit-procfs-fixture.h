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
#include "blocks/procfs.c"
#undef main

static __attribute__((unused)) char testdir[] = "/tmp/dwmblocks-procfs-XXXXXX";

static __attribute__((unused)) const char *
fixture(const char *name)
{
	static char path[512];
	snprintf(path, sizeof(path), "%s/%s", testdir, name);
	return path;
}

static __attribute__((unused)) void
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

/* spec_value_get / spec_b_proc_value_get / spec_b_proc_value_getull */

/* spec_b_proc_read_filefd / spec_b_proc_read_file */

/* spec_b_proc_pid_path (B) */

/* spec_b_proc_name_match / spec_b_proc_exist_at */

/* spec_b_proc_exist — fake /proc directory + remapped pid files */

