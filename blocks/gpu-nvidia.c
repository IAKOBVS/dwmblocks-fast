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
#include "temp.h"
#include <unistd.h>

#if USE_NVSPEED
#	include "binaryfs.h"
#endif

#ifdef USE_CUDA
#	ifndef NVML_HEADER
/**
 * @anchor spec_NVML_HEADER
 * @brief Path to the NVML header, defaulting to `/opt/cuda/include/nvml.h`.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time configuration.
 * @note `config.h` redefines it to the same value; a missing header breaks
 *       builds with `USE_CUDA`.
 */

#		define NVML_HEADER "/opt/cuda/include/nvml.h"
#	endif
#	include NVML_HEADER

#	include <stdlib.h>
#	include <assert.h>
#	include <fcntl.h>

#	include "../config.h"
#	include "../macros.h"
#	include "../utils.h"

/**
 * @anchor spec_b_gpu_mon_ty
 * @brief Cached NVML readings for one GPU device.
 *
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; main-loop use only.
 * @note Fields are filled by b_gpu_read_temp, b_gpu_read_usage, b_gpu_read_usage_vram, b_gpu_read_usage_power and aggregated by b_write_gpus.
 */

typedef struct {
	nvmlDevice_t dev;
	unsigned int temp;
	unsigned int power;
	nvmlUtilization_t utilization;
	nvmlMemory_t memory;
} b_gpu_mon_ty;

/**
 * @anchor spec_b_gpu_ty
 * @brief Aggregate NVML device array, last status, count and init flag.
 *
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; b_gpu is main-loop state.
 * @note b_gpu_cleanup frees `buf` but does not clear `init` — a latent issue noted in b_gpu_cleanup.
 */

typedef struct {
	b_gpu_mon_ty *buf;
	nvmlReturn_t ret;
	unsigned int deviceCount;
	int init;
} b_gpu_ty;
/**
 * @anchor spec_b_gpu
 * @brief Global aggregate NVML state.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Mutated by b_gpu_cleanup/b_gpu_init and read by b_gpu_read_temp, b_gpu_read_usage, b_gpu_read_usage_vram, b_gpu_read_usage_power, b_write_gpus.
 * @par Threading and Reentrancy:
 *   Main-loop global; no locking.
 * @note `buf` is calloc-owned; b_gpu_cleanup frees it without clearing `init`.
 */

b_gpu_ty b_gpu;

/**
 * @anchor spec_b_gpus_ty
 * @brief Metric selector passed to b_write_gpus.
 *
 * @details Values: `B_GPU_MON_TEMP`, `B_GPU_MON_USAGE`, `B_GPU_MON_VRAM`,
 *          `B_GPU_MON_POWER_USAGE`.
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable enum; no synchronization.
 * @note An out-of-range value hits no switch case in b_write_gpus and renders zero.
 */

typedef enum {
	B_GPU_MON_TEMP = 0,
	B_GPU_MON_USAGE,
	B_GPU_MON_VRAM,
	B_GPU_MON_POWER_USAGE
} b_gpus_ty;

#if USE_NVSPEED && USE_NVSPEED_BFS
/**
 * @anchor spec_b_gpu_temp_bfs
 * @brief binaryfs reader for the nvspeed GPU temperature counter.
 *
 * @pre Opened lazily by b_write_gpu_temp with bfs_reader_open.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post Holds the mmap'd int64 counter (whole degrees Celsius) once attached.
 *
 * @par Side Effects:
 *   Read via the non-blocking bfs_read_weak.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Re-attaches automatically across nvspeed restarts.
 */
static bfs_reader_ty b_gpu_temp_bfs;
static int b_gpu_temp_bfs_opened;
/* Heartbeat: seq is bumped by nvspeed every loop. */
static uint64_t b_gpu_temp_bfs_last_seq;
static unsigned int b_gpu_temp_bfs_stale_ticks;
#elif USE_NVSPEED
/**
 * @anchor spec_b_gpu_temp_fd
 * @brief Cached nvspeed temperature fd; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by b_write_gpu_temp; read via b_write_tempfd.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Has external linkage despite being file-local in intent.
 */

int b_gpu_temp_fd = -1;
#endif

