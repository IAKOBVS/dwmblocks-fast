# SPEC-PLAN.md — paste-ready Doxygen contracts

Planning-only document. Every block below is ready to paste immediately above its inventory item. Tags follow the mandatory set: `@anchor spec_<name>`, `@brief`, `@pre`, `@param` for **every** parameter, `@return` (including `void; no value.`), `@post`, `@par Side Effects:`, `@par Threading and Reentrancy:`, `@note`. Types/globals/macros use `@param N/A` and `@return N/A` where applicable. Anchors are unique across this document.

Implementation order: paste blocks file by file, then run the repository's spec check (this repository's `SPEC-PLAN.md` is the source of truth for the contract text; `SPECS.md` drafts are input only). Do not copy the 54 test/bench anchors from `SPECS.md` into source.

---

## File: `dwmblocks-fast.c` — functions

### F01 `g_getcmd` (`:156`)

```c
/**
 * @anchor spec_g_getcmd
 * @brief Invoke a block renderer with the canonical 32-byte row buffer size.
 *
 * @pre `func` is non-NULL; `dst` has room for one status row; `interval` is writable.
 * @param dst Destination scratch buffer for one rendered block.
 * @param func Block render callback to invoke.
 * @param arg Opaque argument forwarded unchanged to `func`.
 * @param interval In/out countdown pointer forwarded to `func`, which may rewrite it.
 * @return Exactly the callback's return value (end pointer, or NULL on failure).
 * @post No wrapper state changes; buffer and `*interval` are as written by `func`.
 *
 * @par Side Effects:
 *   Only those of the invoked callback.
 * @par Threading and Reentrancy:
 *   Pure adapter; use from the single main loop; no locking or handler use.
 * @note The size passed to `func` is always `sizeof(g_statusblocks[0])`; callers
 *       must validate `func` and buffer capacity (M04, F03).
 */
```

### F02 `compare_interval_and_signal` (`:162`)

```c
/**
 * @anchor spec_compare_interval_and_signal
 * @brief qsort comparator for `g_block_ty` by interval, then signal.
 *
 * @pre `a` and `b` point to live `g_block_ty` objects for the call duration.
 * @param a First qsort element.
 * @param b Second qsort element.
 * @return 1 if `a` follows `b`, -1 if `a` precedes `b`, 0 when both keys tie.
 * @post Neither object is modified; ordering is conveyed by the return value.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant; safe from any thread with valid inputs.
 * @note Used by F04; equal keys return 0, so original print order is preserved by
 *       `internal_tostatus_idx` rather than by sort stability.
 */
```

### F03 `b_init` (`:178`)

```c
/**
 * @anchor spec_b_init
 * @brief Validate `g_blocks[]` and populate the scheduler's parallel arrays.
 *
 * @pre F04 has assigned `internal_tostatus_idx` and remapped zero intervals.
 * @post On 0, all `b_*` arrays mirror `g_blocks[]`, every countdown is 0 and
 *       `g_wake_min == 0`; on -1, DIE has printed/asserted.
 *
 * @par Side Effects:
 *   Writes all parallel arrays and `g_wake_min`; may print to stderr and assert.
 * @par Threading and Reentrancy:
 *   Main-loop init and SIGHUP-restart context only; no locking.
 * @note Rejects pad sums above M04, NULL callbacks, and signals above M02;
 *       re-running after restart does not re-sort or re-run F04.
 * @return 0 on success; -1 after DIE on a validation failure.
 * @param void No parameters.
 */
```

### F04 `g_getcmds_init` (`:208`)

```c
/**
 * @anchor spec_g_getcmds_init
 * @brief Seed the status buffer, sort blocks by interval/signal, then call F03.
 *
 * @pre `g_blocks[]` is fully initialized; `g_status_str` is writable.
 * @post `g_blocks[]` sorted by (interval, signal); signal-only blocks carry
 *       interval `(unsigned short)-1`; print indices and `b_*` arrays initialized.
 *
 * @par Side Effects:
 *   Mutates `g_blocks[]`, `g_status_str`, and all arrays written by F03.
 * @par Threading and Reentrancy:
 *   Startup only; single-threaded, no locking.
 * @note The left pad is copied with `memcpy` and relies on static zero-init for
 *       its terminator; this is the only in-place sort of `g_blocks[]`.
 * @return void; no value.
 * @param void No parameters.
 */
```

### F05 `g_internal_getcmds` (`:231`)

```c
/**
 * @anchor spec_g_internal_getcmds
 * @brief Run due or signal-matched blocks and refresh scheduler/change state.
 *
 * @pre F03 initialized the parallel arrays; `B_SLEEP` values are consistent.
 * @param use_signal 0 selects the tick pass; nonzero selects the signal pass.
 * @param signal User signal index matched against `B_SIGNAL(i)` in signal mode.
 * @return 0 after a complete pass; -1 after DIE if a renderer returns NULL.
 * @post `g_wake_min` is the minimum countdown over all blocks; due blocks have
 *       fresh text; change flags and `g_status_start_idx` reflect this pass.
 *
 * @par Side Effects:
 *   Invokes render callbacks; writes countdowns, block rows, lengths, and
 *   change counters; may print/assert via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop tick/signal passes only; callbacks are non-reentrant; no locking.
 * @note Every block is visited even in signal mode so `g_wake_min` stays a full
 *       snapshot; a renderer may rewrite its own countdown after the call;
 *       identical same-length output is suppressed per block.
 */
```

### F06 `g_getcmds` (`:279`)

```c
/**
 * @anchor spec_g_getcmds
 * @brief Perform one tick pass by calling F05 with signal mode disabled.
 *
 * @pre F03 initialized the scheduler arrays.
 * @return F05's result: 0 on success, -1 after DIE.
 * @post Due blocks have been rendered and scheduler state refreshed.
 *
 * @par Side Effects:
 *   Those of F05.
 * @par Threading and Reentrancy:
 *   Main-loop tick pass only; no locking.
 * @note The `signal` argument of F05 is passed as 0 and ignored in this mode.
 * @param void No parameters.
 */
```

### F07 `g_getcmds_sig` (`:289`)

```c
/**
 * @anchor spec_g_getcmds_sig
 * @brief Perform one signal pass, rendering only blocks bound to `signal`.
 *
 * @pre F03 initialized the scheduler arrays; `signal` is a configured user index.
 * @param signal User signal index offset from M03.
 * @return F05's result: 0 on success, -1 after DIE.
 * @post Matching blocks rendered; `g_wake_min` still covers all blocks.
 *
 * @par Side Effects:
 *   Those of F05 for signal-matched blocks.
 * @par Threading and Reentrancy:
 *   Main-loop signal pass only; handlers only set G17, never call this directly.
 * @note Signal passes do not decrement countdowns and do not change the absolute
 *       deadline computed by F14.
 */
```

### F08 `g_sigaction` (`:295`)

```c
/**
 * @anchor spec_g_sigaction
 * @brief Install a signal handler with SA_RESTART and all signals blocked.
 *
 * @pre `signum` is a valid signal number; `handler` is a valid handler value.
 * @param signum Signal whose disposition is replaced.
 * @param handler Handler function pointer for the new disposition.
 * @return 0 on success; -1 after DIE on sigfillset/sigaction failure.
 * @post Process-wide disposition for `signum` changed; handler runs with all
 *       signals blocked and interrupted syscalls restarted.
 *
 * @par Side Effects:
 *   Modifies the process signal table and may print/assert on failure.
 * @par Threading and Reentrancy:
 *   Initialization only; process-wide effect; no locking.
 * @note `sigfillset(&sa.sa_mask)` prevents nested handlers; handlers therefore
 *       never race each other within this process.
 */
```

### F09 `g_sig_block` (`:309`)

```c
/**
 * @anchor spec_g_sig_block
 * @brief Add the configured signal set to the calling thread's mask.
 *
 * @pre G23 (`sigset_rt`) initialized by F10.
 * @return void; no value.
 * @post All signals in G23 are blocked in the calling thread.
 *
 * @par Side Effects:
 *   Changes the calling thread's signal mask; failures are ignored.
 * @par Threading and Reentrancy:
 *   Called at the end of F10; meaningful only in this single-threaded process.
 * @note F15 temporarily unblocks signals via an empty `pselect` mask; there is
 *       no permanent unblock path.
 * @param void No parameters.
 */
```

### F10 `g_init_signals` (`:315`)

```c
/**
 * @anchor spec_g_init_signals
 * @brief Initialize signal sets, install all handlers, then block RT signals.
 *
 * @pre F03 populated `b_signals`; G23/G24 are writable.
 * @return 0 on success; -1 after DIE on any failure or out-of-range signal.
 * @post Handlers installed for RT dummies, block signals, SIGTERM/SIGINT/SIGHUP;
 *       G23 blocked in the calling thread.
 *
 * @par Side Effects:
 *   Changes process signal dispositions and thread mask; may print to stderr.
 * @par Threading and Reentrancy:
 *   Startup only; no locking; process-wide side effects.
 * @note Under M01, every RT signal gets F25 first; user signal `n` maps to
 *       M03 + n and must not exceed M02 or SIGRTMAX. SIGHUP maps to F28.
 * @param void No parameters.
 */
```

### F11 `g_status_get` (`:361`)

```c
/**
 * @anchor spec_g_status_get
 * @brief Compose the current status string, rebuilding only changed regions.
 *
 * @pre `dst == g_status_str`; the left pad is present; G21 was set by F05.
 * @param dst Base of the composed status buffer.
 * @return Pointer one past the last status byte, before any newline.
 * @post `g_status_str` reflects current blocks; G22/G12 updated; G21 reset to
 *       `(unsigned int)-1`.
 *
 * @par Side Effects:
 *   Writes the status buffer and G22; resets G21.
 * @par Threading and Reentrancy:
 *   Main-loop only; relies on shared mutable layout state; no locking.
 * @note The fast path applies only to exactly one same-length change and reuses
 *       G12; zero changes or any length change force a full rebuild from G21.
 */
```

### F12 `g_mono_ns` (`:395`)

```c
/**
 * @anchor spec_g_mono_ns
 * @brief Return CLOCK_MONOTONIC time as unsigned nanoseconds.
 *
 * @pre CLOCK_MONOTONIC is available.
 * @return Nanoseconds since the monotonic epoch as `unsigned long long`.
 * @post No program state changes.
 *
 * @par Side Effects:
 *   None; only reads the system clock.
 * @par Threading and Reentrancy:
 *   Safe from any thread; no shared state.
 * @note The `clock_gettime` return value is ignored, so a failing clock leaves
 *       the result undefined; callers assume success.
 * @param void No parameters.
 */
```

### F13 `g_ticks_advance` (`:413`)

```c
/**
 * @anchor spec_g_ticks_advance
 * @brief Advance wall-clock counters by elapsed whole seconds and decrement sleeps.
 *
 * @pre `now >= g_last_ns`; scheduler globals seeded by F24.
 * @param now Current monotonic nanoseconds (normally from F12).
 * @return void; no value.
 * @post G26 == `now`; G27 carries the sub-second remainder; G01 and every
 *       `B_SLEEP` reduced by elapsed whole seconds.
 *
 * @par Side Effects:
 *   Writes G25/G26/G27 of the scheduler and all countdowns.
 * @par Threading and Reentrancy:
 *   Main-loop tick path only; no locking.
 * @note Sub-second calls leave G27 accumulated; `now < g_last_ns` would underflow;
 *       long stalls clamp countdowns to zero instead of bursting.
 */
```

### F14 `g_next_deadline` (`:433`)

```c
/**
 * @anchor spec_g_next_deadline
 * @brief Compute the next absolute monotonic deadline from scheduler state.
 *
 * @pre G26/G27 and G03 reflect the current pass.
 * @return Absolute monotonic nanoseconds for the next tick boundary.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None (pure expression over scheduler globals).
 * @par Threading and Reentrancy:
 *   Main-loop only; reentrant given stable state.
 * @note Derived from state, so signal passes never shift the deadline; assumes
 *       at least one block keeps G03 below `UINT_MAX`.
 * @param void No parameters.
 */
```

### F15 `g_sleep_till` (`:444`)

```c
/**
 * @anchor spec_g_sleep_till
 * @brief Sleep until an absolute deadline, returning early on interruption.
 *
 * @pre Relevant signals are blocked (F09/F10); G24 is initialized empty.
 * @param deadline Absolute monotonic nanoseconds to wait for.
 * @return 0 when the deadline was reached; 1 if `pselect` failed or was interrupted.
 * @post Wall time advanced to the deadline or the call returned early.
 *
 * @par Side Effects:
 *   Sleeps the process; no globals written.
 * @par Threading and Reentrancy:
 *   Main-loop only; `pselect` temporarily unblocks all signals during the wait.
 * @note The loop retries short waits; a handler setting G17 yields return 1 and
 *       F24 services the mask immediately while recomputing the same deadline.
 */
```

### F16 `g_XStoreNameLen` (`:458`)

```c
/**
 * @anchor spec_g_XStoreNameLen
 * @brief Replace the root window WM_NAME property using an explicit byte length.
 *
 * @pre `USE_X11`; `dpy` open; `w` valid; `name` readable for `len` bytes.
 * @param dpy Open X display.
 * @param w Window whose WM_NAME is replaced.
 * @param name Raw status bytes (need not be NUL-terminated).
 * @param len Exact number of bytes to write.
 * @return Xlib Status: nonzero on success, 0 on failure.
 * @post WM_NAME holds exactly `len` bytes from `name`.
 *
 * @par Side Effects:
 *   Queues an XChangeProperty request; no state in this process changes.
 * @par Threading and Reentrancy:
 *   Main-loop only; Xlib is not generally thread-safe.
 * @note Avoids a `strlen`; F18 ignores the returned Status.
 */
```

### F17 `g_init_x11` (`:465`)

```c
/**
 * @anchor spec_g_init_x11
 * @brief Open the default display and cache screen and root window.
 *
 * @pre `USE_X11` and a usable DISPLAY.
 * @return 0 on success; -1 after DIE if the display cannot be opened.
 * @post G13/G14/G15 initialized to the display, default screen and root window.
 *
 * @par Side Effects:
 *   Opens an X connection; may print to stderr and assert.
 * @par Threading and Reentrancy:
 *   Startup only; single-threaded.
 * @note No X error handler is installed; runtime display loss is not handled.
 * @param void No parameters.
 */
```

### F18 `g_status_write_x11` (`:480`)

