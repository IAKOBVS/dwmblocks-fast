/* SPDX-License-Identifier: ISC */
/* Coverage-only _Exit wrapper: production termination uses _Exit, which
 * skips gcov's atexit flush. Linked only into the coverage child binary. */

#include <stdlib.h>
#include <unistd.h>

extern void __gcov_dump(void);

_Noreturn void
_Exit(int status)
{
	__gcov_dump();
	_exit(status);
}
