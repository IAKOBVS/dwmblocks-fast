# SPEC-ANALYSIS.md — observed behavior and planned contract semantics

Planning-only document. This file analyzes source behavior and records the *planned* semantics of every inventory item in `FUNCTION-INVENTORY.md`. It deliberately does **not** contain final Doxygen text; paste-ready blocks are in `SPEC-PLAN.md`. No builds were run and no source was modified.

## How to read each entry

Each item lists: **Behavior** (what the code actually does today), **Pre**, **Params**, **Return**, **Post**, **Side effects**, **Threading/reentrancy**, and **Edge cases**. Where `SPECS.md` drafts disagree with the source, the discrepancy is called out as `SPECS.md drift`. "Single-threaded main loop" means all normal calls come from the one `main()` thread; signal handlers are a separate asynchronous context and are called out explicitly.

Global conventions used in the plan:

- Every function contract will carry `@brief`, `@pre`, `@param` for **every** parameter (including `unused`, `dst_size`, and function-pointer parameters), `@return` (including `void; no value.` for void functions), `@post`, `@par Side Effects:`, `@par Threading and Reentrancy:`, `@note`, and a unique `@anchor spec_<function>`.
- Every type/global/macro contract will carry `@brief`, `@pre`, `@post`, both `@par` paragraphs, `@note`, a unique anchor, and explicit `@param N/A` / `@return N/A` lines.
- Feature-gated items (`USE_X11`, `USE_ALSA`, `USE_CUDA`, `USE_NVSPEED`, `HAVE_PROCFS`, `HAVE_POWERCAP`, `HAVE_RT_SIGNALS`, `-DTEST`, `-DDEBUG`) will state the gate in `@note`.
- `DIE(x)` calls `perror` only when `errno != 0`, then `assert(0)`, then evaluates `x`; with `NDEBUG` the `assert` is skipped but `x` still runs. Contracts describe the observable return path (`-1`/`NULL`) and note the debug abort explicitly.

---

## 1. `dwmblocks-fast.c` — functions (F01–F29)

### F01 `g_getcmd` (`:156`)
- **Behavior**: One-line inline adapter: `return func(dst, sizeof(g_statusblocks[0]), arg, interval);`. It never inspects the result and forwards the caller's `interval` pointer verbatim so a block may rewrite its own countdown.
- **Pre**: `func` non-NULL; `dst` writable for `sizeof(g_statusblocks[0])` (32) bytes; `interval` points to a writable `unsigned short`.
- **Params**: `dst` = scratch row buffer; `func` = block renderer; `arg` = opaque block argument; `interval` = in/out countdown owned by caller.
- **Return**: Exactly the callback's return value (end pointer, or `NULL` on block failure).
- **Post**: Buffer contents and `*interval` are whatever the callback wrote; no state of this wrapper changes.
- **Side effects**: Only those of the invoked callback.
- **Threading/reentrancy**: Reentrant pure wrapper; normally called from the main loop. No locking.
- **Edge cases**: NULL `func` would crash (guarded earlier by `b_init` and a check in `g_internal_getcmds`); `dst_size` parameter of the callback is *always* 32 and is not caller-controlled.

### F02 `compare_interval_and_signal` (`:162`)
- **Behavior**: Casts both void pointers to `const g_block_ty *`; returns `1` if `p->interval > q->interval`, `-1` if less, then repeats for `signal`; `0` when both tie. Pure comparator for the `qsort` in F04.
- **Pre**: `a`/`b` point to live `g_block_ty` objects for the call duration.
- **Params**: `a`, `b` = qsort elements.
- **Return**: `-1`, `0`, or `1` giving ascending (interval, signal) order.
- **Post**: No object modified; `g_blocks[]` order is unchanged until `qsort` acts on the result.
- **Side effects**: None.
- **Threading/reentrancy**: Pure and reentrant; safe from any thread with valid inputs.
- **Edge cases**: Equal keys return `0`; `qsort` is not guaranteed stable, so print order is preserved by `internal_tostatus_idx` (T02/G06), not by the comparator. Signal-only blocks have interval `65535` after F04.

### F03 `b_init` (`:178`)
- **Behavior**: Iterates `g_blocks[]`; rejects `pad_left`+`pad_right` length > 32, NULL `func`, and `signal > G_SIGNAL_MAX` via `DIE(return -1)`. Copies `func`/`arg` into `b_blocks[i]`, interval into `b_intervals[i]`, original print index into `b_tostatus_idxs[i]`, pads into `b_statuses[B_TOSTATUS(i)]`, signal into `b_signals[i]`, and sets every `B_SLEEP(i) = 0`; finally `g_wake_min = 0`.
- **Pre**: `g_blocks[]` fully initialized (including `internal_tostatus_idx` set by F04); `G_SIGNAL_MAX` valid.
- **Params**: none (`void`).
- **Return**: `0` on success; `-1` after `DIE` on validation failure.
- **Post**: All parallel `b_*` arrays mirror `g_blocks[]`; all countdowns zero; next deadline is within one second.
- **Side effects**: Writes ~8 global arrays and `g_wake_min`; may print to stderr and assert.
- **Threading/reentrancy**: Main loop only (startup via F04, restart via F28 path in F24); no locking; must not run concurrently with F05.
- **Edge cases**: Pads are measured with `strlen` (NUL-terminated requirement); `signal == 0` is allowed (timer-only); re-running after SIGHUP does not re-sort or re-run `g_getcmds_init`, so `internal_tostatus_idx` values are retained from the first sort. `SPECS.md drift`: none material.

### F04 `g_getcmds_init` (`:208`)
- **Behavior**: `memcpy(g_status_str, G_STATUS_PAD_LEFT, S_LEN(...))`; for each block sets `internal_tostatus_idx = i` and maps `interval == 0` to `(unsigned short)-1`; `qsort`s `g_blocks[]` with F02; calls F03.
- **Pre**: `g_blocks[]` initialized; `g_status_str` writable; pads known.
- **Params**: none.
- **Return**: `void; no value.` (failure inside F03 exits via `DIE`).
- **Post**: `g_blocks[]` sorted by (interval, signal), zero-interval blocks sort last, `internal_tostatus_idx` records original print order, `b_*` arrays initialized, `g_status_str` begins with the left pad.
- **Side effects**: Mutates `g_blocks[]` order and `g_status_str`; calls F02/F03.
- **Threading/reentrancy**: Startup only, single-threaded; no locking.
- **Edge cases**: `memcpy` writes no explicit NUL — static zero-initialization of `g_status_str` supplies it; if left pad were longer than `G_STATUSLEN` this would overflow (compile-time constants make this a config constraint). Blocks with interval 0 get 65535, so `B_INTERVAL(i) - 1` in F05 is 65534 for signal-only blocks.

### F05 `g_internal_getcmds` (`:231`)
- **Behavior**: Sets `g_wake_min = UINT_MAX`. For each block reads `left = B_SLEEP(i)`; in signal mode skips blocks whose `B_SIGNAL(i) != signal`; in tick mode skips blocks with `left != 0`, and for due blocks sets `B_SLEEP(i) = B_INTERVAL(i) - 1`. Calls F01 into a local 32-byte `tmp`; `NULL` end → `DIE(return -1)`. Re-reads `B_SLEEP(i)` after the callback (blocks may rewrite it). Computes `tmp_len = tmp_e - tmp`; `status_changed = (tmp_len != B_STATUSBLOCKS_LEN(sti))`; adds to `g_status_changed_len`; if length is equal and `memcmp` equal, skips; otherwise copies into `g_statusblocks[sti]`, updates length, increments `g_status_changed`, and lowers `g_status_start_idx` to `MIN(..., sti)`. The `for` increment expression folds `left` into `g_wake_min` for *every* visited block, including skipped ones.
- **Pre**: `b_*` arrays initialized by F03; each block's buffer/length state consistent; `tmp` writable 32 bytes.
- **Params**: `use_signal` = `0` tick path, nonzero signal path; `signal` = user signal index (ignored when `use_signal == 0`).
- **Return**: `0` after a full pass; `-1` after `DIE` on a block returning NULL.
- **Post**: `g_wake_min` is the minimum countdown across all blocks; due blocks have fresh output; change counters and earliest changed print index reflect this pass.
- **Side effects**: Calls every render callback selected by the mode; writes `b_sleeps`, `g_statusblocks`, `b_statusblocks_len`, `g_status_changed`, `g_status_changed_len`, `g_status_start_idx`, `g_wake_min`.
- **Threading/reentrancy**: Main-loop only; callbacks are not reentrant; no locking. A signal handler never calls this function directly — it only sets `g_signal_mask`.
- **Edge cases**: Suppression is per-block (`status_changed` local), so one length-changing block does not force other unchanged blocks to be copied. A callback may rewrite `B_SLEEP(i)` (audio retry, OBS, time blocks); the post-callback value is the one folded into `g_wake_min`. In signal mode a callback can still rewrite its countdown even though the tick countdown was not decremented. `tmp` is uninitialized on entry; contract requires the renderer to NUL-terminate and return its end pointer.

### F06 `g_getcmds` (`:279`)
- **Behavior**: `return g_internal_getcmds(0, 0);`.
- **Pre**: Scheduler arrays initialized.
- **Params**: none.
- **Return**: F05's result (`0`/`-1`).
- **Post**: One tick pass completed.
- **Side effects**: Those of F05.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: `signal` argument is ignored by F05 in tick mode.

### F07 `g_getcmds_sig` (`:289`)
- **Behavior**: `return g_internal_getcmds(1, signal);`.
- **Pre**: Scheduler arrays initialized; `signal` is a configured user signal index (normally `1..G_SIGNAL_MAX`).
- **Params**: `signal` = user signal number offset from `SIGMINUS`.
- **Return**: F05's result.
- **Post**: Only blocks bound to `signal` rendered; `g_wake_min` still reflects *all* blocks because F05 visits them all.
- **Side effects**: Those of F05.
- **Threading/reentrancy**: Main-loop only; invoked from the handler-driven branch of F24.
- **Edge cases**: `signal == 0` would match signal-only timer blocks (which carry `signal == 0`), but F24 only calls with `s >= 1`; zero is not used in practice.

### F08 `g_sigaction` (`:295`)
- **Behavior**: Zeroes `struct sigaction`, assigns `sa_handler = handler`, `sa_flags = SA_RESTART`, `sigfillset(&sa.sa_mask)` (all signals blocked during handler), then `sigaction(signum, &sa, NULL)`. Errors → `DIE(return -1)`.
- **Pre**: `signum` valid; `handler` non-NULL or an acceptable `SIG_IGN`/`SIG_DFL` value.
- **Params**: `signum` = signal to install; `handler` = handler function pointer.
- **Return**: `0` on success; `-1` after `DIE`.
- **Post**: Process-wide disposition for `signum` changed; `sa_mask` blocks all signals for the handler's duration; `SA_RESTART` set.
- **Side effects**: Process signal table, stderr on failure, assert in debug builds.
- **Threading/reentrancy**: Called during initialization only; no locking; process-wide effect on all threads.
- **Edge cases**: `sigfillset` failure is checked even though POSIX rarely fails; no `SA_SIGINFO` usage, so handlers take a single `int`.

### F09 `g_sig_block` (`:309`)
- **Behavior**: `sigprocmask(SIG_BLOCK, &sigset_rt, NULL);` — return value ignored.
- **Pre**: `sigset_rt` initialized by F10.
- **Params**: none.
- **Return**: `void; no value.`
- **Post**: Calling thread's signal mask contains all signals in `sigset_rt` (all RT signals plus configured block signals).
- **Side effects**: Changes the calling thread's signal mask only.
- **Threading/reentrancy**: Called at the end of F10; safe to call again, but in a multithreaded program `sigprocmask` semantics are unspecified — this program is single-threaded.
- **Edge cases**: Failure is silently ignored; doesn't save the old mask (no unblock path; `pselect`'s `sigset_empty` temporarily unblocks everything during the wait).

### F10 `g_init_signals` (`:315`)
- **Behavior**: Initializes `sigset_rt`/`sigset_empty` empty. With `HAVE_RT_SIGNALS`, installs F25 as a dummy handler for every `SIGRTMIN..SIGRTMAX` and adds each to `sigset_rt`. For each block with `B_SIGNAL(i) > 0`, computes `target_sig = SIGMINUS + B_SIGNAL(i)`; if it exceeds `SIGRTMAX`, prints an error and `DIE`s; adds to `sigset_rt` and installs F26. Then installs F27 on `SIGTERM` and `SIGINT`, F28 on `SIGHUP`, and finally calls F09.
- **Pre**: F03/F04 already populated `b_signals`; `sigset_rt`/`sigset_empty` writable.
- **Params**: none.
- **Return**: `0`; `-1` after `DIE` on any syscall failure or out-of-range signal.
- **Post**: All relevant signals have handlers; RT signals blocked in the main thread; `g_signal_mask`/`g_restart` still zero.
- **Side effects**: Process signal dispositions, thread signal mask, stderr on range error.
- **Threading/reentrancy**: Initialization only; no locking.
- **Edge cases**: Without `HAVE_RT_SIGNALS`, `SIGMINUS = SIGUSR1 - 1` and only two user signals are normally available; `G_SIGNAL_MAX = 31`. `B_SIGNAL(i) == 0` registers nothing. The dummy handler is installed for all RT signals so an unknown RT signal prints a diagnostic instead of terminating the process.

### F11 `g_status_get` (`:361`)
- **Behavior**: Advances `dst` past the left pad, saves `start`, then advances by `g_status_idx[g_status_start_idx]` (cached offset from the previous layout). If `g_status_changed_len || g_status_changed != 1`, rebuilds from `g_status_start_idx` to the end: records `g_status_idx[i]`, and for nonzero-length blocks appends pad_left + stored block text + pad_right, then appends the right pad. Otherwise (exactly one same-length change) it `memcpy`s only that block's text at `dst + strlen(pad_left)` and sets `dst = g_status_str + g_status_str_len` (previous total length). Resets `g_status_start_idx = UINT_MAX`; returns `dst`.
- **Pre**: `dst == g_status_str`; left pad already present; `g_status_start_idx` valid and set by F05; pads and block lengths consistent with the cached `g_status_idx`.
- **Params**: `dst` = status string base buffer.
- **Return**: Pointer one past the last status byte (excludes the newline added by F19).
- **Post**: `g_status_str` contains the current composed status; `g_status_idx` and `g_status_str_len` are up to date; `g_status_start_idx` cleared.
- **Side effects**: Writes the status buffer and layout index; resets `g_status_start_idx`.
- **Threading/reentrancy**: Main-loop only; no locking; uses shared mutable layout state.
- **Edge cases**: Called by F20 only when `g_status_changed != 0`; with zero changes F11 takes the slow path and rebuilds everything (harmless). The fast path relies on unchanged total length; the `strlen(pad_left)` lookup is the only pad access there. `g_status_idx[g_status_start_idx]` is an offset relative to `start` (after left pad).

