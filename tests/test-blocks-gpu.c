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

#define open test_gpu_open
#define pread test_gpu_pread

static int test_gpu_open_fail;
static int test_gpu_open_count;
static const char *test_gpu_temp_text = "45000\n";
static char test_gpu_dev_objs[4];

static int test_gpu_nvml_init_ret;
static unsigned int test_gpu_device_count = 2;
static int test_gpu_handle_fail_index = -1;
static unsigned int test_gpu_temps[4] = {40, 60, 0, 0};
static unsigned int test_gpu_utils[4] = {30, 70, 0, 0};
static unsigned long long test_gpu_total[4] = {100, 100, 0, 0};
static unsigned long long test_gpu_free[4] = {25, 25, 0, 0};
static unsigned int test_gpu_power_mw[4] = {1200, 1800, 0, 0};
static int test_gpu_temp_ret;

int
test_gpu_open(const char *path, int flags, ...)
{
	va_list ap;
	va_start(ap, flags);
	va_end(ap);
	(void)path;
	(void)flags;
	++test_gpu_open_count;
	if (test_gpu_open_fail) {
		errno = EACCES;
		return -1;
	}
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
	return NVML_SUCCESS;
}

nvmlReturn_t
nvmlDeviceGetCount(unsigned int *count)
{
	*count = test_gpu_device_count;
	return NVML_SUCCESS;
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
	return NVML_SUCCESS;
}

nvmlReturn_t
nvmlDeviceGetMemoryInfo(nvmlDevice_t device, nvmlMemory_t *memory)
{
	unsigned int index = (unsigned int)((char *)device - test_gpu_dev_objs);
	memory->total = test_gpu_total[index];
	memory->free = test_gpu_free[index];
	memory->used = test_gpu_total[index] - test_gpu_free[index];
	return NVML_SUCCESS;
}

nvmlReturn_t
nvmlDeviceGetPowerUsage(nvmlDevice_t device, unsigned int *power)
{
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

#include "../blocks/temp.c"
#include "../blocks/gpu-nvidia.c"

static void
gpu_reset(void)
{
	test_gpu_open_fail = 0;
	test_gpu_open_count = 0;
	test_gpu_temp_text = "45000\n";
	test_gpu_nvml_init_ret = NVML_SUCCESS;
	test_gpu_device_count = 2;
	test_gpu_handle_fail_index = -1;
	test_gpu_temp_ret = NVML_SUCCESS;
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
	b_gpu_temp_fd = -1;
	errno = 0;
}

/* spec_b_gpu_init P/N: handle cache and fatal init error via child. */
static void
test_b_gpu_init(void)
{
	printf("  [gpu 1] b_gpu_init handles / fatal error                     ... ");
	gpu_reset();
	b_gpu_init();
	TEST_CHECK_EQ(b_gpu.init, 1, "init flag set");
	TEST_CHECK_EQ(b_gpu.deviceCount, 2, "device count cached");
	TEST_CHECK(b_gpu.buf != NULL, "device array allocated");
	TEST_CHECK(b_gpu.buf[0].dev != NULL, "first handle cached");
	TEST_CHECK(b_gpu.buf[1].dev != NULL, "second handle cached");

	gpu_reset();
	test_gpu_nvml_init_ret = NVML_ERROR_NO_PERMISSION;
	pid_t pid = fork();
	if (pid == 0) {
		b_gpu_init();
		_exit(0);
	}
	int status;
	waitpid(pid, &status, 0);
	TEST_CHECK(WIFSIGNALED(status), "NVML init failure aborts in child");
}

/* spec_b_write_gpus P/N/B: aggregate temp/usage/vram/power and invalid selector. */
static void
test_b_write_gpus(void)
{
	printf("  [gpu 2] b_write_gpus temp/usage/vram/power/invalid           ... ");
	char dst[32];
	unsigned short interval = 3;

	gpu_reset();
	char *end = b_write_gpus(dst, sizeof(dst), NULL, &interval, B_GPU_MON_TEMP, 3);
	TEST_CHECK_STR(dst, "50", "two-device temperature averaged");
	TEST_CHECK(end == dst + 2, "temp end pointer");

	gpu_reset();
	(void)b_write_gpus(dst, sizeof(dst), NULL, &interval, B_GPU_MON_USAGE, 3);
	TEST_CHECK_STR(dst, "50", "utilization averaged");

	gpu_reset();
	(void)b_write_gpus(dst, sizeof(dst), NULL, &interval, B_GPU_MON_VRAM, 3);
	TEST_CHECK_STR(dst, "75", "VRAM percent averaged");

	gpu_reset();
	(void)b_write_gpus(dst, sizeof(dst), NULL, &interval, B_GPU_MON_POWER_USAGE, (unsigned int)-1);
	TEST_CHECK_STR(dst, "2", "power summed across devices");

	gpu_reset();
	test_gpu_device_count = 1;
	(void)b_write_gpus(dst, sizeof(dst), NULL, &interval, B_GPU_MON_POWER_USAGE, (unsigned int)-1);
	TEST_CHECK_STR(dst, "1", "single device power converted");

	gpu_reset();
	(void)b_write_gpus(dst, sizeof(dst), NULL, &interval, (b_gpus_ty)99, 3);
	TEST_CHECK_STR(dst, "0", "invalid selector renders zero");
}

/* spec_b_write_gpu_temp / wrappers P/N: nvspeed file and NVML wrappers. */
static void
test_gpu_writers(void)
{
	printf("  [gpu 3] gpu writers nvspeed / NVML wrappers                  ... ");
	char dst[32];
	unsigned short interval = 2;

	gpu_reset();
	char *end = b_write_gpu_temp(dst, sizeof(dst), "/tmp/nvspeed/temp", &interval);
	TEST_CHECK_STR(dst, "45", "nvspeed temperature formatted");
	TEST_CHECK(end == dst + 2, "temp end pointer");
	int opens = test_gpu_open_count;
	(void)b_write_gpu_temp(dst, sizeof(dst), "/other/temp", &interval);
	TEST_CHECK_EQ(test_gpu_open_count, opens, "temp fd cached");

	gpu_reset();
	test_gpu_open_fail = 1;
	(void)b_write_gpu_temp(dst, sizeof(dst), "/tmp/nvspeed/temp", &interval);
	TEST_CHECK_STR(dst, "?", "missing nvspeed placeholder");

	gpu_reset();
	(void)b_write_gpu_usage(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "50", "usage wrapper renders average");

	gpu_reset();
	(void)b_write_gpu_usage_vram(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "75", "VRAM wrapper renders average");

	gpu_reset();
	(void)b_write_gpu_usage_power(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "2", "power wrapper renders sum");
}

int
main(void)
{
	printf("dwmblocks-fast GPU block tests\n");
	printf("==============================\n\n");

	test_b_gpu_init();
	test_b_write_gpus();
	test_gpu_writers();

	gpu_reset();
	TEST_REPORT("blocks-gpu");
	return test_nfail ? 1 : 0;
}
