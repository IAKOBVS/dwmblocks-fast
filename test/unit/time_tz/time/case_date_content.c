/* Spec contracts: spec_utc_off */
static void case_case_date_content_test_time_case_date_content(void){
	set_tz_east(0);
	for (int attempt = 0; attempt < 8; ++attempt) {
		const time_t t = time(NULL);

		char buf[64] = {0};
		unsigned short interval = 0;
		char *end = b_write_date(buf, sizeof(buf), NULL, &interval);
		CHECK(end != NULL, "writer returned NULL");

		const time_t t2 = time(NULL);
		/* Stale sample (clock ticked around the write): retry. */
		if (t2 != t || localtime(&t2)->tm_sec > 56) {
			sleep(1);
			continue;
		}

		const struct tm tm1 = *localtime(&t);
		char exp[40];
		snprintf(exp, sizeof(exp), "%s, %02u %s %u",
			 DAYS[tm1.tm_wday], (unsigned)tm1.tm_mday,
			 MONTHS[tm1.tm_mon], (unsigned)(tm1.tm_year + 1900));
		char msg[128];
		snprintf(msg, sizeof(msg), "\"%s\" != expected \"%s\"", buf, exp);
		CHECK(strcmp(buf, exp) == 0, msg);
		CHECK(interval > 0, "date interval must be positive");
		/* b_write_date regression: pre-fix the value wrapped below an hour. */
		CHECK(interval >= 3600 || interval <= 90,
		      "date interval wrapped unexpectedly");
		return;
	}
	fprintf(stderr, "  FAIL  could not get a stable date sample\n");
	++test_nfail;
}
