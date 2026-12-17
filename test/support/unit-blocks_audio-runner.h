int test_nfail;
#include "test/support/unit-blocks_audio-fixture.h"
#include "test/unit/blocks_audio/audio-alsa/test_b_read_audio_alsa.c"
#include "test/unit/blocks_audio/audio/test_audio_writers.c"
#include "test/unit/blocks_audio/audio/test_b_write_mic_exists.c"

int
main(void)
{
	int failed = 0;
	test_nfail = 0;
	case_test_b_read_audio_alsa_test_blocks_audio_test_b_read_audio_alsa();
	case_test_audio_writers_test_blocks_audio_test_audio_writers();
	case_test_b_write_mic_exists_test_blocks_audio_test_b_write_mic_exists();
	if (test_nfail)
		failed = 1;
	TEST_REPORT("unit-blocks_audio");
	return failed ? 1 : 0;
}
