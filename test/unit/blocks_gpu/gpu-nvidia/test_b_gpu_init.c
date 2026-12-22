/* Spec contracts: spec_NVML_HEADER spec_b_gpu spec_b_gpu_cleanup spec_b_gpu_err spec_b_gpu_init spec_b_gpu_nvmlDeviceGetTemperature spec_b_gpu_read_temp spec_b_gpu_read_usage spec_b_gpu_read_usage_power spec_b_gpu_read_usage_vram spec_b_gpu_temp_fd spec_b_write_gpu_temp spec_b_write_gpu_usage spec_b_write_gpu_usage_power spec_b_write_gpu_usage_vram spec_b_write_gpus */
static void case_test_b_gpu_init_test_blocks_gpu_test_b_gpu_init(void){
	printf("  [gpu 1] b_gpu_init handles / fatal error                     ... ");
	gpu_reset();
	b_gpu_init();
	TEST_CHECK_EQ(b_gpu.init, 1, "init flag set");
	TEST_CHECK_EQ(b_gpu.deviceCount, 2, "device count cached");
	TEST_CHECK(b_gpu.buf != NULL, "device array allocated");
	TEST_CHECK(b_gpu.buf[0].dev != NULL, "first handle cached");
	TEST_CHECK(b_gpu.buf[1].dev != NULL, "second handle cached");

	b_gpu_cleanup();
	TEST_CHECK_EQ(b_gpu.init, 0, "cleanup clears init");
	TEST_CHECK_EQ(b_gpu.deviceCount, 0, "cleanup clears device count");
	TEST_CHECK(b_gpu.buf == NULL, "cleanup frees device array");

	gpu_reset();
	test_gpu_nvml_init_ret = NVML_ERROR_NO_PERMISSION;
	gpu_expect_abort(b_gpu_init);

	gpu_reset();
	test_gpu_count_ret = NVML_ERROR_UNKNOWN;
	gpu_expect_abort(b_gpu_init);

	gpu_reset();
	test_gpu_calloc_fail = 1;
	gpu_expect_abort(b_gpu_init);
	/* The library init succeeded, so cleanup must shut it down. */
	gpu_reset();
	test_gpu_calloc_fail = 1;
	gpu_expect_abort_with_shutdown(b_gpu_init);

	gpu_reset();
	test_gpu_handle_fail_index = 1;
	gpu_expect_abort(b_gpu_init);
	gpu_reset();
	test_gpu_handle_fail_index = 1;
	gpu_expect_abort_with_shutdown(b_gpu_init);
}
