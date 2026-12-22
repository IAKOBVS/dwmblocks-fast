#!/bin/sh
# Build and run the b_proc_value_get() OOB repro under ASan+UBSan.
set -eu
repo=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
out=${OUT:-/tmp/opencode/repro-proc-value-get-oob}
mkdir -p "$(dirname -- "$out")"
cc -std=gnu11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
	-I"$repo" \
	"$repo/test/reproduce/repro-proc-value-get-oob/repro.c" \
	"$repo/blocks/procfs.c" \
	-o "$out"
"$out"