```c
/**
 * @anchor spec_g_status_write_x11
 * @brief Publish the status string to the X root window and flush X output.
 *
 * @pre `USE_X11`; F17 initialized G13/G15; `status` readable for `status_len` bytes.
 * @param status Composed status bytes.
 * @param status_len Exact byte count (from F11's end pointer).
 * @return void; no value.
 * @post WM_NAME updated and the X connection flushed.
 *
 * @par Side Effects:
 *   XChangeProperty and XFlush traffic; no program globals written.
 * @par Threading and Reentrancy:
 *   Main-loop only; Xlib is not generally thread-safe.
 * @note F16's Status is ignored here, so X failures do not propagate to F20.
 */
```

### F19 `g_status_write_stdout` (`:488`)

```c
/**
 * @anchor spec_g_status_write_stdout
 * @brief Append a newline to the status buffer and write the whole line to stdout.
 *
 * @pre `status` writable for `status_len + 1` bytes; stdout open.
 * @param status Mutable composed status buffer.
 * @param status_len Byte count before the newline.
 * @return 0 on a full write; -1 after DIE on a short or failed write.
 * @post One newline-terminated line written to fd 1; buffer terminator replaced.
 *
 * @par Side Effects:
 *   Writes to stdout; may print to stderr and assert.
 * @par Threading and Reentrancy:
 *   Main-loop only; `write` itself is async-signal-safe but is not used in handlers.
 * @note Partial writes are fatal (no retry); G05 reserves the extra byte.
 */
```

### F20 `g_status_write` (`:498`)

```c
/**
 * @anchor spec_g_status_write
 * @brief Compose and publish the status string to the configured destination.
 *
 * @pre `g_status_changed != 0`; `status == g_status_str`; G16 initialized.
 * @param status Status buffer to compose and publish.
 * @return 0 on success; -1 after DIE on a stdout failure.
 * @post Status published; G12 set; G19/G20 cleared.
 *
 * @par Side Effects:
 *   Writes to stdout or X11 depending on G16; mutates three globals.
 * @par Threading and Reentrancy:
 *   Main-loop only; no locking.
 * @note In non-X11 builds only G_WRITE_STDOUT exists; unknown G16 values publish
 *       nothing but still clear the flags.
 */
```

### F21 `g_paths_sysfs_resolve` (`:522`)

```c
/**
 * @anchor spec_g_paths_sysfs_resolve
 * @brief Rewrite configured sysfs paths whose enumerated component may change.
 *
 * @pre `g_blocks[]` initialized; P01 may return malloc'd strings.
 * @return 0 on success; -1 after DIE if resolution fails.
 * @post Every `/sys/` arg points to an existing original or resolved path.
 *
 * @par Side Effects:
 *   May allocate via P01, mutates `g_blocks[i].arg`, and prints under -DDEBUG.
 * @par Threading and Reentrancy:
 *   Startup only; single-threaded.
 * @note Detection uses `strstr`, so any arg containing `/sys/` is rewritten;
 *       replaced literals are intentionally never freed. Must precede F04.
 * @param void No parameters.
 */
```

### F22 `g_status_init` (`:542`)

```c
/**
 * @anchor spec_g_status_init
 * @brief Run sysfs resolution, X11 setup, block init, and signal setup in order.
 *
 * @pre `g_blocks[]` and compile-time config are available.
 * @return 0 on success; -1 after DIE from any initializer.
 * @post Sysfs paths resolved; X connection open if enabled; scheduler arrays and
 *       signal handlers installed; RT signals blocked.
 *
 * @par Side Effects:
 *   Aggregates F21/F17/F04/F10 side effects.
 * @par Threading and Reentrancy:
 *   Startup only; single-threaded; no locking.
 * @note Order matters: paths are resolved before F04 copies `arg`, and signals
 *       are installed after scheduler arrays exist.
 * @param void No parameters.
 */
```

### F23 `g_status_cleanup` (`:557`)

```c
/**
 * @anchor spec_g_status_cleanup
 * @brief Close the X display during normal shutdown.
 *
 * @pre F17 succeeded in an `USE_X11` build.
 * @return void; no value.
 * @post X display closed; no other resources released.
 *
 * @par Side Effects:
 *   XCloseDisplay closes the connection; F27 does not call this path.
 * @par Threading and Reentrancy:
 *   Called once from F29 after the loop; single-threaded.
 * @note Sysfs paths, ALSA/NVML state and cached fds are not freed here.
 * @param void No parameters.
 */
```

### F24 `g_status_mainloop` (`:566`)

```c
/**
 * @anchor spec_g_status_mainloop
 * @brief Run the event loop: service signals or ticks, publish changes, sleep.
 *
 * @pre F22 completed and G17/G18 are clear.
 * @return 0 after one pass under -DTEST; otherwise the loop never returns.
 * @post Each pass leaves scheduler globals, status text, and G17 consistent.
 *
 * @par Side Effects:
 *   Reads/clears G17 atomically; invokes F03/F06/F07/F13/F14/F20/F15; sleeps.
 * @par Threading and Reentrancy:
 *   Main loop only; `__sync_fetch_and_and` avoids losing handler bits; no locking.
 * @note Restart takes precedence over pending signal bits; missed deadlines
 *       collapse to one catch-up pass; the trailing return 0 is unreachable.
 * @param void No parameters.
 */
```

### F25 `g_handler_sig_dummy` (`:612`)

```c
/**
 * @anchor spec_g_handler_sig_dummy
 * @brief Report an unexpected realtime signal to stderr from a handler.
 *
 * @pre M01 enabled; installed by F10 as a signal handler.
 * @param signum Unexpected signal number.
 * @return void; no value.
 * @post Best-effort diagnostic line written; no program state changed.
 *
 * @par Side Effects:
 *   Writes to stderr with `write`.
 * @par Threading and Reentrancy:
 *   Async-signal context; uses only stack buffers and async-signal-safe helpers.
 * @note Avoids `fprintf` deliberately; negative numbers get a leading '-'.
 */
```

### F26 `g_handler_sig` (`:628`)

```c
/**
 * @anchor spec_g_handler_sig
 * @brief Record a user signal in the pending bitmask.
 *
 * @pre Installed by F10; `signum` within the configured RT/fallback range.
 * @param signum Delivered signal number.
 * @return void; no value.
 * @post The bit for `signum - M03` is set in G17; other bits preserved.
 *
 * @par Side Effects:
 *   Writes a `volatile sig_atomic_t` global.
 * @par Threading and Reentrancy:
 *   Async-signal context; single `sig_atomic_t` store; no locking needed.
 * @note Index 0 is ignored and out-of-range indices are dropped; multiple
 *       signals accumulate rather than overwriting each other.
 */
```

### F27 `g_handler_term` (`:636`)

```c
/**
 * @anchor spec_g_handler_term
 * @brief Print an exit message and terminate immediately with success status.
 *
 * @pre Installed on SIGTERM/SIGINT by F10.
 * @param signum Delivered signal (unused).
 * @return void; no value; never returns.
 * @post Process terminated with EXIT_SUCCESS; no cleanup runs.
 *
 * @par Side Effects:
 *   Writes to stderr and calls `_Exit`.
 * @par Threading and Reentrancy:
 *   Async-signal context; `write` and `_Exit` are async-signal-safe.
 * @note F23 is bypassed; the exit code is success even on a termination signal.
 */
```

### F28 `g_handler_restart` (`:644`)

```c
/**
 * @anchor spec_g_handler_restart
 * @brief Mark all signal bits pending and request a scheduler reinit.
 *
 * @pre Installed on SIGHUP by F10.
 * @param signum Delivered signal (unused).
 * @return void; no value.
 * @post G17 is all bits set and G18 is 1; F24 will consume both next pass.
 *
 * @par Side Effects:
 *   Writes two `volatile sig_atomic_t` globals.
 * @par Threading and Reentrancy:
 *   Async-signal context; two `sig_atomic_t` stores; no locking.
 * @note Pending signal bits are overwritten deliberately; restart wins and
 *       triggers F03 without re-running F04.
 */
```

### F29 `main` (`:652`)

```c
/**
 * @anchor spec_main
 * @brief Parse `-p`, initialize the statusbar, run the loop, and clean up.
 *
 * @pre Standard process arguments.
 * @param argc Number of argv entries.
 * @param argv Argument vector; only the exact string "-p" is recognized.
 * @return EXIT_SUCCESS after normal loop completion and cleanup.
 * @post Process exits with status 0; all init/loop work has completed.
 *
 * @par Side Effects:
 *   May set G16; runs F22, F24 and F23 and all their side effects.
 * @par Threading and Reentrancy:
 *   Single-threaded entry point; no locking.
 * @note argv[0] is inspected too; unknown arguments are ignored. In non-X11
 *       builds G16 is declared const while this function still assigns it,
 *       an observed source inconsistency flagged for follow-up.
 */
```

---

## File: `dwmblocks-fast.c` — type, state objects, macros

### T01 `g_write_ty` (`:70`)

```c
/**
 * @anchor spec_g_write_ty
 * @brief Destination selector enum for published status text.
 *
 * @details `G_WRITE_STATUSBAR = 0` selects F18; `G_WRITE_STDOUT` selects F19.
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A (compile-time type).
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable type; no runtime state or synchronization.
 * @note Defined in the .c file, not the public header; G16 is its only instance.
 */
```

### G01 `g_time` (`:58`; extern in `dwmblocks-fast.h:4`)

```c
/**
 * @anchor spec_g_time
 * @brief Coarse seconds counter used as a cache generation by disk and RAM blocks.
 *
 * @details Advanced only by F13; read by A25 and A57.
 * @pre N/A (global object).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F13; read by disk/RAM cache helpers.
 * @par Threading and Reentrancy:
 *   Main-loop state; no synchronization; handlers do not touch it.
 * @note Zero-initialized; `unsigned int` wraps after roughly 136 years. The
 *       extern declaration in `dwmblocks-fast.h` is the same entity, not a
 *       second contract.
 */
```

### G02 `b_sleeps` (`:75`)

```c
/**
 * @anchor spec_b_sleeps
 * @brief Per-block countdown in seconds, indexed by sorted scheduler index.
 *
 * @details Decremented by F13, reloaded by F05, and rewritten directly by
 *          render callbacks through F01's interval pointer.
 * @pre N/A (global array).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Mutated by F03/F05/F13 and by block writers.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Unsigned short; clamped to zero on large elapsed times; interval 65535
 *       reloads as 65534 for signal-only blocks.
 */
```

### G03 `g_wake_min` (`:79`)

```c
/**
 * @anchor spec_g_wake_min
 * @brief Minimum countdown across all blocks, used to schedule F15's sleep.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F03/F05; read by F14.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Recomputed on signal passes too; initialized to 0 by F03 so the first
 *       deadline is immediate.
 */
```

### G04 `b_blocks` (`:80`)

```c
/**
 * @anchor spec_b_blocks
 * @brief Parallel array of render callbacks and opaque arguments.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F03; read via M06/M07 in F05.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note `arg` may be NULL or a heap pointer installed by F21; NULL `func` is
 *       rejected by F03.
 */
```

### G05 `b_intervals` (`:84`)

```c
/**
 * @anchor spec_b_intervals
 * @brief Configured interval copy in seconds for each scheduler entry.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F03; read by F05.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Signal-only blocks hold 65535 after F04; callback-rewritten intervals
 *       update only `b_sleeps`, not this array.
 */
```

### G06 `b_tostatus_idxs` (`:86`)

```c
/**
 * @anchor spec_b_tostatus_idxs
 * @brief Permutation from sorted scheduler index to original print index.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F03; read via M12.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Must fit in unsigned char; G28 must stay within 32 entries.
 */
```

### G07 `b_statusblocks_len` (`:88`)

```c
/**
 * @anchor spec_b_statusblocks_len
 * @brief Rendered text length for each print index.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F05; read by F05 and F11 via M13.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Drives per-block change detection and F11's layout; values above 32
 *       indicate a misbehaving block writer.
 */
```

### G08 `b_statuses` (`:89`)

```c
/**
 * @anchor spec_b_statuses
 * @brief Pad strings for each print index.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F03; read by F11 via M08/M09.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Indexed by `B_TOSTATUS(i)`, not by scheduler index; pad pointers are
 *       borrowed from `g_blocks[]` for process lifetime.
 */
```

### G09 `b_signals` (`:93`)

```c
/**
 * @anchor spec_b_signals
 * @brief User signal index for each scheduler entry.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F03; read by F05 and F10 via M14.
 * @par Threading and Reentrancy:
 *   Main-loop/startup state; no locking.
 * @note 0 denotes timer-only; values above M02 are rejected by F03.
 */
```

### G10 `g_statusblocks` (`:95`)

```c
/**
 * @anchor spec_g_statusblocks
 * @brief Matrix of last rendered text for each print index.
 *
 * @details 32 bytes per row (M04); written with U10 and compared with memcmp.
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F05; read by F05/F11.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Rows are NUL-terminated by U10; bytes past the terminator are stale and
 *       never compared.
 */
```

### G11 `g_status_str` (`:96`)

```c
/**
 * @anchor spec_g_status_str
 * @brief Single composed status buffer published to X11 or stdout.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F04, F11 and F19 (newline).
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Sized by M05; statically zero-initialized so F04's memcpy leaves a NUL.
 */
```

### G12 `g_status_str_len` (`:97`)

```c
/**
 * @anchor spec_g_status_str_len
 * @brief Length of the last published status, excluding the newline.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F20; read by F11's fast path.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Valid only when F11's single-change fast path is taken.
 */
```

### G13 `g_dpy` (`:137`)

```c
/**
 * @anchor spec_g_dpy
 * @brief Open X display pointer used for status publication.
 *
 * @pre N/A (`USE_X11` build).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F17; read by F18/F23.
 * @par Threading and Reentrancy:
 *   Main-loop only; Xlib connection is not protected for concurrent use.
 * @note NULL before F17; absent in non-X11 builds.
 */
```

### G14 `g_screen` (`:138`)

```c
/**
 * @anchor spec_g_screen
 * @brief Default X screen number cached during initialization.
 *
 * @pre N/A (`USE_X11` build).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written and read by F17.
 * @par Threading and Reentrancy:
 *   Main-loop/startup only.
 * @note Used only to obtain G15.
 */
```

### G15 `g_win_root` (`:139`)

```c
/**
 * @anchor spec_g_win_root
 * @brief Root window of the default screen, target of WM_NAME updates.
 *
 * @pre N/A (`USE_X11` build).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F17; read by F18.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Absent in non-X11 builds.
 */
```

### G16 `g_write_dst` (`:140`/`:142`)

```c
/**
 * @anchor spec_g_write_dst
 * @brief Selected output destination for published status text.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F29 in X11 builds; read by F20.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Mutable G_WRITE_STATUSBAR under USE_X11, const G_WRITE_STDOUT otherwise;
 *       F29's assignment conflicts with the const variant (observed issue).
 */
```

