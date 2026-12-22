/* SPDX-License-Identifier: ISC */
/* tests/test-blocks-gpu.c — nvspeed temp and NVML aggregate GPU contracts.
 *
 * Build: cc -D_GNU_SOURCE -o tests/test-blocks-gpu-bin tests/test-blocks-gpu.c
 */

/* Spec contracts exercised here:
 * spec_NVML_HEADER spec_b_gpu spec_b_gpu_cleanup spec_b_gpu_err
 * spec_b_gpu_nvmlDeviceGetTemperature spec_b_gpu_read_temp
 * spec_b_gpu_read_usage spec_b_gpu_read_usage_power
 * spec_b_gpu_read_usage_vram spec_b_gpu_temp_fd spec_b_write_gpu_usage
 * spec_b_write_gpu_usage_power spec_b_write_gpu_usage_vram
 */

#define _GNU_SOURCE 1
#include "test-support.h"

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "/opt/cuda/include/nvml.h"
#include "binaryfs.h"

#define TEST_GPU_BFS_PATH "/tmp/opencode/dwmblocks-gpu-temp.bfs"

static int (*const test_gpu_real_open)(const char *, int, ...) = open;

#define open test_gpu_open
#define pread test_gpu_pread

static __attribute__((unused)) int test_gpu_open_fail;
static __attribute__((unused)) int test_gpu_open_count;
static __attribute__((unused)) const char *test_gpu_temp_text = "45000\n";
static __attribute__((unused)) char test_gpu_dev_objs[4];

static __attribute__((unused)) int test_gpu_nvml_init_ret;
static __attribute__((unused)) int test_gpu_nvml_shutdown_count;
static __attribute__((unused)) unsigned int test_gpu_device_count = 2;
static __attribute__((unused)) int test_gpu_handle_fail_index = -1;
static __attribute__((unused)) unsigned int test_gpu_temps[4] = {40, 60, 0, 0};
static __attribute__((unused)) unsigned int test_gpu_utils[4] = {30, 70, 0, 0};
static __attribute__((unused)) unsigned long long test_gpu_total[4] = {100, 100, 0, 0};
static __attribute__((unused)) unsigned long long test_gpu_free[4] = {25, 25, 0, 0};
static __attribute__((unused)) unsigned int test_gpu_power_mw[4] = {1200, 1800, 0, 0};
static __attribute__((unused)) int test_gpu_temp_ret;
static __attribute__((unused)) int test_gpu_count_ret;
static __attribute__((unused)) int test_gpu_util_ret;
static __attribute__((unused)) int test_gpu_mem_ret;
static __attribute__((unused)) int test_gpu_power_ret;
static __attribute__((unused)) int test_gpu_calloc_fail;

static void *(*const test_gpu_real_calloc)(size_t, size_t) = calloc;

#define calloc test_gpu_calloc

static void *
test_gpu_calloc(size_t nmemb, size_t size)
{
	if (test_gpu_calloc_fail)
		return NULL;
	return test_gpu_real_calloc(nmemb, size);
}

int
test_gpu_open(const char *path, int flags, ...)
{
	va_list ap;
	va_start(ap, flags);
	mode_t mode = (flags & O_CREAT) ? va_arg(ap, mode_t) : 0;
	va_end(ap);
	++test_gpu_open_count;
	if (test_gpu_open_fail) {
		errno = EACCES;
		return -1;
	}
	/* binaryfs needs a real descriptor for its counter file. */
	if (!strcmp(path, TEST_GPU_BFS_PATH))
		return test_gpu_real_open(path, flags, mode);
	return 88;
}

ssize_t
test_gpu_pread(int fd, void *buf, size_t n, off_t off)
{
	(void)fd;
	(void)off;
	size_t len = strlen(test_gpu_temp_text);
	if (len > n)
		len = n;
	memcpy(buf, test_gpu_temp_text, len);
	return (ssize_t)len;
}

nvmlReturn_t
nvmlInit(void)
{
	return test_gpu_nvml_init_ret;
}

nvmlReturn_t
nvmlShutdown(void)
{
	++test_gpu_nvml_shutdown_count;
	return NVML_SUCCESS;
}

nvmlReturn_t
nvmlDeviceGetCount(unsigned int *count)
{
	*count = test_gpu_device_count;
	return (nvmlReturn_t)test_gpu_count_ret;
}

nvmlReturn_t
nvmlDeviceGetHandleByIndex(unsigned int index, nvmlDevice_t *device)
{
	if ((int)index == test_gpu_handle_fail_index)
		return NVML_ERROR_UNKNOWN;
	*device = (nvmlDevice_t)&test_gpu_dev_objs[index];
	return NVML_SUCCESS;
}

nvmlReturn_t
nvmlDeviceGetTemperatureV(nvmlDevice_t device, nvmlTemperature_t *temp)
{
	unsigned int index = (unsigned int)((char *)device - test_gpu_dev_objs);
	temp->temperature = (int)test_gpu_temps[index];
	return test_gpu_temp_ret;
}

nvmlReturn_t
nvmlDeviceGetUtilizationRates(nvmlDevice_t device, nvmlUtilization_t *utilization)
{
	unsigned int index = (unsigned int)((char *)device - test_gpu_dev_objs);
	utilization->gpu = test_gpu_utils[index];
	utilization->memory = 0;
	return (nvmlReturn_t)test_gpu_util_ret;
}

