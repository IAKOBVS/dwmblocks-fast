/* SPDX-License-Identifier: ISC */
/* Xlib seam for output/main tests.  Include before dwmblocks-fast.c so
 * its X calls bind to the recorders below; no real display is opened. */

#ifndef TEST_X11_MOCK_H
#define TEST_X11_MOCK_H 1

#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <string.h>

static Display *test_x11_fake_display = (Display *)0x1234;
static Window test_x11_fake_root = (Window)0x5678;
static int test_x11_screen = 3;
static int test_x11_open_count;
static int test_x11_open_fail;
static int test_x11_close_count;
static int test_x11_flush_count;
static int test_x11_change_count;
static int test_x11_change_fail;
static int test_x11_change_len;
static Atom test_x11_change_prop;
static Atom test_x11_change_type;
static int test_x11_change_format;
static int test_x11_change_mode;
static char test_x11_change_data[512];

static Display *
test_x11_open_display(const char *name)
{
	(void)name;
	++test_x11_open_count;
	return test_x11_open_fail ? NULL : test_x11_fake_display;
}

static int
test_x11_close_display(Display *dpy)
{
	(void)dpy;
	++test_x11_close_count;
	return 0;
}

static int
test_x11_flush(Display *dpy)
{
	(void)dpy;
	++test_x11_flush_count;
	return 1;
}

static int
test_x11_change_property(Display *dpy, Window w, Atom property, Atom type,
                         int format, int mode, const unsigned char *data,
                         int nelements)
{
	(void)dpy;
	(void)w;
	++test_x11_change_count;
	test_x11_change_prop = property;
	test_x11_change_type = type;
	test_x11_change_format = format;
	test_x11_change_mode = mode;
	test_x11_change_len = nelements;
	size_t n = (size_t)nelements;
	if (n > sizeof(test_x11_change_data) - 1)
		n = sizeof(test_x11_change_data) - 1;
	memcpy(test_x11_change_data, data, n);
	test_x11_change_data[n] = '\0';
	return test_x11_change_fail ? 0 : 1;
}

static Window
test_x11_root_window(Display *dpy, int screen)
{
	(void)dpy;
	(void)screen;
	return test_x11_fake_root;
}

static int
test_x11_default_screen(Display *dpy)
{
	(void)dpy;
	return test_x11_screen;
}

#define XOpenDisplay test_x11_open_display
#define XCloseDisplay test_x11_close_display
#define XFlush test_x11_flush
#define XChangeProperty test_x11_change_property
#undef DefaultScreen
#define DefaultScreen(dpy) test_x11_default_screen(dpy)
#undef RootWindow
#define RootWindow(dpy, screen) test_x11_root_window((dpy), (screen))

#endif /* TEST_X11_MOCK_H */