### G17 `g_signal_mask` (`:144`)

```c
/**
 * @anchor spec_g_signal_mask
 * @brief Atomic bitmask of pending user signals.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   ORed by F26, saturated by F28, read-and-cleared by F24.
 * @par Threading and Reentrancy:
 *   Explicit handler/main-loop handoff using `__sync_fetch_and_and` on a
 *   `volatile sig_atomic_t`.
 * @note Bit 0 is unused; width limits high user signal numbers on narrow
 *       `sig_atomic_t` platforms.
 */
```

### G18 `g_restart` (`:145`)

```c
/**
 * @anchor spec_g_restart
 * @brief Flag requesting a scheduler reinitialization on the next pass.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Set by F28; cleared by F24 before calling F03.
 * @par Threading and Reentrancy:
 *   Signal-handler/main-loop handoff via `volatile sig_atomic_t`.
 * @note Multiple SIGHUPs coalesce into one reinit; restart wins over pending bits.
 */
```

### G19 `g_status_changed` (`:146`)

```c
/**
 * @anchor spec_g_status_changed
 * @brief Count of blocks whose text changed in the current pass.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Incremented by F05; read by F11/F24; cleared by F20.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note 0 suppresses publishing; values other than 1 force F11's slow path.
 */
```

### G20 `g_status_changed_len` (`:147`)

```c
/**
 * @anchor spec_g_status_changed_len
 * @brief Count of length changes observed in the current pass.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Incremented by F05; read by F11; cleared by F20.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Per-block suppression uses a local flag, so unchanged blocks are not
 *       copied merely because this global is nonzero.
 */
```

### G21 `g_status_start_idx` (`:148`)

```c
/**
 * @anchor spec_g_status_start_idx
 * @brief Earliest print index changed in the current pass.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Lowered by F05; read and reset to `UINT_MAX` by F11.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note F11 is called only when G19 is nonzero, so a valid index is available.
 */
```

### G22 `g_status_idx` (`:149`)

```c
/**
 * @anchor spec_g_status_idx
 * @brief Cached byte offsets of print blocks within `g_status_str`.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Rebuilt by F11's slow path; reused by its fast path.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Offsets are relative to the position after the left pad; a length
 *       change always forces a full rebuild.
 */
```

### G23 `sigset_rt` (`:151`)

```c
/**
 * @anchor spec_sigset_rt
 * @brief Signal set blocked in the main thread during normal execution.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Initialized by F10; read by F09.
 * @par Threading and Reentrancy:
 *   Static process-wide set, read-only after initialization.
 * @note Contains all RT signals when M01 is enabled plus configured block signals.
 */
```

### G24 `sigset_empty` (`:152`)

```c
/**
 * @anchor spec_sigset_empty
 * @brief Empty signal mask passed to `pselect` in F15.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Initialized by F10; read by F15.
 * @par Threading and Reentrancy:
 *   Static, read-only after initialization.
 * @note Empty means all signals are unblocked only while the wait is in progress.
 */
```

### G25 `g_sched_ns` (`:402`)

```c
/**
 * @anchor spec_g_sched_ns
 * @brief Absolute monotonic deadline used for the current sleep.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F24; read by F24 when calling F15.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Recomputed after every pass from F14.
 */
```

### G26 `g_last_ns` (`:403`)

```c
/**
 * @anchor spec_g_last_ns
 * @brief Last monotonic timestamp observed by the tick scheduler.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F13/F24; read by F13/F14.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Signal passes do not update it, which keeps deadlines stable.
 */
```

### G27 `g_rem_ns` (`:404`)

```c
/**
 * @anchor spec_g_rem_ns
 * @brief Sub-second nanosecond carry between tick passes.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by F13; read by F14.
 * @par Threading and Reentrancy:
 *   Main-loop state; no locking.
 * @note Left accumulated when no whole second has elapsed; F14 subtracts it to
 *       recover the exact tick boundary.
 */
```

### M01 `HAVE_RT_SIGNALS` (`:35`)

```c
/**
 * @anchor spec_HAVE_RT_SIGNALS
 * @brief Compile-time flag for POSIX realtime signal support.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; selects F25 installation and M02/M03 definitions.
 * @par Threading and Reentrancy:
 *   Immutable compile-time configuration.
 * @note Defined only when `_POSIX_REALTIME_SIGNALS > 0`.
 */
```

### M02 `G_SIGNAL_MAX` (`:41`)

```c
/**
 * @anchor spec_G_SIGNAL_MAX
 * @brief Maximum user signal index accepted by F03/F10/F24/F26.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note `SIGRTMAX - SIGRTMIN` with M01, otherwise 31; config `SIG_*` must fit.
 */
```

### M03 `SIGMINUS` (`:61`)

```c
/**
 * @anchor spec_SIGMINUS
 * @brief Base signal number for user signal index conversion.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note `SIGRTMIN` with M01, else `SIGUSR1 - 1`; index 0 is reserved and ignored.
 */
```

### M04 `G_STATUSBLOCKLEN` (`:66`)

```c
/**
 * @anchor spec_G_STATUSBLOCKLEN
 * @brief Canonical byte capacity of one rendered block row.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Value 32; passed as `dst_len` by F01 and used by F03 for pad validation.
 */
```

### M05 `G_STATUSLEN` (`:68`)

```c
/**
 * @anchor spec_G_STATUSLEN
 * @brief Compile-time byte size of the composed status buffer.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Uses `sizeof(g_statusblocks)` twice to over-provision; the final +1
 *       covers F19's newline.
 */
```

### M06 `B_FUNC` (`:99`)

```c
/**
 * @anchor spec_B_FUNC
 * @brief Lvalue accessor for a block's render callback.
 *
 * @pre N/A (macro); index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_blocks[idx].func`; assignment through it writes the array.
 * @par Threading and Reentrancy:
 *   No synchronization; main-loop context only.
 * @note Written by F03, read by F05.
 */
```

### M07 `B_ARG` (`:100`)

```c
/**
 * @anchor spec_B_ARG
 * @brief Lvalue accessor for a block's opaque argument.
 *
 * @pre N/A (macro); index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_blocks[idx].arg`; may be assigned by F03.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note The pointer may be NULL, a string literal, or a malloc'd sysfs path.
 */
```

### M08 `B_PAD_LEFT` (`:102`)

```c
/**
 * @anchor spec_B_PAD_LEFT
 * @brief Lvalue accessor for a block's left pad string, indexed by print index.
 *
 * @pre N/A (macro); print index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_statuses[idx].pad_left`; assignment writes the array.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note Unlike most B_* macros this uses the print index from M12; read by F11.
 */
```

### M09 `B_PAD_RIGHT` (`:103`)

```c
/**
 * @anchor spec_B_PAD_RIGHT
 * @brief Lvalue accessor for a block's right pad string, indexed by print index.
 *
 * @pre N/A (macro); print index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_statuses[idx].pad_right`; assignment writes the array.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note Pads are validated for total length by F03; read by F11.
 */
```

### M10 `B_SLEEP` (`:105`)

```c
/**
 * @anchor spec_B_SLEEP
 * @brief Lvalue accessor for a block's countdown.
 *
 * @pre N/A (macro); scheduler index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_sleeps[idx]`; frequently assigned by F03/F05/F13 and blocks.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note The folded `left` value in F05 is read through this macro.
 */
```

### M11 `B_INTERVAL` (`:106`)

```c
/**
 * @anchor spec_B_INTERVAL
 * @brief Lvalue accessor for a block's configured interval.
 *
 * @pre N/A (macro); scheduler index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_intervals[idx]`; written by F03, read by F05.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note Callback rewrites go to M10, not here.
 */
```

### M12 `B_TOSTATUS` (`:107`)

```c
/**
 * @anchor spec_B_TOSTATUS
 * @brief Lvalue accessor for the scheduler-to-print index permutation.
 *
 * @pre N/A (macro); scheduler index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_tostatus_idxs[idx]`; written by F03, read by F03/F05.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note Preserves G28's original layout after F04's qsort.
 */
```

### M13 `B_STATUSBLOCKS_LEN` (`:108`)

```c
/**
 * @anchor spec_B_STATUSBLOCKS_LEN
 * @brief Lvalue accessor for a rendered row's byte length.
 *
 * @pre N/A (macro); print index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_statusblocks_len[idx]`; written by F05, read by F05/F11.
 * @par Threading and Reentrancy:
 *   Main-loop context only; no synchronization.
 * @note Must remain <= M04.
 */
```

### M14 `B_SIGNAL` (`:109`)

```c
/**
 * @anchor spec_B_SIGNAL
 * @brief Lvalue accessor for a block's user signal index.
 *
 * @pre N/A (macro); scheduler index in range.
 * @param N/A Not a function; macro parameter is `idx`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Expands to `b_signals[idx]`; written by F03, read by F05/F10.
 * @par Threading and Reentrancy:
 *   Main-loop/startup context only; no synchronization.
 * @note 0 means timer-only; upper bound is M02.
 */
```

## File: `macros.h`

### MH01 `DBG` (`:33`/`:35`)

```c
/**
 * @anchor spec_DBG
 * @brief Compile-time debug print gate: expands to `x` under DEBUG, empty otherwise.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `x`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None unless DEBUG is defined, in which case `x` is evaluated.
 * @par Threading and Reentrancy:
 *   Compile-time configuration; no synchronization.
 * @note The empty build expands to nothing, so debug arguments are not evaluated.
 */
```

### MH02 `DIE` (`:38`)

```c
/**
 * @anchor spec_DIE
 * @brief Print errno if set, assert, then evaluate the caller's failure expression.
 *
 * @pre N/A (macro); `errno` reflects the most recent failing operation.
 * @param N/A Not a function; macro parameter is `x`.
 * @return N/A Not a function; `x` supplies the caller's return value.
 * @post N/A.
 *
 * @par Side Effects:
 *   May write to stderr via `perror`, assert, then evaluate `x`.
 * @par Threading and Reentrancy:
 *   Main-loop error paths; uses `errno` and `assert`, not signal-safe.
 * @note Typical use is `DIE(return -1)`; the macro never returns on its own in
 *       debug builds.
 */
```

### MH03 `DIE_DO` (`:46`)

```c
/**
 * @anchor spec_DIE_DO
 * @brief Evaluate `x`, then print errno if set and assert.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `x`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Evaluates `x` (usually cleanup), may write stderr and assert.
 * @par Threading and Reentrancy:
 *   Main-loop error paths; not signal-safe.
 * @note Unlike MH02, cleanup runs before the diagnostic; used by ALSA and NVML
 *       error paths.
 */
```

### MH04 `HAS_BUILTIN` (`:55`/`:57`/`:59`)

```c
/**
 * @anchor spec_HAS_BUILTIN
 * @brief Detect compiler support for a named builtin with a portable fallback.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `name`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; compile-time detection only.
 * @par Threading and Reentrancy:
 *   Compile-time configuration.
 * @note Uses `__glibc_has_builtin`, `__has_builtin`, then `0`.
 */
```

### MH05 `likely` (`:55`/`:57`/`:59`)

```c
/**
 * @anchor spec_likely
 * @brief Hint that a branch condition is expected to be true.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `x`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; `x` is evaluated exactly once in each expansion.
 * @par Threading and Reentrancy:
 *   Compile-time hint; no runtime state.
 * @note Falls back to plain `(x)` when no builtin is available.
 */
```

### MH06 `unlikely` (`:56`/`:58`/`:70`)

```c
/**
 * @anchor spec_unlikely
 * @brief Hint that a branch condition is expected to be false.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `x`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; `x` is evaluated exactly once in each expansion.
 * @par Threading and Reentrancy:
 *   Compile-time hint; no runtime state.
 * @note Falls back to plain `(x)` when no builtin is available.
 */
```

### MH07 `ATTR_INLINE` (`:73`)

```c
/**
 * @anchor spec_ATTR_INLINE
 * @brief Portable always-inline attribute spelling.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; no parameters.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; affects compilation only.
 * @par Threading and Reentrancy:
 *   Compile-time attribute.
 * @note Resolves to `__inline`, `inline`, or empty depending on compiler support.
 */
```

### MH08 `HAS_ATTRIBUTE` (`:84`/`:86`/`:88`)

```c
/**
 * @anchor spec_HAS_ATTRIBUTE
 * @brief Detect compiler support for a named attribute with a portable fallback.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameter is `attr`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; compile-time detection only.
 * @par Threading and Reentrancy:
 *   Compile-time configuration.
 * @note Uses `__glibc_has_attribute`, `__has_attribute`, then `0`.
 */
```

### MH09 `ATTR_MAYBE_UNUSED` (`:92`/`:94`/`:96`)

```c
/**
 * @anchor spec_ATTR_MAYBE_UNUSED
 * @brief Portable maybe-unused attribute spelling.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; no parameters.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; suppresses -Wunused diagnostics at compile time.
 * @par Threading and Reentrancy:
 *   Compile-time attribute.
 * @note Used on static helpers that may be absent in some feature configurations.
 */
```

### MH10 `MAX` (`:99`)

```c
/**
 * @anchor spec_MAX
 * @brief Select the larger of two values.
 *
 * @pre N/A (macro); operands must be comparable without side effects.
 * @param N/A Not a function; macro parameters are `x` and `y`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None beyond operand evaluation; an operand may be evaluated twice.
 * @par Threading and Reentrancy:
 *   Pure expression when operands are pure.
 * @note Avoid arguments with side effects.
 */
```

### MH11 `MIN` (`:100`)

```c
/**
 * @anchor spec_MIN
 * @brief Select the smaller of two values.
 *
 * @pre N/A (macro); operands must be comparable without side effects.
 * @param N/A Not a function; macro parameters are `x` and `y`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None beyond operand evaluation; an operand may be evaluated twice.
 * @par Threading and Reentrancy:
 *   Pure expression when operands are pure.
 * @note Used by A72 to clamp the date countdown to 65535 seconds.
 */
```

### MH12 `S_LEN` (`:101`)

```c
/**
 * @anchor spec_S_LEN
 * @brief Byte length of a string literal excluding its trailing NUL.
 *
 * @pre N/A (macro); argument is a string literal.
 * @param N/A Not a function; macro parameter is `s`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Compile-time constant expression.
 * @note Wrong for runtime pointers; used by A14 and A72 for literal table widths.
 */
```

### MH13 `S_LITERAL` (`:102`)

```c
/**
 * @anchor spec_S_LITERAL
 * @brief Expand a literal into pointer and length arguments.
 *
 * @pre N/A (macro); argument is a string literal.
 * @param N/A Not a function; macro parameter is `s`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Compile-time expansion; no synchronization.
 * @note Equivalent to `s, S_LEN(s)`; convenient for pointer/length APIs.
 */