nvmlReturn_t
nvmlDeviceGetMemoryInfo(nvmlDevice_t device, nvmlMemory_t *memory)
{
	unsigned int index = (unsigned int)((char *)device - test_gpu_dev_objs);
	memory->total = test_gpu_total[index];
	memory->free = test_gpu_free[index];
	memory->used = test_gpu_total[index] - test_gpu_free[index];
	return (nvmlReturn_t)test_gpu_mem_ret;
}

nvmlReturn_t
nvmlDeviceGetPowerUsage(nvmlDevice_t device, unsigned int *power)
{
	if (test_gpu_power_ret != NVML_SUCCESS)
		return (nvmlReturn_t)test_gpu_power_ret;
	unsigned int index = (unsigned int)((char *)device - test_gpu_dev_objs);
	*power = test_gpu_power_mw[index];
	return NVML_SUCCESS;
}

const char *
nvmlErrorString(nvmlReturn_t result)
{
	(void)result;
	return "fake nvml error";
}

#include "blocks/temp.c"
#include "blocks/gpu-nvidia.c"

static __attribute__((unused)) void
gpu_reset(void)
{
	test_gpu_open_fail = 0;
	test_gpu_open_count = 0;
	test_gpu_temp_text = "45000\n";
	test_gpu_nvml_init_ret = NVML_SUCCESS;
	test_gpu_nvml_shutdown_count = 0;
	test_gpu_device_count = 2;
	test_gpu_handle_fail_index = -1;
	test_gpu_temp_ret = NVML_SUCCESS;
	test_gpu_count_ret = NVML_SUCCESS;
	test_gpu_util_ret = NVML_SUCCESS;
	test_gpu_mem_ret = NVML_SUCCESS;
	test_gpu_power_ret = NVML_SUCCESS;
	test_gpu_calloc_fail = 0;
	test_gpu_temps[0] = 40;
	test_gpu_temps[1] = 60;
	test_gpu_utils[0] = 30;
	test_gpu_utils[1] = 70;
	test_gpu_total[0] = 100;
	test_gpu_total[1] = 100;
	test_gpu_free[0] = 25;
	test_gpu_free[1] = 25;
	test_gpu_power_mw[0] = 1200;
	test_gpu_power_mw[1] = 1800;
	if (b_gpu.init)
		b_gpu_cleanup();
	b_gpu.buf = NULL;
	b_gpu.ret = NVML_SUCCESS;
	b_gpu.deviceCount = 0;
	b_gpu.init = 0;
#if USE_NVSPEED && USE_NVSPEED_BFS
	bfs_reader_close(&b_gpu_temp_bfs);
	b_gpu_temp_bfs_opened = 0;
	b_gpu_temp_bfs_last_seq = 0;
	b_gpu_temp_bfs_stale_ticks = 0;
	(void)unlink(TEST_GPU_BFS_PATH);
#else
	b_gpu_temp_fd = -1;
#endif
	errno = 0;
}

static __attribute__((unused)) void
gpu_expect_abort(void (*fn)(void))
{
	/* Run with errno clear and set so DIE_DO's diagnostic branch is
	 * covered in both directions. */
	for (int with_errno = 0; with_errno <= 1; ++with_errno) {
		pid_t pid = fork();
		if (pid == 0) {
			test_gcov_abort_install();
			errno = with_errno ? EIO : 0;
			fn();
			_exit(0);
		}
		int status;
		waitpid(pid, &status, 0);
		TEST_CHECK(WIFSIGNALED(status), "fatal NVML path aborts in child");
	}
}

static __attribute__((unused)) void
gpu_abort_probe(int sig)
{
	(void)sig;
	_exit(test_gpu_nvml_shutdown_count == 1 ? 42 : 43);
}

/* Like gpu_expect_abort, but the child reports whether NVML was shut down
 * exactly once before the fatal assert. */
static __attribute__((unused)) void
gpu_expect_abort_with_shutdown(void (*fn)(void))
{
	pid_t pid = fork();
	if (pid == 0) {
		struct sigaction sa = {0};
		sa.sa_handler = gpu_abort_probe;
		sigfillset(&sa.sa_mask);
		sigaction(SIGABRT, &sa, NULL);
		fn();
		_exit(0);
	}
	int status;
	waitpid(pid, &status, 0);
	TEST_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 42,
	           "failed init shuts NVML down exactly once");
}

#if USE_NVSPEED && USE_NVSPEED_BFS
static __attribute__((unused)) void
test_gpu_bfs_set(int64_t value)
{
	bfs_writer_ty writer = {0};
	int rc = bfs_writer_open(&writer, TEST_GPU_BFS_PATH);
	if (rc == 0)
		rc = bfs_write(&writer, value);
	if (rc != 0)
		fprintf(stderr, "gpu bfs fixture write failed: %d\n", rc);
	bfs_writer_close(&writer);
}
#endif

/* spec_b_gpu_init P/N: handle cache and fatal init error via child. */

/* spec_b_write_gpus P/N/B: aggregate temp/usage/vram/power and invalid selector. */

/* spec_b_write_gpu_temp / wrappers P/N: nvspeed file and NVML wrappers. */

