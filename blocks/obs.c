/* SPDX-License-Identifier: ISC */
/* Copyright 2025-2026 James Tirta Halim <tirtajames45 at gmail dot com>
 * This file is part of dwmblocks-fast.
 *
 * Permission to use, copy, modify, and/or distribute this software
 * for any purpose with or without fee is hereby granted, provided that
 * the above copyright notice and this permission notice appear in all
 * copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL
 * WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE
 * AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR
 * CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM
 * LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT,
 * NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE. */

#include "../config.h"
#include "../blocks/procfs.h"
#include "../macros.h"
#include "../utils.h"

/**
 * @anchor spec_b_obs_recording_pid
 * @brief Cached PID for `obs-ffmpeg-mux`; zero means unknown/not running.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written/read by b_write_obs via b_write_obs_recording.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Stale PIDs are revalidated by b_proc_exist_at; order with b_obs_open_pid matters (g_blocks).
 */

unsigned int b_obs_recording_pid;
/**
 * @anchor spec_b_obs_open_pid
 * @brief Cached PID for `obs`; zero means unknown/not running.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written/read by b_write_obs via b_write_obs_on.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note b_write_obs_recording consults this cache through b_write_obs, so b_write_obs_on must run first.
 */

unsigned int b_obs_open_pid;

/**
 * @anchor spec_b_write_obs
 * @brief Render an OBS state icon using a cached PID and `/proc` validation.
 *
 * @pre `pid_cache` points to b_obs_recording_pid or b_obs_open_pid; `proc_name` non-NULL; `dst` writable;
 *       b_write_obs_on must precede b_write_obs_recording in g_blocks.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out retry countdown.
 * @param proc_name Process name to search for.
 * @param proc_name_len Length of `proc_name`.
 * @param pid_cache Cached PID to read/update.
 * @param proc_interval Retry interval when the process is running.
 * @param proc_icon_on Icon for running state.
 * @param proc_icon_off Icon for absent state.
 * @return End pointer after the icon, `dst` when offline, or NULL on b_proc_exist failure.
 * @post PID cache and interval updated; icon written.
 *
 * @par Side Effects:
 *   Scans `/proc`, reads PID files, mutates caches and interval.
 * @par Threading and Reentrancy:
 *   Main-loop only; caches are globals.
 * @note When recording is absent but OBS is open, the retry interval is
 *       `proc_interval`; otherwise it becomes 65535 until a signal arrives.
 */

char *
b_write_obs(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval, const char *proc_name, unsigned int proc_name_len, unsigned int *pid_cache, unsigned int proc_interval, const char *proc_icon_on, const char *proc_icon_off)
{
	/* Need to search /proc/[pid] for proc. */
	if (*pid_cache == 0) {
		/* Cache the pid to avoid searching for next calls. */
		*pid_cache = b_proc_exist(proc_name, proc_name_len);
			if (unlikely(*pid_cache == (unsigned int)-1))
				return u_stpcpy_len(dst, S_LITERAL("?"));
		if (*pid_cache == 0) {
			/* OBS is not recording, but still on. Keep checking. */
			if (pid_cache == &b_obs_recording_pid && b_obs_open_pid)
				*interval = proc_interval;
			/* OBS is closed. Stop checking. */
			else
				*interval = (unsigned short)-1;
			dst = u_stpcpy(dst, proc_icon_off);
			return dst;
		}
	} else {
		/* Construct path: /proc/[pid]/(status|comm). */
#ifdef HAVE_PROCFS_PID_COMM
		char fname[S_LEN("/proc/") + sizeof(unsigned int) * 3 + S_LEN("/comm") + 1];
		b_proc_pid_path(fname, *pid_cache, S_LITERAL("/comm"));
#else
		char fname[S_LEN("/proc/") + sizeof(unsigned int) * 3 + S_LEN("/status") + 1];
		b_proc_pid_path(fname, *pid_cache, S_LITERAL("/status"));
#endif
		int ret = b_proc_exist_at(proc_name, proc_name_len, fname);
		if (ret == 0) {
			*pid_cache = 0;
			*interval = (unsigned short)-1;
			dst = u_stpcpy(dst, proc_icon_off);
			return dst;
		} else if (unlikely(ret == -1)) {
			DIE(return u_stpcpy_len(dst, S_LITERAL("?")));
		}
	}
	dst = u_stpcpy(dst, proc_icon_on);
	*interval = proc_interval;
	(void)unused;
	(void)dst_size;
	return dst;
}

/**
 * @anchor spec_b_write_obs_on
 * @brief Render the OBS-open icon via b_write_obs using b_obs_open_pid.
 *
 * @pre As b_write_obs; must be ordered before b_write_obs_recording in g_blocks.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out retry countdown.
 * @return b_write_obs's result.
 * @post OBS-open icon rendered.
 *
 * @par Side Effects:
 *   Those of b_write_obs.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Uses `"obs"`, `INTERVAL_OBS_ON`, and ICON_OBS_ON/OFF.
 */

char *
b_write_obs_on(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	return b_write_obs(dst, dst_size, unused, interval, S_LITERAL("obs"), &b_obs_open_pid, INTERVAL_OBS_ON, ICON_OBS_ON, ICON_OBS_OFF);
}

/**
 * @anchor spec_b_write_obs_recording
 * @brief Render the OBS-recording icon via b_write_obs using b_obs_recording_pid.
 *
 * @pre b_write_obs_on must have run first (g_blocks order constraint).
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out retry countdown.
 * @return b_write_obs's result.
 * @post Recording icon rendered.
 *
 * @par Side Effects:
 *   Those of b_write_obs.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Uses `"obs-ffmpeg-mux"`, `INTERVAL_OBS_RECORDING`, and recording icons;
 *       without b_write_obs_on first, absent recording sets interval 65535.
 */

char *
b_write_obs_recording(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	return b_write_obs(dst, dst_size, unused, interval, S_LITERAL("obs-ffmpeg-mux"), &b_obs_recording_pid, INTERVAL_OBS_RECORDING, ICON_OBS_RECORDING_ON, ICON_OBS_RECORDING_OFF);
}
