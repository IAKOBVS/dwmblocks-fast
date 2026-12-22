/* Spec contracts: spec_NVML_HEADER spec_b_gpu spec_b_gpu_cleanup spec_b_gpu_err spec_b_gpu_init spec_b_gpu_nvmlDeviceGetTemperature spec_b_gpu_read_temp spec_b_gpu_read_usage spec_b_gpu_read_usage_power spec_b_gpu_read_usage_vram spec_b_gpu_temp_bfs spec_b_gpu_temp_fd spec_b_write_gpu_temp spec_b_write_gpu_usage spec_b_write_gpu_usage_power spec_b_write_gpu_usage_vram spec_b_write_gpus */
#include <sys/mman.h>

static void gpu_fatal_usage(void) { char d[32]; unsigned short iv = 1; (void)b_write_gpu_usage(d, sizeof(d), NULL, &iv); }
static void gpu_fatal_vram(void) { char d[32]; unsigned short iv = 1; (void)b_write_gpu_usage_vram(d, sizeof(d), NULL, &iv); }
static void gpu_fatal_power(void) { char d[32]; unsigned short iv = 1; (void)b_write_gpu_usage_power(d, sizeof(d), NULL, &iv); }
static void gpu_fatal_temp(void) { char d[32]; unsigned short iv = 1; (void)b_write_gpus(d, sizeof(d), NULL, &iv, B_GPU_MON_TEMP, 3); }