/**
 * @anchor spec_b_gpu_cleanup
 * @brief Shut down NVML and free the device array.
 *
 * @pre `b_gpu` valid.
 * @return void; no value.
 * @post NVML shut down if initialized; `b_gpu.buf` NULL and `init`/`deviceCount`
 *       cleared so the next write reinitializes.
 *
 * @par Side Effects:
 *   Frees heap memory; shuts down the NVML library.
 * @par Threading and Reentrancy:
 *   Main-loop error path only.
 * @note Clearing `init` and `deviceCount` prevents a later b_write_gpus from
 *       skipping reinitialization with a NULL buffer.
 * @param void No parameters.
 */

void
b_gpu_cleanup(void)
{
	if (b_gpu.init)
		nvmlShutdown();
	free(b_gpu.buf);
	b_gpu.buf = NULL;
	b_gpu.init = 0;
	b_gpu.deviceCount = 0;
}

/**
 * @anchor spec_b_gpu_err
 * @brief Print the last NVML error and clean up GPU state.
 *
 * @pre `b_gpu.ret` holds an NVML error.
 * @return void; no value.
 * @post Diagnostic emitted; cleanup performed.
 *
 * @par Side Effects:
 *   Writes stderr; shuts down NVML and frees memory.
 * @par Threading and Reentrancy:
 *   Main-loop error path only.
 * @note Used through `DIE_DO(b_gpu_err())`; `B_ASSERT(0)` follows in debug builds.
 * @param void No parameters.
 */

void
b_gpu_err(void)
{
	fprintf(stderr, "nvml error: %s\n", nvmlErrorString(b_gpu.ret));
	b_gpu_cleanup();
}

static ATTR_INLINE
nvmlReturn_t
/**
 * @anchor spec_b_gpu_nvmlDeviceGetTemperature
 * @brief Query GPU temperature through the version-appropriate NVML API.
 *
 * @pre NVML initialized; `dev` valid; `temp` writable.
 * @param dev NVML device handle.
 * @param sensorType Temperature sensor selector.
 * @param temp Output temperature value.
 * @return NVML status from the underlying call.
 * @post `*temp` set on success.
 *
 * @par Side Effects:
 *   Issues one NVML query; no program globals written.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note The versioned path fills `nvmlTemperature_v1` and copies its
 *       `temperature`; older headers call the simple API directly.
 */

b_gpu_nvmlDeviceGetTemperature(nvmlDevice_t dev, nvmlTemperatureSensors_t sensorType, unsigned int *temp)
{
#	if USE_NVML_DEVICEGETTEMPERATUREV
	nvmlTemperature_t tmp;
	tmp.sensorType = sensorType;
	tmp.version = nvmlTemperature_v1;
	const nvmlReturn_t ret = nvmlDeviceGetTemperatureV(dev, &tmp);
	if (ret == NVML_SUCCESS)
		*temp = (unsigned int)tmp.temperature;
	return ret;
#	else
	return nvmlDeviceGetTemperature(dev, sensorType, temp);
#	endif
}

/**
 * @anchor spec_b_gpu_init
 * @brief Initialize NVML and cache handles for all visible GPUs.
 *
 * @pre NVML library/driver present; `USE_CUDA`.
 * @return void; no value; failures return after b_gpu_err cleanup.
 * @post b_gpu `buf`, `deviceCount` and `init` populated on success; on failure
 *       they keep b_gpu_cleanup's cleared values and `init` stays 0.
 *
 * @par Side Effects:
 *   Initializes NVML, allocates memory, may clean up through b_gpu_err.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note `deviceCount == 0` may make `calloc(0, ...)` return NULL and be treated
 *       as failure depending on libc; there is no per-device retry.
 * @param void No parameters.
 */

