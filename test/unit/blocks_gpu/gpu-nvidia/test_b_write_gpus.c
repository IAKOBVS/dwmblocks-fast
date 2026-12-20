/* Spec contracts: spec_NVML_HEADER spec_b_gpu spec_b_gpu_cleanup spec_b_gpu_err spec_b_gpu_init spec_b_gpu_nvmlDeviceGetTemperature spec_b_gpu_read_temp spec_b_gpu_read_usage spec_b_gpu_read_usage_power spec_b_gpu_read_usage_vram spec_b_gpu_temp_fd spec_b_write_gpu_temp spec_b_write_gpu_usage spec_b_write_gpu_usage_power spec_b_write_gpu_usage_vram spec_b_write_gpus */
static void case_test_b_write_gpus_test_blocks_gpu_test_b_write_gpus(void){
	printf("  [gpu 2] b_write_gpus temp/usage/vram/power/invalid           ... ");
	char dst[32];
	unsigned short interval = 3;

	gpu_reset();
	char *end = b_write_gpus(dst, sizeof(dst), NULL, &interval, B_GPU_MON_TEMP, 3);
	TEST_CHECK_STR(dst, "50", "two-device temperature averaged");
	TEST_CHECK(end == dst + 2, "temp end pointer");

	gpu_reset();
	(void)b_write_gpus(dst, sizeof(dst), NULL, &interval, B_GPU_MON_TEMP, 3);
	end = b_write_gpus(dst, sizeof(dst), NULL, &interval, B_GPU_MON_TEMP, 3);
	TEST_CHECK(end == dst + 2, "already-initialized GPU is reused");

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