### F12 `g_mono_ns` (`:395`)
- **Behavior**: `clock_gettime(CLOCK_MONOTONIC, &ts)` and returns `ts.tv_sec * 1e9 + ts.tv_nsec`; return value of `clock_gettime` ignored.
- **Pre**: `CLOCK_MONOTONIC` available (POSIX).
- **Params**: none.
- **Return**: Monotonic nanoseconds since an unspecified epoch as `unsigned long long`.
- **Post**: No state modified.
- **Side effects**: None (clock read only).
- **Threading/reentrancy**: Pure with respect to program state; safe from any thread.
- **Edge cases**: If `clock_gettime` fails, `ts` is uninitialized/partially set and the result is garbage; code assumes success.

### F13 `g_ticks_advance` (`:413`)
- **Behavior**: `g_rem_ns += now - g_last_ns`; `g_last_ns = now`; `secs = g_rem_ns / 1e9`; returns early if `secs == 0` (leaving the remainder accumulated). Otherwise `g_rem_ns %= 1e9`, `g_time += secs`, and each `B_SLEEP(i) = (left > secs) ? left - secs : 0`.
- **Pre**: `now >= g_last_ns`; `g_last_ns`, `g_rem_ns`, `g_time` initialized (F24 seeds them).
- **Params**: `now` = current monotonic nanoseconds (normally from F12).
- **Return**: `void; no value.`
- **Post**: Countdowns reduced by elapsed whole seconds; `g_time` increased by the same; carry remainder below one second retained.
- **Side effects**: Mutates `g_rem_ns`, `g_last_ns`, `g_time`, and all `b_sleeps`.
- **Threading/reentrancy**: Main-loop tick path only; no locking.
- **Edge cases**: A stall of many seconds collapses to one pass (countdowns clamp at 0, not a burst). `now < g_last_ns` would underflow unsigned arithmetic. Sub-second calls leave `g_rem_ns` unreduced, which is intentional and consumed by F14.

### F14 `g_next_deadline` (`:433`)
- **Behavior**: Pure expression `g_last_ns - g_rem_ns + ((unsigned long long)g_wake_min + 1) * 1e9`.
- **Pre**: `g_last_ns`, `g_rem_ns`, `g_wake_min` consistent (F13 and F05 have run).
- **Params**: none.
- **Return**: Absolute monotonic-ns deadline for the next tick pass.
- **Post**: No state modified.
- **Side effects**: None.
- **Threading/reentrancy**: Pure function of globals; main-loop only; reentrant if state is stable.
- **Edge cases**: `g_wake_min == UINT_MAX` (e.g. zero blocks) would overflow into a very distant deadline — with a non-empty `g_blocks[]` F05 always sets a real minimum. Signal passes do not alter `g_last_ns`/`g_rem_ns`, so servicing a signal early neither loses nor extends the deadline.

### F15 `g_sleep_till` (`:444`)
- **Behavior**: Loop: `now = g_mono_ns()`; if `now >= deadline` return `0`; else `pselect(0, NULL, NULL, NULL, &timespec_from(deadline-now), &sigset_empty)`; any `-1` returns `1`; success loops again (handles short/spurious waits).
- **Pre**: Signals of interest blocked in the calling thread (F09/F10); deadline in monotonic-ns; `sigset_empty` initialized.
- **Params**: `deadline` = absolute monotonic-ns wake time.
- **Return**: `0` when deadline reached; `1` on `pselect` error (treated as "signal interrupted, service now") — note all errors, not only `EINTR`, map to `1`.
- **Post**: Wall clock advanced to (approximately) the deadline, or the call returned early due to an error/signal.
- **Side effects**: Sleeps the process; no global state written.
- **Threading/reentrancy**: Main-loop only; `pselect` with empty temporary mask allows signal delivery during wait.
- **Edge cases**: `rem` is truncated to `time_t`/`long` fields; `pselect` with zero fds is a pure timer; a signal handler setting `g_signal_mask` interrupts the wait → F24 immediately processes it and recomputes the same deadline.

### F16 `g_XStoreNameLen` (`:458`)
- **Behavior**: `XChangeProperty(dpy, w, XA_WM_NAME, XA_STRING, 8, PropModeReplace, name, len)`; returns its `Status` directly; avoids a `strlen` by using the supplied length.
- **Pre**: `USE_X11`; `dpy` open; `w` valid; `name` readable for `len` bytes; `len >= 0`.
- **Params**: `dpy` = X display; `w` = target window; `name` = raw status bytes (not necessarily NUL-terminated); `len` = byte count.
- **Return**: Xlib `Status` (`0` on failure, nonzero on success).
- **Post**: Root window `WM_NAME` property replaced with exactly `len` bytes.
- **Side effects**: X11 protocol request queued to the server.
- **Threading/reentrancy**: Main-loop only; Xlib is not generally thread-safe; no locking.
- **Edge cases**: No error check by caller (F18 ignores the return); `len == 0` writes an empty property.

### F17 `g_init_x11` (`:465`)
- **Behavior**: `XOpenDisplay(NULL)`; NULL → `fprintf(stderr, ...)` + `DIE(return -1)`. Then `g_screen = DefaultScreen(g_dpy)`, `g_win_root = RootWindow(g_dpy, g_screen)`; returns `0`.
- **Pre**: `USE_X11`; `DISPLAY` usable.
- **Params**: none.
- **Return**: `0` on success; `-1` after `DIE`.
- **Post**: `g_dpy`, `g_screen`, `g_win_root` initialized.
- **Side effects**: Opens an X connection; stderr on failure.
- **Threading/reentrancy**: Startup only; single-threaded.
- **Edge cases**: No `XSetErrorHandler`; no retry if the display disappears during runtime.

### F18 `g_status_write_x11` (`:480`)
- **Behavior**: Calls `g_XStoreNameLen(g_dpy, g_win_root, status, status_len)` then `XFlush(g_dpy)`; ignores the `Status`.
- **Pre**: `USE_X11`; F17 completed; `status` readable for `status_len` bytes.
- **Params**: `status` = composed status bytes; `status_len` = byte count.
- **Return**: `void; no value.`
- **Post**: Root window name updated and X output flushed.
- **Side effects**: X protocol traffic (`XChangeProperty`, `XFlush`).
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: `status_len` comes from `end - status` in F20 (signed int); no error propagation to F20.

### F19 `g_status_write_stdout` (`:488`)
- **Behavior**: Appends `'\n'` at `status[status_len++]`, then `write(STDOUT_FILENO, status, (unsigned int)status_len)`; any short/failed write → `DIE(return -1)`; returns `0`.
- **Pre**: `status` writable for `status_len + 1` bytes; stdout open.
- **Params**: `status` = mutable composed status buffer; `status_len` = byte count before newline.
- **Return**: `0` on a full write; `-1` after `DIE`.
- **Post**: One line written to stdout; buffer's terminating byte replaced by newline.
- **Side effects**: Writes to fd 1; stderr/assert on failure.
- **Threading/reentrancy**: Main-loop only; `write` itself is async-signal-safe but this function is not called from handlers.
- **Edge cases**: Partial writes are fatal (no retry loop); comparison is `ssize_t` vs `int`; `G_STATUSLEN` over-provisions by one byte for the newline.

### F20 `g_status_write` (`:498`)
- **Behavior**: `end = g_status_get(status)`; switch on `g_write_dst`: under `USE_X11` `G_WRITE_STATUSBAR` → F18 with `end - status`; `G_WRITE_STDOUT` → F19 (failure → `DIE`). Then `g_status_str_len = end - status`; clears `g_status_changed` and `g_status_changed_len`; returns `0`.
- **Pre**: `g_status_changed != 0`; status buffer valid; destination initialized by G16/main.
- **Params**: `status` = status buffer (must be `g_status_str` in practice, F11 assumes it).
- **Return**: `0`; `-1` on stdout `DIE`.
- **Post**: Current status published to the configured destination; dirty flags cleared; cached length recorded for F11's fast path.
- **Side effects**: Writes to stdout or X11; mutates three globals.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: In non-X11 builds only the stdout `case` exists; unknown `g_write_dst` values silently publish nothing but still clear flags.