void
b_gpu_init(void)
{
	b_gpu.ret = nvmlInit();
	if (unlikely(unlikely(b_gpu.ret != NVML_SUCCESS))) {
		DIE_DO(b_gpu_err());
		return;
	}
	/* NVML is now initialized: record it immediately so every later
	 * failure path (count, calloc, handle) reaches nvmlShutdown through
	 * b_gpu_cleanup instead of leaking the library initialization. */
	b_gpu.init = 1;
	b_gpu.ret = nvmlDeviceGetCount(&b_gpu.deviceCount);
	if (unlikely(b_gpu.ret != NVML_SUCCESS)) {
		DIE_DO(b_gpu_err());
		return;
	}
	b_gpu.buf = (b_gpu_mon_ty *)calloc(b_gpu.deviceCount, sizeof(*b_gpu.buf));
	if (b_gpu.buf == NULL) {
		DIE_DO(b_gpu_err());
		return;
	}
	for (unsigned int i = 0; i < b_gpu.deviceCount; ++i) {
		b_gpu.ret = nvmlDeviceGetHandleByIndex(i, &b_gpu.buf[i].dev);
		if (unlikely(b_gpu.ret != NVML_SUCCESS)) {
			DIE_DO(b_gpu_err());
			return;
		}
	}
}

/**
 * @anchor spec_b_gpu_read_temp
 * @brief Read GPU temperature and route NVML errors through DIE/b_gpu_err.
 *
 * @pre NVML initialized.
 * @param dev NVML device handle.
 * @param temp Output temperature value.
 * @return Temperature value as unsigned.
 * @post `*temp` filled; `b_gpu.ret` set.
 *
 * @par Side Effects:
 *   NVML query; possible global cleanup via b_gpu_err.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Always requests `NVML_TEMPERATURE_GPU` through b_gpu_nvmlDeviceGetTemperature.
 */

static ATTR_INLINE unsigned int
b_gpu_read_temp(nvmlDevice_t dev, unsigned int *temp)
{
	b_gpu.ret = b_gpu_nvmlDeviceGetTemperature(dev, NVML_TEMPERATURE_GPU, temp);
	if (unlikely(b_gpu.ret != NVML_SUCCESS)) {
		DIE_DO(b_gpu_err());
		return 0;
	}
	return *temp;
}

/**
 * @anchor spec_b_gpu_read_usage
 * @brief Read GPU utilization percent and route errors through DIE/b_gpu_err.
 *
 * @pre NVML initialized.
 * @param dev NVML device handle.
 * @param utilization Output utilization struct.
 * @return GPU utilization percent.
 * @post `*utilization` filled; `b_gpu.ret` set.
 *
 * @par Side Effects:
 *   NVML query; possible cleanup via b_gpu_err.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note The struct's memory-utilization field is filled but ignored here.
 */

static ATTR_INLINE unsigned int
b_gpu_read_usage(nvmlDevice_t dev, nvmlUtilization_t *utilization)
{
	b_gpu.ret = nvmlDeviceGetUtilizationRates(dev, utilization);
	if (unlikely(b_gpu.ret != NVML_SUCCESS)) {
		DIE_DO(b_gpu_err());
		return 0;
	}
	return utilization->gpu;
}

/**
 * @anchor spec_b_gpu_read_usage_vram
 * @brief Compute used VRAM percentage from NVML memory information.
 *
 * @pre NVML initialized; `memory->total > 0`.
 * @param dev NVML device handle.
 * @param memory Output memory struct.
 * @return Used VRAM percent.
 * @post `*memory` filled; `b_gpu.ret` set.
 *
 * @par Side Effects:
 *   NVML query; possible cleanup via b_gpu_err.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A zero `total` (or `free >= total`) yields 0 percent instead of an
 *       infinity cast, so the result is always in 0..100.
 */

static ATTR_INLINE unsigned int
b_gpu_read_usage_vram(nvmlDevice_t dev, nvmlMemory_t *memory)
{
	b_gpu.ret = nvmlDeviceGetMemoryInfo(dev, memory);
	if (unlikely(b_gpu.ret != NVML_SUCCESS)) {
		DIE_DO(b_gpu_err());
		return 0;
	}
	if (unlikely(memory->total == 0))
		return 0;
	if (unlikely(memory->free >= memory->total))
		return 0;
	return 100 - (unsigned int)(((long double)memory->free / (long double)memory->total) * (long double)100);
}