```

### MH14 `LEN` (`:103`)

```c
/**
 * @anchor spec_LEN
 * @brief Return the element count of a fixed-size array.
 *
 * @pre N/A (macro); argument must be an array, not a decayed pointer.
 * @param N/A Not a function; macro parameter is `a`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Compile-time expression; reentrant.
 * @note Silent and wrong for pointers; only use with actual arrays.
 */
```

### MH15 `XGLIBC_PREREQ` (`:106`/`:108`)

```c
/**
 * @anchor spec_XGLIBC_PREREQ
 * @brief Check glibc version with a portable fallback.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; macro parameters are `maj` and `min`.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; compile-time feature gate.
 * @par Threading and Reentrancy:
 *   Compile-time configuration.
 * @note Uses `__GLIBC_PREREQ` where available, otherwise compares encoded versions.
 */
```

### MH16 `io_fileno` (`:138`)

```c
/**
 * @anchor spec_io_fileno
 * @brief Portable wrapper around `fileno(FILE *)`.
 *
 * @pre N/A (macro); `stream` is a valid open stream.
 * @param N/A Not a function; macro parameter is `stream`.
 * @return N/A Not a function; expands to the underlying fd.
 * @post N/A.
 *
 * @par Side Effects:
 *   None beyond calling `fileno`.
 * @par Threading and Reentrancy:
 *   Reentrant for distinct streams.
 * @note Used by A62 to obtain the pipe fd from `popen`.
 */
```

### MH17 `ASSERT_FUNC` (`:26`)

```c
/**
 * @anchor spec_ASSERT_FUNC
 * @brief Portable function-name macro used in assertion diagnostics.
 *
 * @pre N/A (macro).
 * @param N/A Not a function; no parameters.
 * @return N/A Not a function; expands to a function-name string.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Compile-time configuration; no runtime state.
 * @note Resolves to `__ASSERT_FUNCTION` or `__func__`.
 */
```

### MH18 `macros_have_features` (`:113`–`:151`)

```c
/**
 * @anchor spec_macros_have_features
 * @brief Grouped compile-time feature gates for optional libc/OS facilities.
 *
 * @details Covers `HAVE_POPEN`, `HAVE_PCLOSE`, `HAVE_FILENO`, `HAVE_STPCPY`,
 *          `HAVE_MEMMEM`, `HAVE_MEMRCHR`, `HAVE_STRCHRNUL`, `HAVE_WMEMPCPY`,
 *          `HAVE_MEMPCPY`, `HAVE_STRCASESTR`, `HAVE_PROCFS`, `HAVE_SYSINFO`,
 *          `HAVE_SYSFS`, `HAVE_PROCFS_PID_COMM` and `HAVE_POWERCAP`.
 * @pre N/A (macro group).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; selects which block code is compiled.
 * @par Threading and Reentrancy:
 *   Immutable compile-time configuration.
 * @note These gates drive the conditional compilation paths documented in A14,
 *       A19, A22, A38, A51, A54, A62, A73 and AG01–AG24.
 */
```

---

## File: `utils.h`

### UC1 `U_units` (`:180`)

```c
/**
 * @anchor spec_U_units
 * @brief Binary unit scale constants used by humanized formatting.
 *
 * @details `U_KIB` is 1024ULL; `U_MIB`, `U_GIB`, `U_TIB`, `U_PIB` and `U_EIB`
 *          are derived by successive multiplication.
 * @pre N/A (macro group).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constants.
 * @note Used by U14/U15 and by A59 for KiB-to-bytes conversion; values are
 *       `unsigned long long`.
 */
```

### U01 `u_ulltoa_p` (`:16`)

```c
/**
 * @anchor spec_u_ulltoa_p
 * @brief Format an unsigned 64-bit integer in reverse into a fixed char array.
 *
 * @pre `dst` has at least 20 bytes; `n` is any `unsigned long long`.
 * @param dst Destination char array for reversed decimal digits.
 * @param n Value to convert.
 * @return Pointer one past the last reversed digit written.
 * @post Reverse the returned span to obtain normal decimal order.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Pure with caller-owned storage; no globals; reentrant.
 * @note Zero yields a single '0'; no NUL terminator is written.
 */
```

### U02 `u_utoa_p` (`:22`)

```c
/**
 * @anchor spec_u_utoa_p
 * @brief Format an unsigned value in reverse using `u_ulltoa_p`.
 *
 * @pre `dst` has at least 20 bytes.
 * @param dst Destination array for reversed decimal digits.
 * @param n Value to convert.
 * @return Pointer one past the last reversed digit.
 * @post `dst` holds reversed decimal digits of `n`.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant wrapper around U01; no globals.
 * @note Widens `unsigned` to `unsigned long long`; relies on U01's no-terminator
 *       convention.
 */
```

### U03 `u_utoa_le2_p` (`:29`)

```c
/**
 * @anchor spec_u_utoa_le2_p
 * @brief Format a value as exactly two little-endian decimal digits, reversed.
 *
 * @pre `dst` has at least 2 bytes; `n <= 99`.
 * @param dst Destination array for reversed two-digit output.
 * @param n Value to convert.
 * @return Pointer one past the two reversed digits.
 * @post `dst` holds reversed digits with leading zero for values below 10.
 *
 * @par Side Effects:
 *   Writes exactly two bytes.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Values above 99 are truncated to the low two digits by the implementation.
 */
```

### U04 `u_utoa_le3_p` (`:42`)

```c
/**
 * @anchor spec_u_utoa_le3_p
 * @brief Format a value as exactly three little-endian decimal digits, reversed.
 *
 * @pre `dst` has at least 3 bytes; `n <= 999`.
 * @param dst Destination array for reversed three-digit output.
 * @param n Value to convert.
 * @return Pointer one past the three reversed digits.
 * @post `dst` holds reversed digits with leading zeroes as needed.
 *
 * @par Side Effects:
 *   Writes exactly three bytes.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Values above 999 are truncated to the low three digits by the
 *       implementation.
 */
```

### U05 `u_isdigit` (`:47`)

```c
/**
 * @anchor spec_u_isdigit
 * @brief Test whether a byte is an ASCII decimal digit.
 *
 * @pre N/A.
 * @param c Character value to test.
 * @return Nonzero for '0'..'9'; zero otherwise.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant; independent of locale.
 * @note Avoids locale-sensitive `isdigit` in parser paths.
 */
```

### U06 `u_strtoull10` (`:52`)

```c
/**
 * @anchor spec_u_strtoull10
 * @brief Parse a signed-base-10 string into an unsigned 64-bit value.
 *
 * @pre `s` readable; `end` writable when non-NULL.
 * @param s Input string, optionally preceded by whitespace and '+'/'-'.
 * @param end Optional out parameter receiving the first unconsumed byte.
 * @return Parsed value, saturating at ULLONG_MAX; negative values map to 0.
 * @post `*end` (if provided) points just past consumed digits.
 *
 * @par Side Effects:
 *   Writes through `end` only.
 * @par Threading and Reentrancy:
 *   Pure apart from `end`; no globals; reentrant.
 * @note Leading whitespace is skipped with MH10; a leading '-' yields 0 rather
 *       than a wrapped value.
 */
```

### U07 `u_strtou10` (`:69`)

```c
/**
 * @anchor spec_u_strtou10
 * @brief Parse a signed-base-10 string into an unsigned value.
 *
 * @pre `s` readable; `end` writable when non-NULL.
 * @param s Input string.
 * @param end Optional out parameter for the first unconsumed byte.
 * @return Parsed unsigned value with U06's sign and saturation behavior.
 * @post `*end` updated when provided.
 *
 * @par Side Effects:
 *   Writes through `end` only.
 * @par Threading and Reentrancy:
 *   Reentrant wrapper around U06.
 * @note Truncates to `unsigned` if the saturated 64-bit result exceeds its range.
 */
```

### U08 `u_atoull10` (`:79`)

```c
/**
 * @anchor spec_u_atoull10
 * @brief Convert a NUL-terminated decimal string to unsigned 64-bit.
 *
 * @pre `s` readable and NUL-terminated.
 * @param s String to convert.
 * @return Parsed value using U06 semantics, including whitespace and sign.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Ignores trailing non-digits; no end pointer is exposed.
 */
```

### U09 `u_atou10` (`:84`)

```c
/**
 * @anchor spec_u_atou10
 * @brief Convert a NUL-terminated decimal string to unsigned.
 *
 * @pre `s` readable and NUL-terminated.
 * @param s String to convert.
 * @return Parsed value using U07 semantics.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Thin wrapper over U08 with a narrowing cast.
 */
```

### U10 `u_stpcpy_len` (`:92`)

```c
/**
 * @anchor spec_u_stpcpy_len
 * @brief Copy up to `n` bytes and NUL-terminate, returning the end pointer.
 *
 * @pre `dst` writable with room for `min(n, strlen(src)) + 1` bytes.
 * @param dst Destination buffer.
 * @param src Source string.
 * @param n Maximum source bytes to copy.
 * @return Pointer to the NUL byte written in `dst`.
 * @post `dst` is NUL-terminated; at most `n` source bytes copied.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant with distinct buffers; no globals.
 * @note Used by F05 to fill one 32-byte block row safely.
 */
```

### U11 `u_mempcpy` (`:108`)

```c
/**
 * @anchor spec_u_mempcpy
 * @brief Copy `n` bytes and return a pointer just past the destination copy.
 *
 * @pre `dst`/`src` readable and writable for `n` bytes; no overlap.
 * @param dst Destination memory.
 * @param src Source memory.
 * @param n Byte count.
 * @return `dst + n`.
 * @post First `n` bytes of `dst` equal `src`.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant with non-overlapping buffers; no globals.
 * @note Overlapping ranges are undefined, matching `memcpy`.
 */
```

### U12 `u_stpcpy` (`:112`)

```c
/**
 * @anchor spec_u_stpcpy
 * @brief Copy a NUL-terminated string and return a pointer to its NUL.
 *
 * @pre `dst` has room for `strlen(src) + 1` bytes; no overlap.
 * @param dst Destination buffer.
 * @param src Source string.
 * @return Pointer to the destination's terminating NUL.
 * @post `dst` contains a copy of `src` including its terminator.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant with distinct buffers; no globals.
 * @note Implemented via U11/U13-style helpers rather than libc `stpcpy`.
 */
```

### U13 `u_strstr_len` (`:117`)

```c
/**
 * @anchor spec_u_strstr_len
 * @brief Search a length-delimited buffer for a substring without NUL assumptions.
 *
 * @pre `s` readable for `n` bytes; `needle` NUL-terminated.
 * @param s Start of the search buffer.
 * @param n Number of bytes to search.
 * @param needle Substring to find.
 * @return Pointer to the first match within `s`, or NULL when absent.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note A failed search returns NULL even when `needle` is empty only if `n == 0`.
 */
```

### U14 `u_humanize` (`:130`)

```c
/**
 * @anchor spec_u_humanize
 * @brief Format a byte count into a short human-readable value and unit.
 *
 * @pre `dst` writable for at least 8 bytes; `sz` is a byte count.
 * @param dst Destination for the numeric portion.
 * @param sz Byte count to format.
 * @return Pointer to the terminating NUL in `dst`.
 * @post `dst` holds the scaled number; the caller appends a unit suffix.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Used by A26/A27/A37/A38; chooses scaling by magnitude thresholds.
 */
```

### U15 `u_write_humanized` (`:141`)

```c
/**
 * @anchor spec_u_write_humanized
 * @brief Write a humanized byte count into a block's status buffer.
 *
 * @pre `dst` writable; `dst_len` >= 2; `sz` valid.
 * @param dst Destination block buffer.
 * @param dst_len Destination capacity.
 * @param sz Byte count to format.
 * @return Pointer one past the written bytes.
 * @post `dst` holds the formatted value plus unit suffix and a NUL.
 *
 * @par Side Effects:
 *   Writes into `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant with caller-owned buffers; no globals.
 * @note Formats e.g. "1.5G" or "900K" using U14's scaling; clamps to capacity.
 */
```

---

## File: `path.h`

### P01 `path_sysfs_resolve` (`:17`)

```c
/**
 * @anchor spec_path_sysfs_resolve
 * @brief Resolve one sysfs path with a possibly changing enumerated component.
 *
 * @pre `path` is non-NULL; filesystem sysfs mount is available.
 * @param path Template path containing an enumerated component.
 * @return Newly allocated resolved path, or NULL on failure.
 * @post Caller owns the returned string and must `free` it.
 *
 * @par Side Effects:
 *   Performs directory enumeration and may allocate heap memory.
 * @par Threading and Reentrancy:
 *   Reentrant; uses only caller inputs and local state.
 * @note F21 calls this only for args containing `/sys/`; returned literals may be
 *       leaked by design for process lifetime.
 */
```

---

## File: `blocks-struct.h`

### T02 `g_block_ty` (`:14`)

```c
/**
 * @anchor spec_g_block_ty
 * @brief Descriptor for one status block: interval, signal, pads, writer, arg.
 *
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; no synchronization.
 * @note `interval` is in seconds; `signal` is a user index; `func` receives the
 *       shared 32-byte row buffer plus this `arg`.
 */
```

---

## File: `blocks.h`

### G28 `g_blocks[]` (`:172`)

```c
/**
 * @anchor spec_g_blocks
 * @brief Static configuration table of status blocks in desired print order.
 *
 * @pre N/A (global object).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Read by F04/F21; entries mutated in place by F04 and F21.
 * @par Threading and Reentrancy:
 *   Startup/init and main-loop state; no locking.
 * @note Must stay within 32 entries for F06's `unsigned char` print indices;
 *       pad strings are validated by F03.
 */
```

## File: `blocks/audio-alsa.c`

### A01 `b_audio_alsa_cleanup_one`

```c
/**
 * @anchor spec_b_audio_alsa_cleanup_one
 * @brief Release ALSA mixer resources held by one mixer state.
 *
 * @pre `audio_alsa` points to an initialized or zeroed state.
 * @param audio_alsa Mixer state to clean.
 * @return void; no value.
 * @post `handle` and `sid` are NULL and `init == 0`.
 *
 * @par Side Effects:
 *   Closes the mixer handle and frees the selem id.
 * @par Threading and Reentrancy:
 *   Main-loop only; ALSA handles are not shared with handlers; safe to call twice.
 * @note Does not clear `elem` or cached volume/mute fields; invoked from A04/A06/A07
 *       error paths.
 */
