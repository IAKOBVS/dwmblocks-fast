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

#ifndef BLOCKS_H
#	define BLOCKS_H 1

#	include "config.h"

#	include "blocks/webcam.h"
#	include "blocks/time.h"
#	include "blocks/shell.h"
#	include "blocks/obs.h"
#	include "blocks/audio.h"
#	include "blocks/cpu.h"
#	include "blocks/ram.h"
#	include "blocks/gpu.h"
#	include "blocks/webcam.h"
#	include "blocks/temp.h"
#	include "blocks/cat.h"
#	include "blocks/disk.h"

#	include "blocks-struct.h"

/* Modify this file to change what to output to your statusbar, and recompile using make. */
/**
 * @anchor spec_g_blocks
 * @brief Static configuration table of status blocks in desired print order.
 *
 * @pre N/A (global object).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Read by g_getcmds_init/g_paths_sysfs_resolve; entries mutated in place by g_getcmds_init and g_paths_sysfs_resolve.
 * @par Threading and Reentrancy:
 *   Startup/init and main-loop state; no locking.
 * @note Must stay within 32 entries for g_getcmds's `unsigned char` print indices;
 *       pad strings are validated by b_init.
 */

static ATTR_MAYBE_UNUSED g_block_ty g_blocks[] = {
/* To use a shell script, set func to b_write_shell and arg to the shell script.
	 * To use a C function, set arg to NULL.
	 *
	 * format: pad_left + %s + pad_right */

/* Shell script or arg */
#	if defined HAVE_POPEN && defined HAVE_PCLOSE && defined HAVE_FILENO
/* { .func = b_write_shell, .arg = "some_arg | other_arg ", .pad_left = "my arg:", .pad_right = " | ", .interval = 0, .signal = SIG_AUDIO }, */
#	endif

/* Read a file */
/* { .func = b_write_cat, .arg = "/home/james/.xinitrc ", .pad_left = "my_file:", .pad_right = " | ", .interval = 2, .signal = 0 }, */

/* Temp file */
#	ifdef HAVE_SYSFS
/* If using sysfs, make sure that the path starts with /sys/devices/platform, not /sys/class. */
/* { .func = b_write_temp, .arg = "/path/to/temp ", .pad_left = "my_temp: ", .pad_right = "° | ", .interval = 2, .signal = 0 }, */
#	endif

/* Webcam */
#	ifdef HAVE_PROCFS
	{ .func = b_write_webcam_on,           .arg = NULL,                .pad_left = "",          .pad_right = " | ",  .interval = 0,    .signal = SIG_WEBCAM },
#	endif

/* Obs */
#	ifdef HAVE_PROCFS
	/****************************************************************************************/
	/* Do not change the order: b_write_obs_on must be placed before b_write_obs_recording! */
	/****************************************************************************************/
	{ .func = b_write_obs_on,              .arg = NULL,                .pad_left = "",          .pad_right = " | ",  .interval = 0,    .signal = SIG_OBS    },
	{ .func = b_write_obs_recording,       .arg = NULL,                .pad_left = "",          .pad_right = " | ",  .interval = 0,    .signal = SIG_OBS    },
/****************************************************************************************/
#	endif

/* Audio volume (mic) */
#	if defined USE_ALSA
	{ .func = b_write_mic_vol,             .arg = NULL,                .pad_left = "",          .pad_right = "% | ", .interval = 4,    .signal = SIG_MIC    },
#	endif

	/* Date */
	{ .func = b_write_date,                .arg = NULL,                .pad_left = "📅 ",       .pad_right = " | ",  .interval = 3600, .signal = 0          },

	/* Disk */
	{ .func = b_write_disk_usage_percent,  .arg = "/home",             .pad_left = "📁 /home ", .pad_right = "% ",   .interval = 32,   .signal = 0          },
	{ .func = b_write_disk_usage_free,     .arg = "/home",             .pad_left = "",          .pad_right = " | ",  .interval = 32,   .signal = 0          },
	{ .func = b_write_disk_usage_percent,  .arg = "/",                 .pad_left = "📁 / ",     .pad_right = "% ",   .interval = 32,   .signal = 0          },
	{ .func = b_write_disk_usage_free,     .arg = "/",                 .pad_left = "",          .pad_right = " | ",  .interval = 32,   .signal = 0          },

/* Ram */
#	ifdef HAVE_PROCFS
	{ .func = b_write_ram_usage_percent,   .arg = NULL,                .pad_left = "🧠 ",       .pad_right = "% ",   .interval = 8,    .signal = 0          },
	{ .func = b_write_ram_usage_available, .arg = NULL,                .pad_left = "",          .pad_right = " | ",  .interval = 8,    .signal = 0          },
#	endif

/* CPU temp, usage */
#	ifdef HAVE_PROCFS
/* format: [temp] [usage] */
#		if USE_CFAN && USE_CFAN_BFS
	{ .func = b_write_cpu_temp,            .arg = "/tmp/cfan/temp_cpu.bfs", .pad_left = "💻 ",       .pad_right = "° ",   .interval = 2,    .signal = 0          },
#		elif USE_CFAN
	{ .func = b_write_cpu_temp,            .arg = "/tmp/cfan/temp_cpu",     .pad_left = "💻 ",       .pad_right = "° ",   .interval = 2,    .signal = 0          },
#		elif defined HAVE_SYSFS
	{ .func = b_write_cpu_temp,            .arg = TEMP_FILE_CPU,             .pad_left = "💻 ",       .pad_right = "° ",   .interval = 2,    .signal = 0          },
#		endif
	{ .func = b_write_cpu_usage,           .arg = NULL,                .pad_left = "",          .pad_right = "% ",   .interval = 2,    .signal = 0          },
#		ifdef HAVE_POWERCAP
	{ .func = b_write_cpu_usage_power,     .arg = NULL,                .pad_left = "",          .pad_right = "W | ", .interval = 2,    .signal = 0          },
#		endif
#	endif

/* GPU temp, usage */
#	if defined USE_CUDA
	/* format: [temp] [usage] [vram] */
	{ .func = b_write_gpu_temp,            .arg = "/tmp/nvspeed/temp.bfs", .pad_left = "🚀 ",   .pad_right = "° | ", .interval = 2,    .signal = 0          },
/* { .func = b_write_gpu_usage,           .arg = NULL,          .pad_left = "",          .pad_right = "% ",   .interval = 2,    .signal = 0          }, */
/* { .func = b_write_gpu_usage_vram,      .arg = NULL,          .pad_left = "",          .pad_right = "% ",   .interval = 2,    .signal = 0          }, */
/* { .func = b_write_gpu_usage_power,     .arg = NULL,          .pad_left = "",          .pad_right = "W | ", .interval = 2,    .signal = 0          }, */
#	endif

/* Audio volume (speaker) */
#	if defined USE_ALSA
	{ .func = b_write_speaker_vol,         .arg = NULL,                .pad_left = "",          .pad_right = "% | ", .interval = 0,    .signal = SIG_AUDIO  },
#	endif

	/* Time */
	{ .func = b_write_time,                .arg = NULL,                .pad_left = "⏰ ",       .pad_right = "",     .interval = 59,   .signal = 0          },
};

#endif /* BLOCKS_H */