/**
 * @anchor spec_b_gpu_read_usage_power
 * @brief Read GPU power draw and convert milliwatts to whole watts.
 *
 * @pre NVML initialized.
 * @param dev NVML device handle.
 * @param power In/out milliwatt value, overwritten with whole watts.
 * @return Whole watts.
 * @post `*power` holds the converted value; `b_gpu.ret` set.
 *
 * @par Side Effects:
 *   NVML query; possible cleanup via b_gpu_err.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Fractional watts are truncated; the conversion runs only after a
 *       successful query, so a failed call never publishes an output value.
 */

static ATTR_INLINE unsigned int
b_gpu_read_usage_power(nvmlDevice_t dev, unsigned int *power)
{
#if 0
	nvmlFieldValue_t values = { .fieldId = NVML_FI_DEV_POWER_INSTANT };
	b_gpu.ret = nvmlDeviceGetFieldValues(dev, 1, &values);
	/* Convert from miliwatt to watt. */
	*power = values.value.uiVal / (double)1000;
#else
	b_gpu.ret = nvmlDeviceGetPowerUsage(dev, power);
	if (unlikely(b_gpu.ret != NVML_SUCCESS)) {
		DIE_DO(b_gpu_err());
		return 0;
	}
	*power = (double)*power / (double)1000;
#endif
	if (unlikely(b_gpu.ret != NVML_SUCCESS)) {
		DIE_DO(b_gpu_err());
		return 0;
	}
	return *power;
}

/**
 * @anchor spec_b_write_gpus
 * @brief Render an aggregate NVML metric across all visible GPUs.
 *
 * @pre NVML available; `mon_type` is one of b_gpus_ty; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @param mon_type Metric selector.
 * @param max_digits 3 for percent/temperature, `(unsigned)-1` for power.
 * @return End pointer.
 * @post Aggregate metric written to `dst`.
 *
 * @par Side Effects:
 *   Initializes NVML via b_gpu_init if needed; queries devices; may clean up on error.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Percent/temperature values are averaged across devices; power values
 *       are summed because only `max_digits == 3` enables averaging. An invalid
 *       `mon_type` leaves the accumulator at zero. A failed read or init
 *       renders `?` (b_gpu_err has already cleaned up) instead of `0`.
 */

static ATTR_INLINE char *
b_write_gpus(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval, b_gpus_ty mon_type, unsigned int max_digits)
{
	if (b_gpu.init == 0)
		b_gpu_init();
	unsigned int avg = 0;
	for (unsigned int i = 0; i < b_gpu.deviceCount; ++i)
		switch (mon_type) {
		case B_GPU_MON_TEMP:
			avg += b_gpu_read_temp(b_gpu.buf[i].dev, &b_gpu.buf[i].temp);
			break;
		case B_GPU_MON_USAGE:
			avg += b_gpu_read_usage(b_gpu.buf[i].dev, &b_gpu.buf[i].utilization);
			break;
		case B_GPU_MON_VRAM:
			avg += b_gpu_read_usage_vram(b_gpu.buf[i].dev, &b_gpu.buf[i].memory);
			break;
		case B_GPU_MON_POWER_USAGE:
			avg += b_gpu_read_usage_power(b_gpu.buf[i].dev, &b_gpu.buf[i].power);
			break;
		}
	/* b_gpu_err() clears init on every fatal path, including a failed
	 * b_gpu_init, so a cleared flag means the reads above did not succeed. */
	if (unlikely(b_gpu.init == 0))
		return u_stpcpy_len(dst, S_LITERAL("?"));
	if (b_gpu.deviceCount > 1)
		if (max_digits == 3)
			avg /= b_gpu.deviceCount;
	char *p = dst;
	if (max_digits == 3)
		p = u_utoa_le3_p(avg, p);
	else
		p = u_utoa_p(avg, p);
	(void)dst_size;
	(void)unused;
	(void)interval;
	return p;
}

/**
 * @anchor spec_b_write_gpu_temp
 * @brief Render GPU temperature via the nvspeed counter or NVML.
 *
 * @pre `USE_CUDA`; either the nvspeed IPC source or NVML is available.
 * @param dst Output buffer.
 * @param dst_size Capacity forwarded to b_write_tempfd in the legacy branch.
 * @param temp_file nvspeed IPC path (ignored in the NVML branch).
 * @param interval Countdown forwarded to the selected renderer.
 * @return End pointer.
 * @post Temperature text or `?` in `dst`.
 *
 * @par Side Effects:
 *   Opens a sensor fd, maps a binaryfs counter, or issues NVML queries.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note With `USE_NVSPEED_BFS` the value is read non-blockingly with
 *       bfs_read_weak; a missing counter writes `?` and retries next tick.
 *       Otherwise b_gpu_temp_fd caches the fd, so `temp_file` is ignored
 *       after the first successful open.
 */

