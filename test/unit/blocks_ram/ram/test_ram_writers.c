/* Spec contracts: spec_B_PAGE_SIZE spec_b_meminfo spec_b_meminfo_read spec_b_meminfo_sz spec_b_meminfo_time spec_b_ram_init spec_b_read_ram_usage_available spec_b_read_ram_usage_percent spec_b_write_ram_usage_ spec_b_write_ram_usage_available spec_b_write_ram_usage_percent spec_fd_ram */
static void case_test_ram_writers_test_blocks_ram_test_ram_writers(void){
	printf("  [ram 5] ram writers percent / humanized / failures          ... ");
	char dst[32];
	unsigned short interval = 7;

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 250 kB\n");
	char *end = b_write_ram_usage_percent(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "75", "percent rendered");
	TEST_CHECK(end == dst + 2, "percent end pointer");
	TEST_CHECK_EQ(interval, 7, "interval untouched");

	ram_reset("MemTotal: 1000 kB\nMemAvailable: 0 kB\n");
	(void)b_write_ram_usage_percent(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "100", "three-digit percent");

	ram_reset("MemTotal: 4096 kB\nMemAvailable: 2048 kB\n");
	end = b_write_ram_usage_available(dst, sizeof(dst), NULL, &interval);
	TEST_CHECK_STR(dst, "2M", "available bytes humanized");
	TEST_CHECK(end == dst + 2, "available end pointer");

	ram_reset("MemTotal: 4096 kB\n");
	TEST_CHECK(b_write_ram_usage_percent(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "percent writer degrades to ?");
	ram_reset("MemTotal: 4096 kB\n");
	errno = EIO;
	TEST_CHECK(b_write_ram_usage_percent(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "percent writer degrades to ? with errno set");
	ram_reset("MemTotal: 4096 kB\n");
	TEST_CHECK(b_write_ram_usage_available(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "available writer degrades to ?");
	ram_reset("MemTotal: 4096 kB\n");
	errno = EIO;
	TEST_CHECK(b_write_ram_usage_available(dst, sizeof(dst), NULL, &interval) != NULL && dst[0] == '?' && dst[1] == '\0',
	           "available writer degrades to ? with errno set");
}