```

### A02 `b_audio_alsa_cleanup`

```c
/**
 * @anchor spec_b_audio_alsa_cleanup
 * @brief Clean both global ALSA mixer states.
 *
 * @pre AG01/AG02 exist (statically zeroed initially).
 * @return void; no value.
 * @post Speaker and mic mixer states are cleaned.
 *
 * @par Side Effects:
 *   Closes both mixers and frees both selem ids.
 * @par Threading and Reentrancy:
 *   Main-loop only; idempotent.
 * @note Calls A01 twice; used by A03 and by ALSA failure paths.
 * @param void No parameters.
 */
```

### A03 `b_audio_alsa_err`

```c
/**
 * @anchor spec_b_audio_alsa_err
 * @brief Diagnose the last ALSA errors and clean up both mixers.
 *
 * @pre AG01/AG02 `ret` fields contain recent ALSA error codes.
 * @return void; no value.
 * @post Diagnostics emitted; both mixer states cleaned.
 *
 * @par Side Effects:
 *   Writes two lines to stderr; releases ALSA resources.
 * @par Threading and Reentrancy:
 *   Main-loop error path; uses `fprintf`, not signal-safe.
 * @note Prints both errors even when only one device failed; used through
 *       `DIE_DO(A03())`.
 * @param void No parameters.
 */
```

### A04 `b_audio_alsa_init_internal`

```c
/**
 * @anchor spec_b_audio_alsa_init_internal
 * @brief Open and configure one ALSA mixer for playback or capture.
 *
 * @pre `audio_alsa` writable; `card` NUL-terminated; direction is AM01 or AM02.
 * @param audio_alsa Mixer state to initialize.
 * @param card ALSA card name.
 * @param playback_or_capture AM01 playback or AM02 capture selector.
 * @return 0 on success; -1 when the selem is absent, direction is invalid, or
 *         a fatal error occurred.
 * @post On success `handle`, `sid`, `elem`, volume ranges, `has_mute` and `init`
 *       are populated.
 *
 * @par Side Effects:
 *   Opens ALSA resources; may print/assert through DIE and may call A01/A03.
 * @par Threading and Reentrancy:
 *   Main-loop only; no locking around ALSA calls.
 * @note The direction check mixes the parameter for playback and the state field
 *       for capture; they agree in normal use. Failures after open do not leak
 *       because A03 cleans both globals.
 */
```

### A05 `b_audio_alsa_init`

```c
/**
 * @anchor spec_b_audio_alsa_init
 * @brief Initialize a mixer state using its own configured card and direction.
 *
 * @pre `audio_alsa->card` and `audio_alsa->playback_or_capture` are set.
 * @param audio_alsa Mixer state to initialize.
 * @return A04's result.
 * @post As A04.
 *
 * @par Side Effects:
 *   Those of A04.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note No override is possible at call time; AG01/AG02 provide the defaults.
 */
```

### A06 `b_read_audio_alsa_vol`

```c
/**
 * @anchor spec_b_read_audio_alsa_vol
 * @brief Read the front-left volume percentage from one ALSA mixer.
 *
 * @pre Mixer state is valid or initializable.
 * @param audio_alsa Mixer state.
 * @return Percent 0..100, 0 for a degenerate range, -1 if init failed; negative
 *         results beyond -1 indicate an error path.
 * @post `curr_vol` and `ret` updated; `init` may become 1.
 *
 * @par Side Effects:
 *   Handles ALSA events and reads mixer state; may clean up via A03.
 * @par Threading and Reentrancy:
 *   Main-loop only; no locking.
 * @note Uses integer truncation; values above 100 are not clamped; `max_vol ==
 *       min_vol` avoids division by zero.
 */
```

### A07 `b_read_audio_alsa_muted`

```c
/**
 * @anchor spec_b_read_audio_alsa_muted
 * @brief Read the front-left mute switch from one ALSA mixer.
 *
 * @pre Mixer state is valid or initializable.
 * @param audio_alsa Mixer state.
 * @return 1 when muted, 0 when unmuted or without a switch, -1 on init failure.
 * @post `ret` updated; `init` may become 1.
 *
 * @par Side Effects:
 *   Handles ALSA events and reads the switch; may clean up via A03.
 * @par Threading and Reentrancy:
 *   Main-loop only; no locking.
 * @note ALSA switch value 0 means muted; devices without a mute switch always
 *       report unmuted.
 */
```

### A08 `b_read_mic_vol`

```c
/**
 * @anchor spec_b_read_mic_vol
 * @brief Read microphone volume from AG02.
 *
 * @pre AG02 available or initializable.
 * @return A06's result.
 * @post As A06 for the mic state.
 *
 * @par Side Effects:
 *   Those of A06.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Mic and speaker states initialize independently.
 * @param void No parameters.
 */
```

### A09 `b_read_speaker_vol`

```c
/**
 * @anchor spec_b_read_speaker_vol
 * @brief Read speaker volume from AG01.
 *
 * @pre AG01 available or initializable.
 * @return A06's result.
 * @post As A06 for the speaker state.
 *
 * @par Side Effects:
 *   Those of A06.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Shares no initialization state with the mic.
 * @param void No parameters.
 */
```

### A10 `b_read_mic_muted`

```c
/**
 * @anchor spec_b_read_mic_muted
 * @brief Read microphone mute state from AG02.
 *
 * @pre AG02 available or initializable.
 * @return A07's result.
 * @post As A07 for the mic state.
 *
 * @par Side Effects:
 *   Those of A07.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A device without a mute switch reports unmuted.
 * @param void No parameters.
 */
```

### A11 `b_read_speaker_muted`

```c
/**
 * @anchor spec_b_read_speaker_muted
 * @brief Read speaker mute state from AG01.
 *
 * @pre AG01 available or initializable.
 * @return A07's result.
 * @post As A07 for the speaker state.
 *
 * @par Side Effects:
 *   Those of A07.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A device without a mute switch reports unmuted.
 * @param void No parameters.
 */
```

## File: `blocks/audio.c`

### A12 `b_write_speaker_vol`

```c
/**
 * @anchor spec_b_write_speaker_vol
 * @brief Render speaker icon and volume into one status row.
 *
 * @pre `dst` has 32 writable bytes; `interval` writable; ALSA configured.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused; F01/M04 guarantee 32 bytes).
 * @param unused Block argument (unused).
 * @param interval In/out retry countdown.
 * @return End pointer; may equal `dst` on error.
 * @post Speaker text written, or buffer left empty; `interval` may become 60.
 *
 * @par Side Effects:
 *   Reads ALSA mixer state; may initialize mixers or emit diagnostics.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note `muted == -1` and volume-read failure both set a 60-second retry;
 *       muted-with-empty-off-icon still writes a space before the volume.
 */
```

### A13 `b_write_mic_vol`

```c
/**
 * @anchor spec_b_write_mic_vol
 * @brief Render microphone icon and volume into one status row.
 *
 * @pre `dst` has 32 writable bytes; `interval` writable; ALSA configured.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out retry countdown.
 * @return End pointer; may equal `dst` on error.
 * @post Mic text written, or buffer left empty; `interval` may become 4.
 *
 * @par Side Effects:
 *   Reads/initializes ALSA mic state.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Volume path adds a leading space only on success; an empty off-icon
 *       leaves the muted buffer empty.
 */
```

### A14 `b_write_mic_exists`

```c
/**
 * @anchor spec_b_write_mic_exists
 * @brief Emit `name` only when it appears in `/proc/asound/cards`.
 *
 * @pre `name` NUL-terminated; `dst` writable for `strlen(name) + 1` bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param name Card name to search for.
 * @param interval Countdown (unused).
 * @return End pointer after the name, `dst` when absent, NULL after DIE.
 * @post `dst` contains `name` only on a match.
 *
 * @par Side Effects:
 *   Opens and reads a procfs file; fatal on read failure.
 * @par Threading and Reentrancy:
 *   Main-loop only; no globals.
 * @note Matching is a substring search via U13, not an exact card match;
 *       `(void)dst_size`/`(void)interval` are unreachable after `return`.
 */
```

## File: `blocks/cat.c`

### A15 `b_write_cat`

```c
/**
 * @anchor spec_b_write_cat
 * @brief Copy the first line of `filename` into a status row.
 *
 * @pre `filename` NUL-terminated; `dst` writable for `dst_size` bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity; zero means no work.
 * @param filename File to read.
 * @param interval Countdown (unused).
 * @return End pointer, `dst` for zero capacity, or NULL after DIE.
 * @post First line (or truncated prefix) NUL-terminated in `dst`.
 *
 * @par Side Effects:
 *   Opens/closes a file; prints/asserts on error via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop only; no globals.
 * @note Embedded NULs are not special; a short read leaves unused capacity intact.
 */
```

## File: `blocks/cpu.c`

### A16 `b_cpu_init`

```c
/**
 * @anchor spec_b_cpu_init
 * @brief Open a CPU/procfs sensor file exactly once.
 *
 * @pre `filename` NUL-terminated.
 * @param filename Procfs/sysfs path.
 * @return Open fd (>= 0), or -1 on failure.
 * @post Caller owns the fd on success.
 *
 * @par Side Effects:
 *   Opens a file descriptor; no diagnostics here.
 * @par Threading and Reentrancy:
 *   Main-loop only; fds stored in globals by callers.
 * @note Missing sensors degrade to placeholders in A19/A22 rather than aborting.
 */
```

### A17 `b_read_cpu_usage`

```c
/**
 * @anchor spec_b_read_cpu_usage
 * @brief Compute CPU usage percent from `/proc/stat` jiffy counters.
 *
 * @pre `/proc/stat` readable; AG06 initially zeroed.
 * @return Usage percent, 0 on degenerate cases, -1 on read/open failure.
 * @post AG03 fd open; AG06 holds the latest sample.
 *
 * @par Side Effects:
 *   Reads procfs; mutates AG03/AG06; may print/assert via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop only; shared sample state.
 * @note The first call compares against zero, producing a lifetime average;
 *       counter wrap is ignored.
 * @param void No parameters.
 */
```

### A18 `b_cpu_energy_diff`

```c
/**
 * @anchor spec_b_cpu_energy_diff
 * @brief Compute a RAPL energy delta with wrap correction.
 *
 * @pre `curr`, `prev` and `max_range_uj` use consistent microjoule units.
 * @param curr Current counter reading.
 * @param prev Previous counter reading.
 * @param max_range_uj Counter wrap point.
 * @return Energy delta in microjoules.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note With `max_range_uj == 0` a wrapped counter yields a negative modular
 *       result; theoretical overflow wraps modulo 2^64.
 */
```

### A19 `b_read_cpu_usage_power`

```c
/**
 * @anchor spec_b_read_cpu_usage_power
 * @brief Estimate package power in watts from RAPL counters.
 *
 * @pre `HAVE_POWERCAP` and capability for RAPL files.
 * @return Whole watts, 0 when unavailable or on same-tick calls, -1 only on fatal
 *         clock/read errors.
 * @post AG04 encodes fd state (-1 untried, -2 unavailable, >= 0 open); AG07/AG08/
 *       AG09 updated.
 *
 * @par Side Effects:
 *   Opens/reads up to two RAPL files; mutates globals.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Missing RAPL degrades to 0 rather than aborting; the first sample has a
 *       zero baseline and may be inflated.
 * @param void No parameters.
 */
```

### A20 `b_write_cpu_usage`

```c
/**
 * @anchor spec_b_write_cpu_usage
 * @brief Render CPU usage percent as 1–3 decimal digits.
 *
 * @pre `/proc/stat` available; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return End pointer, or NULL after DIE.
 * @post Decimal percent written.
 *
 * @par Side Effects:
 *   Those of A17.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A -1 result from A17 is fatal; values above 999 would assert in U04.
 */
```

### A21 `b_write_cpu_usage_power`

```c
/**
 * @anchor spec_b_write_cpu_usage_power
 * @brief Render package power in watts, allowing more than three digits.
 *
 * @pre `dst` writable for up to 21 bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return End pointer.
 * @post Decimal watts written.
 *
 * @par Side Effects:
 *   Those of A19.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Uses U04 below 1000 W and U01 otherwise; A19's -1 converts to a large
 *       unsigned value because no error check is performed.
 */
```

### A22 `b_write_cpu_temp`

```c
/**
 * @anchor spec_b_write_cpu_temp
 * @brief Render CPU temperature from a cached sysfs fd, or `?`.
 *
 * @pre `temp_file` NUL-terminated; `HAVE_SYSFS` in the default config.
 * @param dst Output buffer.
 * @param dst_size Capacity forwarded to A68.
 * @param temp_file Sysfs sensor path.
 * @param interval Countdown forwarded to A68.
 * @return End pointer from A68 or the placeholder path.
 * @post Temperature digits or `?` in `dst`; AG05 may be set.
 *
 * @par Side Effects:
 *   Opens a sensor fd; reads sysfs; no fatal exit on a missing sensor.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note `temp_file` is ignored after the first successful open because AG05 is
 *       cached; failures leave AG05 at -1 so the next tick retries.
 */
```

## File: `blocks/disk.c`

### A23 `b_fd_init`

```c
/**
 * @anchor spec_b_fd_init
 * @brief Lazily open a mountpoint fd and store it through `fdp`.
 *
 * @pre `fdp` points to a writable int; `file` NUL-terminated.
 * @param file Mountpoint path.
 * @param fd_ptr In/out cached fd pointer.
 * @return Open fd or -1.
 * @post `*fd_ptr` may be changed from -1 to an open fd.
 *
 * @par Side Effects:
 *   Opens a file descriptor on first use.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A failed open leaves -1, so every call retries; the fd is never closed.
 */
```

### A24 `b_mountpoint_getfd`

```c
/**
 * @anchor spec_b_mountpoint_getfd
 * @brief Return the cached fd for `/` or `/home`, or a sentinel for other paths.
 *
 * @pre `mountpoint` NUL-terminated.
 * @param mountpoint Configured mountpoint.
 * @return fd > 0 cached fd, 0 unknown mountpoint, -1 open failure.
 * @post AG13/AG14 may be set.
 *
 * @par Side Effects:
 *   Those of A23.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Comparison is exact; `/home/` falls back to path-based `statvfs`.
 */
```

### A25 `b_read_statvfs`

```c
/**
 * @anchor spec_b_read_statvfs
 * @brief Return current filesystem statistics, cached by second and mountpoint.
 *
 * @pre `sfs` writable; `g_time` maintained by F13.
 * @param mountpoint Cache key and path.
 * @param sfs Output struct (normally AG10).
 * @return 0 on success, -1 after DIE.
 * @post AG10 holds current stats; AG11/AG12 hold the cache key.
 *
 * @par Side Effects:
 *   Calls `statvfs`/`fstatvfs`; writes AG10–AG12; may print/assert via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop only; cache is not thread-safe.
 * @note The key uses pointer identity of `mountpoint`, so equal strings at
 *       different addresses force a refresh; two blocks using the same pointer
 *       in the same second share one snapshot.
 */
