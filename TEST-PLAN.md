# TEST-PLAN.md — dwmblocks-fast

## Scope

Planning only. This document defines the test work to perform before editing tests. No source, tests, build files, or existing untracked notes are modified by this plan.

## Ground Rules

- **Preserve dirty tree**: `blocks.h`, `blocks/obs.c`, `blocks/temp.c` are modified/uncommitted; plan tests around current behavior intent but do not revert or normalize them. `blocks/obs.c` has a reported syntax issue near lines 34-35 (`return NULL);` in `SPECS.md` notes / current diff context) — tests targeting `b_write_obs` error paths must be gated behind a compile-fix note and added only after the syntax is repaired in source work, not as part of test-only edits.
- **No forced config regeneration**: tests/build must not overwrite user `config.h`, `blocks.h`, `config.mk`.
- **Generated/untracked artifacts must not be committed**: `bin/*`, `*.o`, `*.d`, `cpu-temp-file.generated.h`, `compile_commands.json`, `tests/*-bin`, `.cache`, `build.ninja`, `.ninja_*`, `__pycache__`, `.mypy_cache`.
- **Hermetic by default**: unit tests use temp dirs, temp files, fake `/proc`/sysfs fixtures, mock X11/ALSA/NVML/popener seams, and dependency injection where possible. Integration tests that touch real system state must be opt-in/skip-cleanly with explicit reason.
- **Assertions over exit code**: wrappers and integration tests assert stdout/stderr/content/state, not only exit status.

## Current Test Inventory

| File | Type | Current coverage | Issues/gaps |
|---|---|---|---|
| `tests/test-status.c` | unit/engine (includes `dwmblocks-fast.c`) | `compare_interval_and_signal`, `g_getcmds_init` layout/permutation/OBS order, `g_status_get` slow path | No scheduler core, signal dispatch, X/stdout writers, path resolve, init/cleanup, mainloop, handlers |
| `tests/test-time.c` | unit/content (fork-isolated TZ) | `b_write_time` hour formatting, `b_write_date` content/interval regression | No `b_time_init`/`b_read_time` direct negative/boundary tests, no `gmtime_r` failure seam, no midnight-wrap boundary harness beyond interval check |
| `tests/test-edge-cases.c` | unit/block/utils | NULL/empty arg smoke, interval modified, disk valid path, consecutive time calls, procfs iterator, `u_strtoull10`, `b_cpu_energy_diff`, `b_proc_value_getull`, utils boundary matrix | Mostly positive/smoke; no direct negative/boundary for most block writers, no filesystem/error injection, no procfs read/exist/path/name-match direct tests |
| `tests/test-stress.c` | stress/signal | signal mask accumulation, fork/kill smoke against real binary, mock signal edge cases | Uses mimic/local handlers instead of production `g_handler_sig*` where possible; depends on built binary/setcap; no stdout assertions; no scheduler integration |
| `tests/test-run` | smoke wrapper | runs `tests/test-run-bin -p >/dev/null` | Discards stdout, no cleanup trap, no expected-output contract, no temp artifacts management |
| `tests/test-stress-run` | wrapper | runs stress bin | `set -e` makes final FAIL branch unreachable; cleanup only removes bin |
| `tests/test-edge-cases-run` | wrapper | runs edge bin | `set -e` makes final FAIL branch unreachable; cleanup only removes bin |
| `tests/bench-blocks.c` | benchmark | dispatch microbenchmark AoS/SoA variants | Not a correctness test; keep separate from `test-*` correctness gates |

## Test File Plan

| Planned file | Purpose | Hermeticity | Notes |
|---|---|---|---|
| `tests/test-utils.c` | Direct unit tests for `utils.h` contracts | full | Replaces/extends utils coverage from edge-cases; keeps edge-cases focused on block/procfs regressions or trims duplication after migration |
| `tests/test-procfs.c` | Direct procfs/parser/fs helper tests | full, temp files/dirs | Covers iter/value/read/name/exist/pid-path; no `/proc` dependency except optional gated smoke |
| `tests/test-path.c` | `path_sysfs_resolve` glob/regex/access behavior | full, temp sysfs-like tree | Uses temp dirs and `PATH_MAX`-safe fixtures |
| `tests/test-scheduler.c` | Scheduler core: init, getcmds, sig dispatch, ticks, deadline, sleep | full, clock/pselect seams | Compile with `-DTEST=1` as needed; stub time/pselect/X/write |
| `tests/test-output.c` | Status composition and output contracts | full, fake write/X11 seam | Captures stdout bytes and X11 property calls |
| `tests/test-signals.c` | Production signal handlers/init behavior | full/process-local | Directly exercises `g_handler_sig`, `g_handler_term` seam, `g_handler_restart`, `g_init_signals`, `g_sigaction`/`g_sig_block` wrappers where observable |
| `tests/test-blocks-time.c` | `blocks/time.c` direct + boundary | full, TZ/env fork isolation | Extends existing `test-time.c` cases; may supersede `test-time.c` or keep as shim |
| `tests/test-blocks-disk.c` | disk/statvfs/path cache behavior | full, temp mountpoints/fake statvfs seam | No reliance on host disk usage values except optional smoke |
| `tests/test-blocks-ram.c` | meminfo parse/cache writers | full, temp meminfo fixtures/fd seam | Covers missing keys, malformed values, cache refresh |
| `tests/test-blocks-cpu.c` | cpu usage/power/temp/energy | full, temp procfs/sysfs/rapl fixtures | Covers wrap, zero delta, missing files, short reads |
| `tests/test-blocks-proc.c` | webcam/obs/proc-exist block behaviors | full, fake `/proc` tree via seam/chroot-like path injection | OBS compile-fix prerequisite noted |
| `tests/test-blocks-temp-cat-shell.c` | temp/cat/shell block contracts | full, temp files/fake popen seam | `b_write_shell` uses command seam or controlled script fixture; no network |
| `tests/test-blocks-audio.c` | ALSA/audio wrappers | mostly mocked; real ALSA gated | Default unit tests mock ALSA API; optional hardware smoke skipped cleanly |
| `tests/test-blocks-gpu.c` | NVML/nvspeed GPU wrappers | mostly mocked; real CUDA gated | Mock NVML symbols/dlopen seam; no dependency on installed GPU |
| `tests/test-main.c` | `main`/CLI/X11-vs-stdout selection and init failure paths | full, seams | Uses `-DTEST`/stubbed loop to avoid infinite run |
| `tests/test-integration-stdout.c` | End-to-end stdout contract for `dwmblocks-fast -p` | hermetic where possible | Runs binary with controlled block config/fixtures; asserts exact/structured stdout lines, not discarded output |
| `tests/test-integration-signals.c` | Real process signal delivery to production binary/handlers | integration, skips if binary/signals unavailable | Uses direct production handlers in-process where possible; fork/exec only for process-bound checks |
| `tests/test-integration-x11.c` | X11 root-window name updates | gated/hermetic with Xvfb | Skip cleanly if Xvfb/X11 libs unavailable; assert WM_NAME changes |

