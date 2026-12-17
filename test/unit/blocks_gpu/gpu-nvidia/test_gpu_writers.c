/* Spec contracts: spec_NVML_HEADER spec_b_gpu spec_b_gpu_cleanup spec_b_gpu_err spec_b_gpu_init spec_b_gpu_nvmlDeviceGetTemperature spec_b_gpu_read_temp spec_b_gpu_read_usage spec_b_gpu_read_usage_power spec_b_gpu_read_usage_vram spec_b_gpu_temp_fd spec_b_write_gpu_temp spec_b_write_gpu_usage spec_b_write_gpu_usage_power spec_b_write_gpu_usage_vram spec_b_write_gpus */
static void case_test_gpu_writers_test_blocks_gpu_test_gpu_writers(void){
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