```

### A26 `b_read_disk_usage_percent`

```c
/**
 * @anchor spec_b_read_disk_usage_percent
 * @brief Compute the used percentage of a mountpoint from `statvfs`.
 *
 * @pre Valid mountpoint.
 * @param mountpoint Filesystem path.
 * @return Percent used (0–100), or `(unsigned)-1` after DIE.
 * @post AG10–AG12 possibly refreshed.
 *
 * @par Side Effects:
 *   Those of A25.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Uses `f_bfree`, not `f_bavail`, so reserved blocks count as used.
 */
```

### A27 `b_write_disk_usage_free`

```c
/**
 * @anchor spec_b_write_disk_usage_free
 * @brief Render human-readable free space for a mountpoint.
 *
 * @pre Valid mountpoint; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param mountpoint Filesystem path.
 * @param interval Countdown (unused).
 * @return End pointer, or NULL after DIE.
 * @post Humanized free bytes in `dst`.
 *
 * @par Side Effects:
 *   Those of A25.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Computes `f_bsize * f_bavail`; sub-kilobyte values print as raw bytes.
 */
```

### A28 `b_write_disk_usage_percent`

```c
/**
 * @anchor spec_b_write_disk_usage_percent
 * @brief Render disk usage percent as decimal digits.
 *
 * @pre Valid mountpoint.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param mountpoint Filesystem path.
 * @param interval Countdown (unused).
 * @return End pointer, or NULL after DIE.
 * @post Decimal percent in `dst`.
 *
 * @par Side Effects:
 *   Those of A25/A26.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note A zero-block filesystem renders `"0"`.
 */
```

## File: `blocks/gpu-nvidia.c`

### A29 `b_gpu_cleanup`

```c
/**
 * @anchor spec_b_gpu_cleanup
 * @brief Shut down NVML and free the device array.
 *
 * @pre `b_gpu` valid.
 * @return void; no value.
 * @post NVML shut down if initialized; `b_gpu.buf` NULL.
 *
 * @par Side Effects:
 *   Frees heap memory; shuts down the NVML library.
 * @par Threading and Reentrancy:
 *   Main-loop error path only.
 * @note `init` and `deviceCount` are not cleared, so a later A37 could skip
 *       reinitialization with a NULL buffer; flagged as a latent issue.
 * @param void No parameters.
 */
```

### A30 `b_gpu_err`

```c
/**
 * @anchor spec_b_gpu_err
 * @brief Print the last NVML error and clean up GPU state.
 *
 * @pre `b_gpu.ret` holds an NVML error.
 * @return void; no value.
 * @post Diagnostic emitted; cleanup performed.
 *
 * @par Side Effects:
 *   Writes stderr; shuts down NVML and frees memory.
 * @par Threading and Reentrancy:
 *   Main-loop error path only.
 * @note Used through `DIE_DO(A30())`; `assert(0)` follows in debug builds.
 * @param void No parameters.
 */
```

### A31 `b_gpu_nvmlDeviceGetTemperature`

```c
/**
 * @anchor spec_b_gpu_nvmlDeviceGetTemperature
 * @brief Query GPU temperature through the version-appropriate NVML API.
 *
 * @pre NVML initialized; `dev` valid; `temp` writable.
 * @param dev NVML device handle.
 * @param sensorType Temperature sensor selector.
 * @param temp Output temperature value.
 * @return NVML status from the underlying call.
 * @post `*temp` set on success.
 *
 * @par Side Effects:
 *   Issues one NVML query; no program globals written.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note The versioned path fills `nvmlTemperature_v1` and copies its
 *       `temperature`; older headers call the simple API directly.
 */
```

### A32 `b_gpu_init`

```c
/**
 * @anchor spec_b_gpu_init
 * @brief Initialize NVML and cache handles for all visible GPUs.
 *
 * @pre NVML library/driver present; `USE_CUDA`.
 * @return void; no value; failures exit or assert.
 * @post AG15 `buf`, `deviceCount` and `init` populated; NVML initialized.
 *
 * @par Side Effects:
 *   Initializes NVML, allocates memory, may clean up through A30.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note `deviceCount == 0` may make `calloc(0, ...)` return NULL and be treated
 *       as failure depending on libc; there is no per-device retry.
 * @param void No parameters.
 */
```

### A33 `b_gpu_read_temp`

```c
/**
 * @anchor spec_b_gpu_read_temp
 * @brief Read GPU temperature and route NVML errors through DIE/A30.
 *
 * @pre NVML initialized.
 * @param dev NVML device handle.
 * @param temp Output temperature value.
 * @return Temperature value as unsigned.
 * @post `*temp` filled; `b_gpu.ret` set.
 *
 * @par Side Effects:
 *   NVML query; possible global cleanup via A30.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Always requests `NVML_TEMPERATURE_GPU` through A31.
 */
```

### A34 `b_gpu_read_usage`

```c
/**
 * @anchor spec_b_gpu_read_usage
 * @brief Read GPU utilization percent and route errors through DIE/A30.
 *
 * @pre NVML initialized.
 * @param dev NVML device handle.
 * @param utilization Output utilization struct.
 * @return GPU utilization percent.
 * @post `*utilization` filled; `b_gpu.ret` set.
 *
 * @par Side Effects:
 *   NVML query; possible cleanup via A30.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note The struct's memory-utilization field is filled but ignored here.
 */
```

### A35 `b_gpu_read_usage_vram`

```c
/**
 * @anchor spec_b_gpu_read_usage_vram
 * @brief Compute used VRAM percentage from NVML memory information.
 *
 * @pre NVML initialized; `memory->total > 0`.
 * @param dev NVML device handle.
 * @param memory Output memory struct.
 * @return Used VRAM percent.
 * @post `*memory` filled; `b_gpu.ret` set.
 *
 * @par Side Effects:
 *   NVML query; possible cleanup via A30.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note `total == 0` produces a long-double infinity cast to unsigned, which is
 *       undefined behavior; no guard exists.
 */
```

### A36 `b_gpu_read_usage_power`

```c
/**
 * @anchor spec_b_gpu_read_usage_power
 * @brief Read GPU power draw and convert milliwatts to whole watts.
 *
 * @pre NVML initialized.
 * @param dev NVML device handle.
 * @param power In/out milliwatt value, overwritten with whole watts.
 * @return Whole watts.
 * @post `*power` holds the converted value; `b_gpu.ret` set.
 *
 * @par Side Effects:
 *   NVML query; possible cleanup via A30.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Fractional watts are truncated; the error check follows the conversion.
 */
```

### A37 `b_write_gpus`

```c
/**
 * @anchor spec_b_write_gpus
 * @brief Render an aggregate NVML metric across all visible GPUs.
 *
 * @pre NVML available; `mon_type` is one of AT05; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @param mon_type Metric selector.
 * @param max_digits 3 for percent/temperature, `(unsigned)-1` for power.
 * @return End pointer.
 * @post Aggregate metric written to `dst`.
 *
 * @par Side Effects:
 *   Initializes NVML via A32 if needed; queries devices; may clean up on error.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Percent/temperature values are averaged across devices; power values
 *       are summed because only `max_digits == 3` enables averaging. An invalid
 *       `mon_type` leaves the accumulator at zero.
 */
```

### A38 `b_write_gpu_temp`

```c
/**
 * @anchor spec_b_write_gpu_temp
 * @brief Render GPU temperature via nvspeed file or NVML.
 *
 * @pre `USE_CUDA`; either the nvspeed file or NVML is available.
 * @param dst Output buffer.
 * @param dst_size Capacity forwarded to A68 in the nvspeed branch.
 * @param temp_file nvspeed sensor path (ignored in the NVML branch).
 * @param interval Countdown forwarded to the selected renderer.
 * @return End pointer.
 * @post Temperature text or `?` in `dst`.
 *
 * @par Side Effects:
 *   Opens a sensor fd or issues NVML queries.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note AG16 caches the fd, so `temp_file` is ignored after the first successful
 *       open; missing sensors write `?` rather than aborting.
 */
```

### A39 `b_write_gpu_usage`

```c
/**
 * @anchor spec_b_write_gpu_usage
 * @brief Render aggregate GPU utilization via A37.
 *
 * @pre NVML initialized or initializable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return A37's end pointer.
 * @post Utilization percent written.
 *
 * @par Side Effects:
 *   Those of A37.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Selects `B_GPU_MON_USAGE` with `max_digits == 3`.
 */
```

### A40 `b_write_gpu_usage_vram`

```c
/**
 * @anchor spec_b_write_gpu_usage_vram
 * @brief Render aggregate VRAM usage via A37.
 *
 * @pre NVML initialized or initializable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return A37's end pointer.
 * @post VRAM percent written.
 *
 * @par Side Effects:
 *   Those of A37.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Selects `B_GPU_MON_VRAM` with `max_digits == 3`.
 */
```

### A41 `b_write_gpu_usage_power`

```c
/**
 * @anchor spec_b_write_gpu_usage_power
 * @brief Render aggregate GPU power via A37.
 *
 * @pre NVML initialized or initializable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return A37's end pointer.
 * @post Watts written.
 *
 * @par Side Effects:
 *   Those of A37.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Selects `B_GPU_MON_POWER_USAGE` with unlimited width, so multiple GPUs
 *       are summed.
 */
```

## File: `blocks/obs.c`

### A42 `b_write_obs`

```c
/**
 * @anchor spec_b_write_obs
 * @brief Render an OBS state icon using a cached PID and `/proc` validation.
 *
 * @pre `pid_cache` points to AG17 or AG18; `proc_name` non-NULL; `dst` writable;
 *       A43 must precede A44 in G28.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out retry countdown.
 * @param proc_name Process name to search for.
 * @param proc_name_len Length of `proc_name`.
 * @param pid_cache Cached PID to read/update.
 * @param proc_interval Retry interval when the process is running.
 * @param proc_icon_on Icon for running state.
 * @param proc_icon_off Icon for absent state.
 * @return End pointer after the icon, `dst` when offline, or NULL on A54 failure.
 * @post PID cache and interval updated; icon written.
 *
 * @par Side Effects:
 *   Scans `/proc`, reads PID files, mutates caches and interval.
 * @par Threading and Reentrancy:
 *   Main-loop only; caches are globals.
 * @note When recording is absent but OBS is open, the retry interval is
 *       `proc_interval`; otherwise it becomes 65535 until a signal arrives.
 */
```

### A43 `b_write_obs_on`

```c
/**
 * @anchor spec_b_write_obs_on
 * @brief Render the OBS-open icon via A42 using AG18.
 *
 * @pre As A42; must be ordered before A44 in G28.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out retry countdown.
 * @return A42's result.
 * @post OBS-open icon rendered.
 *
 * @par Side Effects:
 *   Those of A42.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Uses `"obs"`, `INTERVAL_OBS_ON`, and ICON_OBS_ON/OFF.
 */
```

### A44 `b_write_obs_recording`

```c
/**
 * @anchor spec_b_write_obs_recording
 * @brief Render the OBS-recording icon via A42 using AG17.
 *
 * @pre A43 must have run first (G28 order constraint).
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out retry countdown.
 * @return A42's result.
 * @post Recording icon rendered.
 *
 * @par Side Effects:
 *   Those of A42.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Uses `"obs-ffmpeg-mux"`, `INTERVAL_OBS_RECORDING`, and recording icons;
 *       without A43 first, absent recording sets interval 65535.
 */
```

## File: `blocks/procfs.c` / `blocks/procfs.h`

### A45 `value_get`

```c
/**
 * @anchor spec_value_get
 * @brief Locate a key followed by a delimiter in a length-delimited procfs buffer.
 *
 * @pre Buffers valid for their lengths; `key_len > 0`.
 * @param procfs_buf Start of the buffer.
 * @param procfs_buf_len Number of valid bytes.
 * @param key Key to locate.
 * @param key_len Length of `key`.
 * @param delimiter Byte expected after the key.
 * @return Pointer to the matching key position, or NULL.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note Returns the key position, not the value; a key at the very end without
 *       a delimiter byte does not match.
 */
```

### A46 `b_proc_value_get`

```c
/**
 * @anchor spec_b_proc_value_get
 * @brief Return a pointer to the value following a key in a procfs buffer.
 *
 * @pre As A45.
 * @param procfs_buf Start of the buffer.
 * @param procfs_buf_len Number of valid bytes.
 * @param key Key to locate.
 * @param key_len Length of `key`.
 * @param delimiter Byte after the key.
 * @return Pointer to the value start, or NULL.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note The returned text is not NUL-terminated; the caller must respect the
 *       buffer length.
 */
```

### A47 `b_proc_value_getull`

```c
/**
 * @anchor spec_b_proc_value_getull
 * @brief Parse an unsigned decimal value associated with a procfs key.
 *
 * @pre Value text is decimal digits or empty; buffer lengths are consistent.
 * @param procfs_buf Start of the buffer.
 * @param procfs_buf_len Number of valid bytes.
 * @param key Key to locate.
 * @param key_len Length of `key`.
 * @param delimiter Byte after the key.
 * @param space Character to skip before the value.
 * @return Parsed value, or `(unsigned long long)-1` when the key is missing.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note An empty value parses as 0; callers must distinguish the all-ones
 *       sentinel from a legitimate reading.
 */
```

### A48 `b_proc_read_filefd`

```c
/**
 * @anchor spec_b_proc_read_filefd
 * @brief Read a procfs file from an already-open fd without moving its offset.
 *
 * @pre `fd` open and readable; `dst` writable for `dst_size` bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity.
 * @param fd Open file descriptor.
 * @return Bytes read, or `(unsigned)-1` on bad size or error.
 * @post `dst` NUL-terminated on success.
 *
 * @par Side Effects:
 *   Uses `pread` at offset 0; no global state.
 * @par Threading and Reentrancy:
 *   Reentrant; `pread` is safe on a shared fd.
 * @note No EINTR retry; an empty file returns 0 with `dst[0] = '\0'`.
 */