## Wrapper Fix Plan

| Wrapper | Current problem | Planned fix | Assertion |
|---|---|---|---|
| `tests/test-run` | no cleanup trap, discards stdout, exit-code only | add `set -eu` (or explicit checks), `tmpdir=$(mktemp -d)`, `trap 'rm -rf "$tmpdir"' EXIT INT TERM`, capture stdout/stderr to files, compare against expected contract or golden pattern | fail if output missing newline/expected prefix/format; fail on unexpected stderr; print concise diagnostics on mismatch |
| `tests/test-stress-run` | `set -e` makes FAIL branch unreachable | capture exit code under `set +e`/`if ! cmd; then ret=$?; ... fi`, keep trap cleanup | assert pass/fail message and propagated exit code; keep binary cleanup |
| `tests/test-edge-cases-run` | `set -e` makes FAIL branch unreachable | same pattern as stress wrapper | assert pass/fail message and propagated exit code |
| all wrappers | no artifact isolation | write transient logs under `tests/build/logs/` or `mktemp`; never leave `*-bin` except intentional build outputs cleaned by target | verify cleanup in trap |

## Integration Test Improvement Plan

1. **Replace discarded stdout smoke**: `test-run` becomes `test-integration-stdout.c` driver or a wrapper that captures stdout and validates line structure (`G_STATUS_PAD_LEFT ... G_STATUS_PAD_RIGHT\n`), field count/order sanity, and no NUL/garbage before newline.
2. **Use direct production handlers in-process**: signal tests should call/install production `g_handler_sig`, `g_handler_restart`, `g_handler_term` seam where safe; fork/exec integration only for behaviors requiring process signal delivery, pselect wakeup, or binary CLI.
3. **No mimic-only signal logic**: keep mimic tests only as regression characterization, then migrate assertions to production functions compiled from `dwmblocks-fast.c` or a dedicated test shim exposing statics.
4. **Hermetic fixtures**: provide temp fake procfs/sysfs trees and path/env overrides (`FAKE_PROC`, `FAKE_SYS`, `FAKE_STATVFS` seam) so integration tests do not depend on host CPU/RAM/GPU/OBS state.
5. **X11 integration**: run under `xvfb-run -a` when available; assert `XGetWindowProperty(WM_NAME)` contains composed status after one iteration; skip with reason otherwise.
6. **Output contracts**: every integration test asserts both process result and observable output/state: stdout bytes, file contents, X property, or signal-mask-driven state transitions.

## Per-Function Contract Matrix

Legend: **P**=positive, **N**=negative/error, **B**=boundary. "Planned test file" is the exact file to add/extend.

