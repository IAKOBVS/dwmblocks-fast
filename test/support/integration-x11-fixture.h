/* SPDX-License-Identifier: ISC */
/* tests/test-integration-x11.c — X11 root-window WM_NAME integration.
 *
 * Starts a private Xvfb when available, runs the production binary against it,
 * and asserts that the root WM_NAME is published and updated.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-integration-x11-bin tests/test-integration-x11.c -lX11
 */

#define _GNU_SOURCE 1
#include "test-support.h"

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static __attribute__((unused)) void
sleep_ms(long ms)
{
	struct timespec ts = { .tv_sec = ms / 1000, .tv_nsec = (ms % 1000) * 1000000L };
	nanosleep(&ts, NULL);
}

static __attribute__((unused)) int
read_wm_name(Display *dpy, char *buf, size_t cap, size_t *len)
{
	Atom type = None;
	int format = 0;
	unsigned long nitems = 0;
	unsigned long after = 0;
	unsigned char *data = NULL;
	int rc = XGetWindowProperty(dpy, DefaultRootWindow(dpy), XA_WM_NAME, 0,
	                            (long)cap, False, XA_STRING, &type, &format,
	                            &nitems, &after, &data);
	if (rc != Success || format != 8 || nitems == 0 || data == NULL)
		return -1;
	size_t n = (size_t)nitems;
	if (n > cap - 1)
		n = cap - 1;
	memcpy(buf, data, n);
	buf[n] = '\0';
	*len = (size_t)nitems;
	XFree(data);
	return 0;
}


