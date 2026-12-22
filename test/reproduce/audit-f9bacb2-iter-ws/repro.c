/* Audit repro: b_proc_iter_next() only trims spaces since f9bacb2; tabs and
 * CR (from /proc/<pid>/status style "Key:\tvalue" lines and CRLF data) are
 * returned verbatim. cbe3ba6 trimmed ' ', '\t' and '\r'. */
#include <stdio.h>
#include <string.h>

#include "blocks/procfs.h"

int
main(void)
{
	const char *s = "Name:\tobs\nVmRSS:\t   1234 kB\r\n";
	struct b_proc_iter it;
	b_proc_iter_init(&it, s, (unsigned int)strlen(s));
	const char *k, *v;
	unsigned int kl, vl;
	while (b_proc_iter_next(&it, &k, &kl, &v, &vl, ':'))
		printf("key=[%.*s] val=[%.*s]\n", (int)kl, k, (int)vl, v);
	return 0;
}