### F21 `g_paths_sysfs_resolve` (`:522`)
- **Behavior**: For each `g_blocks[i]` whose `arg` is non-NULL and contains `"/sys/"`, calls `path_sysfs_resolve(arg)` (P01); NULL → `DIE(return -1)`; if the returned pointer differs, replaces `g_blocks[i].arg` with it.
- **Pre**: `g_blocks[]` initialized; resolved strings may be heap-allocated by P01.
- **Params**: none.
- **Return**: `0`; `-1` after `DIE`.
- **Post**: Every sysfs arg points to an existing path (original literal if it already existed, otherwise a malloc'd resolved path).
- **Side effects**: May allocate memory (via P01), mutate `g_blocks[i].arg`, print debug lines under `-DDEBUG`.
- **Threading/reentrancy**: Startup only; single-threaded.
- **Edge cases**: Uses `strstr` (not a prefix check) so any arg containing `/sys/` is rewritten; replaced literal pointers are never freed (intentional process-lifetime leak). Must run before F04 copies `arg` into `b_blocks`.

### F22 `g_status_init` (`:542`)
- **Behavior**: Calls F21; under `USE_X11` calls F17; then F04; then F10; returns `0`. Each failure → `DIE(return -1)`.
- **Pre**: `g_blocks[]` and config constants available.
- **Params**: none.
- **Return**: `0`; `-1` after any `DIE`.
- **Post**: Sysfs paths resolved, X connection open (if enabled), scheduler arrays initialized, signal handlers installed and RT signals blocked.
- **Side effects**: All of the called initializers.
- **Threading/reentrancy**: Startup only; no locking.
- **Edge cases**: Order is significant: sysfs resolution before arg capture, signal installation after scheduler arrays exist.

### F23 `g_status_cleanup` (`:557`)
- **Behavior**: Under `USE_X11`, `XCloseDisplay(g_dpy)`; otherwise empty; returns void.
- **Pre**: F17 succeeded (X11 build).
- **Params**: none.
- **Return**: `void; no value.`
- **Post**: X display closed; no other state cleaned.
- **Side effects**: Closes the X connection.
- **Threading/reentrancy**: Called from `main()` after the loop; single-threaded.
- **Edge cases**: Does not free resolved sysfs paths, ALSA/NVML resources, or cached file descriptors (those are only freed by their own `*_cleanup` routines, which `main` never calls).

### F24 `g_status_mainloop` (`:566`)
- **Behavior**: Seeds `g_last_ns = g_sched_ns = g_mono_ns()`. Loop: atomically read-and-clear `g_signal_mask` via `__sync_fetch_and_and(&g_signal_mask, 0)`. If nonzero: when `g_restart` set, clear it and call F03; otherwise for `s = 1..G_SIGNAL_MAX` call F07 for each set bit. If zero: F13 with `g_mono_ns()`, then F06. Then `g_sched_ns = F14()`; if `g_status_changed`, call F20. Under `-DTEST` return `0` after one pass. Otherwise F15 with `g_sched_ns`. The trailing `return 0` is unreachable.
- **Pre**: F22 completed; signal mask blocked; static state zero-initialized.
- **Params**: none.
- **Return**: `0` (only reachable under `-DTEST`, or the unreachable tail); failures exit via `DIE`.
- **Post**: Infinite event loop until `F27` terminates the process; in test builds one pass completes with all state updated.
- **Side effects**: All scheduler, output, and signal-mask state; sleeps.
- **Threading/reentrancy**: Main loop only; the atomic read-and-clear prevents a handler that fires between read and clear from losing its bit.
- **Edge cases**: Restart takes precedence over pending signal bits (mask is consumed but bits are not processed). Missed deadlines collapse to one catch-up pass. `G_SIGNAL_MAX` loop bound must cover all configured `SIG_*` values. `SPECS.md drift`: draft calls `g_status_write(g_status_str)` correctly; no drift.

### F25 `g_handler_sig_dummy` (`:612`)
- **Behavior**: Builds `"dwmblocks-fast: sending unknown signal: <num>\n"` into a stack buffer using `u_stpcpy_len` and `u_utoa_p`, handling negative `signum` with a `'-'`; writes it with `write(STDERR_FILENO, ...)`. Avoids `fprintf` (not reentrant).
- **Pre**: `HAVE_RT_SIGNALS`; called only as a signal handler.
- **Params**: `signum` = the unexpected RT signal number.
- **Return**: `void; no value.`
- **Post**: Best-effort diagnostic line emitted; no program state changed.
- **Side effects**: Writes to stderr.
- **Threading/reentrancy**: Async-signal context; uses only stack buffers and `write`/integer helpers; no malloc, no stdio.
- **Edge cases**: Buffer sized for 64-bit decimal plus sign; `INT_MIN` conversion to unsigned in `u_utoa_p` yields a large positive digit sequence — safe but not exactly `-2147483648` in pathological cases.

### F26 `g_handler_sig` (`:628`)
- **Behavior**: `sig_num = signum - SIGMINUS`; if `1 <= sig_num <= G_SIGNAL_MAX`, ORs `(1u << sig_num)` into `g_signal_mask`.
- **Pre**: Installed by F10; `signum` in the RT/fallback range.
- **Params**: `signum` = delivered signal.
- **Return**: `void; no value.`
- **Post**: Bit set in `g_signal_mask` (other bits preserved).
- **Side effects**: Mutates a `volatile sig_atomic_t` global.
- **Threading/reentrancy**: Async-signal context; single write to `sig_atomic_t` is safe; multiple pending signals accumulate instead of overwriting.
- **Edge cases**: `sig_num == 0` (signal `SIGMINUS` itself) is ignored; out-of-range values ignored; other signals are blocked during handlers by F08's `sigfillset`.

### F27 `g_handler_term` (`:636`)
- **Behavior**: `write(STDERR_FILENO, "Exiting!\n", ...)`; `_Exit(EXIT_SUCCESS)`; `(void)signum`.
- **Pre**: Called as signal handler for `SIGTERM`/`SIGINT`.
- **Params**: `signum` = delivered signal (unused).
- **Return**: `void; no value.` (never returns).
- **Post**: Process terminated with status 0; no cleanup handlers run.
- **Side effects**: Writes to stderr; terminates the process.
- **Threading/reentrancy**: Async-signal context; uses `write` and `_Exit`, both async-signal-safe.
- **Edge cases**: No F23/X close, no stdio flush; exit code is success even on termination signal.

### F28 `g_handler_restart` (`:644`)
- **Behavior**: Sets `g_signal_mask = (sig_atomic_t)~0` and `g_restart = 1`; `(void)signum`.
- **Pre**: Installed on `SIGHUP` by F10.
- **Params**: `signum` = delivered signal (unused).
- **Return**: `void; no value.`
- **Post**: Next F24 pass sees a nonzero mask and `g_restart`, clears the flag and calls F03 to reinitialize scheduler arrays.
- **Side effects**: Mutates two `volatile sig_atomic_t` globals.
- **Threading/reentrancy**: Async-signal context; two plain `sig_atomic_t` stores; no locking.
- **Edge cases**: Overwrites any pending signal bits (deliberate: restart wins); does not re-run F04, so block order/`internal_tostatus_idx` persist.

### F29 `main` (`:652`)
- **Behavior**: Scans `argv[0..argc-1]` for `"-p"`; if found sets `g_write_dst = G_WRITE_STDOUT`. Calls F22, F24, F23; returns `EXIT_SUCCESS`.
- **Pre**: Standard C process arguments.
- **Params**: `argc` = argument count; `argv` = argument vector (only `"-p"` recognized).
- **Return**: `EXIT_SUCCESS` after cleanup; init/loop failures handled internally by `DIE`.
- **Post**: Process exits with status 0 on normal (non-infinite) completion.
- **Side effects**: Runs the whole application; may change `g_write_dst`.
- **Threading/reentrancy**: Single-threaded entry point.
- **Edge cases**: Unknown arguments are ignored (including a second `-p`); matching starts at `i = 0` so `argv[0]` is inspected too. `SPECS.md drift`: in non-X11 builds `g_write_dst` is declared `const` (G16) but `main` still assigns it — an observed source inconsistency to flag in `@note`; plan will state the assignment is compiled only in mutable (`USE_X11`) configurations as written, and document the non-X11 compile concern.

---

## 2. `dwmblocks-fast.c` — types, state, macros (T01, G01–G27, M01–M14)

### T01 `g_write_ty` (`:70`) / XH1 cross-ref
- **Behavior**: Two-value enum: `G_WRITE_STATUSBAR = 0`, `G_WRITE_STDOUT`. Selects F18 vs F19 in F20. Declared in the `.c`, not in the header.
- **Pre**: N/A (type).
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A (compile-time type).
- **Side effects**: None.
- **Threading/reentrancy**: Immutable type; no runtime state.
- **Edge cases**: Values outside the enum are not produced by any code; `g_write_dst` is static, so no external mutation.

### G01 `g_time` (`:58`; extern at `dwmblocks-fast.h:4`) / XH1
- **Behavior**: Coarse seconds counter advanced only by F13; read by disk (AG11/AG12) and RAM (AG20/AG21) blocks as a cache generation key.
- **Pre**: N/A (object).
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F13; read by F13, disk/ram helpers.
- **Threading/reentrancy**: Written from the main loop, read from block callbacks called by that loop; not synchronized for external threads; signal handlers do not touch it.
- **Edge cases**: `unsigned int` wraps after ~136 years; initial value 0, and block caches initialize their generation to `(unsigned int)-1` so the first call refreshes.

### G02 `b_sleeps` (`:75`)
- **Behavior**: Per-block countdown in seconds, indexed by scheduler index `i`; decremented by F13, reset/refreshed by F03/F05, rewritten by some render callbacks via F01's `interval` pointer.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Read/written by F03, F05, F13; read by F14 indirectly through `g_wake_min`.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: `unsigned short`; `B_INTERVAL(i) - 1` with interval 65535 yields 65534; clamp-to-zero on large elapsed seconds prevents underflow.

### G03 `g_wake_min` (`:79`)
- **Behavior**: Minimum `b_sleeps` value across all blocks, recomputed every F05 pass (including signal passes) and zeroed by F03.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F03/F05; read by F14.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: `UINT_MAX` before the first F05 pass; F03 resets it to 0 so F14 schedules an immediate refresh.

### G04 `b_blocks` (`:80`)
- **Behavior**: Parallel array of `{func, arg}`; indexed by scheduler index; populated by F03 from the sorted `g_blocks[]`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F03; read by F05 via M06/M07.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: `arg` may be NULL (most blocks) or a literal/malloc'd path; `func` NULL is rejected by F03.

### G05 `b_intervals` (`:84`)
- **Behavior**: Configured interval copy (seconds), for signal-only blocks 65535 after F04's zero-interval mapping.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F03; read by F05 to reload `b_sleeps` when a countdown reaches zero.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Blocks that rewrite their own `interval` via F01 do **not** update `b_intervals`; only `b_sleeps` changes, so the rewritten value applies to the current countdown only.

### G06 `b_tostatus_idxs` (`:86`)
- **Behavior**: Permutation from sorted scheduler index to original print index; populated from `internal_tostatus_idx` by F03.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F03; read by F05 (M12) and F11.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Must fit in `unsigned char` — F03's `G_STATUSBLOCKLEN = 32` assumption bounds `LEN(g_blocks)`; config with more than 255 blocks would truncate.

### G07 `b_statusblocks_len` (`:88`)
- **Behavior**: Rendered-text length for each print index; used for per-block change detection (F05) and layout (F11).
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F05; read by F05/F11 via M13.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Length is computed as end-pointer minus buffer start; values above 32 indicate a buggy block.

### G08 `b_statuses` (`:89`)
- **Behavior**: Pad strings indexed by *print* index (not scheduler index), populated by F03 using `B_TOSTATUS(i)`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F03; read by F11 via M08/M09.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Pad pointers are borrowed from `g_blocks[]` and must remain valid for process lifetime.

### G09 `b_signals` (`:93`)
- **Behavior**: User signal index per scheduler entry; populated by F03; consulted by F05 in signal mode and F10 during handler installation.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F03; read by F05/F10 via M14.
- **Threading/reentrancy**: Main-loop/startup state; no locking.
- **Edge cases**: `0` means timer-only; values `> G_SIGNAL_MAX` are rejected by F03.

### G10 `g_statusblocks` (`:95`)
- **Behavior**: `LEN(g_blocks) x 32` char matrix holding the last rendered text for each print index.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F05 through `u_stpcpy_len`; read by F05 (`memcmp`) and F11.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Rows are NUL-terminated by `u_stpcpy_len`; stale bytes beyond the terminator remain but are never compared beyond `tmp_len`.

### G11 `g_status_str` (`:96`)
- **Behavior**: Single composed status buffer of size `G_STATUSLEN`; initialized with left pad by F04, rewritten by F11, published by F20.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F04/F11/F19 (newline).
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Statically zero-initialized; F04's `memcpy` relies on that for the terminator; F11's fast path assumes the previous total length in `g_status_str_len` is still valid.

### G12 `g_status_str_len` (`:97`)
- **Behavior**: Length of the last published status (before newline), set by F20, consumed by F11's fast path.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F20; read by F11.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Zero until the first publish; the fast path is only taken when exactly one same-length block changed, so the cached length remains correct.

### G13 `g_dpy` (`:137`)
- **Behavior**: Open X display pointer; set by F17, used by F18/F23.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F17; read by F18/F23.
- **Threading/reentrancy**: Main-loop only; Xlib connection not protected for concurrent use.
- **Edge cases**: NULL before F17; presence gated by `USE_X11`.

### G14 `g_screen` (`:138`)
- **Behavior**: Default screen number from `DefaultScreen(g_dpy)`, used once by F17 to obtain the root window.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F17; read by F17.
- **Threading/reentrancy**: Main-loop/startup only.
- **Edge cases**: Gated by `USE_X11`; no runtime re-read after display changes.

### G15 `g_win_root` (`:139`)
- **Behavior**: Root window of `g_screen`, target of F16's `XChangeProperty`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F17; read by F18.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Gated by `USE_X11`.

### G16 `g_write_dst` (`:140`/`:142`)
- **Behavior**: Destination selector; mutable `G_WRITE_STATUSBAR` under `USE_X11`, `const G_WRITE_STDOUT` otherwise. F29 sets it to `G_WRITE_STDOUT` for `-p`; F20 switches on it.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F29 (X11 builds), read by F20.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Non-X11 `const` declaration conflicts with F29's assignment — documented as an observed source inconsistency (see F29).

### G17 `g_signal_mask` (`:144`)
- **Behavior**: `volatile sig_atomic_t` bitmask of pending user signals; F26 ORs bits, F28 sets all bits, F24 atomically reads-and-clears with `__sync_fetch_and_and`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by handlers F26/F28 and F24; read by F24.
- **Threading/reentrancy**: Designed specifically for signal-handler/main-loop concurrency using atomic AND; bit width limits range to `G_SIGNAL_MAX`.
- **Edge cases**: Bit 0 unused; `sig_atomic_t` may be narrower than 32 bits on some platforms, making high signal numbers unsafe — config signals 1–4 are fine.

### G18 `g_restart` (`:145`)
- **Behavior**: `volatile sig_atomic_t` flag set by F28; consumed (cleared) by F24 to trigger F03.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F28/F24; read by F24.
- **Threading/reentrancy**: Signal-handler/main-loop handoff via `sig_atomic_t`; no locking.
- **Edge cases**: Only one restart is coalesced; repeated SIGHUPs before a pass produce one reinit.

### G19 `g_status_changed` (`:146`)
- **Behavior**: Count of blocks whose rendered text changed in the current pass; F05 increments, F11 branches on it (`!= 1` → slow path), F20 clears it.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F05/F20; read by F11/F24.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Value 0 means no publish needed; `> 1` forces full rebuild; the count is per pass, not cumulative across publishes.

### G20 `g_status_changed_len` (`:147`)
- **Behavior**: Count of length changes this pass (each contributes 1 via F05). Nonzero forces F11's slow path.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F05/F20; read by F11.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Suppression for a block uses its own local `status_changed`, so unchanged blocks are not copied even when this global is nonzero.

### G21 `g_status_start_idx` (`:148`)
- **Behavior**: Earliest *print* index changed in the current pass; F05 lowers it with `MIN`, F11 uses it to skip unchanged prefix blocks and then resets it to `UINT_MAX`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F05/F11; read by F11.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: `UINT_MAX` means no change; F11 is only called when `g_status_changed` is nonzero so a valid index is available.

### G22 `g_status_idx` (`:149`)
- **Behavior**: Cached byte offset (relative to the position after the left pad) of each print block in `g_status_str`; rebuilt in F11's slow path, reused in the fast path.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written/read by F11.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Stale entries for prefix blocks are valid because lengths did not change when the slow path was last taken; a length change always forces a full rebuild.

### G23 `sigset_rt` (`:151`)
- **Behavior**: Signal set containing all RT signals (with `HAVE_RT_SIGNALS`) plus each configured block signal; installed into the thread mask by F09 and used by none else.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Initialized by F10; read by F09.
- **Threading/reentrancy**: Static process-wide set; read-only after init.
- **Edge cases**: Without RT signals contains only configured fallback signals; `sigemptyset`/`sigaddset` failures abort via `DIE`.

### G24 `sigset_empty` (`:152`)
- **Behavior**: Empty signal set passed as `pselect`'s mask in F15 so signals are unblocked only during the wait.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Initialized by F10; read by F15.
- **Threading/reentrancy**: Static, read-only after init.
- **Edge cases**: Empty means *all* signals are unblocked during `pselect`, including termination signals.

### G25 `g_sched_ns` (`:402`)
- **Behavior**: Absolute monotonic-ns deadline computed by F14 each pass and handed to F15.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F24; read by F24.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Initialized to `g_mono_ns()` at loop start; recomputed after every pass, so early signal handling does not shift it.

### G26 `g_last_ns` (`:403`)
- **Behavior**: Last monotonic timestamp observed by F13; also the tick-bucket origin used by F14.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F13/F24; read by F13/F14.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Must be initialized before F13 (F24 does this); signal passes do not update it.

### G27 `g_rem_ns` (`:404`)
- **Behavior**: Sub-second remainder carried across F13 passes; subtracted in F14 to form the exact tick boundary.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by F13; read by F14.
- **Threading/reentrancy**: Main-loop state; no locking.
- **Edge cases**: Not reduced modulo 1e9 when `secs == 0`; F14's subtraction handles the accumulated fraction correctly.

### M01 `HAVE_RT_SIGNALS` (`:35`)
- **Behavior**: Defined to 1 when `_POSIX_REALTIME_SIGNALS > 0`; gates F25 installation and RT-specific branches in F10.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None (compile-time).
- **Threading/reentrancy**: Immutable compile-time configuration.
- **Edge cases**: With it undefined, `SIGMINUS` falls back to `SIGUSR1 - 1` and only two user signals are usable.

### M02 `G_SIGNAL_MAX` (`:41`)
- **Behavior**: `SIGRTMAX - SIGRTMIN` when RT signals available, else `31`. Bounds user signal indices in F03, F10, F24, F26.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Immutable.
- **Edge cases**: Config `SIG_*` values must be `<= G_SIGNAL_MAX`; `b_signals` is `unsigned char`, so values above 255 would truncate (configuration constraint).

### M03 `SIGMINUS` (`:61`)
- **Behavior**: Base signal number: `SIGRTMIN` with RT signals, `SIGUSR1 - 1` otherwise. User signal `n` maps to `SIGMINUS + n`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Immutable.
- **Edge cases**: Index 0 is deliberately reserved (F26 ignores it); with RT signals `SIGRTMIN` itself is consumed by the dummy handler.

### M04 `G_STATUSBLOCKLEN` (`:66`)
- **Behavior**: Per-block render buffer size (32); passed as `dst_len` by F01 and used for pad-length validation in F03.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Immutable.
- **Edge cases**: Must fit in `unsigned char` for G07; block writers ignore `dst_size` and rely on this exact size.

### M05 `G_STATUSLEN` (`:68`)
- **Behavior**: Compile-time size of `g_status_str`: left pad + two `sizeof(g_statusblocks)` + right pad + 1 (generous bound for pads and newline).
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Immutable.
- **Edge cases**: Uses `sizeof` (includes NUL bytes) rather than `strlen`, intentionally over-provisioning; F19 needs the final `+1` for the newline.

### M06–M14 `B_*` accessors (`:99`–`:109`)
- **Behavior**: Direct lvalue macros onto the parallel arrays: `B_FUNC`→`b_blocks[i].func`, `B_ARG`→`b_blocks[i].arg`, `B_PAD_LEFT`/`B_PAD_RIGHT`→`b_statuses[i].*`, `B_SLEEP`→`b_sleeps[i]`, `B_INTERVAL`→`b_intervals[i]`, `B_TOSTATUS`→`b_tostatus_idxs[i]`, `B_STATUSBLOCKS_LEN`→`b_statusblocks_len[i]`, `B_SIGNAL`→`b_signals[i]`. All expand to lvalues (read *and* write).
- **Pre**: N/A (macro).
- **Params**: N/A (each takes one `idx` token).
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Depending on context, expansion may write the underlying array element.
- **Threading/reentrancy**: No synchronization; safe only in main-loop context.
- **Edge cases**: `idx` must be in `[0, LEN(g_blocks))`; pads are indexed by *print* index while the others use *scheduler* index; no bounds checking. Each macro gets its own anchor/analysis entry (M06, M07, M08, M09, M10, M11, M12, M13, M14).

---

## 3. `macros.h` (MH01–MH18)

### MH01 `DBG` (`:33`)
- **Behavior**: Expands to `x` under `-DDEBUG`, otherwise to nothing (argument not evaluated).
- **Pre**: N/A.
- **Params**: N/A (`x` is a statement expression token).
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: In debug builds, whatever `x` does (typically `fprintf(stderr, ...)`); in release builds none.
- **Threading/reentrancy**: Compile-time choice; debug `fprintf` calls are not signal-safe but are only used outside handlers.
- **Edge cases**: Argument with side effects silently disappears in release builds; used at F05/F11/F21/P01.

### MH02 `DIE` (`:38`)
- **Behavior**: `do { if (errno) perror("errno error:"); assert(0); x; } while (0)`.
- **Pre**: N/A.
- **Params**: N/A (`x` is a fallback statement, usually `return -1`).
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: May print to stderr, abort in debug builds, then evaluate `x`.
- **Threading/reentrancy**: Uses stdio/assert; not async-signal-safe; only used outside handlers.
- **Edge cases**: `errno` is not cleared; with `NDEBUG` execution continues into `x`; `x` must be a single statement valid in a `do/while`.

### MH03 `DIE_DO` (`:46`)
- **Behavior**: Like `DIE` but evaluates `x` **first**, then `perror` (if `errno`) and `assert(0)`; used for ALSA/NVML cleanup-then-abort paths.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Runs cleanup `x`, may print/abort.
- **Threading/reentrancy**: Not async-signal-safe.
- **Edge cases**: Ordering matters: cleanup happens even in release builds, then control continues after the macro (the fallback return is inside `x` if needed).

### MH04 `HAS_BUILTIN` (`:55`)
- **Behavior**: Compiler probe: `__glibc_has_builtin`, else `__has_builtin`, else `0`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time only.
- **Edge cases**: Used to gate `likely`/`unlikely` definitions; returns integer constant 0/1.

### MH05 `likely` / MH06 `unlikely` (`:63`, `:64`)
- **Behavior**: Branch hints via `__glibc_likely`/`__glibc_unlikely`, else `__builtin_expect((x),1|0)`, else identity.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None; value of `x` is preserved by all expansions.
- **Threading/reentrancy**: Compile-time only.
- **Edge cases**: Identity fallback means `x` may be evaluated exactly once in all variants; used in F03, F05, F10, F11, U04, etc.

### MH07 `ATTR_INLINE` (`:73`)
- **Behavior**: Portable inline keyword alias (`__inline`, `inline` for C99/C++, or empty).
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: Empty fallback may produce multiple definitions if headers are included in multiple TUs; current build uses LTO/C99.

### MH08 `HAS_ATTRIBUTE` (`:84`)
- **Behavior**: `__glibc_has_attribute`, else `__has_attribute`, else `0`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: Used only to select `ATTR_MAYBE_UNUSED`.

### MH09 `ATTR_MAYBE_UNUSED` (`:92`)
- **Behavior**: `__attribute_maybe_unused__`, else `__attribute__((__unused__))`, else empty.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: Suppresses warnings for header statics not used in every TU (all `u_*` helpers, `g_blocks`).

### MH10 `MAX` / MH11 `MIN` (`:99`, `:100`)
- **Behavior**: Ternary selection; both operands are evaluated once by the chosen branch only (the losing branch is not evaluated in C's `?:`).
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None beyond those of the selected operand.
- **Threading/reentrancy**: Compile-time expansion; no runtime state.
- **Edge cases**: No type checking; mixed signed/unsigned operands convert per usual arithmetic rules (used deliberately in F05, F11, A72).

### MH12 `S_LEN` (`:101`)
- **Behavior**: `sizeof(s) - 1`; only valid for string *literals* / arrays, not pointers.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: Applied to a `char *` would yield pointer-size minus one; all current uses are literals or arrays.

### MH13 `S_LITERAL` (`:102`)
- **Behavior**: Expands to two macro arguments `s, S_LEN(s)` for `u_stpcpy_len(dst, S_LITERAL("x"))` style calls.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: Only valid where two comma-separated arguments are expected; not a standalone expression.

### MH14 `LEN` (`:103`)
- **Behavior**: Array element count `sizeof(a) / sizeof(a[0])`; used to size all parallel arrays from `g_blocks`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: Silently wrong for decayed pointers; all uses are actual arrays.

### MH15 `XGLIBC_PREREQ` (`:106`)
- **Behavior**: `__GLIBC_PREREQ` when available; otherwise manual version comparison from `__GLIBC__`/`__GLIBC_MINOR__`; undefined if neither macro exists.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: Undefined expansion on non-glibc builds where `__GLIBC_PREREQ` and `__GLIBC__` are absent — used in `#if` at `:121`, where undefined identifiers evaluate to 0.

### MH16 `io_fileno` (`:138`)
- **Behavior**: Direct alias for `fileno(stream)`; unlocked-stdio wrappers were removed as unreachable.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None; returns the fd without consuming buffered data.
- **Threading/reentrancy**: Thin wrapper around stdio; used by A62 on a freshly opened `popen` stream.
- **Edge cases**: `fileno` failure returns `-1`, checked by A62.

### MH17 `ASSERT_FUNC` (`:26`)
- **Behavior**: `__ASSERT_FUNCTION` when available, otherwise `__func__`; used only in `DBG` messages.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: `__ASSERT_FUNCTION` is a static const string inside assert internals on glibc; otherwise `__func__` is automatic.

### MH18 `HAVE_*` feature gates (`:113`–`:151`)
- **Behavior**: Compile-time booleans derived from `_GNU_SOURCE`, `_POSIX_C_SOURCE`, `__linux__`, and `LINUX_VERSION_CODE`: `HAVE_POPEN`/`HAVE_PCLOSE`, `HAVE_FILENO`, `HAVE_STPCPY`, `HAVE_MEMMEM`, `HAVE_MEMRCHR`, `HAVE_STRCHRNUL`, `HAVE_WMEMPCPY`, `HAVE_MEMPCPY`, `HAVE_STRCASESTR`, `HAVE_PROCFS`, `HAVE_SYSINFO`, `HAVE_SYSFS`, `HAVE_PROCFS_PID_COMM` (kernel >= 2.6.33), `HAVE_POWERCAP` (>= 2.6.24).
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None at runtime; they select alternative implementations in U10–U13 and gate whole block files.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: `HAVE_PROCFS_PID_COMM` changes which pseudo-file is read (`/comm` vs `/status`) in procfs/OBS blocks; missing `_GNU_SOURCE` disables the `memmem`/`mempcpy` fast paths.

---

## 4. `utils.h` (U01–U15, UC1)

### U01 `u_ulltoa_p` (`:27`)
- **Behavior**: Writes decimal digits of `num` into `buf` least-significant first, appends NUL, reverses in place via swaps, returns pointer to the terminating NUL.
- **Pre**: `buf` writable for the number of digits plus one NUL.
- **Params**: `num` = value to format; `buf` = destination.
- **Return**: End pointer (`buf + digits`) pointing at the NUL.
- **Post**: `[buf, return)` holds decimal digits; `*return == '\0'`.
- **Side effects**: Writes only to `buf`.
- **Threading/reentrancy**: Pure/reentrant; no globals.
- **Edge cases**: `num == 0` produces `"0"`; no sign handling; caller must size buffer (e.g. `SIZE_T_MAX_DIGITS + 1` for 64-bit).

### U02 `u_utoa_p` (`:45`)
- **Behavior**: Thin wrapper: `return u_ulltoa_p(num, buf);` with unsigned-int widening.
- **Pre**: As U01.
- **Params**: `num` = 32-bit value; `buf` = destination.
- **Return**: U01's end pointer.
- **Post**: As U01.
- **Side effects**: Those of U01.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: `UINT_MAX` yields 10 digits; no overflow because of widening.

### U03 `u_utoa_le2_p` (`:51`)
- **Behavior**: If `num > 9`, writes two digits via division/modulo and NUL at `buf+2`; otherwise writes one digit and NUL at `buf+1`. Returns end pointer.
- **Pre**: `num <= 99`; `buf` writable for 3 bytes.
- **Params**: `num` = value; `buf` = destination.
- **Return**: `buf+1` or `buf+2` (at NUL).
- **Post**: Fixed-width up to 2 digits with NUL.
- **Side effects**: Writes only to `buf`.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Values > 99 overflow the two-digit field (no assert); used for clock hour/day where range is known.

### U04 `u_utoa_le3_p` (`:67`)
- **Behavior**: Fast two-digit path when `10 <= num <= 99` (via unsigned `(num-10) < 90`); one-digit path when `num < 10`; otherwise asserts `num <= 999` and writes three digits. Returns end pointer.
- **Pre**: `num <= 999`; `buf` writable for 4 bytes.
- **Params**: `num` = value; `buf` = destination.
- **Return**: End pointer at NUL (1–3 digits).
- **Post**: Correct decimal for in-range values.
- **Side effects**: Writes `buf`; `assert` may abort debug builds.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: `num > 999` is UB in release builds (assert removed) — callers with unbounded values must use U01/U02; A21 explicitly branches to U01 for watts >= 1000.

### U05 `u_isdigit` (`:94`)
- **Behavior**: `((unsigned)c - '0' < 10)`; no locale dependence.
- **Pre**: N/A beyond an `int` argument.
- **Params**: `c` = character code.
- **Return**: Nonzero for ASCII `'0'`–`'9'`, else 0.
- **Post**: No state change.
- **Side effects**: None.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Negative `c` converts to large unsigned and returns 0; EOF-safe.

### U06 `u_strtoull10` (`:100`)
- **Behavior**: Accumulates base-10 digits from `p` with wraparound multiplication, stops at first non-digit, writes the stop position to `*endp`, returns the accumulated value. No sign or overflow detection.
- **Pre**: `p` points to readable NUL-terminated text; `endp` writable.
- **Params**: `p` = input; `endp` = out pointer to first unconsumed char.
- **Return**: Parsed unsigned value (0 if no digits).
- **Post**: `*endp` points just past the consumed digits.
- **Side effects**: Writes `*endp` only.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Leading non-digit returns 0 with `*endp == p`; overflow wraps modulo 2^64; casts away const internally but does not write through `p`.

### U07 `u_strtou10` (`:111`)
- **Behavior**: `return u_strtoull10(p, endp);` truncated to `unsigned int`.
- **Pre**: As U06.
- **Params**: `p`, `endp` as U06.
- **Return**: Parsed 32-bit value.
- **Post**: `*endp` advanced as U06.
- **Side effects**: Those of U06.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Values above `UINT_MAX` truncate; POSIX-like parse conventions otherwise.

### U08 `u_atoull10` (`:117`)
- **Behavior**: Calls U06 with a local `unused` end pointer and discards it.
- **Pre**: As U06.
- **Params**: `p` = input.
- **Return**: Parsed value.
- **Post**: No externally visible state change.
- **Side effects**: None.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: No way to detect malformed input; used for known-numeric procfs fields.

### U09 `u_atou10` (`:124`)
- **Behavior**: `return u_atoull10(p);` truncated to `unsigned int`.
- **Pre**: As U08.
- **Params**: `p` = input.
- **Return**: Parsed 32-bit value.
- **Post**: No state change.
- **Side effects**: None.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Used for PID names from `/proc`; truncation harmless for realistic PIDs.

### U10 `u_stpcpy_len` (`:130`)
- **Behavior**: Copies exactly `n` bytes from `src` to `dst` using `mempcpy` when available (else `memcpy + n`), writes NUL at the returned position, returns end pointer.
- **Pre**: `dst` writable for `n+1`; `src` readable for `n`; no overlap requirement.
- **Params**: `dst`, `src`, `n`.
- **Return**: Pointer to the written NUL.
- **Post**: `[dst, dst+n)` == `src[0..n)`; `*return == '\0'`.
- **Side effects**: Writes `dst`.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: `n == 0` writes just NUL; overlapping ranges are undefined (memcpy semantics).

### U11 `u_mempcpy` (`:144`)
- **Behavior**: `mempcpy` when available, else `memcpy` + advance; returns one past the copied bytes (no NUL).
- **Pre**: `dst` writable `n`; `src` readable `n`; no overlap.
- **Params**: `dst`, `src`, `n`.
- **Return**: `dst + n`.
- **Post**: Bytes copied; no terminator written.
- **Side effects**: Writes `dst`.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Used by F11 for exact block text; callers must supply lengths.

### U12 `u_stpcpy` (`:156`)
- **Behavior**: `stpcpy` when available, else `strlen(src)` + `memcpy` + NUL; returns pointer to copied NUL.
- **Pre**: `src` NUL-terminated; `dst` writable for `strlen(src)+1`.
- **Params**: `dst`, `src`.
- **Return**: Pointer to the NUL written in `dst`.
- **Post**: `dst` holds a copy of `src`.
- **Side effects**: Writes `dst`.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Empty string returns `dst`; unbounded `strlen` on non-terminated input would over-read.

### U13 `u_strstr_len` (`:169`)
- **Behavior**: Under `HAVE_STPCPY` (a proxy for GNU extensions) uses `memmem(hs, hs_len, ne, ne_len)`; otherwise `strstr` and ignores lengths via `(void)` casts.
- **Pre**: Under memmem: buffers valid for given lengths; otherwise both strings NUL-terminated.
- **Params**: `hs`, `hs_len`, `ne`, `ne_len`.
- **Return**: Pointer into `hs` at the first match, or NULL.
- **Post**: No state change.
- **Side effects**: None.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Embedded NULs only match with the `memmem` path; fallback may read past `hs_len` if haystack lacks NUL; `ne_len == 0` behavior depends on libc.

### U14 `u_humanize` (`:188`)
- **Behavior**: In-place reduces `*size` through KiB/EiB thresholds and returns the unit character `'K'..'E'`, or `'\0'` below 1 KiB (value unchanged).
- **Pre**: `size` non-NULL.
- **Params**: `size` = in/out byte count.
- **Return**: Unit character or `'\0'`.
- **Post**: `*size` divided by the selected unit (integer truncation).
- **Side effects**: Mutates `*size`.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Values >= 1 EiB divide by EiB; no unit beyond `'E'`; zero and sub-KiB values unchanged.

### U15 `u_write_humanized` (`:219`)
- **Behavior**: Calls U14 on a local copy, formats the reduced number with U01, appends the unit char when nonzero, writes NUL, returns end pointer.
- **Pre**: `dst` writable for digits + 1 unit + NUL.
- **Params**: `dst` = destination; `size` = byte count (by value).
- **Return**: Pointer to terminating NUL.
- **Post**: `dst` holds `"<n>[K|M|G|T|P|E]"`.
- **Side effects**: Writes `dst` only (caller's `size` unchanged).
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Sub-KiB prints plain digits; `size == 0` yields `"0"`.

### UC1 `U_*` size constants (`:180`)
- **Behavior**: `U_KIB = 1024ULL`, `U_MIB = KIB*KIB`, up to `U_EIB = PIB*KIB`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time constants.
- **Edge cases**: All `unsigned long long`; no overflow at definition time.

---

## 5. `path.h` (P01)

### P01 `path_sysfs_resolve` (`:44`)
- **Behavior**: If `access(filename, F_OK) == 0`, returns the original pointer. Otherwise compiles a POSIX regex matching `/sys/devices.../<non-digit-prefix><digits>/<tail>`, builds a glob with `[0-9]*` in place of the numeric component, calls `glob`, and on a match returns a `malloc`'d copy of `gl_pathv[0]`; no match, regex failure, glob error, or malloc failure returns NULL. Regex is freed and glob storage released on all relevant paths.
- **Pre**: `filename` NUL-terminated; for the rewrite path it should start with `/sys/devices/platform` (documented constraint); buffer sized `PATH_MAX + NAME_MAX` on stack.
- **Params**: `filename` = configured sysfs path.
- **Return**: Original pointer if the file already exists; otherwise heap-allocated resolved path; NULL on failure.
- **Post**: On success the caller owns a valid path string (borrowed or owned — F21 compares pointer identity to decide).
- **Side effects**: Filesystem probes (`access`, `glob`), regex compilation/free, malloc; debug prints under `-DDEBUG`.
- **Threading/reentrancy**: Reentrant in isolation (no globals), but uses non-reentrant stdio only inside `DBG`; called at startup from F21.
- **Edge cases**: Regex requires a numeric component (`hwmon2`, `thermal_zone1`) followed by a filename; paths without digits cannot be rewritten and return NULL; `glob` order is unspecified but only `gl_pathv[0]` is used; `malloc` failure returns NULL without `globfree` in that branch (observed leak).

---

## 6. `blocks-struct.h` / `blocks.h` (T02, G28)

### T02 `g_block_ty` (`:22`)
- **Behavior**: Descriptor: `func` (render callback with canonical 4-arg signature), `arg`, `pad_left`, `pad_right`, `interval` (seconds; 0 = signal-only before F04's remap), `const unsigned char signal`, mutable `internal_tostatus_idx`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: F04 mutates `g_blocks[]` in place at startup; afterwards treated as read-only by F03/F05.
- **Edge cases**: `signal` is `const`, so runtime changes require a restart; `internal_tostatus_idx` is assigned by F04 before F03 reads it; `arg` may be replaced by F21 with a malloc'd path.

### G28 `g_blocks[]` (`:40`)
- **Behavior**: Static user-configurable array wiring every enabled block to pads, interval, and signal. Current entries (lines 62–122): webcam, OBS-on/OBS-recording (order-constrained), mic/speaker ALSA, date, four disk readers (`/home`, `/`), RAM percent/available, CPU temp/usage/power, GPU temp, time. Entries are gated by `HAVE_PROCFS`, `HAVE_SYSFS`, `HAVE_POWERCAP`, `USE_ALSA`, `USE_CUDA`, `USE_NVSPEED`.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Mutated in place by F21 (arg rewrite) and F04 (sort, index assignment, interval remap).
- **Threading/reentrancy**: Startup mutations only; afterwards read-only from main loop.
- **Edge cases**: OBS order constraint (on before recording) is documented in the array and must be preserved; `LEN(g_blocks)` sizes all parallel arrays; zero blocks would make F05's `g_wake_min` remain `UINT_MAX`.

---

## 7. `blocks/audio-alsa.c` (A01–A11, AM01–AM02, AT01, AG01–AG02)

### A01 `b_audio_alsa_cleanup_one` (`:48`)
- **Behavior**: If `handle` non-NULL, `snd_mixer_close` and NULL it; if `sid` non-NULL, `snd_mixer_selem_id_free` and NULL it; sets `init = 0`. Does not clear `elem` or cached volumes.
- **Pre**: `audio_alsa` points to an initialized or zeroed `b_audio_alsa_ty`.
- **Params**: `audio_alsa` = mixer state to clean.
- **Return**: `void; no value.`
- **Post**: `handle`/`sid` NULL, `init == 0`.
- **Side effects**: Releases ALSA resources; may mutate stderr indirectly (none here).
- **Threading/reentrancy**: Main-loop only; ALSA handles not shared with handlers.
- **Edge cases**: Safe to call twice (NULL checks); called from error paths A04/A06/A07.

### A02 `b_audio_alsa_cleanup` (`:62`)
- **Behavior**: Calls A01 on `b_audio_alsa_speaker` then `b_audio_alsa_mic`.
- **Pre**: Both globals exist (statically zeroed initially).
- **Params**: none.
- **Return**: `void; no value.`
- **Post**: Both mixer states cleaned.
- **Side effects**: Those of A01 twice.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Idempotent; called by A03 and on ALSA failures.

### A03 `b_audio_alsa_err` (`:69`)
- **Behavior**: Prints two lines to stderr with `snd_strerror()` of the speaker's and mic's stored `ret`, then calls A02.
- **Pre**: `ret` fields contain recent ALSA error codes.
- **Params**: none.
- **Return**: `void; no value.`
- **Post**: Mixer states cleaned; diagnostic emitted.
- **Side effects**: stderr writes, resource release.
- **Threading/reentrancy**: Main-loop error path only; uses `fprintf`, not signal-safe.
- **Edge cases**: Prints both errors even if only one device failed; used by `DIE_DO`.

### A04 `b_audio_alsa_init_internal` (`:77`)
- **Behavior**: Opens mixer, attaches to `card`, registers selem, loads mixer, allocates `sid` (NULL → `DIE(return -1)`), sets index 0 and name from `audio_alsa->selem_name`, finds element (NULL → cleanup + `-1`); for playback reads playback volume range and mute capability, for capture reads capture equivalents, else `DIE(return -1)`; sets `init = 1`, returns 0. Every ALSA error goes through `DIE_DO(A03())`.
- **Pre**: `audio_alsa` writable; `card` NUL-terminated; `playback_or_capture` is AM01 or AM02.
- **Params**: `audio_alsa` = state to initialize; `card` = ALSA card name; `playback_or_capture` = direction selector.
- **Return**: `0` on success; `-1` on selem-not-found/invalid direction/fatal error.
- **Post**: On success `handle`, `sid`, `elem`, ranges, `has_mute`, `init` populated.
- **Side effects**: Opens ALSA mixer resources; stderr/assert via DIE; may call A01/A03.
- **Threading/reentrancy**: Main-loop only; no locking around ALSA calls.
- **Edge cases**: Note the branch checks `playback_or_capture` for playback but `audio_alsa->playback_or_capture` for capture — normally identical; failure after open leaks nothing because A03 cleans both globals.

### A05 `b_audio_alsa_init` (`:115`)
- **Behavior**: `return b_audio_alsa_init_internal(audio_alsa, audio_alsa->card, audio_alsa->playback_or_capture);`.
- **Pre**: `card`/`playback_or_capture` fields set (as in AG01/AG02).
- **Params**: `audio_alsa` = state to initialize.
- **Return**: A04's result.
- **Post**: As A04.
- **Side effects**: Those of A04.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: No override of card/selem at call time.

### A06 `b_read_audio_alsa_vol` (`:123`)
- **Behavior**: Lazily initializes via A05 when `init == 0`; calls `snd_mixer_handle_events`; reads front-left volume for playback or capture; if `max_vol == min_vol` returns 0; otherwise computes `100 * (curr-min)/(max-min)` as an int (truncating). Errors go through `DIE_DO(A03())`.
- **Pre**: Mixer state valid or initializable.
- **Params**: `audio_alsa` = mixer state.
- **Return**: Percent `0..100`, `0` for degenerate range, `-1` if init failed; negative values must be treated as errors.
- **Post**: `curr_vol` and `ret` updated; `init` may become 1.
- **Side effects**: ALSA events/reads; possible cleanup via A03.
- **Threading/reentrancy**: Main-loop only; no locking.
- **Edge cases**: Volume can exceed 100 if ALSA reports above max range (no clamp); `max == min` guard prevents division by zero.

### A07 `b_read_audio_alsa_muted` (`:146`)
- **Behavior**: Lazily initializes; when `has_mute`, handles events and reads front-left playback/capture switch into `i = 1`, then returns `!i`; when no mute switch, returns 0 (unmuted). Errors → `DIE_DO(A03())`.
- **Pre**: Mixer state valid or initializable.
- **Params**: `audio_alsa` = mixer state.
- **Return**: `1` muted, `0` unmuted/no-switch, `-1` init failure.
- **Post**: `ret` updated; `init` may become 1.
- **Side effects**: ALSA reads; possible cleanup.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Switch value 0 means muted in ALSA; device without a switch always reports unmuted.

### A08–A11 `b_read_mic_vol` / `b_read_speaker_vol` / `b_read_mic_muted` / `b_read_speaker_muted` (`:170`, `:176`, `:182`, `:188`)
- **Behavior**: One-line wrappers forwarding to A06/A07 with AG02 (mic) or AG01 (speaker).
- **Pre**: Corresponding global mixer state available.
- **Params**: none (`void`).
- **Return**: A06/A07 result.
- **Post**: Those of A06/A07.
- **Side effects**: Those of A06/A07.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Mic/speaker states are independent and can be initialized at different times; each has its own `init` flag.

### AM01 / AM02 `B_AUDIO_ALSA_PLAYBACK` / `B_AUDIO_ALSA_CAPTURE` (`:27`, `:28`)
- **Behavior**: Enum-like constants `1` and `2` used as direction selectors in AT01/A04/A06/A07; `#undef`ed at file end.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: Any other value triggers `DIE(return -1)` in A04/A06/A07.

### AT01 `b_audio_alsa_ty` (`:30`)
- **Behavior**: Holds card/selem names, ALSA handles, element, min/max/current volume, last `ret`, `init`, direction, `has_mute`, and unused `last_vol`/`last_muted` fields.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Plain data; no synchronization.
- **Edge cases**: `last_vol`/`last_muted` are written nowhere in current code (dead fields, documented as such).

### AG01 / AG02 `b_audio_alsa_speaker` / `b_audio_alsa_mic` (`:44`, `:45`)
- **Behavior**: Statically initialized mixer states: card `"default"`, selem `"Master"`/`"Capture"`, directions AM01/AM02; all pointers/flags zero.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Mutated by A01/A04/A06/A07.
- **Threading/reentrancy**: Global mutable state, main-loop only.
- **Edge cases**: `selem_name` is fixed at initialization; different hardware needs source edits.

---

## 8. `blocks/audio.c` (A12–A14)

### A12 `b_write_speaker_vol` (`:28`)
- **Behavior**: Reads mute state (A10); on unmuted appends `ICON_AUDIO_SPEAKER_ON` + space, on muted appends `ICON_AUDIO_SPEAKER_OFF` (+ space unless icon empty). If muted == -1 sets `*interval = 60` and returns `dst` (empty text). Reads volume (A09); on failure sets `*interval = 60` and returns `dst`; otherwise appends 1–3 digits via U04.
- **Pre**: `dst` writable (32 bytes); `interval` writable; ALSA configured.
- **Params**: `dst` = output; `dst_size` = capacity (unused); `unused` = block arg (unused); `interval` = retry countdown out.
- **Return**: End pointer; may equal `dst` on error.
- **Post**: Rendered speaker icon/volume or empty string; `interval` possibly changed to 60.
- **Side effects**: ALSA reads, global mixer init, possible stderr from A03.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: `muted == 1` with empty off-icon still writes a space then volume; `muted == -1` returns early with no icon.

### A13 `b_write_mic_vol` (`:54`)
- **Behavior**: Reads A08; unmuted appends `ICON_AUDIO_MIC_ON`; muted sets `*interval = 4`, returns empty on `-1` or when `ICON_AUDIO_MIC_OFF` is empty, else appends off-icon; then reads volume, on failure sets `*interval = 4` and returns `dst`, otherwise appends space + 1–3 digits.
- **Pre**: As A12.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval`.
- **Return**: End pointer (possibly `dst`).
- **Post**: Rendered mic text; retry interval possibly set to 4.
- **Side effects**: ALSA reads/initialization.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Off-icon empty check uses `S_LEN(...) == 0`; the muted-but-icon-empty path leaves `dst` empty; volume path adds a space only on success (asymmetric with A12).

### A14 `b_write_mic_exists` (`:83`)
- **Behavior**: Reads `/proc/asound/cards` into a `B_PAGE_SIZE+1` stack buffer with A49; read failure → `DIE(return NULL)`; searches for `name` with U13; on match copies `name` into `dst`, else returns `dst` unchanged.
- **Pre**: `name` NUL-terminated; `dst` writable for `strlen(name)+1`; procfs available.
- **Params**: `dst` = output; `dst_size` (unused); `name` = card name to find; `interval` (unused).
- **Return**: End pointer after copied name, or `dst` when absent; NULL on read failure.
- **Post**: `dst` holds name only when found.
- **Side effects**: Opens/reads a procfs file; fatal on failure.
- **Threading/reentrancy**: Main-loop only; no global state.
- **Edge cases**: `(void)dst_size`/`(void)interval` are placed after `return`, so unreachable but harmless; substring match (not exact card) may produce false positives.

---

## 9. `blocks/cat.c` (A15)

### A15 `b_write_cat` (`:26`)
- **Behavior**: `dst_size == 0` → returns `dst` without touching files. Otherwise opens `filename` O_RDONLY (failure → `DIE(return NULL)`), reads up to `dst_size-1` bytes, closes (failure → DIE), trims at first `'\n'` via `memchr`, NUL-terminates, returns end pointer.
- **Pre**: `filename` NUL-terminated; `dst` writable for `dst_size` bytes.
- **Params**: `dst` = output; `dst_size` = capacity; `filename` = file to read; `interval` (unused).
- **Return**: End pointer, or `dst` for zero capacity, or NULL after DIE.
- **Post**: First line of file (or truncated prefix) in `dst`, NUL-terminated.
- **Side effects**: Opens/closes fd; stderr/assert on error.
- **Threading/reentrancy**: Main-loop only; no globals.
- **Edge cases**: Empty file returns `dst` with NUL; embedded NULs in file are not specially handled; `read` shorter than capacity leaves unused bytes.

---

## 10. `blocks/cpu.c` (A16–A22, AM03, AT02, AG03–AG09)

### A16 `b_cpu_init` (`:41`)
- **Behavior**: Single `open(filename, O_RDONLY)` attempt; no retry loop.
- **Pre**: `filename` NUL-terminated.
- **Params**: `filename` = procfs/sysfs path.
- **Return**: Open fd (>= 0) or `-1`.
- **Post**: Caller owns the fd on success.
- **Side effects**: Opens a file descriptor.
- **Threading/reentrancy**: Main-loop only; fds stored in globals.
- **Edge cases**: Missing sensor degrades to placeholder in A22/A19 rather than aborting; no `errno` printing here.

### A17 `b_read_cpu_usage` (`:54`)
- **Behavior**: Lazily opens `/proc/stat` into AG03 (failure → DIE). Reads via A48, parses the first seven jiffy counters with U06, computes `time` (all seven) and `cpu_time` (excluding idle/iowait). Zero total → 0; zero delta → stores sample and returns 0; else `100 * (cpu_time - last.cpu_time)/time_diff` truncated to int; stores sample in AG06.
- **Pre**: `/proc/stat` readable; AG06 initially zeroed.
- **Params**: none.
- **Return**: Usage percent (int), 0 on degenerate cases, -1 on read/open failure.
- **Post**: AG03 fd open, AG06 updated.
- **Side effects**: Reads procfs, mutates AG03/AG06.
- **Threading/reentrancy**: Main-loop only; shared sample state.
- **Edge cases**: First call compares against zero-initialized `last`, producing a lifetime-average value on the first tick; counter wrap (unsigned 64-bit) is ignored.

### A18 `b_cpu_energy_diff` (`:100`)
- **Behavior**: Pure `(curr >= prev) ? curr - prev : curr + max_range_uj - prev` for RAPL wrap correction.
- **Pre**: Counters/max range are consistent units (uJ).
- **Params**: `curr`, `prev` = consecutive readings; `max_range_uj` = counter wrap point.
- **Return**: Energy delta in uJ.
- **Post**: No state change.
- **Side effects**: None.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: `max_range_uj == 0` yields `curr - prev` even when wrapped; overflow wraps modulo 2^64 in theoretical cases.

### A19 `b_read_cpu_usage_power` (`:106`)
- **Behavior**: Lazily opens RAPL `energy_uj` and `max_energy_range_uj`; on any failure sets AG04 to `-2` and returns 0 (no abort). Reads energy with A48, reads `CLOCK_MONOTONIC`, computes diff with A18, updates AG07/AG09, and returns `energy_diff / (clock_diff * 1e6)` (uJ/s → W). Nonpositive clock delta → 0.
- **Pre**: `HAVE_POWERCAP`; capability (`cap_dac_read_search`) for RAPL files.
- **Params**: none.
- **Return**: Integer watts, `0` when unavailable or on same-tick calls, `-1` only on fatal read/clock errors.
- **Post**: AG04 fd cached (-1 untried, -2 unavailable, >= 0 open), AG07/AG08/AG09 updated.
- **Side effects**: Opens up to two fds, reads them, mutates globals.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Missing RAPL does not kill the bar; first sample has zero baseline, so first reading may be inflated; clock diff computed with mixed integer/double arithmetic.

### A20 `b_write_cpu_usage` (`:155`)
- **Behavior**: Calls A17; `-1` → `DIE(return NULL)` (and a redundant `usage <= -1` check); formats with U04.
- **Pre**: `/proc/stat` available; `dst` writable.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval` (unused).
- **Return**: End pointer or NULL after DIE.
- **Post**: 1–3 digit percentage written.
- **Side effects**: Those of A17.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Values > 999 are impossible for a percentage but would assert in U04; negative results from A17 are treated as fatal.

### A21 `b_write_cpu_usage_power` (`:171`)
- **Behavior**: Calls A19; uses U04 when `< 1000`, otherwise U01 (explicit comment: HEDT can exceed 999 W); no error check on -1 (renders as huge unsigned).
- **Pre**: `dst` writable for up to 21 bytes.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval` (unused).
- **Return**: End pointer.
- **Post**: Decimal watts written.
- **Side effects**: Those of A19.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: `-1` from A19 converts to a 10-digit unsigned; observed behavior worth capturing in `@note`.

### A22 `b_write_cpu_temp` (`:188`)
- **Behavior**: Lazily opens `temp_file` with A16; on failure writes `"?"` and returns (fd stays -1 so next tick retries). Otherwise delegates to A68 (`b_write_tempfd`) with the cached fd.
- **Pre**: `temp_file` NUL-terminated; `HAVE_SYSFS` in default config.
- **Params**: `dst`, `dst_size`, `temp_file` = sysfs sensor path, `interval` forwarded.
- **Return**: End pointer from placeholder or A68.
- **Post**: `?` or temperature digits in `dst`; AG05 may be set.
- **Side effects**: Opens fd, reads sysfs; no fatal exit on missing sensor.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: `temp_file` is ignored after first successful open (cached fd), so changing config at runtime has no effect.

### AM03 `SIZE_T_MAX_DIGITS` (`:31`)
- **Behavior**: 20, used to size RAPL decimal read buffers (`+1` for NUL).
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: 20 digits covers 64-bit unsigned maximum.

### AT02 `time_ty` (`:46`)
- **Behavior**: Seven jiffy counters plus derived `time` and `cpu_time`; one instance AG06 holds previous sample.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Plain data, main-loop only.
- **Edge cases**: `unsigned long long` fields; no timestamp field, so deltas depend on block cadence.

### AG03 / AG04 / AG05 (`:33`–`:35`)
- **Behavior**: Cached fds for `/proc/stat`, RAPL energy, and CPU temp; `-1` means "not yet opened", `-2` (AG04 only) means "unavailable".
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Opened by A17/A19/A22; never closed explicitly.
- **Threading/reentrancy**: Main-loop globals.
- **Edge cases**: FDs persist across SIGHUP restarts (F03 doesn't reset them).

### AG06 / AG07 / AG08 / AG09 (`:51`, `:92`–`:94`)
- **Behavior**: Previous CPU sample, previous RAPL energy, RAPL wrap point, previous monotonic clock; all zero-initialized.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Updated by A17/A19.
- **Threading/reentrancy**: Main-loop globals.
- **Edge cases**: First-use baseline zeros cause first-tick values that are not true deltas.

---

## 11. `blocks/disk.c` (A23–A28, AG10–AG14)

### A23 `b_fd_init` (`:35`)
- **Behavior**: If `*fdp == -1`, opens `file` O_RDONLY and stores it; returns `*fdp`.
- **Pre**: `fdp` points to a valid int (usually static AG13/AG14); `file` NUL-terminated.
- **Params**: `file` = mountpoint path; `fdp` = in/out cached fd.
- **Return**: Open fd or -1.
- **Post**: `*fdp` may be updated.
- **Side effects**: Opens a fd on first use.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: A failed open leaves -1, so every call retries; fd is never closed.

### A24 `b_mountpoint_getfd` (`:43`)
- **Behavior**: For `"/"` calls A23 with AG13; for `"/home"` with AG14; any other mountpoint returns 0 (sentinel "use statvfs by path").
- **Pre**: `mountpoint` NUL-terminated.
- **Params**: `mountpoint` = configured path.
- **Return**: fd > 0 cached fd, 0 unknown mountpoint, -1 open failure.
- **Post**: Corresponding fd global may be set.
- **Side effects**: Those of A23.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: String comparison is exact; trailing slash (`/home/`) falls back to path-based `statvfs`.

### A25 `b_read_statvfs` (`:53`)
- **Behavior**: If `g_time != AG12` or `AG11 != mountpoint`, records the new key and obtains an fd via A24; fd == 0 → `statvfs(mountpoint, sfs)`, fd > 0 → `fstatvfs(fd, sfs)`, fd < 0 → DIE; failures of both calls → DIE(return -1). Otherwise returns cached AG10 unchanged.
- **Pre**: `sfs` writable; `g_time` maintained by F13.
- **Params**: `mountpoint` = key/path; `sfs` = output struct (typically AG10).
- **Return**: 0 (fresh or cached), -1 after DIE.
- **Post**: AG10 holds current stats, AG11/AG12 hold cache key.
- **Side effects**: Filesystem stat calls, global cache writes.
- **Threading/reentrancy**: Main-loop only; cache is not thread-safe.
- **Edge cases**: Two blocks for the same mountpoint share one cached struct, so their successive calls in the same second reuse the same values; pointer identity on `mountpoint` is the cache key (different string objects for the same path cause a refresh).

### A26 `b_read_disk_usage_percent` (`:73`)
- **Behavior**: Calls A25; `f_blocks == 0` → 0; else `100 - f_bfree/f_blocks * 100` with long-double math, truncated to unsigned.
- **Pre**: Valid mountpoint.
- **Params**: `mountpoint` = filesystem path.
- **Return**: Percent used (0–100), or `(unsigned)-1` after DIE.
- **Post**: AG10/AG11/AG12 possibly refreshed.
- **Side effects**: Those of A25.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Uses `f_bfree` (not `f_bavail`), so reserved blocks are counted as used; values above 100 are impossible in practice.

### A27 `b_write_disk_usage_free` (`:84`)
- **Behavior**: Calls A25, then formats `f_bsize * f_bavail` with U15 (humanized units).
- **Pre**: Valid mountpoint; `dst` writable.
- **Params**: `dst`, `dst_size` (unused), `mountpoint`, `interval` (unused).
- **Return**: End pointer, or NULL after DIE.
- **Post**: Human-readable free space in `dst`.
- **Side effects**: Those of A25.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Multiplication is `fsblkcnt_t * fsfilcnt_t` promoted to unsigned long long by U15's signature; below 1 KiB prints plain bytes.

### A28 `b_write_disk_usage_percent` (`:94`)
- **Behavior**: Calls A26; `(unsigned)-1` → DIE(return NULL); formats with U01.
- **Pre**: Valid mountpoint.
- **Params**: `dst`, `dst_size` (unused), `mountpoint`, `interval` (unused).
- **Return**: End pointer or NULL.
- **Post**: Decimal percent in `dst`.
- **Side effects**: Those of A25/A26.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Zero-block filesystems render `"0"`.

### AG10–AG14 (`:28`–`:32`)
- **Behavior**: Cached `statvfs`, cached mountpoint pointer, cache generation (`(unsigned)-1` initially), and two mountpoint fds.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by A23/A25; read by A26–A28.
- **Threading/reentrancy**: Main-loop globals.
- **Edge cases**: FDs for `/` and `/home` are independent; other mountpoints never get a cached fd.

---

## 12. `blocks/gpu-nvidia.c` (A29–A41, AM04, AT03–AT05, AG15–AG16)

### A29 `b_gpu_cleanup` (`:63`)
- **Behavior**: If `b_gpu.init`, calls `nvmlShutdown()`; `free(b_gpu.buf)` and NULLs it. Does not clear `init`/`deviceCount`.
- **Pre**: `b_gpu` valid.
- **Params**: none.
- **Return**: `void; no value.`
- **Post**: NVML shut down (if initialized), buffer freed.
- **Side effects**: Frees memory, shuts NVML.
- **Threading/reentrancy**: Called from A30 error path; main-loop only.
- **Edge cases**: `init` remains 1 after cleanup — a later A37 would skip re-init and use NULL `buf`; observed latent issue to note.

### A30 `b_gpu_err` (`:72`)
- **Behavior**: Prints `nvmlErrorString(b_gpu.ret)` to stderr and calls A29.
- **Pre**: `b_gpu.ret` holds an NVML error.
- **Params**: none.
- **Return**: `void; no value.`
- **Post**: Cleanup performed, diagnostic emitted.
- **Side effects**: stderr, NVML shutdown/free.
- **Threading/reentrancy**: Main-loop error path.
- **Edge cases**: Used via `DIE_DO(A30())`; `assert(0)` follows in debug builds.

### A31 `b_gpu_nvmlDeviceGetTemperature` (`:80`)
- **Behavior**: With `USE_NVML_DEVICEGETTEMPERATUREV`, fills `nvmlTemperature_v1` struct and calls `nvmlDeviceGetTemperatureV`, copying `tmp.temperature` to `*temp`; otherwise calls `nvmlDeviceGetTemperature(dev, sensorType, temp)` directly. Returns NVML status.
- **Pre**: NVML initialized; `temp` writable; `dev` valid.
- **Params**: `dev`, `sensorType`, `temp`.
- **Return**: `nvmlReturn_t` from the underlying call.
- **Post**: `*temp` set on success.
- **Side effects**: NVML query; none to program globals (caller stores into `b_gpu.ret`).
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Versioned path uses a stack struct with explicit version field; older NVML headers use the simple API.

### A32 `b_gpu_init` (`:95`)
- **Behavior**: `nvmlInit`, `nvmlDeviceGetCount`, `calloc(deviceCount, sizeof)` into AG15.buf, then `nvmlDeviceGetHandleByIndex` for each device; any failure → `DIE_DO(A30())`; sets `init = 1`.
- **Pre**: NVML library/driver present; `USE_CUDA`.
- **Params**: none.
- **Return**: `void; no value.` (failures exit/assert).
- **Post**: `b_gpu.buf`, `deviceCount`, `init` set; NVML initialized.
- **Side effects**: NVML init, heap allocation, possible cleanup via A30.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: `deviceCount == 0` → `calloc(0, ...)` may return NULL and be treated as failure depending on libc; no per-device retry.

### A33 `b_gpu_read_temp` (`:115`)
- **Behavior**: Calls A31 with `NVML_TEMPERATURE_GPU`, stores status in `b_gpu.ret`, DIE_DO(A30) on failure, returns `*temp`.
- **Pre**: NVML initialized.
- **Params**: `dev`, `temp` (out).
- **Return**: Temperature value (unsigned).
- **Post**: `*temp` filled; `b_gpu.ret` set.
- **Side effects**: NVML query, possible cleanup via A30.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Error path cleans up globally (A29) rather than locally.

### A34 `b_gpu_read_usage` (`:124`)
- **Behavior**: `nvmlDeviceGetUtilizationRates`, stores status, DIE_DO(A30) on failure, returns `utilization->gpu`.
- **Pre**: NVML initialized.
- **Params**: `dev`, `utilization` (out).
- **Return**: GPU utilization percent.
- **Post**: `*utilization` filled; `b_gpu.ret` set.
- **Side effects**: NVML query.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Memory utilization inside the struct is read but ignored by this function.

### A35 `b_gpu_read_usage_vram` (`:133`)
- **Behavior**: `nvmlDeviceGetMemoryInfo`, DIE_DO(A30) on failure, returns `100 - free/total * 100` truncated to unsigned.
- **Pre**: NVML initialized; `total > 0`.
- **Params**: `dev`, `memory` (out).
- **Return**: Used VRAM percent.
- **Post**: `*memory` filled; `b_gpu.ret` set.
- **Side effects**: NVML query.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: `total == 0` divides by zero (long double division yields inf, cast to unsigned is UB); no guard.

### A36 `b_gpu_read_usage_power` (`:142`)
- **Behavior**: Active branch calls `nvmlDeviceGetPowerUsage(dev, power)` and converts milliwatts to watts with `(double)*power / 1000`, then returns `*power` (truncated). `#if 0` branch would use `nvmlDeviceGetFieldValues`.
- **Pre**: NVML initialized.
- **Params**: `dev`, `power` (in/out; written by NVML then overwritten by conversion).
- **Return**: Whole watts.
- **Post**: `*power` holds converted value; `b_gpu.ret` set.
- **Side effects**: NVML query.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Fractional watts truncated; error check happens after the conversion (conversion of an error value is harmless but odd).

### A37 `b_write_gpus` (`:159`)
- **Behavior**: Initializes NVML via A32 if `b_gpu.init == 0`; loops over devices accumulating A33/A34/A35/A36 results by `mon_type`; for multiple devices with `max_digits == 3` divides by count (average); formats with U04 when `max_digits == 3`, else U01.
- **Pre**: NVML available; `b_gpu.buf` valid after init; `mon_type` one of AT05 values.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval` (unused), `mon_type` = metric selector, `max_digits` = 3 for percent/temp, `(unsigned)-1` for power.
- **Return**: End pointer.
- **Post**: Aggregate metric rendered in `dst`.
- **Side effects**: NVML init/queries, possible global cleanup on error via A30.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: For power (`max_digits != 3`) no averaging occurs, so multiple GPUs' watts are summed; `mon_type` outside enum hits no case and leaves `avg = 0`.

### A38 `b_write_gpu_temp` (`:194`)
- **Behavior**: With `USE_NVSPEED`, lazily opens `temp_file` (single attempt; failure writes `"?"` and keeps fd -1 for retry) and delegates to A68; otherwise delegates to A37 with `B_GPU_MON_TEMP`.
- **Pre**: `USE_CUDA`; either nvspeed file or NVML available.
- **Params**: `dst`, `dst_size`, `temp_file` = nvspeed temp file (ignored in NVML branch), `interval` forwarded.
- **Return**: End pointer.
- **Post**: Temperature text or placeholder.
- **Side effects**: Opens fd or queries NVML.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: `temp_file` is ignored after the first successful open (AG16 caches fd).

### A39–A41 `b_write_gpu_usage` / `_vram` / `_power` (`:211`, `:217`, `:223`)
- **Behavior**: Thin wrappers over A37 selecting `B_GPU_MON_USAGE`/`B_GPU_MON_VRAM`/`B_GPU_MON_POWER_USAGE` with `max_digits` 3/3/`(unsigned)-1`.
- **Pre**: NVML initialized or initializable.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval` (unused).
- **Return**: A37's end pointer.
- **Post**: As A37.
- **Side effects**: Those of A37.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Power wrapper's unlimited width is deliberate; no per-call retry logic.

### AM04 `NVML_HEADER` (`:25`)
- **Behavior**: Default `"/opt/cuda/include/nvml.h"`, overridable by `config.h` (which defines it to the same value).
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: Missing header breaks the build when `USE_CUDA` is set.

### AT03 / AT04 / AT05 (`:37`, `:45`, `:53`)
- **Behavior**: Per-device NVML reading cache (`dev`, `temp`, `power`, `utilization`, `memory`), aggregate state (`buf`, `ret`, `deviceCount`, `init`), and metric enum (temp/usage/vram/power).
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Plain data, main-loop only.
- **Edge cases**: `init` is not cleared by A29 (noted above); enum values are used as switch cases in A37.

### AG15 / AG16 (`:51`, `:60`)
- **Behavior**: Global aggregate NVML state and cached nvspeed temperature fd.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Mutated by A29/A32/A38.
- **Threading/reentrancy**: Main-loop globals.
- **Edge cases**: `b_gpu_temp_fd` is non-static despite being file-local in intent (external linkage).

---

## 13. `blocks/obs.c` (A42–A44, AG17–AG18)

### A42 `b_write_obs` (`:28`)
- **Behavior**: If cached PID is 0, searches with A54; `-1` → NULL. If not found: when caching recording PID and an OBS PID is cached, sets retry `proc_interval`, else sets interval 65535 ("stop checking"); writes `proc_icon_off` and returns. If cached PID nonzero, builds `/proc/<pid>/(comm|status)` via A50 and validates with A52; a miss clears cache, sets 65535, writes off-icon; `-1` → DIE. On success writes `proc_icon_on` and sets `proc_interval`.
- **Pre**: `pid_cache` points to AG17/AG18; `proc_name` non-NULL; `dst` writable; OBS-on block must be ordered before OBS-recording (G28).
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval` (in/out), `proc_name`, `proc_name_len`, `pid_cache`, `proc_interval`, `proc_icon_on`, `proc_icon_off`.
- **Return**: End pointer after icon, or `dst` for offline, or NULL on A54 failure.
- **Post**: PID cache and interval updated; icon written.
- **Side effects**: Scans `/proc`, reads pid files, mutates caches and interval.
- **Threading/reentrancy**: Main-loop only; caches are globals.
- **Edge cases**: The `pid_cache == &b_obs_recording_pid && b_obs_open_pid` dependency is why G28's order matters; setting interval to 65535 effectively disables polling until a signal arrives; A54's `(unsigned)-1` error can arise from `opendir` failure.
- **SPECS.md drift**: draft notes the order dependency correctly; plan adds explicit `@pre` for it.

### A43 `b_write_obs_on` (`:73`)
- **Behavior**: Calls A42 with proc name `"obs"`, AG18 cache, `INTERVAL_OBS_ON`, and ICON_OBS_ON/OFF.
- **Pre**: As A42.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval`.
- **Return**: A42's result.
- **Post**: OBS-open state/icon rendered.
- **Side effects**: Those of A42.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Empty off-icon yields an unchanged `dst`.

### A44 `b_write_obs_recording` (`:79`)
- **Behavior**: Calls A42 with `"obs-ffmpeg-mux"`, AG17 cache, `INTERVAL_OBS_RECORDING`, and recording icons.
- **Pre**: A43 block must have run first (G28 constraint).
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval`.
- **Return**: A42's result.
- **Post**: Recording state/icon rendered.
- **Side effects**: Those of A42.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Without A43 first, the retry interval when recording is absent becomes 65535 instead of `proc_interval`.

### AG17 / AG18 (`:24`, `:25`)
- **Behavior**: Cached PIDs for the muxer and the OBS process; zero means "unknown/not running".
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by A42; read by A42 (cross-block dependency).
- **Threading/reentrancy**: Main-loop globals.
- **Edge cases**: `(unsigned)-1` is not stored (A42 returns NULL before that), but stale PIDs are revalidated via A52.

---

## 14. `blocks/procfs.c` / `blocks/procfs.h` (A45–A55, AM05, AT06)

### A45 `value_get` (`:34`)
- **Behavior**: Scans `procfs_buf` for `key` followed by `delimiter`, skipping by `key_len` and using `memchr` to jump to the next occurrence of `key[0]`; returns a pointer to the *key* position, not the value. Stops when fewer than `key_len` bytes remain.
- **Pre**: Buffers valid for given lengths; `key_len > 0`.
- **Params**: `procfs_buf`, `procfs_buf_len`, `key`, `key_len`, `delimiter`.
- **Return**: Pointer into `procfs_buf` at matching key, or NULL.
- **Post**: No state change.
- **Side effects**: None.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: A key at the very end (with no delimiter byte) is not matched; `key_len == 0` would make the loop step zero (never used).

### A46 `b_proc_value_get` (`:50`)
- **Behavior**: Calls A45; NULL → NULL. Advances past `key_len`, then skips spaces up to the remaining length, and returns a pointer to the value start (not NUL-terminated).
- **Pre**: As A45.
- **Params**: `procfs_buf`, `procfs_buf_len`, `key`, `key_len`, `delimiter`.
- **Return**: Pointer to value, or NULL.
- **Post**: No state change.
- **Side effects**: None.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: `procfs_buf_len -= key_len` happens before checking whether the value fits; a truncated buffer can yield a pointer at/near the end; caller controls valid ranges.

### A47 `b_proc_value_getull` (`:63`)
- **Behavior**: Calls A46; NULL → `(unsigned long long)-1`. Computes remaining length, decrements once (for delimiter), skips `space` characters, and parses with U08.
- **Pre**: Value text is decimal digits or empty.
- **Params**: `procfs_buf`, `procfs_buf_len`, `key`, `key_len`, `delimiter`, `space`.
- **Return**: Parsed value, or `ULLONG_MAX` sentinel on missing key.
- **Post**: No state change.
- **Side effects**: None.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Empty value parses as 0; a buffer where `val - procfs_buf >= procfs_buf_len` underflows the length, but A59 calls it with the full 4 KiB buffer so lengths are safe in practice.

### A48 `b_proc_read_filefd` (`:75`)
- **Behavior**: `dst_size == 0` → `(unsigned)-1`. `pread(fd, dst, dst_size-1, 0)`; `-1` → sentinel; otherwise NUL at `dst[read_sz]` and return `read_sz`.
- **Pre**: `fd` open and readable; `dst` writable `dst_size` bytes.
- **Params**: `dst`, `dst_size`, `fd`.
- **Return**: Bytes read, or `(unsigned)-1` on bad size/error.
- **Post**: `dst` NUL-terminated on success.
- **Side effects**: Reads from fd at offset 0 (does not move file position).
- **Threading/reentrancy**: Pure-ish; `pread` is thread-safe on the same fd.
- **Edge cases**: Empty file returns 0 with NUL at `dst[0]`; no retry on EINTR.

### A49 `b_proc_read_file` (`:87`)
- **Behavior**: `dst_size == 0` → sentinel; opens `filename` O_RDONLY (failure → sentinel); reads up to `dst_size-1`; closes (failure → sentinel); NUL-terminates; returns byte count.
- **Pre**: `filename` NUL-terminated; `dst` writable.
- **Params**: `dst`, `dst_size`, `filename`.
- **Return**: Bytes read or `(unsigned)-1`.
- **Post**: `dst` NUL-terminated on success; fd closed.
- **Side effects**: Opens/reads/closes a file.
- **Threading/reentrancy**: Reentrant; called from main-loop blocks.
- **Edge cases**: A close failure discards successfully read data; no EINTR retry.

### A50 `b_proc_pid_path` (`:108`)
- **Behavior**: Writes `"/proc/"`, decimal `pid`, and `suffix` into `dst` with U01/U10; NUL-terminates.
- **Pre**: `dst` writable for `S_LEN("/proc/") + 10 + suffix_len + 1`; `suffix` readable for `suffix_len`.
- **Params**: `dst`, `pid`, `suffix`, `suffix_len`.
- **Return**: `void; no value.`
- **Post**: Complete NUL-terminated path in `dst`.
- **Side effects**: Writes `dst`.
- **Threading/reentrancy**: Pure/reentrant; no globals.
- **Edge cases**: `pid == 0` produces `/proc/0/...`; stack buffers in A42/A54 are sized with `sizeof(unsigned int) * 3` (=12) as a digit-count bound.

### A51 `b_proc_name_match` (`:116`)
- **Behavior**: Under `HAVE_PROCFS_PID_COMM`, compares `proc_buf_sz - 1` to `proc_name_len` and requires exact bytes plus trailing `'\n'`. Otherwise searches for `"Name:\t"` via U13, advances past it, and requires `proc_buf_sz > proc_name_len`, matching bytes plus `'\n'`.
- **Pre**: Buffer contains file contents with a trailing newline; lengths valid.
- **Params**: `proc_buf`, `proc_buf_sz`, `proc_name`, `proc_name_len`.
- **Return**: 1 on match, 0 otherwise.
- **Post**: No state change.
- **Side effects**: None.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: `proc_buf_sz == 0` underflows the `-1` check in the `/comm` path (callers always pass `read_sz >= 1`); trailing newline is mandatory, so a `/comm` without newline does not match.

### A52 `b_proc_exist_at` (`:135`)
- **Behavior**: Opens `pid_status_path` (errno cleared first); `open` failure with `errno != ENOMEM` → 0, with ENOMEM → -1. Reads up to `B_PAGE_SIZE`, closes, read error → 0 (process may have vanished), NUL-terminates, and returns A51's result.
- **Pre**: Path NUL-terminated; procfs mounted.
- **Params**: `proc_name`, `proc_name_len`, `pid_status_path`.
- **Return**: 1 match, 0 absent/unreadable, -1 ENOMEM.
- **Post**: No globals changed.
- **Side effects**: Opens/reads/closes a file.
- **Threading/reentrancy**: Reentrant.
- **Edge cases**: `sizeof(buf) == 0` guard is a compile-time no-op; close return ignored; ENOMEM from `open` is treated as fatal (propagated by A54 as -1).

### A53 `b_proc_iter_next` (`:158`)
- **Behavior**: Walks lines within `[pos,end)`; splits each at the first `delimiter`, trims spaces from key and value, writes `key`/`key_len`/`val`/`val_len`, advances `iter->pos` past the newline (or to end for a final unterminated line), returns 1. Lines without a delimiter are skipped; returns 0 when exhausted.
- **Pre**: `iter` initialized by A55; output pointers non-NULL; buffer stable during iteration.
- **Params**: `iter` (in/out), `key`, `key_len`, `val`, `val_len`, `delimiter`.
- **Return**: 1 if a key/value line was produced, 0 at end.
- **Post**: `iter->pos` advanced; out parameters describe the current line (borrowed pointers into the buffer).
- **Side effects**: Mutates `iter` and out parameters.
- **Threading/reentrancy**: Pure with respect to globals; reentrant per iterator instance.
- **Edge cases**: Empty key/value lines are returned with length 0; trailing whitespace trimmed; a value containing the delimiter is split at the first occurrence.

### A54 `b_proc_exist` (`:198`)
- **Behavior**: Builds a `/proc/<pid>/(comm|status)` stack path template; `opendir("/proc/")` failure → `(unsigned)-1`; iterates `readdir`, skips names starting with `.` or non-digits, parses PID with U09, builds path via A50, calls A52; `-1` → closes dir and returns -1; first match returns PID immediately (directory left open on this path); after loop, `errno == EBADF` → -1, `closedir` failure → -1, otherwise 0.
- **Pre**: procfs mounted; `proc_name` NUL-terminated.
- **Params**: `proc_name`, `proc_name_len`.
- **Return**: PID (>0), 0 not found, `(unsigned)-1` on error.
- **Post**: On the not-found path the directory is closed; on the match path it remains open (observed leak).
- **Side effects**: Opens/reads `/proc`, closes dir on some paths.
- **Threading/reentrancy**: Reentrant; main-loop only.
- **Edge cases**: First matching PID wins (not necessarily the intended process); `errno` is cleared before iteration so a stale value doesn't trigger EBADF handling.

### A55 `b_proc_iter_init` (`procfs.h:49`)
- **Behavior**: Sets `iter->pos = buf`, `iter->end = buf + len`.
- **Pre**: `iter` writable; `buf` readable for `len` bytes.
- **Params**: `iter`, `buf`, `len`.
- **Return**: `void; no value.`
- **Post**: Iterator ready for A53.
- **Side effects**: Writes the two iterator fields.
- **Threading/reentrancy**: Pure/reentrant per iterator.
- **Edge cases**: `len == 0` gives empty range (`pos == end`) and A53 returns 0 immediately.

### AT06 `struct b_proc_iter` (`procfs.h:43`)
- **Behavior**: Two borrowed pointers delimiting the scan range.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Plain data; no synchronization.
- **Edge cases**: Pointers are only valid while the backing buffer lives; the struct does not own memory.

### AM05 `B_PAGE_SIZE` (`procfs.h:26`)
- **Behavior**: 4096, used to size procfs read buffers throughout blocks.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: `/proc` files larger than one page are truncated (e.g. `/proc/modules` with many modules may miss matches).

---

## 15. `blocks/ram.c` (A56–A61, AG19–AG22)

### A56 `b_ram_init` (`:39`)
- **Behavior**: Single `open(filename, O_RDONLY)`; returns fd or -1.
- **Pre**: `filename` NUL-terminated.
- **Params**: `filename` = `/proc/meminfo` path.
- **Return**: fd or -1.
- **Post**: Caller owns fd.
- **Side effects**: Opens a fd.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Missing file triggers DIE in A57 (unlike CPU's placeholder behavior).

### A57 `b_meminfo_read` (`:48`)
- **Behavior**: If `g_time == AG21`, returns cached data immediately. Otherwise updates AG21, lazily opens `/proc/meminfo` into AG19 (failure → DIE), reads via A48 into `meminfo`, stores length in AG22, DIE on read failure, returns 0.
- **Pre**: `meminfo` writable `meminfo_sz`; `g_time` maintained.
- **Params**: `meminfo`, `meminfo_sz`.
- **Return**: 0, or -1 after DIE.
- **Post**: AG19 fd and AG20/AG21/AG22 cache updated.
- **Side effects**: Reads procfs, mutates globals.
- **Threading/reentrancy**: Main-loop only; cache not thread-safe.
- **Edge cases**: Both RAM blocks run at the same interval, so the second block in a tick reuses the first block's data; pointer/size handed to A47 in A59 uses `sizeof(b_meminfo)` rather than AG22 (reads stale bytes but bounded by the static buffer).

### A58 `b_read_ram_usage_percent` (`:65`)
- **Behavior**: Refreshes via A57; iterates lines with A55/A53 looking for `MemTotal` and `MemAvailable`, parses with U08, stops once both found; missing either → DIE; computes `100 - avail/total*100` as int.
- **Pre**: `/proc/meminfo` readable.
- **Params**: none.
- **Return**: Percent used (int), -1 after DIE.
- **Post**: AG20/AG21/AG22 possibly updated.
- **Side effects**: Those of A57.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Exact key-length comparison avoids matching `MemAvailable` as `MemTotal`; `total == 0` divides by zero (long double, cast to int is UB).

### A59 `b_read_ram_usage_available` (`:98`)
- **Behavior**: Refreshes via A57; extracts `MemAvailable` with A47 (delimiter `:`, space `' '`); sentinel → DIE; converts KiB to bytes with `U_KIB`.
- **Pre**: `/proc/meminfo` readable.
- **Params**: none.
- **Return**: Available bytes, or `(unsigned long long)-1` after DIE.
- **Post**: Those of A57.
- **Side effects**: Those of A57.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Uses `sizeof(b_meminfo)` as the buffer length (not AG22), so stale tail bytes are searchable; value conversion may overflow for absurd meminfo values.

### A60 `b_write_ram_usage_percent` (`:110`)
- **Behavior**: Calls A58, DIE on -1, formats with U04.
- **Pre**: `/proc/meminfo` available.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval` (unused).
- **Return**: End pointer or NULL.
- **Post**: Decimal percent written.
- **Side effects**: Those of A58.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Values > 999 assert in U04 (not possible for a percentage).

### A61 `b_write_ram_usage_available` (`:124`)
- **Behavior**: Calls A59, DIE on sentinel, formats with U15.
- **Pre**: As A59.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval` (unused).
- **Return**: End pointer or NULL.
- **Post**: Humanized available bytes in `dst`.
- **Side effects**: Those of A59.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Sub-KiB values print raw bytes (never happens for meminfo).

### AG19–AG22 (`:33`–`:36`)
- **Behavior**: Cached `/proc/meminfo` fd, 4 KiB+1 buffer, generation key (`(unsigned)-1` initially), and cached byte count.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by A57; read by A58/A59.
- **Threading/reentrancy**: Main-loop globals.
- **Edge cases**: FD never closed; generation uses coarse `g_time`, so within-second changes are not observed.

---

## 16. `blocks/shell.c` (A62)

### A62 `b_write_shell` (`:29`)
- **Behavior**: `popen(cmd, "r")` (failure → DIE), `io_fileno(fp)` (MH16; `-1` → `pclose` + DIE), `read(fd, dst, dst_size-1)`, `pclose` (failure → DIE), read failure → DIE; finds first `'\n'` with `memchr`, replaces it (or the byte at end of read) with NUL, returns that pointer.
- **Pre**: `HAVE_POPEN`/`HAVE_PCLOSE`/`HAVE_FILENO`; `cmd` NUL-terminated; `dst_size > 0` (callers pass 32).
- **Params**: `dst`, `dst_size`, `cmd`, `interval` (unused).
- **Return**: End pointer (at inserted NUL), or NULL after DIE.
- **Post**: First line of command output in `dst`, NUL-terminated.
- **Side effects**: Forks a shell, writes to its stdin pipe indirectly, waits via `pclose`, writes `dst`.
- **Threading/reentrancy**: Main-loop only; `popen`/`pclose` are not async-signal-safe; no global state.
- **Edge cases**: `dst_size == 0` would read `-1` bytes converted to huge size (configuration constraint); multi-line output truncated at first newline; command exit status is only checked via `pclose` return, not `WEXITSTATUS`.

---

## 17. `blocks/temp.c` (A63–A68, AM06)

### A63 `b_write_temp_placeholder` (`:32`)
- **Behavior**: Copies `B_TEMP_PLACEHOLDER` (`"?"`) into `dst` with U10 and returns end pointer.
- **Pre**: `dst` writable for 2 bytes.
- **Params**: `dst`.
- **Return**: `dst + 1` (at NUL).
- **Post**: `"?"` written.
- **Side effects**: Writes `dst`.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: None beyond buffer size.

### A64 `b_temp_format` (`:41`)
- **Behavior**: `read_sz < 3` → placeholder (A63). Otherwise strips a trailing `'\n'` if present, subtracts 3 (millidegrees), writes NUL at that position, returns `dst + read_sz`.
- **Pre**: `dst` contains at least `read_sz` readable bytes from a sensor; `read_sz` from a read/pread call.
- **Params**: `dst`, `read_sz`.
- **Return**: End pointer at NUL (temperature digits) or placeholder end.
- **Post**: Buffer holds whole degrees (or `?`).
- **Side effects**: Writes `dst`.
- **Threading/reentrancy**: Pure/reentrant.
- **Edge cases**: Exactly 3 bytes (`"000"`) yields empty string; a value without newline still drops the last three chars; negative temperatures are not handled (leading `-` would be dropped with the millidigits).

### A65 `b_write_tempfd_internal` (`:55`)
- **Behavior**: `pread(fd, dst, 7, 0)` (3 digits + 3 millidigits + newline) and delegates to A64; `dst_size` explicitly unused.
- **Pre**: `fd` open; `dst` writable for 8 bytes.
- **Params**: `dst`, `dst_size` (unused), `fd`.
- **Return**: A64's end pointer.
- **Post**: Formatted temperature or `?`.
- **Side effects**: Reads fd at offset 0.
- **Threading/reentrancy**: Reentrant; no globals.
- **Edge cases**: A failed pread (-1) triggers the `read_sz < 3` placeholder path; sensor values with more digits are truncated by the 7-byte read.

### A66 `b_write_temp_internal` (`:63`)
- **Behavior**: Opens `temp_file`; failure → placeholder. Reads 7 bytes, closes (failure → placeholder), `read_sz <= 3` → placeholder, else A64. `dst_size` unused.
- **Pre**: `temp_file` NUL-terminated.
- **Params**: `dst`, `dst_size` (unused), `temp_file`.
- **Return**: End pointer.
- **Post**: Formatted temperature or `?`, fd closed.
- **Side effects**: Opens/reads/closes a sensor file.
- **Threading/reentrancy**: Main-loop only; reentrant in isolation.
- **Edge cases**: Missing/transient sensor never aborts; the block retries on its next tick; close failure discards a valid read.

### A67 `b_write_temp` (`:78`)
- **Behavior**: Thin wrapper over A66; `interval` unused.
- **Pre**: As A66.
- **Params**: `dst`, `dst_size`, `temp_file`, `interval` (unused).
- **Return**: A66's end pointer.
- **Post**: As A66.
- **Side effects**: Those of A66.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: None.

### A68 `b_write_tempfd` (`:88`)
- **Behavior**: Thin wrapper over A65; `interval` unused.
- **Pre**: As A65.
- **Params**: `dst`, `dst_size`, `fd`, `interval` (unused).
- **Return**: A65's end pointer.
- **Post**: As A65.
- **Side effects**: Those of A65.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Used by A22 (CPU temp), A38 (nvspeed GPU temp).

### AM06 `B_TEMP_PLACEHOLDER` (`:26`)
- **Behavior**: `"?"`, used by A63/A66 on sensor failure.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: None.
- **Threading/reentrancy**: Compile-time.
- **Edge cases**: One-byte text keeps status layout stable; no DIE on missing sensor.

---

## 18. `blocks/time.c` (A69–A72, AG23–AG24)

### A69 `b_time_init` (`:28`)
- **Behavior**: `time(NULL)`; `-1` → return -1; `localtime(&t)`; NULL → -1; returns `tm->tm_gmtoff`.
- **Pre**: `time`/`localtime` available; `TZ` environment set as desired.
- **Params**: none.
- **Return**: UTC offset in seconds (time_t), or -1 on failure.
- **Post**: No globals written by this function (A70 caches the result in AG23).
- **Side effects**: Reads system clock/timezone.
- **Threading/reentrancy**: Uses `localtime` (not thread-safe) but called once from main loop.
- **Edge cases**: `-1` is also a plausible UTC offset (west of UTC by one second — not realistic); failure sentinel conflates with valid offsets in theory.

### A70 `b_read_time` (`:42`)
- **Behavior**: Lazily calls A69 into AG23; `-1` → NULL. Calls `time(NULL)` (failure → NULL), adds `utc_off`, and returns `gmtime_r(&t, &g_tm)` (AG24).
- **Pre**: `g_tm` writable; AG23 initially -1.
- **Params**: none.
- **Return**: Pointer to static `g_tm`, or NULL.
- **Post**: AG23 cached, AG24 filled.
- **Side effects**: Mutates AG23/AG24.
- **Threading/reentrancy**: `gmtime_r` is reentrant w.r.t. other threads, but AG24 is shared; main-loop only.
- **Edge cases**: Uses fixed captured offset, so DST transitions during a long-running process are not reflected; `time_t` addition may overflow in extreme cases.

### A71 `b_write_time` (`:59`)
- **Behavior**: Calls A70; NULL → DIE(return NULL). Converts hour to 12-hour with AM/PM (`0 → 12 AM`, `12 → 12 PM`), writes hour with U03, `':'`, zero-padded minutes, space, meridiem + `'M'`, NUL. Sets `*interval = 60 - tm_sec` so the next update lands on the minute boundary.
- **Pre**: `dst` writable for ~9 bytes; `interval` writable.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval` (out).
- **Return**: End pointer or NULL after DIE.
- **Post**: Time text in `dst`; `interval` set.
- **Side effects**: Those of A70; writes `dst`/`interval`.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: `tm_sec == 0` yields interval 60 (not 0); the configured interval in G28 (59) is overridden on the first render.

### A72 `b_write_date` (`:104`)
- **Behavior**: Calls A70; NULL → DIE. Writes weekday from a 7-entry table (`S_LEN("Day, ")` = 5 bytes), day via U03, space, month from a 12-entry table (`S_LEN("Mon ")` = 4), year via U02 with `tm_year + 1900`, NUL. Sets `*interval = MIN(secs_until_midnight, 65535)` with an explicit comment that wrapping made the date re-run every ~5.8 h.
- **Pre**: As A71.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval` (out).
- **Return**: End pointer or NULL.
- **Post**: Date text in `dst`; `interval` clamped to 65535.
- **Side effects**: Those of A70; writes `dst`/`interval`.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Clamp means near-midnight waits may be shorter than a full day, which is intended; year beyond 9999 prints more digits (U02 handles arbitrary width).

### AG23 / AG24 (`:25`, `:39`)
- **Behavior**: Cached UTC offset (sentinel -1) and shared `struct tm` result buffer.
- **Pre**: N/A.
- **Params**: N/A.
- **Return**: N/A.
- **Post**: N/A.
- **Side effects**: Written by A69/A70; read by A71/A72.
- **Threading/reentrancy**: Main-loop globals; not thread-safe.
- **Edge cases**: Both time blocks share AG24, so A71 and A72 in the same tick see the same `tm` (they call A70 again and overwrite it).

---

## 19. `blocks/webcam.c` (A73)

### A73 `b_write_webcam_on` (`:33`)
- **Behavior**: Reads `/proc/modules` into a `B_PAGE_SIZE+1` buffer with A49 (failure → DIE(return NULL)); searches for `"uvcvideo"` with U13; on match writes `ICON_WEBCAM_ON` into `dst`; otherwise leaves `dst` unchanged (empty off-icon by config).
- **Pre**: procfs mounted; `dst` writable for icon length; `HAVE_PROCFS`.
- **Params**: `dst`, `dst_size` (unused), `unused` (unused), `interval` (unused).
- **Return**: End pointer or NULL after DIE.
- **Post**: Icon written only when the module is loaded.
- **Side effects**: Reads `/proc/modules`.
- **Threading/reentrancy**: Main-loop only.
- **Edge cases**: Truncated read at 4 KiB may miss the module entry; substring match on module text.

---

## 20. Declared-only prototypes (X01, X02)

### X01 `b_read_temp` (`blocks/temp.h:29`)
- **Behavior**: Declared as `int b_read_temp(const char *temp_file)` but **no definition exists** anywhere in the repository's in-scope sources (verified by search). It is not called by any in-scope code.
- **Pre**: N/A (no implementation); if implemented, `temp_file` would need to be a NUL-terminated sensor path.
- **Params**: `temp_file` = nominal sensor path (declaration only).
- **Return**: Declared `int`; no observed behavior.
- **Post**: N/A.
- **Side effects**: None today; linking any caller would fail.
- **Threading/reentrancy**: No implementation to characterize.
- **Edge cases**: Plan supplies a declaration-side contract solely for traceability and flags the missing definition as a documentation/implementation gap; implementation must not invent behavior.

### X02 `b_write_gpu_all` (`blocks/gpu-nvidia.h:29`)
- **Behavior**: Declared as a standard 4-argument block writer, but **no definition exists**; not called by in-scope code. The commented-out G28 entries for GPU usage/vram/power hint at an earlier aggregate renderer.
- **Pre**: N/A (no implementation).
- **Params**: `dst`, `dst_size`, `unused`, `interval` (declaration only).
- **Return**: Declared `char *`; no observed behavior.
- **Post**: N/A.
- **Side effects**: None today; linking any caller would fail.
- **Threading/reentrancy**: No implementation to characterize.
- **Edge cases**: Plan supplies a declaration-side contract flagged as a gap; do not claim it aggregates metrics — current aggregate behavior lives in A37 (`b_write_gpus`).

---

## 21. Cross-cutting edge cases and consistency checks

- **Signal/restart interaction**: F28 sets every bit and `g_restart`; F24 consumes the mask but skips `g_getcmds_sig` when restarting. F03 zeroes countdowns and `g_wake_min`, so F14 schedules a full refresh within one second.
- **Countdown authority**: Only F13 decrements `b_sleeps`; signal passes call F05 with `use_signal = 1`, which does not decrement. Render callbacks may rewrite their own `b_sleeps` via F01's `interval` pointer (A12/A13/A38/A42/A43/A44/A71/A72).
- **Cache generations**: Disk (A25) and RAM (A57) key caches on the coarse `g_time` and, for disk, on pointer identity of the mountpoint. Two blocks sharing a mountpoint in the same tick share one stat snapshot.
- **Fatal vs placeholder policy**: CPU temp (A22) and nvspeed GPU temp (A38) degrade to `"?"`; RAPL power (A19) degrades to `0`; ALSA failures retry with longer intervals (A12/A13); most procfs/statvfs/meminfo failures go through `DIE`.
- **Caller buffer contract**: Every block writer ignores `dst_size` in practice and assumes the 32-byte canonical row enforced by F01/M04; this is a documented precondition in each block-writer `@pre`.
- **SPECS.md reconciliation**: All 118 source anchors map one-to-one to the 118 in-scope function definitions (including header-inline A55). Two declared-only prototypes (X01/X02) and all 42 type/global/macro items are new work. The 54 test/bench anchors in `SPECS.md` remain out of scope and must not be copied into `SPEC-PLAN.md`. Draft contracts missing `@return`/`@note` are completed; the F18 wording and non-X11 `const g_write_dst` issue (G16/F29) are corrected above.