| Anchor | Function | Module | P | N | B | Planned test file |
|---|---|---|---|---|---|---|
| `spec_g_getcmd` | `g_getcmd` | `dwmblocks-fast.c` | returns writer end pointer; writes into provided row buffer | writer returns NULL propagates as NULL | `dst_size == sizeof(g_statusblocks[0])` passed; empty write returns `dst` | `tests/test-scheduler.c` |
| `spec_compare_interval_and_signal` | `compare_interval_and_signal` | `dwmblocks-fast.c` | interval ordering | N/A (total comparator) | equal interval compares signal; equal both returns 0; qsort stability expectation not assumed | `tests/test-status.c` |
| `spec_b_init` | `b_init` | `dwmblocks-fast.c` | copies valid block fields; sets sleeps/wake_min=0 | NULL func -> DIE/-1; signal > G_SIGNAL_MAX -> DIE/-1; pad too long -> DIE/-1 | max pad length == row-1; signal==G_SIGNAL_MAX accepted; interval 0 preserved in B_INTERVAL? verify contract | `tests/test-scheduler.c` |
| `spec_g_getcmds_init` | `g_getcmds_init` | `dwmblocks-fast.c` | initializes status prefix, sorts blocks, initializes B_* arrays, tostatus permutation | N/A; relies on b_init validation | interval 0 mapped to USHRT_MAX before sort; OBS on before recording after sort | `tests/test-status.c` |
| `spec_g_internal_getcmds` | `g_internal_getcmds` | `dwmblocks-fast.c` | tick path renders due blocks; updates status cache; recalculates g_wake_min | writer NULL -> DIE/-1; writer returns NULL -> DIE/-1 | use_signal skips non-matching; matching signal renders even if sleeping; sleep rewritten by writer used for wake_min; unchanged content no dirty bump | `tests/test-scheduler.c` |
| `spec_g_getcmds` | `g_getcmds` | `dwmblocks-fast.c` | periodic pass renders due zero-sleep blocks | propagates internal DIE/-1 | all non-due blocks only affect wake_min | `tests/test-scheduler.c` |
| `spec_g_getcmds_sig` | `g_getcmds_sig` | `dwmblocks-fast.c` | signal pass renders matching block and updates wake_min | propagates internal DIE/-1 | non-matching signal visits all blocks but renders none; signal block rewrites interval | `tests/test-scheduler.c` |
| `spec_g_sigaction` | `g_sigaction` | `dwmblocks-fast.c` | installs handler with SA_RESTART and full mask | sigfillset/sigaction failure -> DIE/-1 | handler for SIGTERM/SIGHUP/SIGINT/RT signals installable | `tests/test-signals.c` |
| `spec_g_sig_block` | `g_sig_block` | `dwmblocks-fast.c` | blocks sigset_rt | sigprocmask failure observable via seam | empty/initialized sigset_rt behavior | `tests/test-signals.c` |
| `spec_g_init_signals` | `g_init_signals` | `dwmblocks-fast.c` | initializes empty/rt sets, installs handlers, blocks RT | sigaddset/sigaction failure -> DIE/-1; target_sig > SIGRTMAX -> DIE/-1 | B_SIGNAL==0 ignored; max valid signal accepted; HAVE_RT_SIGNALS path gated | `tests/test-signals.c` |
| `spec_g_status_get` | `g_status_get` | `dwmblocks-fast.c` | composes pads+rows; fast path single unchanged-length row; slow path multi/len-change | N/A | empty rows contribute nothing; g_status_start_idx reset to UINT_MAX; buffer bounds < G_STATUSLEN | `tests/test-output.c` |
| `spec_g_mono_ns` | `g_mono_ns` | `dwmblocks-fast.c` | returns monotonic ns | clock_gettime failure seam -> defined behavior | large tv_sec/tv_nsec conversion; nonzero | `tests/test-scheduler.c` |
| `spec_g_ticks_advance` | `g_ticks_advance` | `dwmblocks-fast.c` | advances g_time/rem_ns and decrements sleeps | N/A | secs==0 no-op; remainder carry across passes; sleep clamps to 0; large delta catch-up | `tests/test-scheduler.c` |
| `spec_g_next_deadline` | `g_next_deadline` | `dwmblocks-fast.c` | deadline = last_ns-rem_ns+(wake_min+1)*1e9 | N/A | wake_min==0 nearest 1s; large wake_min arithmetic; signal pass recomputation unchanged | `tests/test-scheduler.c` |
| `spec_g_sleep_till` | `g_sleep_till` | `dwmblocks-fast.c` | sleeps until deadline returns 0 | EINTR/pselect -1 returns 1 | now>=deadline returns 0 immediately; subsecond remainder; deadline unchanged after early return | `tests/test-scheduler.c` |
| `spec_g_XStoreNameLen` | `g_XStoreNameLen` | `dwmblocks-fast.c` | sets WM_NAME with explicit len | XChangeProperty failure returns error | len==0; len!=strlen; UTF-8 bytes | `tests/test-output.c` |
| `spec_g_init_x11` | `g_init_x11` | `dwmblocks-fast.c` | caches display/screen/root | XOpenDisplay NULL -> DIE/-1 | DefaultScreen/RootWindow obtained from mock display | `tests/test-output.c` |
| `spec_g_status_write_x11` | `g_status_write_x11` | `dwmblocks-fast.c` | calls XStoreNameLen + XFlush | X flush/store failure surfaced by seam | empty status; long status | `tests/test-output.c` |
| `spec_g_status_write_stdout` | `g_status_write_stdout` | `dwmblocks-fast.c` | appends newline and writes exact bytes | short write/ -1 -> DIE/-1 | status_len==0 writes "\n"; final buffer has headroom in G_STATUSLEN | `tests/test-output.c` |
| `spec_g_status_write` | `g_status_write` | `dwmblocks-fast.c` | composes, dispatches stdout/X11, resets changed flags/len | destination write failure -> DIE/-1 | changed flags cleared only on success; g_status_str_len updated | `tests/test-output.c` |
| `spec_g_paths_sysfs_resolve` | `g_paths_sysfs_resolve` | `dwmblocks-fast.c` | rewrites stale /sys arg to malloc'd resolved path | resolve NULL -> DIE/-1 | non-/sys arg untouched; existing path untouched; resolved path pointer replacement | `tests/test-path.c` |
| `spec_g_status_init` | `g_status_init` | `dwmblocks-fast.c` | resolves paths, inits X11, init cmds/signals | any sub-init -1 -> DIE/-1 | USE_X11 vs non-X11 path selection | `tests/test-main.c` |
| `spec_g_status_cleanup` | `g_status_cleanup` | `dwmblocks-fast.c` | closes X display when USE_X11 | cleanup on NULL display guarded | non-X11 no-op | `tests/test-main.c` |
| `spec_g_status_mainloop` | `g_status_mainloop` | `dwmblocks-fast.c` | services signal mask, runs tick pass, writes status, sleeps | g_getcmds/g_getcmds_sig/g_status_write -1 -> DIE/-1 | TEST single iteration returns 0; restart flag reinit; mask read-and-clear atomicity | `tests/test-scheduler.c` |
| `spec_g_handler_sig_dummy` | `g_handler_sig_dummy` | `dwmblocks-fast.c` | writes formatted unknown signal message | write failure ignored best-effort | negative/large signum formatting; async-signal-safe path only | `tests/test-signals.c` |
| `spec_g_handler_sig` | `g_handler_sig` | `dwmblocks-fast.c` | ORs bit for valid user signal | out-of-range ignored | sig_num==0 ignored; sig_num==G_SIGNAL_MAX accepted; multiple bits accumulate | `tests/test-signals.c` |
| `spec_g_handler_term` | `g_handler_term` | `dwmblocks-fast.c` | writes exit message and _Exit | N/A | SIGTERM/SIGINT both callable; async-signal-safe | `tests/test-signals.c` |
| `spec_g_handler_restart` | `g_handler_restart` | `dwmblocks-fast.c` | sets all-bits mask and g_restart | N/A | idempotent repeated signal; read-and-clear in mainloop observes restart | `tests/test-signals.c` |
| `spec_main` | `main` | `dwmblocks-fast.c` | parses -p, inits, runs, cleans up, returns 0 | init/mainloop failure -> EXIT_FAILURE | multiple args; -p selects stdout; non-X11 assignment behavior noted/gated | `tests/test-main.c` |
| `spec_u_ulltoa_p` | `u_ulltoa_p` | `utils.h` | converts 0, UINT_MAX, ULLONG_MAX | N/A | max 20 digits; returns end pointer at NUL; buffer contents exact | `tests/test-utils.c` |
| `spec_u_utoa_p` | `u_utoa_p` | `utils.h` | converts unsigned ints | N/A | 0 and UINT_MAX | `tests/test-utils.c` |
| `spec_u_utoa_le2_p` | `u_utoa_le2_p` | `utils.h` | formats 0-99 | N/A | 0,9,10,99; width 1/2 | `tests/test-utils.c` |
| `spec_u_utoa_le3_p` | `u_utoa_le3_p` | `utils.h` | formats 0-999 | N/A (assert in debug for >999) | 0,9,10,99,100,999; no 4-digit write | `tests/test-utils.c` |
| `spec_u_isdigit` | `u_isdigit` | `utils.h` | '0'-'9' true | '/', ':' false | unsigned char boundary; EOF-like int values | `tests/test-utils.c` |
| `spec_u_strtoull10` | `u_strtoull10` | `utils.h` | parses decimal run | stops at non-digit | empty string -> 0,endp==p; full 64-bit value; leading zeros | `tests/test-utils.c` |
| `spec_u_strtou10` | `u_strtou10` | `utils.h` | parses uint range | stops at non-digit | UINT_MAX boundary; overflow behavior documented/asserted by contract tests | `tests/test-utils.c` |
| `spec_u_atoull10` | `u_atoull10` | `utils.h` | parses leading digits ignoring endp | non-digit prefix gives 0 | 64-bit max | `tests/test-utils.c` |
| `spec_u_atou10` | `u_atou10` | `utils.h` | parses leading digits | non-digit prefix gives 0 | UINT_MAX | `tests/test-utils.c` |
| `spec_u_stpcpy_len` | `u_stpcpy_len` | `utils.h` | copies n bytes, NUL terminates, returns end | N/A | n==0; embedded NUL bytes copied; dest has NUL at n | `tests/test-utils.c` |
| `spec_u_mempcpy` | `u_mempcpy` | `utils.h` | copies n bytes and returns dst+n | N/A | n==0; overlap not required; binary bytes | `tests/test-utils.c` |
| `spec_u_stpcpy` | `u_stpcpy` | `utils.h` | copies string and returns terminator | N/A | empty string; long string | `tests/test-utils.c` |
| `spec_u_strstr_len` | `u_strstr_len` | `utils.h` | finds needle in haystack | returns NULL when absent | needle at start/end; empty needle behavior; hs_len/ne_len respected in memmem path | `tests/test-utils.c` |
| `spec_u_humanize` | `u_humanize` | `utils.h` | scales bytes to K/M/G/T/P/E | N/A | boundaries at powers of 1024; below KiB returns '\0' and leaves size | `tests/test-utils.c` |
| `spec_u_write_humanized` | `u_write_humanized` | `utils.h` | formats scaled value + unit | N/A | 0,1023,1024,MiB,GiB,TiB boundaries; end pointer at NUL | `tests/test-utils.c` |
| `spec_path_sysfs_resolve` | `path_sysfs_resolve` | `path.h` | resolves stale hwmon/thermal glob to malloc'd existing path | glob/regexec failure -> NULL; GLOB_NOMATCH -> NULL | existing file returns original pointer; no match; multiple matches deterministic first; PATH_MAX/NAME_MAX bounds | `tests/test-path.c` |
| `spec_b_proc_iter_init` | `b_proc_iter_init` | `blocks/procfs.c` | initializes iter pointers/len | N/A | zero len; NULL buf with zero len guarded by caller contract | `tests/test-procfs.c` |
| `spec_b_proc_value_get` | `b_proc_value_get` | `blocks/procfs.c` | returns pointer to value for key | missing key -> NULL | key at start/middle/end; delimiter variations | `tests/test-procfs.c` |
| `spec_b_proc_value_getull` | `b_proc_value_getull` | `blocks/procfs.c` | parses integer value after key | missing key -> (ull)-1 | value with spaces/KiB suffix; late key; 64-bit value | `tests/test-procfs.c` |
| `spec_b_proc_read_filefd` | `b_proc_read_filefd` | `blocks/procfs.c` | preads full/partial file, NUL terminates | fd -1/read error -> -1 | zero-size dst behavior; short read; offset 0 | `tests/test-procfs.c` |
| `spec_b_proc_read_file` | `b_proc_read_file` | `blocks/procfs.c` | opens, reads, closes, NUL terminates | open/read/close failure -> -1 | empty file; large file truncated to dst_size-1 | `tests/test-procfs.c` |
| `spec_b_proc_pid_path` | `b_proc_pid_path` | `blocks/procfs.c` | builds `/proc/<pid>/...` | N/A | pid 0/max uint; suffix empty; buffer sized exactly | `tests/test-procfs.c` |
| `spec_b_proc_name_match` | `b_proc_name_match` | `blocks/procfs.c` | matches comm/status name | non-match -> 0 | newline/whitespace boundaries; prefix-only not match | `tests/test-procfs.c` |
| `spec_b_proc_exist_at` | `b_proc_exist_at` | `blocks/procfs.c` | returns 1/0/-1 based on file contents | read/open error -> -1 | comm vs status path; name longer than buffer | `tests/test-procfs.c` |
| `spec_b_proc_iter_next` | `b_proc_iter_next` | `blocks/procfs.c` | yields key/value pairs | returns 0 at end | skips no-delimiter/empty lines; trims spaces; trailing no newline | `tests/test-procfs.c` |
| `spec_b_proc_exist` | `b_proc_exist` | `blocks/procfs.c` | finds pid by scanning /proc | opendir/read errors -> (uint)-1 | no match -> 0; first/last entry; non-numeric dirs ignored | `tests/test-procfs.c` |
| `spec_b_audio_alsa_cleanup_one` | `b_audio_alsa_cleanup_one` | `blocks/audio-alsa.c` | closes/free ALSA handles safely | double-cleanup safe | NULL fields no-op; partial init state | `tests/test-blocks-audio.c` |
| `spec_b_audio_alsa_cleanup` | `b_audio_alsa_cleanup` | `blocks/audio-alsa.c` | cleans both speaker/mic | N/A | idempotent | `tests/test-blocks-audio.c` |
| `spec_b_audio_alsa_err` | `b_audio_alsa_err` | `blocks/audio-alsa.c` | prints snd_strerror and cleans up | N/A | err==0/negative; writes stderr | `tests/test-blocks-audio.c` |
| `spec_b_audio_alsa_init_internal` | `b_audio_alsa_init_internal` | `blocks/audio-alsa.c` | opens mixer, attaches, registers, loads, finds selem | any ALSA call failure -> -1 and cleanup | playback/capture direction; missing selem | `tests/test-blocks-audio.c` |
| `spec_b_audio_alsa_init` | `b_audio_alsa_init` | `blocks/audio-alsa.c` | initializes descriptor by its card/direction | propagates -1 | reinit after cleanup; already initialized behavior | `tests/test-blocks-audio.c` |
| `spec_b_read_audio_alsa_vol` | `b_read_audio_alsa_vol` | `blocks/audio-alsa.c` | returns 0-100 | ALSA errors -> -1 | min==max; rounding/clamp boundaries 0/100 | `tests/test-blocks-audio.c` |
| `spec_b_read_audio_alsa_muted` | `b_read_audio_alsa_muted` | `blocks/audio-alsa.c` | returns 0 or 1 | error -> -1 | playback/capture switch mute query | `tests/test-blocks-audio.c` |
| `spec_b_read_mic_vol` | `b_read_mic_vol` | `blocks/audio-alsa.c` | delegates to mic descriptor | propagates -1 | uninitialized mic lazy-init | `tests/test-blocks-audio.c` |
| `spec_b_read_speaker_vol` | `b_read_speaker_vol` | `blocks/audio-alsa.c` | delegates to speaker descriptor | propagates -1 | lazy-init | `tests/test-blocks-audio.c` |
| `spec_b_read_mic_muted` | `b_read_mic_muted` | `blocks/audio-alsa.c` | delegates to mic descriptor | propagates -1 | muted/unmuted | `tests/test-blocks-audio.c` |
| `spec_b_read_speaker_muted` | `b_read_speaker_muted` | `blocks/audio-alsa.c` | delegates to speaker descriptor | propagates -1 | muted/unmuted | `tests/test-blocks-audio.c` |
| `spec_b_write_speaker_vol` | `b_write_speaker_vol` | `blocks/audio.c` | writes icon+percent | ALSA failure sets backoff interval and returns safe placeholder/empty per contract | muted vs unmuted icon; interval backoff value; 0/100 vol | `tests/test-blocks-audio.c` |
| `spec_b_write_mic_vol` | `b_write_mic_vol` | `blocks/audio.c` | writes icon+percent | ALSA failure backoff | muted/unmuted; 0/100; interval set | `tests/test-blocks-audio.c` |
| `spec_b_write_mic_exists` | `b_write_mic_exists` | `blocks/audio.c` | writes name when present | read failure -> DIE/NULL per contract | empty cards file; name at start/end; no match returns dst unchanged | `tests/test-blocks-audio.c` |
| `spec_b_write_cat` | `b_write_cat` | `blocks/cat.c` | writes first line of file | open/read failure -> DIE/NULL | empty file; no newline; long first line truncation; NUL termination | `tests/test-blocks-temp-cat-shell.c` |
| `spec_b_cpu_init` | `b_cpu_init` | `blocks/cpu.c` | opens CPU file fd and caches it | open failure -> -1 | repeated init returns cached fd; invalid path | `tests/test-blocks-cpu.c` |
| `spec_b_read_cpu_usage` | `b_read_cpu_usage` | `blocks/cpu.c` | computes percentage from /proc/stat deltas | read/parse failure -> -1 | first sample baseline; zero total delta; 0-100 clamp | `tests/test-blocks-cpu.c` |
| `spec_b_cpu_energy_diff` | `b_cpu_energy_diff` | `blocks/cpu.c` | normal delta | N/A | equal->0; wrap-around uses max_range; never negative; delta <= max_range | `tests/test-edge-cases.c` |
| `spec_b_read_cpu_usage_power` | `b_read_cpu_usage_power` | `blocks/cpu.c` | computes watts from RAPL energy delta | missing file/read failure -> -1 | wrap; zero interval/delta; large counter | `tests/test-blocks-cpu.c` |
| `spec_b_write_cpu_usage` | `b_write_cpu_usage` | `blocks/cpu.c` | renders integer percent | read failure -> DIE/NULL | 0/100; single/double/triple digits | `tests/test-blocks-cpu.c` |
| `spec_b_write_cpu_usage_power` | `b_write_cpu_usage_power` | `blocks/cpu.c` | renders watts | read failure -> DIE/NULL | >999W uses u_utoa_p; 0W | `tests/test-blocks-cpu.c` |
| `spec_b_write_cpu_temp` | `b_write_cpu_temp` | `blocks/cpu.c` | renders temp from sysfs path/fd | missing sensor/file -> placeholder or DIE per contract | short read; malformed; millidegree trimming | `tests/test-blocks-cpu.c` |
| `spec_b_fd_init` | `b_fd_init` | `blocks/disk.c` | lazily opens and caches fd | open failure -> -1 | repeated call returns cached fd; fd slot already set | `tests/test-blocks-disk.c` |
| `spec_b_mountpoint_getfd` | `b_mountpoint_getfd` | `blocks/disk.c` | returns fd for `/` and `/home` | unsupported mountpoint -> 0 or -1 per contract | unknown mountpoint; same mountpoint twice cached | `tests/test-blocks-disk.c` |
| `spec_b_read_statvfs` | `b_read_statvfs` | `blocks/disk.c` | refreshes cache on time/mountpoint change | fstatvfs failure -> -1 | same tick same mountpoint cached; different mountpoint refresh; pointer-identity caveat | `tests/test-blocks-disk.c` |
| `spec_b_read_disk_usage_percent` | `b_read_disk_usage_percent` | `blocks/disk.c` | computes used percent | statvfs failure -> -1 | zero/near-full filesystem; rounding | `tests/test-blocks-disk.c` |
| `spec_b_write_disk_usage_free` | `b_write_disk_usage_free` | `blocks/disk.c` | renders humanized free bytes | read failure -> DIE/NULL | KiB/MiB/GiB/TiB boundaries | `tests/test-blocks-disk.c` |
| `spec_b_write_disk_usage_percent` | `b_write_disk_usage_percent` | `blocks/disk.c` | renders used percent | read failure -> DIE/NULL | 0%/100%; 1-3 digits | `tests/test-blocks-disk.c` |
| `spec_b_gpu_cleanup` | `b_gpu_cleanup` | `blocks/gpu-nvidia.c` | shuts down NVML and frees buffers | cleanup safe if uninitialized | idempotent | `tests/test-blocks-gpu.c` |
| `spec_b_gpu_err` | `b_gpu_err` | `blocks/gpu-nvidia.c` | logs NVML error and cleans up | N/A | null/unknown error string | `tests/test-blocks-gpu.c` |
| `spec_b_gpu_nvmlDeviceGetTemperature` | `b_gpu_nvmlDeviceGetTemperature` | `blocks/gpu-nvidia.c` | reads temperature via selected NVML API | NVML failure -> -1 | versioned vs legacy path gated | `tests/test-blocks-gpu.c` |
| `spec_b_gpu_init` | `b_gpu_init` | `blocks/gpu-nvidia.c` | initializes NVML and device handles | NVML init/enumeration failure -> -1 | zero devices; repeated init | `tests/test-blocks-gpu.c` |
| `spec_b_gpu_read_temp` | `b_gpu_read_temp` | `blocks/gpu-nvidia.c` | reads cached temp | NVML failure -> -1 | first read caches; device index boundary | `tests/test-blocks-gpu.c` |
| `spec_b_gpu_read_usage` | `b_gpu_read_usage` | `blocks/gpu-nvidia.c` | reads utilization percent | NVML failure -> -1 | 0/100 | `tests/test-blocks-gpu.c` |
| `spec_b_gpu_read_usage_vram` | `b_gpu_read_usage_vram` | `blocks/gpu-nvidia.c` | computes vram percent | NVML failure -> -1 | zero total guarded; 0/100 | `tests/test-blocks-gpu.c` |
| `spec_b_gpu_read_usage_power` | `b_gpu_read_usage_power` | `blocks/gpu-nvidia.c` | reads watts | NVML failure -> -1 | milliwatt conversion; 0W | `tests/test-blocks-gpu.c` |
| `spec_b_write_gpus` | `b_write_gpus` | `blocks/gpu-nvidia.c` | aggregates metric across devices | init/read failure -> DIE/NULL | zero devices; max_digits clamp; mixed device values | `tests/test-blocks-gpu.c` |
| `spec_b_write_gpu_temp` | `b_write_gpu_temp` | `blocks/gpu-nvidia.c` | renders temp from nvspeed/NVML | read failure -> placeholder/DIE per contract | nvspeed file present/missing fallback | `tests/test-blocks-gpu.c` |
| `spec_b_write_gpu_usage` | `b_write_gpu_usage` | `blocks/gpu-nvidia.c` | renders aggregate usage | failure -> DIE/NULL | 0/100 | `tests/test-blocks-gpu.c` |
| `spec_b_write_gpu_usage_vram` | `b_write_gpu_usage_vram` | `blocks/gpu-nvidia.c` | renders aggregate vram usage | failure -> DIE/NULL | 0/100 | `tests/test-blocks-gpu.c` |
| `spec_b_write_gpu_usage_power` | `b_write_gpu_usage_power` | `blocks/gpu-nvidia.c` | renders aggregate watts | failure -> DIE/NULL | >999W boundary | `tests/test-blocks-gpu.c` |
| `spec_b_write_obs` | `b_write_obs` | `blocks/obs.c` | renders icon when process exists; caches pid | b_proc_exist -1 -> NULL; b_proc_exist_at -1 -> DIE/NULL | pid_cache==0 not found; stale pid clears cache; recording follows open pid interval; obs syntax fix prerequisite | `tests/test-blocks-proc.c` |
| `spec_b_write_obs_on` | `b_write_obs_on` | `blocks/obs.c` | renders OBS on/off icon | propagates errors | interval set to INTERVAL_OBS_ON; uses b_obs_open_pid | `tests/test-blocks-proc.c` |
| `spec_b_write_obs_recording` | `b_write_obs_recording` | `blocks/obs.c` | renders recording icon | propagates errors | depends on open pid cache ordering; interval behavior | `tests/test-blocks-proc.c` |
| `spec_value_get` | `value_get` | `blocks/procfs.c` | finds key token in buffer | missing -> NULL | delimiter at EOL; key near end; repeated keys first match | `tests/test-procfs.c` |
| `spec_b_ram_init` | `b_ram_init` | `blocks/ram.c` | opens /proc/meminfo fd | open failure -> -1 | repeated init cached | `tests/test-blocks-ram.c` |
| `spec_b_meminfo_read` | `b_meminfo_read` | `blocks/ram.c` | refreshes meminfo once per tick | read failure -> DIE/-1 | same g_time cached no read; g_time change refresh | `tests/test-blocks-ram.c` |
| `spec_b_read_ram_usage_percent` | `b_read_ram_usage_percent` | `blocks/ram.c` | computes used percent | missing MemTotal/MemAvailable -> DIE/-1 | 0/100 clamp; integer truncation | `tests/test-blocks-ram.c` |
| `spec_b_read_ram_usage_available` | `b_read_ram_usage_available` | `blocks/ram.c` | returns MemAvailable bytes | missing key -> DIE/(ull)-1 | KiB to bytes multiplication; large value | `tests/test-blocks-ram.c` |
| `spec_b_write_ram_usage_percent` | `b_write_ram_usage_percent` | `blocks/ram.c` | renders percent | read failure -> DIE/NULL | 1-3 digits | `tests/test-blocks-ram.c` |
| `spec_b_write_ram_usage_available` | `b_write_ram_usage_available` | `blocks/ram.c` | renders humanized available RAM | read failure -> DIE/NULL | KiB/MiB/GiB boundaries | `tests/test-blocks-ram.c` |
| `spec_b_write_shell` | `b_write_shell` | `blocks/shell.c` | executes command and writes first line | popen/read/pclose failure -> DIE/NULL | empty output; newline trimming; NUL termination; dst_size==0 contract violation guarded by test as negative/skip | `tests/test-blocks-temp-cat-shell.c` |
| `spec_b_write_temp_placeholder` | `b_write_temp_placeholder` | `blocks/temp.c` | writes "?" | N/A | returns dst+1; NUL terminated | `tests/test-blocks-temp-cat-shell.c` |
| `spec_b_temp_format` | `b_temp_format` | `blocks/temp.c` | formats millidegree string | short read returns placeholder | read_sz==3 boundary; trailing newline; no newline; negative/short read | `tests/test-blocks-temp-cat-shell.c` |
| `spec_b_write_tempfd_internal` | `b_write_tempfd_internal` | `blocks/temp.c` | preads fd and formats | bad fd -> placeholder via format path | offset 0 pread; short read; dst_size ignored | `tests/test-blocks-temp-cat-shell.c` |
| `spec_b_write_temp_internal` | `b_write_temp_internal` | `blocks/temp.c` | opens, reads, closes, formats | open/close/read failure -> placeholder | short read <=3 -> placeholder; valid millidegree | `tests/test-blocks-temp-cat-shell.c` |
| `spec_b_write_temp` | `b_write_temp` | `blocks/temp.c` | wrapper returns formatted temp | propagates placeholder behavior | interval ignored; dst_size ignored | `tests/test-blocks-temp-cat-shell.c` |
| `spec_b_write_tempfd` | `b_write_tempfd` | `blocks/temp.c` | wrapper returns formatted temp | propagates placeholder behavior | interval ignored | `tests/test-blocks-temp-cat-shell.c` |
| `spec_b_time_init` | `b_time_init` | `blocks/time.c` | returns UTC offset seconds east | time/localtime failure -> -1 | TZ east/west; DST environment isolated | `tests/test-blocks-time.c` |
| `spec_b_read_time` | `b_read_time` | `blocks/time.c` | returns gmtime_r tm adjusted by cached offset | time failure/offset init failure -> NULL | first-call caches utc_off; subsequent calls reuse; fork isolation for cache | `tests/test-blocks-time.c` |
| `spec_b_write_time` | `b_write_time` | `blocks/time.c` | renders 12-hour time and next-minute interval | b_read_time NULL -> DIE/NULL | 00:xx AM, 12:xx PM, 13:xx PM; interval 60-sec | `tests/test-blocks-time.c` |
| `spec_b_write_date` | `b_write_date` | `blocks/time.c` | renders date and clamps next-day interval | b_read_time NULL -> DIE/NULL | month/day boundaries; interval clamp to USHRT_MAX; leap year via tm oracle | `tests/test-blocks-time.c` |
| `spec_b_write_webcam_on` | `b_write_webcam_on` | `blocks/webcam.c` | writes icon when uvcvideo present | read failure -> DIE/NULL | no match returns dst unchanged; empty file; match at boundary | `tests/test-blocks-proc.c` |
| `spec_w_cpu` | `w_cpu` | `tests/bench-blocks.c` | writes stub and sets interval | N/A | deterministic output; returns dst+2 | `tests/test-bench-contract.c` (optional, low priority) |
| `spec_w_time` | `w_time` | `tests/bench-blocks.c` | writes stub and sets interval | N/A | deterministic | `tests/test-bench-contract.c` |
| `spec_w_disk` | `w_disk` | `tests/bench-blocks.c` | writes stub and sets interval | N/A | deterministic | `tests/test-bench-contract.c` |
| `spec_w_date` | `w_date` | `tests/bench-blocks.c` | writes stub and sets interval | N/A | deterministic | `tests/test-bench-contract.c` |
| `spec_w_icon_off` | `w_icon_off` | `tests/bench-blocks.c` | writes empty string | N/A | returns dst; interval set | `tests/test-bench-contract.c` |
| `spec_w_power` | `w_power` | `tests/bench-blocks.c` | writes stub and sets interval | N/A | deterministic | `tests/test-bench-contract.c` |
| `spec_iv_of` | `iv_of` | `tests/bench-blocks.c` | deterministic pattern by index | N/A | i wraps by pattern length | `tests/test-bench-contract.c` |
| `spec_sig_of` | `sig_of` | `tests/bench-blocks.c` | deterministic pattern by index | N/A | i wraps by pattern length | `tests/test-bench-contract.c` |
| `spec_run_aos` | `run_aos` | `tests/bench-blocks.c` | advances sleeps and sink | N/A | zero/one tick; n==0 guard if added | `tests/test-bench-contract.c` |
| `spec_run_soa` | `run_soa` | `tests/bench-blocks.c` | advances sleeps and sink | N/A | zero/one tick | `tests/test-bench-contract.c` |
| `spec_run_soa_mod` | `run_soa_mod` | `tests/bench-blocks.c` | modulo dispatch updates sink | N/A | interval==1 every tick; no mutation of itv/idx | `tests/test-bench-contract.c` |
| `spec_now_ns` | `now_ns` | `tests/bench-blocks.c` | returns monotonic double ns | N/A | non-negative, monotonic in smoke | `tests/test-bench-contract.c` |
| `spec_cmp_u` | `cmp_u` | `tests/bench-blocks.c` | orders doubles ascending | N/A | equal returns 0; NaN not expected | `tests/test-bench-contract.c` |
| `spec_cmp_blk` | `cmp_blk` | `tests/bench-blocks.c` | orders by interval then signal | N/A | equal keys | `tests/test-bench-contract.c` |
| `spec_median` | `median` | `tests/bench-blocks.c` | returns upper-middle after sort | N/A | n==1; even/odd n; in-place reorder | `tests/test-bench-contract.c` |
| `spec_main_bench_blocks` | `main` (bench) | `tests/bench-blocks.c` | runs benchmark and prints medians | bad args handled | rounds default/override; allocations freed | `tests/test-bench-contract.c` |
| `spec_test_null_arg` | `test_null_arg` | `tests/test-edge-cases.c` | passes with NULL arg | failing CHECK increments nfail | N/A | `tests/test-edge-cases.c` |
| `spec_test_empty_arg` | `test_empty_arg` | `tests/test-edge-cases.c` | passes with empty arg | failing CHECK increments nfail | N/A | `tests/test-edge-cases.c` |
| `spec_test_interval_modified` | `test_interval_modified` | `tests/test-edge-cases.c` | interval becomes (0,90] | failing CHECK increments nfail | boundary 1/90 | `tests/test-edge-cases.c` |
| `spec_test_disk_valid_path` | `test_disk_valid_path` | `tests/test-edge-cases.c` | valid "/" returns short percent | failing CHECK increments nfail | 1-3 chars | `tests/test-blocks-disk.c` (make hermetic) |
| `spec_test_consecutive_calls` | `test_consecutive_calls` | `tests/test-edge-cases.c` | same-second output identical | failing CHECK increments nfail | minute boundary retry if needed | `tests/test-blocks-time.c` |
| `spec_test_procfs_iterator` | `test_procfs_iterator` | `tests/test-edge-cases.c` | parses expected key/value sequence | failing CHECK increments nfail | delimiter-less/empty/trailing no newline | `tests/test-procfs.c` |
| `spec_test_u_strtoull10` | `test_u_strtoull10` | `tests/test-edge-cases.c` | parses 64-bit value | failing CHECK increments nfail | > UINT32_MAX | `tests/test-utils.c` |
| `spec_test_cpu_energy_wrap` | `test_cpu_energy_wrap` | `tests/test-edge-cases.c` | wrap-safe delta correct | failing CHECK increments nfail | equal/max_range wrap | `tests/test-blocks-cpu.c` |
| `spec_test_proc_value_get` | `test_proc_value_get` | `tests/test-edge-cases.c` | finds late key and missing key sentinel | failing CHECK increments nfail | tail-window underflow regression | `tests/test-procfs.c` |
| `spec_test_utils_matrix` | `test_utils_matrix` | `tests/test-edge-cases.c` | utility boundary matrix passes | failing CHECK increments nfail | ULLONG_MAX, humanize boundaries | `tests/test-utils.c` |
| `spec_main_edge_cases` | `main` (edge-cases) | `tests/test-edge-cases.c` | returns 0 all pass | returns 1 on any failure | nfail accumulation | `tests/test-edge-cases.c` |
| `spec_test_comparator` | `test_comparator` | `tests/test-status.c` | verifies ordering | CHECK failure increments nfail | tie on interval | `tests/test-status.c` |
| `spec_test_init_layout` | `test_init_layout` | `tests/test-status.c` | verifies sort/permutation/OBS order | CHECK failure increments nfail | signal-only interval mapped to max | `tests/test-status.c` |
| `spec_test_status_builder` | `test_status_builder` | `tests/test-status.c` | verifies slow path composition | CHECK failure increments nfail | empty rows omitted; length bound | `tests/test-output.c` |
| `spec_main_status` | `main` (status) | `tests/test-status.c` | returns 0 all pass | returns 1 on failure | nfail accumulation | `tests/test-status.c` |
| `spec_reset_rt_handlers` | `reset_rt_handlers` | `tests/test-stress.c` | resets RT handlers to SIG_DFL | sigaction failure ignored by current impl; test should assert expected disposition | SIGRTMIN..SIGRTMAX bounds | `tests/test-integration-signals.c` |
| `spec_probe_binary` | `probe_binary` | `tests/test-stress.c` | returns 1 when binary exits 0 | returns 0 on fork/exec/timeout/nonzero | caches result; skips cleanly when missing | `tests/test-integration-signals.c` |
| `spec_handler_signal` | `handler_signal` (test-local) | `tests/test-stress.c` | sets bit for valid signal | ignores invalid | index 0 ignored; max accepted | `tests/test-signals.c` (replace with production handler) |
| `spec_read_and_clear_mask` | `read_and_clear_mask` (test-local) | `tests/test-stress.c` | returns old mask and clears | N/A | concurrent delivery caveat documented | `tests/test-signals.c` |
| `spec_unblock_rt_signals` | `unblock_rt_signals` | `tests/test-stress.c` | unblocks RT set | sigprocmask failure detectable | empty/all-RT set | `tests/test-signals.c` |
| `spec_test_signal_delivery` | `test_signal_delivery` | `tests/test-stress.c` | single and accumulated signals pass | returns 1 on failure | SIGPLUS+0 reserved ignored | `tests/test-signals.c` |
| `spec_run_forkkill` | `run_forkkill` | `tests/test-stress.c` | binary survives signal bursts | returns 1 on unexpected signal/death | skip when probe fails; noise signal outside configured range | `tests/test-integration-signals.c` |
| `spec_test_fork_kill_stress` | `test_fork_kill_stress` | `tests/test-stress.c` | 100x2 signal rounds pass/skip | returns 1 on failure | rounds configurable | `tests/test-integration-signals.c` |
| `spec_test_rapid_resignal` | `test_rapid_resignal` | `tests/test-stress.c` | 50x4 signal rounds pass/skip | returns 1 on failure | multi-signal burst | `tests/test-integration-signals.c` |
| `spec_test_edge_cases` | `test_edge_cases` (stress) | `tests/test-stress.c` | reserved index 0 and top-range accepted | returns failure count | top range clamps to G_SIGNAL_MAX | `tests/test-signals.c` |
| `spec_mock_init` | `mock_init` | `tests/test-stress.c` | initializes mock signals | N/A | fixed 4-entry array | `tests/test-signals.c` |
| `spec_mock_getcmds_sig` | `mock_getcmds_sig` | `tests/test-stress.c` | returns 1 on match, 0 otherwise | out-of-range returns 0 | signal 0 no match | `tests/test-signals.c` |
| `spec_test_mock_edge` | `test_mock_edge` | `tests/test-stress.c` | covers 99/1/0 cases | returns failure count | boundary >G_SIGNAL_MAX | `tests/test-signals.c` |
| `spec_main_stress` | `main` (stress) | `tests/test-stress.c` | runs all stress tests and returns status | returns 1 if any fail | signal mask save/restore | `tests/test-integration-signals.c` |
| `spec_set_tz_east` | `set_tz_east` | `tests/test-time.c` | sets TZ for east offset | setenv failure detectable in hardened test | hour 0/23 | `tests/test-blocks-time.c` |
| `spec_expect_time` | `expect_time` | `tests/test-time.c` | formats expected 12h string | N/A | midnight/noon/13:00 boundaries | `tests/test-blocks-time.c` |
| `spec_case_time_hour` | `case_time_hour` | `tests/test-time.c` | matches writer against oracle | increments nfail after retries exhausted | second>56 skipped; clock tick retry | `tests/test-blocks-time.c` |
| `spec_case_date_content` | `case_date_content` | `tests/test-time.c` | matches date oracle and interval bounds | increments nfail on mismatch/unstable | interval clamp regression; day boundary retry | `tests/test-blocks-time.c` |
| `spec_run_isolated` | `run_isolated` | `tests/test-time.c` | fork child returns isolated pass/fail | fork/wait failure returns 1 | child _Exit code propagation | `tests/test-blocks-time.c` |
| `spec_case_midnight` | `case_midnight` | `tests/test-time.c` | 00:xx -> 12:MM AM | increments nfail | midnight boundary | `tests/test-blocks-time.c` |
| `spec_case_noon` | `case_noon` | `tests/test-time.c` | 12:xx -> 12:MM PM | increments nfail | noon boundary | `tests/test-blocks-time.c` |
| `spec_case_afternoon` | `case_afternoon` | `tests/test-time.c` | 13:xx -> 1:MM PM | increments nfail | PM conversion | `tests/test-blocks-time.c` |
| `spec_main_time` | `main` (time) | `tests/test-time.c` | runs isolated cases; returns 0 on success | returns fail count | summary output | `tests/test-blocks-time.c` |