char *
b_write_gpu_temp(char *dst, unsigned int dst_size, const char *temp_file, unsigned short *interval)
{
#if USE_NVSPEED && USE_NVSPEED_BFS
	int64_t value;
	uint64_t seq;
	if (unlikely(!b_gpu_temp_bfs_opened)) {
		/* Single attempt; a bad path renders a placeholder and
		 * retries on the next tick. */
		if (unlikely(bfs_reader_open(&b_gpu_temp_bfs, temp_file) != 0))
			return u_stpcpy_len(dst, S_LITERAL("?"));
		b_gpu_temp_bfs_opened = 1;
	}
	if (unlikely(!bfs_read_weak_seq(&b_gpu_temp_bfs, &value, &seq)))
		return u_stpcpy_len(dst, S_LITERAL("?"));
	if (seq == b_gpu_temp_bfs_last_seq) {
		if (++b_gpu_temp_bfs_stale_ticks >= USE_NVSPEED_BFS_STALE_TICKS)
			return u_stpcpy_len(dst, S_LITERAL("?"));
	} else {
		b_gpu_temp_bfs_last_seq = seq;
		b_gpu_temp_bfs_stale_ticks = 0;
	}
	if (unlikely(value < 0 || value > 999))
		return u_stpcpy_len(dst, S_LITERAL("?"));
	(void)dst_size;
	(void)interval;
	return u_utoa_le3_p((unsigned int)value, dst);
#elif USE_NVSPEED
	if (unlikely(b_gpu_temp_fd == -1)) {
		/* Single attempt; missing sensor renders a placeholder and
		 * retries the open on the next tick. */
		b_gpu_temp_fd = open(temp_file, O_RDONLY);
		if (unlikely(b_gpu_temp_fd < 0))
			return u_stpcpy_len(dst, S_LITERAL("?"));
	}
	return b_write_tempfd(dst, dst_size, b_gpu_temp_fd, interval);
#else
	return b_write_gpus(dst, dst_size, temp_file, interval, B_GPU_MON_TEMP, 3);
#endif
}

/**
 * @anchor spec_b_write_gpu_usage
 * @brief Render aggregate GPU utilization via b_write_gpus.
 *
 * @pre NVML initialized or initializable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return b_write_gpus's end pointer.
 * @post Utilization percent written.
 *
 * @par Side Effects:
 *   Those of b_write_gpus.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Selects `B_GPU_MON_USAGE` with `max_digits == 3`.
 */

char *
b_write_gpu_usage(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	return b_write_gpus(dst, dst_size, unused, interval, B_GPU_MON_USAGE, 3);
}

/**
 * @anchor spec_b_write_gpu_usage_vram
 * @brief Render aggregate VRAM usage via b_write_gpus.
 *
 * @pre NVML initialized or initializable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return b_write_gpus's end pointer.
 * @post VRAM percent written.
 *
 * @par Side Effects:
 *   Those of b_write_gpus.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Selects `B_GPU_MON_VRAM` with `max_digits == 3`.
 */

char *
b_write_gpu_usage_vram(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	return b_write_gpus(dst, dst_size, unused, interval, B_GPU_MON_VRAM, 3);
}

/**
 * @anchor spec_b_write_gpu_usage_power
 * @brief Render aggregate GPU power via b_write_gpus.
 *
 * @pre NVML initialized or initializable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return b_write_gpus's end pointer.
 * @post Watts written.
 *
 * @par Side Effects:
 *   Those of b_write_gpus.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Selects `B_GPU_MON_POWER_USAGE` with unlimited width, so multiple GPUs
 *       are summed.
 */

char *
b_write_gpu_usage_power(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)
{
	return b_write_gpus(dst, dst_size, unused, interval, B_GPU_MON_POWER_USAGE, (unsigned int)-1);
}

#endif