```

### A49 `b_proc_read_file`

```c
/**
 * @anchor spec_b_proc_read_file
 * @brief Open, read and close a procfs file into a bounded buffer.
 *
 * @pre `filename` NUL-terminated; `dst` writable for `dst_size` bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity.
 * @param filename File to read.
 * @return Bytes read, or `(unsigned)-1` on any failure.
 * @post `dst` NUL-terminated on success; fd closed.
 *
 * @par Side Effects:
 *   Opens/reads/closes a file.
 * @par Threading and Reentrancy:
 *   Reentrant; called from main-loop blocks.
 * @note A `close` failure discards successfully read data; no EINTR retry.
 */
```

### A50 `b_proc_pid_path`

```c
/**
 * @anchor spec_b_proc_pid_path
 * @brief Build `/proc/<pid>/<suffix>` into a caller-provided buffer.
 *
 * @pre `dst` writable for `S_LEN("/proc/") + 10 + suffix_len + 1` bytes.
 * @param dst Output buffer.
 * @param pid Process id.
 * @param suffix Path suffix.
 * @param suffix_len Length of `suffix`.
 * @return void; no value.
 * @post NUL-terminated path written to `dst`.
 *
 * @par Side Effects:
 *   Writes `dst` only.
 * @par Threading and Reentrancy:
 *   Pure and reentrant; no globals.
 * @note `pid == 0` yields `/proc/0/...`; callers size digit space using
 *       `sizeof(unsigned int) * 3`.
 */
```

### A51 `b_proc_name_match`

```c
/**
 * @anchor spec_b_proc_name_match
 * @brief Compare a procfs comm/status buffer against a process name.
 *
 * @pre Buffer contains file contents with a trailing newline; lengths valid.
 * @param proc_buf Buffer contents.
 * @param proc_buf_sz Byte count.
 * @param proc_name Expected process name.
 * @param proc_name_len Length of `proc_name`.
 * @return 1 on match, 0 otherwise.
 * @post No state changes.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note With `HAVE_PROCFS_PID_COMM` an exact bytes-plus-newline comparison is
 *       used; otherwise `"Name:\t"` is searched and skipped.
 */
```

### A52 `b_proc_exist_at`

```c
/**
 * @anchor spec_b_proc_exist_at
 * @brief Check a specific `/proc/<pid>` status path for a process name.
 *
 * @pre Path NUL-terminated; procfs mounted.
 * @param proc_name Expected process name.
 * @param proc_name_len Length of `proc_name`.
 * @param pid_status_path Status/comm path to inspect.
 * @return 1 on match, 0 absent/unreadable, -1 on ENOMEM.
 * @post No globals changed.
 *
 * @par Side Effects:
 *   Opens, reads and closes a file.
 * @par Threading and Reentrancy:
 *   Reentrant; main-loop only.
 * @note Read errors are treated as "process vanished"; ENOMEM is the only
 *       fatal open result; the close return is ignored.
 */
```

### A53 `b_proc_iter_next`

```c
/**
 * @anchor spec_b_proc_iter_next
 * @brief Yield the next `key`/`value` line from a procfs-style buffer.
 *
 * @pre `iter` initialized by A55; output pointers non-NULL; buffer stable.
 * @param iter In/out iterator.
 * @param key Out: borrowed key pointer.
 * @param key_len Out: key length.
 * @param val Out: borrowed value pointer.
 * @param val_len Out: value length.
 * @param delimiter Byte separating key from value.
 * @return 1 when a line was produced, 0 at end.
 * @post `iter->pos` advanced; outputs describe the current line.
 *
 * @par Side Effects:
 *   Mutates the iterator and out parameters.
 * @par Threading and Reentrancy:
 *   No globals; reentrant per iterator instance.
 * @note Lines without a delimiter are skipped; empty key/value lines are
 *       returned with length 0; returned pointers borrow the input buffer.
 */
```

### A54 `b_proc_exist`

```c
/**
 * @anchor spec_b_proc_exist
 * @brief Scan `/proc` numerically for a process with the given name.
 *
 * @pre procfs mounted; `proc_name` non-NUL-terminated length given.
 * @param proc_name Expected process name.
 * @param proc_name_len Length of `proc_name`.
 * @return Matching PID (>0), 0 not found, `(unsigned)-1` on error.
 * @post On not-found the directory is closed; on match it remains open.
 *
 * @par Side Effects:
 *   Opens/reads `/proc` and closes the directory on some paths.
 * @par Threading and Reentrancy:
 *   Reentrant; main-loop only.
 * @note The first matching PID wins; the directory fd is leaked on the match
 *       path. `errno` is cleared before iteration so stale EBADF cannot trigger
 *       the error path.
 */
```

### A55 `b_proc_iter_init`

```c
/**
 * @anchor spec_b_proc_iter_init
 * @brief Initialize a procfs line iterator over a borrowed buffer.
 *
 * @pre `iter` writable; `buf` readable for `len` bytes.
 * @param iter Iterator to initialize.
 * @param buf Start of the borrowed buffer.
 * @param len Number of valid bytes.
 * @return void; no value.
 * @post `iter->pos == buf` and `iter->end == buf + len`.
 *
 * @par Side Effects:
 *   Writes the two iterator fields.
 * @par Threading and Reentrancy:
 *   Pure and reentrant per iterator instance.
 * @note `len == 0` creates an empty range; A53 then returns 0 immediately.
 */
```

## File: `blocks/ram.c`

### A56 `b_ram_init`

```c
/**
 * @anchor spec_b_ram_init
 * @brief Open `/proc/meminfo` exactly once.
 *
 * @pre `filename` NUL-terminated.
 * @param filename Meminfo path.
 * @return Open fd or -1.
 * @post Caller owns the fd on success.
 *
 * @par Side Effects:
 *   Opens a file descriptor.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Unlike A16, A57 treats open failure as fatal via DIE.
 */
```

### A57 `b_meminfo_read`

```c
/**
 * @anchor spec_b_meminfo_read
 * @brief Refresh and cache a `/proc/meminfo` snapshot once per coarse second.
 *
 * @pre `meminfo` writable for `meminfo_sz` bytes; `g_time` maintained.
 * @param meminfo Output buffer.
 * @param meminfo_sz Capacity.
 * @return 0 on success, -1 after DIE.
 * @post AG19 fd and AG20/AG21/AG22 cache updated.
 *
 * @par Side Effects:
 *   Reads procfs and mutates globals; may print/assert via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop only; cache is not thread-safe.
 * @note Two RAM blocks in the same second share one snapshot; the fd is never
 *       closed.
 */
```

### A58 `b_read_ram_usage_percent`

```c
/**
 * @anchor spec_b_read_ram_usage_percent
 * @brief Compute used RAM percent from `MemTotal` and `MemAvailable`.
 *
 * @pre `/proc/meminfo` readable.
 * @return Percent used, or -1 after DIE.
 * @post AG20–AG22 possibly updated.
 *
 * @par Side Effects:
 *   Those of A57.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Exact key lengths prevent matching `MemAvailable` as `MemTotal`;
 *       `MemTotal == 0` produces undefined behavior in the unsigned cast.
 * @param void No parameters.
 */
```

### A59 `b_read_ram_usage_available`

```c
/**
 * @anchor spec_b_read_ram_usage_available
 * @brief Return available RAM in bytes from `MemAvailable`.
 *
 * @pre `/proc/meminfo` readable.
 * @return Available bytes, or `(unsigned long long)-1` after DIE.
 * @post Those of A57.
 *
 * @par Side Effects:
 *   Those of A57.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Uses `sizeof(b_meminfo)` rather than AG22 as the search length, so stale
 *       tail bytes remain searchable; KiB conversion uses `U_KIB`.
 * @param void No parameters.
 */
```

### A60 `b_write_ram_usage_percent`

```c
/**
 * @anchor spec_b_write_ram_usage_percent
 * @brief Render RAM usage percent as 1–3 decimal digits.
 *
 * @pre `/proc/meminfo` available; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return End pointer, or NULL after DIE.
 * @post Decimal percent written.
 *
 * @par Side Effects:
 *   Those of A58.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Values above 999 would assert in U04, which cannot occur for a percent.
 */
```

### A61 `b_write_ram_usage_available`

```c
/**
 * @anchor spec_b_write_ram_usage_available
 * @brief Render available RAM as a humanized byte count.
 *
 * @pre As A59; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return End pointer, or NULL after DIE.
 * @post Humanized available bytes in `dst`.
 *
 * @par Side Effects:
 *   Those of A59.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Sub-kilobyte values print raw bytes; meminfo never produces them.
 */
```

## File: `blocks/shell.c`

### A62 `b_write_shell`

```c
/**
 * @anchor spec_b_write_shell
 * @brief Run a shell command and copy its first output line into a status row.
 *
 * @pre `HAVE_POPEN`/`HAVE_PCLOSE`/`HAVE_FILENO`; `cmd` NUL-terminated; `dst_size > 0`.
 * @param dst Output buffer.
 * @param dst_size Capacity.
 * @param cmd Command passed to `popen(cmd, "r")`.
 * @param interval Countdown (unused).
 * @return End pointer at the inserted NUL, or NULL after DIE.
 * @post First line of output NUL-terminated in `dst`.
 *
 * @par Side Effects:
 *   Forks a shell, waits via `pclose`, writes `dst`; may print/assert via DIE.
 * @par Threading and Reentrancy:
 *   Main-loop only; `popen`/`pclose` are not async-signal-safe; no globals.
 * @note `dst_size == 0` would convert `-1` into a huge read count; configuration
 *       must supply a positive capacity (32 from F01/M04). Command exit status
 *       is not inspected beyond `pclose`'s return.
 */
```

## File: `blocks/temp.c`

### A63 `b_write_temp_placeholder`

```c
/**
 * @anchor spec_b_write_temp_placeholder
 * @brief Write the single-character sensor placeholder into a status row.
 *
 * @pre `dst` writable for 2 bytes.
 * @param dst Output buffer.
 * @return `dst + 1` (pointer to the NUL).
 * @post `B_TEMP_PLACEHOLDER` written and terminated.
 *
 * @par Side Effects:
 *   Writes `dst`.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note One-byte text keeps status layout stable when a sensor is missing.
 */
```

### A64 `b_temp_format`

```c
/**
 * @anchor spec_b_temp_format
 * @brief Convert millidegree sensor text into whole-degree text in place.
 *
 * @pre `dst` contains at least `read_sz` readable bytes from a sensor.
 * @param dst Mutable sensor buffer.
 * @param read_sz Byte count returned by a read/pread call.
 * @return End pointer at the NUL, or the placeholder end.
 * @post `dst` holds whole degrees or `?`.
 *
 * @par Side Effects:
 *   Writes `dst`.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 * @note `read_sz < 3` yields the placeholder; three bytes (`"000"`) yields an
 *       empty string; negative temperatures are not handled.
 */
```

### A65 `b_write_tempfd_internal`

```c
/**
 * @anchor spec_b_write_tempfd_internal
 * @brief Read seven sensor bytes from a cached fd and format them via A64.
 *
 * @pre `fd` open; `dst` writable for 8 bytes.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param fd Open sensor fd.
 * @return A64's end pointer.
 * @post Temperature digits or `?` in `dst`.
 *
 * @par Side Effects:
 *   Reads the fd at offset 0 via `pread`.
 * @par Threading and Reentrancy:
 *   Reentrant; no globals.
 * @note A failed pread becomes `read_sz < 3` and therefore the placeholder;
 *       longer sensor values are truncated by the 7-byte read.
 */
```

### A66 `b_write_temp_internal`

```c
/**
 * @anchor spec_b_write_temp_internal
 * @brief Open, read and close a temperature file, formatting via A64.
 *
 * @pre `temp_file` NUL-terminated; `dst` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param temp_file Sensor path.
 * @return End pointer.
 * @post Temperature digits or `?` in `dst`; fd closed.
 *
 * @par Side Effects:
 *   Opens/reads/closes a sensor file.
 * @par Threading and Reentrancy:
 *   Main-loop only; reentrant in isolation.
 * @note Missing or transient sensors never abort; a close failure discards a
 *       valid read.
 */
```

### A67 `b_write_temp`

```c
/**
 * @anchor spec_b_write_temp
 * @brief Standard block-writer wrapper around A66.
 *
 * @pre As A66.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param temp_file Sensor path.
 * @param interval Countdown (unused).
 * @return A66's end pointer.
 * @post As A66.
 *
 * @par Side Effects:
 *   Those of A66.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note `interval` is intentionally unused; retries follow the configured cadence.
 */
```

### A68 `b_write_tempfd`

```c
/**
 * @anchor spec_b_write_tempfd
 * @brief Standard block-writer wrapper around A65.
 *
 * @pre As A65.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param fd Open sensor fd.
 * @param interval Countdown (unused).
 * @return A65's end pointer.
 * @post As A65.
 *
 * @par Side Effects:
 *   Those of A65.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Used by A22 (CPU temp) and A38 (nvspeed GPU temp).
 */
```

## File: `blocks/time.c`

### A69 `b_time_init`

```c
/**
 * @anchor spec_b_time_init
 * @brief Determine the local UTC offset once at startup.
 *
 * @pre `time`/`localtime` available; `TZ` set as desired.
 * @return UTC offset in seconds, or -1 on failure.
 * @post No globals written by this function.
 *
 * @par Side Effects:
 *   Reads the system clock and timezone.
 * @par Threading and Reentrancy:
 *   Uses non-thread-safe `localtime`; called once from the main loop.
 * @note -1 is also a theoretical valid offset, so failure and offset conflate;
 *       A70 caches whichever value is returned.
 * @param void No parameters.
 */
```

### A70 `b_read_time`

```c
/**
 * @anchor spec_b_read_time
 * @brief Fill the shared `struct tm` with local time using the cached offset.
 *
 * @pre `g_tm` writable; AG23 initially -1.
 * @return Pointer to AG24, or NULL on failure.
 * @post AG23 cached; AG24 filled.
 *
 * @par Side Effects:
 *   Reads clock; mutates AG23/AG24.
 * @par Threading and Reentrancy:
 *   `gmtime_r` is thread-safe, but AG24 is shared; main-loop only.
 * @note A fixed offset means DST transitions during a long-running process are
 *       not reflected; `time_t` addition may overflow in extreme cases.
 * @param void No parameters.
 */
```

### A71 `b_write_time`

```c
/**
 * @anchor spec_b_write_time
 * @brief Render a 12-hour clock and align the next update to the minute.
 *
 * @pre `dst` writable for about 9 bytes; `interval` writable.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out countdown, set to seconds until the next minute.
 * @return End pointer, or NULL after DIE.
 * @post Time text written; `interval` set.
 *
 * @par Side Effects:
 *   Those of A70; writes `dst` and `interval`.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note Hour 0 becomes 12 AM and hour 12 becomes 12 PM; `tm_sec == 0` yields
 *       interval 60, overriding G28's configured 59.
 */