## Gaps Not Directly in SPECS Anchors (Must Still Test)

| Gap | Planned test file | P | N | B |
|---|---|---|---|---|
| `blocks/procfs.c` static helpers with no anchor but visible behavior (`b_proc_iter_*` has anchor; `value_get` anchored) | `tests/test-procfs.c` | normal parse | malformed/no key | EOL/long lines |
| `utils.h` unanchored macro/inline behavior (`S_LEN`, `LEN`, `MIN/MAX`, `likely/unlikely` wrappers) | `tests/test-utils.c` | compile-time/value checks | N/A | zero/negative signed caveats avoided |
| `g_write_dst` non-X11 assignment note from SPECS | `tests/test-main.c` | X11 build `-p` switches to stdout | non-X11 build should compile cleanly without assignment | build-flag matrix |
| OBS syntax error in dirty tree | `tests/test-blocks-proc.c` | after fix: b_proc_exist -1 returns NULL | before fix: compilation blocked | document as prerequisite, not masked |
| Wrapper scripts unreachable FAIL branches | `tests/test-stress-run`, `tests/test-edge-cases-run` | fail path reports FAIL and exit !=0 | command not found | set -e interaction |
| Integration stdout contract currently discarded by `test-run` | `tests/test-integration-stdout.c`, `tests/test-run` | captures expected status line | malformed/no newline fails | empty status, long status, UTF-8 icons |

## Execution Order

1. Fix wrapper control flow and cleanup traps (shell-only, no C behavior change).
2. Add hermetic unit seams/mocks for clock, pselect, X11, ALSA, NVML, popen, procfs/sysfs fixtures.
3. Implement/extend unit tests by module in dependency order: utils/procfs/path -> scheduler/output/signals -> block units -> integration.
4. Add integration stdout/X11/signal tests with skip-cleanly gates.
5. Run `python3 build.py test` equivalent and targeted suites; record gaps before widening coverage.

## Coverage/Quality Gates

- Every `spec_*` anchor has at least one direct test row and a named planned test file.
- Every new/changed test has at least one non-happy-path assertion (negative or boundary).
- No integration test discards stdout/stderr when validating behavior; capture and assert.
- No test depends on host GPU, real OBS, real webcam, or root-only paths unless explicitly skipped with reason.
- Keep benchmarks (`bench-blocks`) separate from correctness `check`/`test` gates.
