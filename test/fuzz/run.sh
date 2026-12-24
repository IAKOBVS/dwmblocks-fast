#!/bin/sh
# Bounded fuzz + gcov coverage for dwmblocks-fast. See test/fuzz/README.md.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$root"

build=test/build/fuzz
corpus=$build/corpus
work=$build/work-corpus
covdir=$build/cov
fuzzbin=$build/fuzz_dwmblocks
covbin=$covdir/fuzz_cov
fuzzcc=${FUZZ_CC:-clang}
covcc=${COV_CC:-cc}
runs=${FUZZ_RUNS:-20000}

blocks='blocks/cat.c blocks/time.c blocks/ram.c blocks/disk.c blocks/obs.c
blocks/webcam.c blocks/audio-alsa.c blocks/audio.c blocks/gpu-nvidia.c
blocks/cpu.c blocks/shell.c'
includes='-I. -Ilib/binaryfs -Itest/include'
libs='-lX11 -lasound -L/opt/cuda/lib64 -lnvidia-ml -lrt'

gen_corpus() {
	rm -rf "$corpus"
	mkdir -p "$corpus"
	python3 - "$corpus" <<'PY'
import pathlib
import sys

root = pathlib.Path(sys.argv[1])
seeds = {
    # selector 0: decimal parsers (unit-utils test_parse.c vectors)
    "parse-digits": b"\x0012345x",
    "parse-empty": b"\x00",
    "parse-zeros": b"\x0000042",
    "parse-ws": b"\x00 \t\r42",
    "parse-sign": b"\x00 +7",
    "parse-ullmax": b"\x0018446744073709551615",
    "parse-overflow": b"\x0018446744073709551616",
    "parse-uintmax": b"\x004294967295",
    "parse-trailing": b"\x0077 trailing",
    "parse-nodigit": b"\x00nope",
    # selector 1: procfs iterator / key lookup (unit-procfs)
    "procfs-meminfo": b"\x01MemTotal:       16315212 kB\nNoDelimiterLine\n"
    b"  WithSpaces   :   ValueWithSpaces   \n\nEmptyKey: \n : EmptyValue\n"
    b"TrailingNoNewline: last",
    "procfs-crlf": b"\x01Name:\tobs\nVmRSS:\t   1234 kB\r\n",
    "procfs-overlap": b"\x01xMemAvailable: 5\n",
    "procfs-ullmax": b"\x01K: 18446744073709551615\n",
    "procfs-bound": b"\x01K:  7",
    "procfs-empty": b"\x01",
    "procfs-trim": b"\x01 \t\rKey: \t\rValue \t\r\n",
    "procfs-key-tail": b"\x01Key \t\r: value\n",
    "procfs-trim2": b"\x01:\n \t\rKey \t\r: v \t\r\n",
    # selector 2: temperature formatting (unit-blocks_temp_cat_shell)
    "temp-normal": b"\x0245000\n",
    "temp-short": b"\x021\n",
    "temp-nonewline": b"\x024500",
    "temp-zero": b"\x02000\n",
    "temp-three": b"\x0245\n",
    "temp-empty": b"\x02",
    # selector 3: status fast path (test_status_get_fast.c)
    "status-simple": b"\x03abc",
    "status-empty": b"\x03",
    "status-rows": b"\x03\x01\x02\x03\x04\x05",
    "status-fast-empty": b"\x03\x00\x00",
}
for name, data in seeds.items():
    (root / name).write_bytes(data)
PY
}

build_fuzz() {
	mkdir -p "$build"
	# shellcheck disable=SC2086
	$fuzzcc -g -O1 -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer \
		-DFUZZ_SOFT_CHECKS $includes test/fuzz/fuzz_dwmblocks.c $blocks \
		-o "$fuzzbin" $libs
}

run_fuzz() {
	rm -rf "$build/artifacts"
	mkdir -p "$work" "$build/artifacts"
	cp "$corpus"/* "$work"/
	# shellcheck disable=SC2086
	if ! "$fuzzbin" -runs="$runs" -max_len=512 -ignore_crashes=1 \
		-artifact_prefix="$build/artifacts/" \
		"$work" > "$build/fuzz.log" 2>&1; then
		tail -25 "$build/fuzz.log"
		return 1
	fi
	tail -3 "$build/fuzz.log"
}

build_cov() {
	rm -rf "$covdir"
	mkdir -p "$covdir"
	# shellcheck disable=SC2086
	$covcc --coverage -O0 -g -DFUZZ_COVERAGE_DRIVER -DFUZZ_SOFT_CHECKS $includes \
		-c test/fuzz/fuzz_dwmblocks.c -o "$covdir/harness.o"
	for src in $blocks; do
		obj=$covdir/$(printf '%s' "$src" | tr '/' '_').o
		# shellcheck disable=SC2086
		$covcc --coverage -O0 -g $includes -c "$src" -o "$obj"
	done
	# shellcheck disable=SC2086
	$covcc --coverage "$covdir"/*.o -o "$covbin" $libs
}

cov_run() {
	out=$1
	shift
	rm -f "$covdir"/*.gcda
	"$covbin" "$@"
	gdir=$(CDPATH= cd -- "$covdir" && pwd)
	( cd "$gdir" && gcov -b -f -o . harness.gcda ) > "$out" 2>&1
}

report() {
	for f in "$build/gcov-before.txt" "$build/gcov-after.txt"; do
		printf '\n== %s\n' "$f"
		grep -A6 -E "Function '(u_strtoull10|u_strtoull10_len|u_atoull10|value_get|b_proc_iter_next|b_proc_value_get|b_proc_value_getull|b_temp_format|g_status_get)'" "$f" || true
	done
}

case ${1:-coverage} in
seeds)
	gen_corpus
	;;
fuzz)
	[ $# -gt 1 ] && runs=$2
	gen_corpus
	build_fuzz
	run_fuzz
	;;
coverage)
	[ $# -gt 1 ] && runs=$2
	gen_corpus
	build_cov
	build_fuzz
	printf 'before: seed corpus only\n'
	cov_run "$build/gcov-before.txt" "$corpus"/*
	printf 'fuzzing %s runs\n' "$runs"
	run_fuzz
	printf 'after: seed + fuzz-generated corpus\n'
	cov_run "$build/gcov-after.txt" "$work"/*
	report
	;;
*)
	printf 'usage: %s [seeds|fuzz|coverage] [runs]\n' "$0" >&2
	exit 2
	;;
esac