static void
gpu_power_failure_preserves_output(void)
{
	unsigned int *shared = mmap(NULL, sizeof(*shared), PROT_READ | PROT_WRITE,
	                            MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	TEST_CHECK(shared != MAP_FAILED, "shared page mapped");
	if (shared == MAP_FAILED)
		return;
	*shared = 4242;
	pid_t pid = fork();
	if (pid == 0) {
		test_gcov_abort_install();
		test_gpu_power_ret = NVML_ERROR_UNKNOWN;
		(void)b_gpu_read_usage_power((nvmlDevice_t)&test_gpu_dev_objs[0], shared);
		_exit(0);
	}
	int status;
	waitpid(pid, &status, 0);
	TEST_CHECK(WIFSIGNALED(status), "fatal power read aborts in child");
	TEST_CHECK_EQ(*shared, 4242u, "failed power read does not publish an output");
	munmap(shared, sizeof(*shared));
}
static void case_test_gpu_writers_test_blocks_gpu_test_gpu_writers(void){
	printf("  [gpu 3] gpu writers nvspeed / NVML wrappers                  ... ");
	char dst[32];
	unsigned short interval = 2;

#if USE_NVSPEED && USE_NVSPEED_BFS
	gpu_reset();
	test_gpu_bfs_set(45);
	char *end = b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "45", "nvspeed temperature formatted");
	TEST_CHECK(end == dst + 2, "temp end pointer");
	test_gpu_bfs_set(67);
	int opens = test_gpu_open_count;
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "67", "updated temperature read");
	TEST_CHECK_EQ(test_gpu_open_count, opens, "bfs reader stays attached");

	gpu_reset();
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "missing nvspeed placeholder");

	gpu_reset();
	test_gpu_open_fail = 1;
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "unopenable nvspeed placeholder");

	gpu_reset();
	test_gpu_bfs_set(1000);
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "out-of-range value placeholder");

	gpu_reset();
	test_gpu_bfs_set(0);
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "0", "zero temperature formatted");

	gpu_reset();
	test_gpu_bfs_set(999);
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "999", "three-digit boundary formatted");

	gpu_reset();
	test_gpu_bfs_set(-1);
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "negative value placeholder");

	/* A counter that appears after a failed tick is picked up next tick. */
	gpu_reset();
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "counter absent");
	test_gpu_bfs_set(50);
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "50", "reader recovers when counter appears");

	/* Heartbeat: unchanged seq is tolerated for a few ticks, then stale. */
	gpu_reset();
	test_gpu_bfs_set(45);
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "45", "fresh heartbeat");
	for (unsigned int i = 1; i < USE_NVSPEED_BFS_STALE_TICKS; ++i)
		(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "45", "heartbeat within grace");
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "stale heartbeat placeholder");
	test_gpu_bfs_set(46);
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "46", "heartbeat recovers on a new write");
#else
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
#endif

	gpu_reset();
	(void)b_write_gpu_usage(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "50", "usage wrapper renders average");

	gpu_reset();
	(void)b_write_gpu_usage_vram(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "75", "VRAM wrapper renders average");

	gpu_reset();
	(void)b_write_gpu_usage_power(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "2", "power wrapper renders sum");

	gpu_reset();
	test_gpu_temp_ret = NVML_ERROR_UNKNOWN;
	gpu_expect_abort(gpu_fatal_temp);

	gpu_reset();
	test_gpu_util_ret = NVML_ERROR_UNKNOWN;
	gpu_expect_abort(gpu_fatal_usage);

	gpu_reset();
	test_gpu_mem_ret = NVML_ERROR_UNKNOWN;
	gpu_expect_abort(gpu_fatal_vram);

	gpu_reset();
	test_gpu_power_ret = NVML_ERROR_UNKNOWN;
	gpu_expect_abort(gpu_fatal_power);

	/* F11: a failed NVML call must not publish its output value. */
	gpu_reset();
	test_gpu_temp_ret = NVML_ERROR_UNKNOWN;
	unsigned int temp_out = 4242;
	TEST_CHECK_EQ(b_gpu_nvmlDeviceGetTemperature((nvmlDevice_t)&test_gpu_dev_objs[0],
	                                            NVML_TEMPERATURE_GPU, &temp_out),
	              (nvmlReturn_t)NVML_ERROR_UNKNOWN, "failed temperature call returns the error");
	TEST_CHECK_EQ(temp_out, 4242u, "failed temperature call leaves the output untouched");

	gpu_reset();
	gpu_power_failure_preserves_output();

	gpu_reset();
	(void)b_write_gpu_temp(dst, sizeof(dst), "", &interval);
	TEST_CHECK_STR(dst, "?", "invalid bfs path placeholder");
}
/* Spec contracts: spec_b_gpu_temp_bfs spec_b_write_gpu_temp */
static void case_test_gpu_writers_corrupt_test_blocks_gpu_test_gpu_writers_corrupt(void){
#if USE_NVSPEED && USE_NVSPEED_BFS
	printf("  [gpu 4] gpu temp corrupt binaryfs counter                  ... ");
	char dst[32];
	unsigned short interval = 2;

	/* Bad magic: a full-size file whose header is garbage. */
	gpu_reset();
	int fd = test_gpu_real_open(TEST_GPU_BFS_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	TEST_CHECK(fd >= 0, "corrupt counter file created");
	if (fd >= 0) {
		char garbage[24] = {0};
		TEST_CHECK_EQ(write(fd, garbage, sizeof(garbage)), (long long)sizeof(garbage),
		              "garbage counter written");
		close(fd);
	}
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "bad-magic counter placeholder");

	/* Wrong size: a truncated counter is rejected the same way. */
	(void)unlink(TEST_GPU_BFS_PATH);
	fd = test_gpu_real_open(TEST_GPU_BFS_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	TEST_CHECK(fd >= 0, "truncated counter file created");
	if (fd >= 0) {
		TEST_CHECK_EQ(write(fd, "abc", 3), 3, "truncated counter written");
		close(fd);
	}
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "?", "truncated counter placeholder");
#else
	printf("  [gpu 4] gpu temp corrupt binaryfs counter (skipped)        ... ");
	printf("SKIP\n");
#endif
}
/* Spec contracts: spec_b_gpu_temp_bfs spec_b_write_gpu_temp */
static void case_test_gpu_writers_recreated_test_blocks_gpu_test_gpu_writers_recreated(void){
#if USE_NVSPEED && USE_NVSPEED_BFS
	printf("  [gpu 5] gpu temp reader follows a recreated counter        ... ");
	char dst[32];
	unsigned short interval = 2;

	gpu_reset();
	test_gpu_bfs_set(45);
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "45", "counter attached before replacement");

	/* Replace the counter with a new inode: the reader must revalidate
	 * and reattach instead of serving the unlinked mapping. */
	TEST_CHECK_EQ(unlink(TEST_GPU_BFS_PATH), 0, "old counter removed");
	test_gpu_bfs_set(67);
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "67", "reader reattached to the recreated counter");

	test_gpu_bfs_set(68);
	(void)b_write_gpu_temp(dst, sizeof(dst), TEST_GPU_BFS_PATH, &interval);
	TEST_CHECK_STR(dst, "68", "heartbeat recovers on the recreated counter");
#else
	printf("  [gpu 5] gpu temp reader follows a recreated counter (skipped) ... ");
	printf("SKIP\n");
#endif
}