```

### A72 `b_write_date`

```c
/**
 * @anchor spec_b_write_date
 * @brief Render weekday, day, month and year, and align to midnight.
 *
 * @pre As A71.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval In/out countdown, clamped to 65535.
 * @return End pointer, or NULL after DIE.
 * @post Date text written; `interval` clamped.
 *
 * @par Side Effects:
 *   Those of A70; writes `dst` and `interval`.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note The unsigned-short clamp means waits longer than 65535 seconds are
 *       split; years beyond 9999 print more digits via U02.
 */
```

## File: `blocks/webcam.c`

### A73 `b_write_webcam_on`

```c
/**
 * @anchor spec_b_write_webcam_on
 * @brief Emit the webcam icon when `uvcvideo` appears in `/proc/modules`.
 *
 * @pre procfs mounted; `dst` writable for the icon; `HAVE_PROCFS`.
 * @param dst Output buffer.
 * @param dst_size Capacity (unused).
 * @param unused Block argument (unused).
 * @param interval Countdown (unused).
 * @return End pointer, or NULL after DIE.
 * @post Icon written only on a match.
 *
 * @par Side Effects:
 *   Reads `/proc/modules`.
 * @par Threading and Reentrancy:
 *   Main-loop only.
 * @note The 4 KiB read may truncate large module lists; matching is substring
 *       based via U13.
 */
```

## Block-local macros

### AM01 `B_AUDIO_ALSA_PLAYBACK`

```c
/**
 * @anchor spec_B_AUDIO_ALSA_PLAYBACK
 * @brief Direction selector value 1 for ALSA playback mixers.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; `#undef`ed at the end of `audio-alsa.c`.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Any other direction value triggers DIE in A04/A06/A07.
 */
```

### AM02 `B_AUDIO_ALSA_CAPTURE`

```c
/**
 * @anchor spec_B_AUDIO_ALSA_CAPTURE
 * @brief Direction selector value 2 for ALSA capture mixers.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None; `#undef`ed at the end of `audio-alsa.c`.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Pairs with AM01 in AT01/A04/A06/A07.
 */
```

### AM03 `SIZE_T_MAX_DIGITS`

```c
/**
 * @anchor spec_SIZE_T_MAX_DIGITS
 * @brief Decimal digit bound (20) for 64-bit RAPL counter reads.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Callers allocate `SIZE_T_MAX_DIGITS + 1` bytes for the NUL terminator.
 */
```

### AM04 `NVML_HEADER`

```c
/**
 * @anchor spec_NVML_HEADER
 * @brief Path to the NVML header, defaulting to `/opt/cuda/include/nvml.h`.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time configuration.
 * @note `config.h` redefines it to the same value; a missing header breaks
 *       builds with `USE_CUDA`.
 */
```

### AM05 `B_PAGE_SIZE`

```c
/**
 * @anchor spec_B_PAGE_SIZE
 * @brief 4096-byte bound for procfs read buffers.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Larger procfs files are truncated; matches on later pages can be missed.
 */
```

### AM06 `B_TEMP_PLACEHOLDER`

```c
/**
 * @anchor spec_B_TEMP_PLACEHOLDER
 * @brief Single-character text (`?`) used when a temperature sensor fails.
 *
 * @pre N/A (macro).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable compile-time constant.
 * @note Used by A63/A66; one byte keeps status layout stable without DIE.
 */
```

## Block-local types

### AT01 `b_audio_alsa_ty`

```c
/**
 * @anchor spec_b_audio_alsa_ty
 * @brief Per-device ALSA mixer state and volume cache.
 *
 * @details Holds card/selem names, handle, id, element, min/max/current volume,
 *          last `ret`, `init`, direction, mute capability and two unused fields.
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; main-loop use only.
 * @note `last_vol` and `last_muted` are written nowhere in current code.
 */
```

### AT02 `time_ty`

```c
/**
 * @anchor spec_time_ty
 * @brief Seven `/proc/stat` jiffy counters plus derived totals.
 *
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; AG06 is main-loop state.
 * @note `time` includes all seven counters; `cpu_time` excludes idle/iowait.
 */
```

### AT03 `b_gpu_mon_ty`

```c
/**
 * @anchor spec_b_gpu_mon_ty
 * @brief Cached NVML readings for one GPU device.
 *
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; main-loop use only.
 * @note Fields are filled by A33–A36 and aggregated by A37.
 */
```

### AT04 `b_gpu_ty`

```c
/**
 * @anchor spec_b_gpu_ty
 * @brief Aggregate NVML device array, last status, count and init flag.
 *
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; AG15 is main-loop state.
 * @note A29 frees `buf` but does not clear `init` — a latent issue noted in A29.
 */
```

### AT05 `b_gpus_ty`

```c
/**
 * @anchor spec_b_gpus_ty
 * @brief Metric selector passed to A37.
 *
 * @details Values: `B_GPU_MON_TEMP`, `B_GPU_MON_USAGE`, `B_GPU_MON_VRAM`,
 *          `B_GPU_MON_POWER_USAGE`.
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Immutable enum; no synchronization.
 * @note An out-of-range value hits no switch case in A37 and renders zero.
 */
```

### AT06 `struct b_proc_iter`

```c
/**
 * @anchor spec_b_proc_iter
 * @brief Borrowed `[pos, end)` range for iterating procfs-style lines.
 *
 * @pre N/A (type definition).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Plain data type; reentrant per instance.
 * @note The struct does not own the backing buffer; it must outlive iteration.
 */
```

## Block-local objects

### AG01 `b_audio_alsa_speaker`

```c
/**
 * @anchor spec_b_audio_alsa_speaker
 * @brief Default ALSA speaker mixer state (card `"default"`, selem `"Master"`).
 *
 * @pre N/A (global object).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Mutated by A01/A04/A06/A07.
 * @par Threading and Reentrancy:
 *   Global mutable state; main-loop only.
 * @note Direction is AM01; pointer and flag fields are zero-initialized.
 */
```

### AG02 `b_audio_alsa_mic`

```c
/**
 * @anchor spec_b_audio_alsa_mic
 * @brief Default ALSA mic mixer state (card `"default"`, selem `"Capture"`).
 *
 * @pre N/A (global object).
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Mutated by A01/A04/A06/A07.
 * @par Threading and Reentrancy:
 *   Global mutable state; main-loop only.
 * @note Direction is AM02; mic and speaker initialize independently.
 */
```

### AG03 `fd_cpu_usage`

```c
/**
 * @anchor spec_fd_cpu_usage
 * @brief Cached fd for `/proc/stat`; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by A17; never closed explicitly.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Persists across SIGHUP restarts because F03 does not reset it.
 */
```

### AG04 `fd_cpu_usage_power`

```c
/**
 * @anchor spec_fd_cpu_usage_power
 * @brief Cached RAPL fd: -1 untried, -2 unavailable, >= 0 open.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Set by A19.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note -2 prevents repeated failed open attempts for missing RAPL files.
 */
```

### AG05 `fd_cpu_temp`

```c
/**
 * @anchor spec_fd_cpu_temp
 * @brief Cached CPU temperature sensor fd; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by A22; read via A68.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note A failed open leaves -1 so the next tick retries with `"?"`.
 */
```

### AG06 `last_cpu`

```c
/**
 * @anchor spec_last_cpu
 * @brief Previous `/proc/stat` sample used by A17 for delta computation.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A17.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Zero-initialized, so the first reading is a lifetime average.
 */
```

### AG07 `last_energy`

```c
/**
 * @anchor spec_last_energy
 * @brief Previous RAPL energy counter value in microjoules.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A19.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Paired with AG09 for power computation.
 */
```

### AG08 `energy_max_range`

```c
/**
 * @anchor spec_energy_max_range
 * @brief RAPL counter wrap point in microjoules.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A19; read by A18.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Zero would make wrap correction ineffective.
 */
```

### AG09 `last_clock`

```c
/**
 * @anchor spec_last_clock
 * @brief Previous CLOCK_MONOTONIC sample for RAPL power deltas.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A19.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Nonpositive clock deltas produce 0 watts.
 */
```

### AG10 `b_statvfs`

```c
/**
 * @anchor spec_b_statvfs
 * @brief Cached `statvfs` result shared by disk blocks.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A25; read by A26–A28.
 * @par Threading and Reentrancy:
 *   Main-loop global; not thread-safe.
 * @note Refreshed when the coarse second or mountpoint pointer changes.
 */
```

### AG11 `b_mountpoint`

```c
/**
 * @anchor spec_b_mountpoint
 * @brief Pointer identity of the mountpoint used in the disk cache key.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A25.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Equal strings at different addresses force a refresh.
 */
```

### AG12 `b_statvfs_time`

```c
/**
 * @anchor spec_b_statvfs_time
 * @brief Coarse-second generation for AG10; initially `(unsigned)-1`.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A25 from `g_time`.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Within-second filesystem changes are not observed by disk blocks.
 */
```

### AG13 `b_mountpoint_root_fd`

```c
/**
 * @anchor spec_b_mountpoint_root_fd
 * @brief Cached fd for the `/` mountpoint; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by A23 via A24.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Independent of AG14; never closed explicitly.
 */
```

### AG14 `b_mountpoint_home_fd`

```c
/**
 * @anchor spec_b_mountpoint_home_fd
 * @brief Cached fd for the `/home` mountpoint; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by A23 via A24.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Other mountpoints use path-based `statvfs` instead.
 */
```

### AG15 `b_gpu`

```c
/**
 * @anchor spec_b_gpu
 * @brief Global aggregate NVML state.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Mutated by A29/A32 and read by A33–A37.
 * @par Threading and Reentrancy:
 *   Main-loop global; no locking.
 * @note `buf` is calloc-owned; A29 frees it without clearing `init`.
 */
```

### AG16 `b_gpu_temp_fd`

```c
/**
 * @anchor spec_b_gpu_temp_fd
 * @brief Cached nvspeed temperature fd; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by A38; read via A68.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Has external linkage despite being file-local in intent.
 */
```

### AG17 `b_obs_recording_pid`

```c
/**
 * @anchor spec_b_obs_recording_pid
 * @brief Cached PID for `obs-ffmpeg-mux`; zero means unknown/not running.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written/read by A42 via A44.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Stale PIDs are revalidated by A52; order with AG18 matters (G28).
 */
```

### AG18 `b_obs_open_pid`

```c
/**
 * @anchor spec_b_obs_open_pid
 * @brief Cached PID for `obs`; zero means unknown/not running.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written/read by A42 via A43.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note A44 consults this cache through A42, so A43 must run first.
 */
```

### AG19 `fd_ram`

```c
/**
 * @anchor spec_fd_ram
 * @brief Cached `/proc/meminfo` fd; -1 means not yet opened.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Opened by A57; never closed.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Open failure is fatal in A57.
 */
```

### AG20 `b_meminfo`

```c
/**
 * @anchor spec_b_meminfo
 * @brief `B_PAGE_SIZE + 1` byte cache of `/proc/meminfo` contents.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A57; read by A58/A59.
 * @par Threading and Reentrancy:
 *   Main-loop global; not thread-safe.
 * @note A59 searches `sizeof(b_meminfo)` bytes, including stale tail bytes.
 */
```

### AG21 `b_meminfo_time`

```c
/**
 * @anchor spec_b_meminfo_time
 * @brief Coarse-second generation for AG20; initially `(unsigned)-1`.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A57 from `g_time`.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Both RAM blocks reuse one snapshot within the same second.
 */
```

### AG22 `b_meminfo_sz`

```c
/**
 * @anchor spec_b_meminfo_sz
 * @brief Byte count of the most recent AG20 read.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A57.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note A59 intentionally does not use it for the search length.
 */
```

### AG23 `utc_off`

```c
/**
 * @anchor spec_utc_off
 * @brief Cached local UTC offset in seconds; -1 means "not computed".
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A70 from A69; read by A70.
 * @par Threading and Reentrancy:
 *   Main-loop global.
 * @note Captured once, so DST transitions are not reflected later.
 */
```

### AG24 `g_tm_block`

```c
/**
 * @anchor spec_g_tm_block
 * @brief Shared `struct tm` result buffer for both time blocks.
 *
 * @pre N/A.
 * @param N/A Not a function.
 * @return N/A Not a function.
 * @post N/A.
 *
 * @par Side Effects:
 *   Written by A70; read by A71/A72.
 * @par Threading and Reentrancy:
 *   Main-loop global; not thread-safe.
 * @note A71 and A72 in the same tick each call A70 and overwrite this buffer.
 */
```

## Declared-only prototypes (gaps)

### X01 `b_read_temp`

```c
/**
 * @anchor spec_b_read_temp
 * @brief Declaration for a temperature reader with no implementation in scope.
 *
 * @pre N/A (no definition); if implemented, `temp_file` must name a sensor path.
 * @param temp_file Nominal sensor path (declaration only).
 * @return Declared `int`; no observed behavior.
 * @post N/A.
 *
 * @par Side Effects:
 *   None today; linking any caller would fail.
 * @par Threading and Reentrancy:
 *   No implementation to characterize.
 * @note FLAG: declaration exists at `blocks/temp.h:29` but no definition exists;
 *       do not invent behavior. This contract is for traceability only.
 */
```

### X02 `b_write_gpu_all`

```c
/**
 * @anchor spec_b_write_gpu_all
 * @brief Declaration for an aggregate GPU writer with no implementation in scope.
 *
 * @pre N/A (no definition).
 * @param dst Nominal output buffer (declaration only).
 * @param dst_size Nominal capacity (declaration only).
 * @param unused Nominal block argument (declaration only).
 * @param interval Nominal countdown pointer (declaration only).
 * @return Declared `char *`; no observed behavior.
 * @post N/A.
 *
 * @par Side Effects:
 *   None today; linking any caller would fail.
 * @par Threading and Reentrancy:
 *   No implementation to characterize.
 * @note FLAG: declaration exists at `blocks/gpu-nvidia.h:29` but no definition
 *       exists; current aggregate behavior lives in A37 (`b_write_gpus`).
 */
```

---

## Verification checklist

- [ ] Paste each block directly above the inventory item in its source file; do not paste these headings into source.
- [ ] Function blocks include every declared parameter and a `@return` line (void uses `void; no value.`).
- [ ] Type/object/macro blocks include `@param N/A` and `@return N/A`.
- [ ] Anchors are unique; XH1 has no new anchor because it aliases G01.
- [ ] X01/X02 remain flagged as declaration-only gaps; no definition is fabricated.
- [ ] The 54 `SPECS.md` test/bench anchors are not copied into source.
- [ ] After pasting, run the repository's spec/anchor checker and report missing or duplicate anchors before any build.
