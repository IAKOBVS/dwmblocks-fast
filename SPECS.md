# dwmblocks-fast — Function Specification Reference

Scope: every function definition (static and non-static) in every `.c` file of
the repository (root, `blocks/`, and `tests/`), plus every function defined in a
header (the `static`/`static inline` helpers in `utils.h`, `path.h`, and
`procfs.h`). Header files that contain only declarations, types, or macros get a
heading with an explanatory note; the functions they declare are documented in
full under the `.c` file that defines them.

Each function has a unique `@anchor`. The token `main` is defined in several
translation units, so those anchors are disambiguated with a file suffix
(`spec_main`, `spec_main_bench_blocks`, ...). Function names are otherwise
globally unique in this codebase.

These comments describe observed behavior of the current source and are meant
to be pasted verbatim next to each function to drive a cross-checking test
suite.

---

## File: `dwmblocks-fast.c`

### g_getcmd

/**
 * @anchor spec_g_getcmd
 * @brief Invoke a block render callback with the canonical row buffer size.
 *
 * @details Thin inline adapter used by g_internal_getcmds. It calls the
 *          supplied function pointer `func` with `dst`, the compile-time row
 *          size `sizeof(g_statusblocks[0])` as `dst_len`, the opaque `arg`, and
 *          the caller-owned `interval` pointer, and returns whatever the
 *          callback returns. It reads no other state and adds no buffering:
 *          `dst` must have room for one full status row (G_STATUSBLOCKLEN
 *          bytes). No failure is detected here; a NULL callback would crash,
 *          so callers must validate the pointer first.
 * @pre `func` is non-NULL; `dst` points to at least one status-row's worth of
 *      writable bytes; `interval` points to a writable unsigned short.
 * @param dst destination buffer for the rendered block text.
 * @param func block render callback to invoke.
 * @param arg opaque argument forwarded verbatim to `func`.
 * @param interval pointer forwarded to `func`, which may rewrite it.
 * @post On success, returns the callback's end pointer (one past the rendered
 *       text); on failure the return value is whatever the callback returned,
 *       typically NULL.
 * @par Side Effects:
 *   Only those performed by the invoked callback; this wrapper itself changes
 *   nothing.
 * @par Threading and Reentrancy:
 *   Main-loop/thread of the owning process only; not made thread-safe.
 */

### compare_interval_and_signal

/**
 * @anchor spec_compare_interval_and_signal
 * @brief qsort comparator ordering g_block_ty by interval then signal.
 *
 * @details Treats `a` and `b` as `const g_block_ty *`. Returns 1/0/-1 by first
 *          comparing `interval` ascending and, on a tie, `signal` ascending.
 *          The function is pure: it reads only the two pointed-to structs and
 *          writes nothing. It is the comparator passed to qsort in
 *          g_getcmds_init, establishing the stable (interval, signal) layout
 *          relied on by the scheduler and the OBS-order constraint.
 * @pre `a` and `b` point to valid, alive g_block_ty objects for the call
 *      duration.
 * @param a pointer to the first block (qsort element).
 * @param b pointer to the second block (qsort element).
 * @post No object is modified; the return value encodes the relative order.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant; safe from any thread provided inputs stay valid.
 */

### b_init

/**
 * @anchor spec_b_init
 * @brief Validate g_blocks[] and copy it into the scheduler's parallel arrays.
 *
 * @details Iterates g_blocks[] and, for each entry, verifies that the combined
 *          pad lengths fit in one status row (sizeof(g_statusblocks[0])), that
 *          `func` is non-NULL, and that `signal <= G_SIGNAL_MAX`; any violation
 *          triggers DIE (errno/perror then assert(0)) and returns -1. On the
 *          valid path it populates b_blocks (func/arg), b_intervals,
 *          b_tostatus_idxs, b_statuses pad pointers indexed by
 *          `internal_tostatus_idx`, b_signals, and resets every b_sleeps entry
 *          to 0. Finally it sets g_wake_min = 0 so the next deadline schedules
 *          a full refresh. Re-running b_init (e.g. after SIGHUP) restores this
 *          invariant without re-sorting g_blocks[].
 * @pre g_blocks[] is a fully initialized array; G_SIGNAL_MAX is the configured
 *      signal ceiling.
 * @post On success (0), all b_* arrays and g_wake_min reflect g_blocks[] with
 *       every countdown zero; on failure (-1) DIE has already aborted/asserted.
 * @par Side Effects:
 *   Writes all parallel b_* arrays and the global g_wake_min; may print an
 *   error and assert via DIE.
 * @par Threading and Reentrancy:
 *   Main loop only (init and SIGHUP-restart paths); no locking.
 */

### g_getcmds_init

/**
 * @anchor spec_g_getcmds_init
 * @brief Prepare status buffer and block ordering, then call b_init.
 *
 * @details Copies the literal G_STATUS_PAD_LEFT into g_status_str. For every
 *          g_blocks[] entry it records `internal_tostatus_idx = i` (preserving
 *          original print order) and maps a zero interval to
 *          `(unsigned short)-1` so signal-only blocks sort last. It then qsorts
 *          g_blocks[] using compare_interval_and_signal and calls b_init() to
 *          populate the scheduler arrays. This function is the single place
 *          that mutates g_blocks[] ordering; all later passes read the sorted
 *          result.
 * @pre g_blocks[] is initialized; g_status_str is writable and large enough
 *      for the left pad.
 * @post g_blocks[] is sorted by (interval, signal); the tostatus permutation
 *       and all b_* arrays are initialized; signal-only blocks carry the max
 *       interval.
 * @par Side Effects:
 *   Reorders the global g_blocks[] in place, writes g_status_str, and invokes
 *   b_init (which writes all scheduler state).
 * @par Threading and Reentrancy:
 *   Main-loop init phase only; not reentrant (it re-sorts and re-inits).
 */

### g_internal_getcmds

/**
 * @anchor spec_g_internal_getcmds
 * @brief Core dispatch pass: render due or signal-matched blocks, maintain wake minimum.
 *
 * @details Visits every block. In tick mode (`use_signal == 0`), a block is due
 *          only when its countdown B_SLEEP(i) is zero, in which case the
 *          countdown is reset to B_INTERVAL(i)-1; in signal mode
 *          (`use_signal != 0`), only blocks whose B_SIGNAL(i) equals `signal`
 *          render, while countdowns of all other blocks are left untouched.
 *          Regardless of mode, each iteration folds the current countdown
 *          into g_wake_min (initialized to UINT_MAX), so g_wake_min is a full
 *          snapshot of b_sleeps[] after the pass. NULL function pointers are
 *          skipped. A callback is invoked through g_getcmd into a 32-byte
 *          stack temp; a NULL return triggers DIE. The rendered length is
 *          compared with B_STATUSBLOCKS_LEN(sti): a length change increments
 *          g_status_changed_len; a changed or new-length block copies into
 *          g_statusblocks[sti], updates its length, increments
 *          g_status_changed, and lowers g_status_start_idx. A same-length,
 *          byte-equal result is suppressed. The callback may rewrite its own
 *          B_SLEEP(i), which is re-read after rendering before the min fold.
 * @pre The blocks arrays were initialized by g_getcmds_init/b_init; each block
 *      callback, if invoked, obeys the writer contract (returns a pointer into
 *      its dst, never NULL on success).
 * @param use_signal zero for the periodic tick pass, nonzero for a signal pass.
 * @param signal user signal number to match in signal mode (ignored in tick mode).
 * @post Returns 0 on completion; g_wake_min holds the minimum countdown and
 *       change tracking (g_status_changed, g_status_changed_len,
 *       g_status_start_idx, g_statusblocks) reflects this pass.
 * @par Side Effects:
 *   Writes b_sleeps[] countdowns, g_wake_min, g_statusblocks[],
 *   b_statusblocks_len[], g_status_changed, g_status_changed_len, and
 *   g_status_start_idx; may abort via DIE on a NULL render result.
 * @par Threading and Reentrancy:
 *   Main loop only; not thread-safe and callbacks are assumed non-blocking.
 */

### g_getcmds

/**
 * @anchor spec_g_getcmds
 * @brief Run the periodic tick dispatch pass.
 *
 * @details Delegates to g_internal_getcmds(0, 0): render all blocks whose
 *          countdown reached zero, using countdowns previously aged by
 *          g_ticks_advance, and refresh g_wake_min. Reads no arguments of its
 *          own.
 * @pre Blocks were initialized by g_getcmds_init/b_init.
 * @post Returns whatever g_internal_getcmds returns (0 on success).
 * @par Side Effects:
 *   Identical to g_internal_getcmds in tick mode.
 * @par Threading and Reentrancy:
 *   Main loop only.
 */

### g_getcmds_sig

/**
 * @anchor spec_g_getcmds_sig
 * @brief Run a signal-triggered dispatch pass for one user signal.
 *
 * @details Delegates to g_internal_getcmds(1, signal): only blocks bound to
 *          `signal` render, but every block is visited so g_wake_min remains a
 *          complete snapshot of b_sleeps[] (a matched callback may rewrite its
 *          own countdown, e.g. the audio retry interval).
 * @pre Blocks were initialized; `signal` is a valid user signal number in
 *      [1, G_SIGNAL_MAX].
 * @param signal the user signal number whose blocks should re-render.
 * @post Returns whatever g_internal_getcmds returns (0 on success).
 * @par Side Effects:
 *   Identical to g_internal_getcmds in signal mode.
 * @par Threading and Reentrancy:
 *   Main loop only; invoked from the signal-service branch.
 */

### g_sigaction

/**
 * @anchor spec_g_sigaction
 * @brief Install a signal handler with all signals blocked and SA_RESTART.
 *
 * @details Zeroes a struct sigaction, sets `sa_handler = handler`, sets
 *          `sa_flags = SA_RESTART`, and calls sigfillset(&sa.sa_mask) so every
 *          signal is blocked while the handler runs (no nesting). It then
 *          calls sigaction(signum, &sa, NULL). Failure of either libc call
 *          triggers DIE (perror + assert) and returns -1.
 * @pre `handler` is a valid signal-handler function pointer; `signum` is a
 *      valid signal number.
 * @param signum signal number whose disposition is replaced.
 * @param handler new handler function.
 * @post On success (0), `signum` is handled by `handler` with all signals
 *       blocked during its execution; on failure DIE has aborted.
 * @par Side Effects:
 *   Mutates the process-wide signal disposition for `signum`.
 * @par Threading and Reentrancy:
 *   Process-global from the init path; must not race other sigaction calls.
 */

### g_sig_block

/**
 * @anchor spec_g_sig_block
 * @brief Block the process signal set sigset_rt via sigprocmask.
 *
 * @details Inline helper that calls sigprocmask(SIG_BLOCK, &sigset_rt, NULL),
 *          adding every signal in the global sigset_rt (all RT signals plus
 *          configured block signals) to the process signal mask. It reads
 *          sigset_rt and ignores the sigprocmask return value.
 * @pre sigset_rt was initialized by g_init_signals.
 * @post The calling thread's signal mask includes sigset_rt.
 * @par Side Effects:
 *   Mutates the calling thread's/process's signal mask.
 * @par Threading and Reentrancy:
 *   Called once from init; signal-mask changes are process-wide.
 */

### g_init_signals

/**
 * @anchor spec_g_init_signals
 * @brief Initialize signal sets and install all handlers, then block RT signals.
 *
 * @details Calls sigemptyset on sigset_rt and sigset_empty. When
 *          HAVE_RT_SIGNALS is defined it installs g_handler_sig_dummy for every
 *          signal in SIGRTMIN..SIGRTMAX and adds each to sigset_rt. For each
 *          configured block with B_SIGNAL(i) > 0 it computes
 *          `target_sig = SIGMINUS + B_SIGNAL(i)`, rejects values above SIGRTMAX
 *          (with a stderr message + DIE) in RT builds, adds target_sig to
 *          sigset_rt, and installs g_handler_sig. It installs g_handler_term
 *          for SIGTERM and SIGINT and g_handler_restart for SIGHUP. Finally it
 *          calls g_sig_block(). Any failure returns -1 through DIE.
 * @pre g_getcmds_init/b_init have populated B_SIGNAL for all blocks.
 * @post On success (0), signal dispositions are installed, sigset_rt contains
 *       all swallowed/handled signals, sigset_empty is empty, and those
 *       signals are blocked in the process mask.
 * @par Side Effects:
 *   Writes global sigset_rt and sigset_empty; installs many process signal
 *   handlers; blocks signals; may print to stderr and assert via DIE.
 * @par Threading and Reentrancy:
 *   Init path only; process-global side effects.
 */

### g_status_get

/**
 * @anchor spec_g_status_get
 * @brief Compose the current status string from changed rows and pads.
 *
 * @details Expects `dst` to be g_status_str. It advances past G_STATUS_PAD_LEFT
 *          and then by the cached g_status_idx[g_status_start_idx] offset. In
 *          the slow path (g_status_changed_len nonzero or g_status_changed !=
 *          1) it walks rows from g_status_start_idx to the end, records each
 *          row's offset in g_status_idx[i], and for non-empty rows appends
 *          pad_left + g_statusblocks[i] + pad_right, finally appending
 *          G_STATUS_PAD_RIGHT. In the fast path (exactly one same-length row
 *          changed) it memcpy's only that row's bytes at the recorded offset
 *          (leaving the existing pad/right text intact) and takes the previous
 *          g_status_str_len as the end. In both cases it resets
 *          g_status_start_idx to UINT_MAX and returns the end pointer (a
 *          pointer to the trailing NUL).
 * @pre `dst == g_status_str`; g_status_str_len and g_status_idx[] reflect the
 *      last composition; g_status_start_idx marks the earliest changed row.
 * @param dst the global status buffer, g_status_str.
 * @post Returns a pointer one past the last status byte (at the NUL);
 *       g_status_idx[] and g_status_start_idx are updated.
 * @par Side Effects:
 *   Writes g_status_str, g_status_idx[], and resets g_status_start_idx; emits
 *   DBG traces under -DDEBUG.
 * @par Threading and Reentrancy:
 *   Main loop only; relies on persistent global composer state.
 */

### g_mono_ns

/**
 * @anchor spec_g_mono_ns
 * @brief Return CLOCK_MONOTONIC time expressed in nanoseconds.
 *
 * @details Calls clock_gettime(CLOCK_MONOTONIC, &ts) and combines `tv_sec` and
 *          `tv_nsec` into a single unsigned long long nanosecond value. It
 *          reads only the clock and writes only the local timespec; no global
 *          state is touched. The clock_gettime return value is not checked.
 * @pre The platform provides CLOCK_MONOTONIC.
 * @post Returns a monotonic nanosecond timestamp; no state modified.
 * @par Side Effects:
 *   None observable beyond the local timespec.
 * @par Threading and Reentrancy:
 *   Pure/reentrant; safe to call from any thread.
 */

### g_ticks_advance

/**
 * @anchor spec_g_ticks_advance
 * @brief Advance scheduler time by real elapsed monotonic time and age countdowns.
 *
 * @details Adds `now - g_last_ns` to the sub-second remainder g_rem_ns and sets
 *          g_last_ns = now. If the accumulated remainder is under one second it
 *          returns immediately; otherwise it reduces g_rem_ns modulo 1e9, adds
 *          the whole seconds to the global g_time, and subtracts those seconds
 *          from every B_SLEEP(i), clamping each countdown at zero. This makes
 *          periodic blocks track wall-clock time rather than iteration count.
 * @pre `now` is a CLOCK_MONOTONIC value >= g_last_ns (both initialized by the
 *      main loop before the first call).
 * @param now current monotonic timestamp in nanoseconds.
 * @post g_last_ns, g_rem_ns, g_time and all b_sleeps[] countdowns are updated
 *       consistently with the elapsed time.
 * @par Side Effects:
 *   Writes globals g_last_ns, g_rem_ns, g_time and every b_sleeps[] entry.
 * @par Threading and Reentrancy:
 *   Main loop only; not thread-safe.
 */

### g_next_deadline

/**
 * @anchor spec_g_next_deadline
 * @brief Compute the absolute next wake deadline from scheduler state.
 *
 * @details Pure computation: returns
 *          `g_last_ns - g_rem_ns + (g_wake_min + 1) * 1000000000ULL`, i.e. the
 *          start of the current one-second bucket plus the nearest block's
 *          countdown plus one second. Because it derives only from globals and
 *          has no side effects, recomputing it after a signal pass yields the
 *          same deadline as before, so signals never extend or shorten the
 *          wait.
 * @pre g_last_ns, g_rem_ns, and g_wake_min hold valid scheduler state.
 * @post Returns the absolute monotonic deadline; no state is modified.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure/reentrant relative to its inputs; called from the main loop.
 */

### g_sleep_till

/**
 * @anchor spec_g_sleep_till
 * @brief Sleep with pselect until an absolute deadline, returning early on signals.
 *
 * @details Loops: reads now via g_mono_ns; if `now >= deadline` returns 0.
 *          Otherwise computes the remaining time and calls pselect with no
 *          descriptors, a relative timespec for the remainder, and the empty
 *          signal set sigset_empty (so any blocked signal interrupts it). If
 *          pselect fails (typically EINTR on signal delivery) it returns 1;
 *          otherwise it rechecks the clock and loops. The absolute deadline is
 *          never modified, so a caller can recompute the same schedule after a
 *          signal.
 * @pre sigset_empty is initialized; `deadline` is a monotonic timestamp; any
 *      signals that should interrupt are blocked in the process mask.
 * @param deadline absolute monotonic wake time in nanoseconds.
 * @post Returns 0 when the deadline is reached, 1 if a signal/error cut the
 *       wait short; no global state modified.
 * @par Side Effects:
 *   Blocks the calling thread in pselect for up to the remaining interval.
 * @par Threading and Reentrancy:
 *   Main loop only; pselect is used with an empty signal set for EINTR wakeups.
 */

### g_XStoreNameLen

/**
 * @anchor spec_g_XStoreNameLen
 * @brief Set the X root WM_NAME property directly with an explicit length.
 *
 * @details Available only with USE_X11. Inline wrapper that calls
 *          XChangeProperty(dpy, w, XA_WM_NAME, XA_STRING, 8, PropModeReplace,
 *          name, len), avoiding a strlen by passing `len` explicitly. Returns
 *          the XChangeProperty status. It reads only its arguments.
 * @pre `dpy` is an open Display; `w` is a valid Window; `name` points to at
 *      least `len` readable bytes.
 * @param dpy Xlib display connection.
 * @param w target X window (the root window in production).
 * @param name status string bytes (need not be NUL-terminated).
 * @param len exact byte length to publish.
 * @post Returns the Xlib status of XChangeProperty; the window property may be
 *       updated on the X server.
 * @par Side Effects:
 *   Sends an X ChangeProperty request (server-side state change).
 * @par Threading and Reentrancy:
 *   Main loop only; Xlib calls are not assumed thread-safe here.
 */

### g_init_x11

/**
 * @anchor spec_g_init_x11
 * @brief Open the X display and cache screen/root-window globals.
 *
 * @details Available only with USE_X11. Calls XOpenDisplay(NULL); on failure it
 *          prints a stderr message and DIEs (returns -1). On success it stores
 *          the Display in g_dpy, computes g_screen via DefaultScreen, and sets
 *          g_win_root via RootWindow. These globals are reused by all X output
 *          and by cleanup.
 * @pre A reachable X display (DISPLAY) exists.
 * @post On success (0), g_dpy, g_screen and g_win_root are initialized; on
 *       failure DIE has aborted.
 * @par Side Effects:
 *   Opens an X connection and writes the three global X handles; may print to
 *   stderr and assert via DIE.
 * @par Threading and Reentrancy:
 *   Init path only; process-wide X connection.
 */

### g_status_write_x11

/**
 * @anchor spec_g_status_write_x11
 * @brief Publish the composed status string to the X root window and flush.
 *
 * @details Available only with USE_X11. Calls
 *          g_XStoreNameLen(g_dpy, g_win_root, status, status_len) and then
 *          XFlush(g_dpy) so the WM_NAME update is delivered immediately.
 *          `status_len` is expected to be `end - status` from g_status_get.
 * @pre g_dpy/g_win_root are initialized by g_init_x11; `status` points to
 *      `status_len` readable bytes.
 * @param status status string bytes to publish.
 * @param status_len exact number of bytes to publish.
 * @post The X server eventually reflects the new WM_NAME; no local state changes.
 * @par Side Effects:
 *   Sends and flushes an X property-change request.
 * @par Threading and Reentrancy:
 *   Main loop only.
 */

### g_status_write_stdout

/**
 * @anchor spec_g_status_write_stdout
 * @brief Append a newline and write the status string to stdout.
 *
 * @details Writes a '\n' into `status[status_len]` (incrementing status_len),
 *          then performs a single write(STDOUT_FILENO, status, status_len). If
 *          the return value differs from status_len it triggers DIE (returns
 *          -1). The caller's buffer must have one spare byte for the newline;
 *          in production g_status_str is sized with headroom (G_STATUSLEN).
 * @pre `status` has at least `status_len + 1` writable bytes; stdout is open.
 * @param status status buffer (g_status_str in production).
 * @param status_len byte length of the composed status before the newline.
 * @post Returns 0 on a full write; the buffer's byte at status_len is set to
 *       '\n'.
 * @par Side Effects:
 *   Mutates `status` by appending '\n' and writes to STDOUT_FILENO; may assert
 *   via DIE on a short/failed write.
 * @par Threading and Reentrancy:
 *   Main loop only; single write call, not internally synchronized.
 */

### g_status_write

/**
 * @anchor spec_g_status_write
 * @brief Finalize a status update: compose, emit to the active destination, reset change flags.
 *
 * @details Calls g_status_get(status) to obtain the end pointer, then dispatches
 *          on g_write_dst: with USE_X11 it calls g_status_write_x11(status,
 *          end-status); otherwise it calls g_status_write_stdout and DIEs on
 *          failure. Afterwards it stores g_status_str_len = end - status,
 *          clears g_status_changed and g_status_changed_len, and returns 0.
 *          `status` is expected to be g_status_str.
 * @pre `status == g_status_str`; composer globals reflect the current pass.
 * @param status the global status buffer.
 * @post Returns 0; g_status_str_len records the emitted length and change flags
 *       are cleared.
 * @par Side Effects:
 *   Writes the status to X or stdout, mutates g_status_str_len,
 *   g_status_changed and g_status_changed_len; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Main loop only.
 */

### g_paths_sysfs_resolve

/**
 * @anchor spec_g_paths_sysfs_resolve
 * @brief Rewrite sysfs block arguments that point at stale hwmon/thermal paths.
 *
 * @details For each g_blocks[] entry whose `arg` is non-NULL and contains
 *          "/sys/", it calls path_sysfs_resolve(arg). A NULL result triggers DIE
 *          (returns -1). If the returned pointer differs from the original arg,
 *          it replaces g_blocks[i].arg with the newly resolved, malloc'd string
 *          (an intentional ownership transfer; the allocation is not freed).
 *          Otherwise the original pointer is kept. Sysfs paths are expected to
 *          start with /sys/devices/platform for the rewriter's regex.
 * @pre g_blocks[] is initialized; path_sysfs_resolve's contract holds.
 * @post Returns 0; any resolved args now point to heap strings owned by
 *       g_blocks[].
 * @par Side Effects:
 *   May replace g_blocks[i].arg pointers with malloc'd memory; emits DBG traces
 *   under -DDEBUG; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Startup/init path only; modifies global g_blocks[].
 */

### g_status_init

/**
 * @anchor spec_g_status_init
 * @brief Run the complete startup initialization sequence.
 *
 * @details Calls g_paths_sysfs_resolve(), then (with USE_X11) g_init_x11(), then
 *          g_getcmds_init(), then g_init_signals(). Any failure propagates -1
 *          through DIE. This establishes resolved paths, block ordering, X
 *          connection, and signal handling before the main loop runs.
 * @pre No prior initialization; globals are in their static zero state.
 * @post On success (0), all subsystems are ready for g_status_mainloop; on
 *       failure DIE has aborted.
 * @par Side Effects:
 *   Invokes the four init routines and all of their side effects.
 * @par Threading and Reentrancy:
 *   Called once from main before the loop.
 */

### g_status_cleanup

/**
 * @anchor spec_g_status_cleanup
 * @brief Release resources acquired during initialization.
 *
 * @details With USE_X11 it calls XCloseDisplay(g_dpy) to close the display
 *          connection. In non-X11 builds the function body is empty. It reads
 *          the global g_dpy and returns nothing.
 * @pre g_init_x11 succeeded (if USE_X11).
 * @post The X display connection is closed; no other state is changed.
 * @par Side Effects:
 *   Closes the X connection.
 * @par Threading and Reentrancy:
 *   Called once from main after the loop.
 */

### g_status_mainloop

/**
 * @anchor spec_g_status_mainloop
 * @brief Event-driven scheduling loop with real-time signal servicing.
 *
 * @details Seeds g_last_ns and g_sched_ns from g_mono_ns(), then loops forever.
 *          It atomically reads-and-clears g_signal_mask via
 *          __sync_fetch_and_and(&g_signal_mask, 0). If any bit is set: when
 *          g_restart is set it clears it and calls b_init() to reinitialize
 *          blocks (SIGHUP path); otherwise for s = 1..G_SIGNAL_MAX whose bit is
 *          set it calls g_getcmds_sig(s). When the mask is empty it calls
 *          g_ticks_advance(g_mono_ns()) and g_getcmds(). It then recomputes
 *          g_sched_ns = g_next_deadline(), calls g_status_write(g_status_str)
 *          if g_status_changed, and (except under -DTEST, where it returns 0
 *          after one iteration) sleeps via g_sleep_till(g_sched_ns). Signals
 *          arriving mid-wait cut the sleep short and are serviced on the next
 *          iteration without altering the recomputed deadline.
 * @pre g_status_init() completed; signal mask and scheduler globals initialized.
 * @post Under -DTEST returns 0 after one pass; otherwise it never returns
 *       (process exits via a termination signal handler).
 * @par Side Effects:
 *   Reads/clears g_signal_mask; writes g_restart, all scheduler globals,
 *   g_sched_ns, and status state via the called routines; emits status output.
 * @par Threading and Reentrancy:
 *   Single main thread; signal handlers run asynchronously but only set
 *   sig_atomic_t flags/bits, and the mask read uses an atomic builtin.
 */

### g_handler_sig_dummy

/**
 * @anchor spec_g_handler_sig_dummy
 * @brief Async-signal-safe handler that logs an unexpected RT signal.
 *
 * @details Available only with HAVE_RT_SIGNALS. Builds a stack buffer of the
 *          form "dwmblocks-fast: sending unknown signal: <signum>\n" using
 *          u_stpcpy_len and u_utoa_p (handling a negative signum with a leading
 *          '-'), then performs a single best-effort write(STDERR_FILENO, ...).
 *          It deliberately avoids fprintf/non-reentrant calls. It reads only
 *          `signum` and touches no global state.
 * @pre Registered as a handler for RT signals by g_init_signals.
 * @param signum the signal number that triggered the handler.
 * @post A best-effort diagnostic line is written to stderr; no state changes.
 * @par Side Effects:
 *   Writes to STDERR_FILENO.
 * @par Threading and Reentrancy:
 *   Async-signal-safe: uses only stack buffers, pure helpers, and write.
 */

### g_handler_sig

/**
 * @anchor spec_g_handler_sig
 * @brief Async-signal-safe handler that records a user signal bit.
 *
 * @details Computes `sig_num = signum - SIGMINUS`. If `sig_num` is in (0,
 *          G_SIGNAL_MAX], it ORs `(1u << sig_num)` into the global
 *          g_signal_mask. Index 0 (SIGMINUS+0, timer-only) is intentionally
 *          ignored, as are out-of-range signals. Uses only sig_atomic_t-safe
 *          operations.
 * @pre Registered for configured block signals by g_init_signals.
 * @param signum the delivered signal number.
 * @post The corresponding bit is set in g_signal_mask for the main loop to
 *       service.
 * @par Side Effects:
 *   Mutates the global g_signal_mask bitmask.
 * @par Threading and Reentrancy:
 *   Async-signal-safe; multiple pending signals accumulate rather than
 *   overwrite.
 */

### g_handler_term

/**
 * @anchor spec_g_handler_term
 * @brief Async-signal-safe termination handler.
 *
 * @details Writes the literal "Exiting!\n" to STDERR_FILENO and calls
 *          _Exit(EXIT_SUCCESS) to terminate immediately without running atexit
 *          handlers or flushing stdio. `signum` is intentionally unused.
 * @pre Registered for SIGTERM and SIGINT by g_init_signals.
 * @param signum the delivered termination signal (ignored).
 * @post The process exits with EXIT_SUCCESS.
 * @par Side Effects:
 *   Writes to stderr and terminates the process.
 * @par Threading and Reentrancy:
 *   Async-signal-safe; uses write and _Exit only.
 */

### g_handler_restart

/**
 * @anchor spec_g_handler_restart
 * @brief Async-signal-safe handler that requests a full block reinitialize.
 *
 * @details Sets g_signal_mask to all bits (`~(sig_atomic_t)0`) and sets the
 *          global g_restart = 1. The main loop observes g_restart on its next
 *          iteration and calls b_init() instead of dispatching individual
 *          signals. `signum` is intentionally unused.
 * @pre Registered for SIGHUP by g_init_signals.
 * @param signum the delivered signal (ignored).
 * @post g_signal_mask is all-ones and g_restart is set.
 * @par Side Effects:
 *   Mutates globals g_signal_mask and g_restart.
 * @par Threading and Reentrancy:
 *   Async-signal-safe; only sig_atomic_t stores.
 */

### main

/**
 * @anchor spec_main
 * @brief Program entry point: parse -p, initialize, run loop, clean up.
 *
 * @details Scans argv[0..argc-1] for the exact string "-p" and, when found,
 *          sets g_write_dst = G_WRITE_STDOUT (in USE_X11 builds, whose
 *          g_write_dst is mutable; non-X11 builds default it to stdout at
 *          compile time). It then calls g_status_init(), g_status_mainloop(),
 *          and g_status_cleanup() in order, and returns EXIT_SUCCESS. Failure
 *          of init or loop is handled inside those routines via DIE.
 * @pre argc/argv are the standard process arguments.
 * @param argc number of argv entries.
 * @param argv argument vector (only "-p" is recognized).
 * @post On normal completion returns EXIT_SUCCESS after cleanup.
 * @par Side Effects:
 *   Runs the whole application; may set g_write_dst and performs all init,
 *   loop, and cleanup side effects.
 * @par Threading and Reentrancy:
 *   Single-threaded entry point.
 */

---

## Header files with declarations only (no function definitions)

### `dwmblocks-fast.h`

No function definitions. Declares the global `extern unsigned int g_time;`
(defined in `dwmblocks-fast.c`) used by the disk and RAM blocks for coarse
time-based caching.

### `config.h` / `config.def.h` / `cpu-temp-file.generated.h`

No function definitions. `config.h` (the user copy of `config.def.h`) defines
feature toggles (`USE_X11`, `USE_ALSA`, `USE_CUDA`, `USE_NVSPEED`, `USE_CFAN`,
`USE_NVML_DEVICEGETTEMPERATUREV`), pad strings (`G_STATUS_PAD_LEFT/RIGHT`),
icon strings, OBS intervals, the `SIG_*` signal numbers (1..4), and the NVML
header path. `cpu-temp-file.generated.h` defines the single macro
`TEMP_FILE_CPU`. Important macros from these headers are consumed at
compile time; none have runtime call contracts.

### `macros.h`

No function definitions, only macros. Important ones:
`DBG(x)` (compiles to `x` only under `-DDEBUG`), `DIE(x)` (prints errno via
perror, then `assert(0)`, then evaluates `x`), `DIE_DO(x)` (evaluates `x` first
then perror+assert), `likely`/`unlikely` (branch hints), `MAX`/`MIN`,
`S_LEN(s)` (`sizeof(s)-1`), `S_LITERAL(s)` (expands to `s, S_LEN(s)`), `LEN(a)`
(element count), `ATTR_INLINE`/`ATTR_MAYBE_UNUSED` (portable attribute
aliases), and the feature-detection macros (`HAVE_PROCFS`, `HAVE_SYSFS`,
`HAVE_POWERCAP`, `HAVE_MEMPCPY`, `HAVE_STPCPY`, `HAVE_POPEN`, etc.).

### `blocks-struct.h`

No function definitions. Defines `typedef struct g_block_ty`, the per-block
descriptor read by `dwmblocks-fast.c`: a `func` callback pointer
(`char *(*)(char *, unsigned int, const char *, unsigned short *)`), `arg`,
`pad_left`, `pad_right`, `interval`, `signal`, and the mutable
`internal_tostatus_idx`. All block writers conform to the `func` signature.

### `blocks.h` / `blocks.def.h`

No function definitions. Declare (by including) all block headers and define
the `static ... g_blocks[]` array that wires block callbacks to pads, intervals,
and signals. `blocks.h` is the user copy of `blocks.def.h`. Note the documented
OBS ordering constraint: `b_write_obs_on` must precede `b_write_obs_recording`.

### `blocks/cat.h`, `blocks/disk.h`, `blocks/obs.h`, `blocks/time.h`, `blocks/shell.h`

No function definitions; only prototypes for functions implemented in the
matching `.c` files (documented below under those files).

### `blocks/audio.h`, `blocks/audio-alsa.h`, `blocks/cpu.h`, `blocks/gpu.h`, `blocks/gpu-nvidia.h`, `blocks/ram.h`, `blocks/temp.h`, `blocks/webcam.h`

No function definitions; only feature-gated (`USE_ALSA`, `USE_CUDA`,
`HAVE_PROCFS`) prototypes for functions implemented in the matching `.c` files
(documented below). `gpu.h` merely includes `gpu-nvidia.h` under `USE_CUDA`.

---

## File: `utils.h` (header-defined static helpers)

### u_ulltoa_p

/**
 * @anchor spec_u_ulltoa_p
 * @brief Convert an unsigned long long to a NUL-terminated decimal string.
 *
 * @details Writes digits of `num` into `buf` least-significant first, appends a
 *          terminating NUL, then reverses the digit run in place. It returns a
 *          pointer to the terminating NUL (i.e. one past the last digit).
 *          `buf` must be large enough for up to 20 digits plus the NUL (21
 *          bytes for ULLONG_MAX). No global state is read or written.
 * @pre `buf` points to at least 21 writable bytes.
 * @param num value to stringify (0..ULLONG_MAX).
 * @param buf destination buffer.
 * @post Returns a pointer to the trailing NUL; `buf` holds the decimal text.
 * @par Side Effects:
 *   Writes only into `buf`.
 * @par Threading and Reentrancy:
 *   Pure and reentrant; safe from any thread with a private buffer.
 */

### u_utoa_p

/**
 * @anchor spec_u_utoa_p
 * @brief Convert an unsigned int to a decimal string via u_ulltoa_p.
 *
 * @details Forwards `num` and `buf` to u_ulltoa_p, so it inherits the end-
 *          pointer return convention and the >= 11-byte buffer requirement for
 *          UINT_MAX (10 digits + NUL). Reads no globals.
 * @pre `buf` has room for up to 10 digits plus a NUL (11 bytes).
 * @param num value to stringify (0..UINT_MAX).
 * @param buf destination buffer.
 * @post Returns a pointer to the trailing NUL in `buf`.
 * @par Side Effects:
 *   Writes only into `buf`.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### u_utoa_le2_p

/**
 * @anchor spec_u_utoa_le2_p
 * @brief Write a 1- or 2-digit unsigned value (0..99) with no length check.
 *
 * @details If `num > 9` it writes the tens digit, ones digit and NUL at
 *          `buf[0..2]` and returns `buf+2`; otherwise it writes a single digit
 *          and NUL at `buf[0..1]` and returns `buf+1`. It is a fast path that
 *          assumes `num <= 99`; larger values produce more than two digits and
 *          overflow the intended width. No globals touched.
 * @pre `num <= 99`; `buf` has at least 3 writable bytes.
 * @param num value to stringify (expected 0..99).
 * @param buf destination buffer.
 * @post Returns a pointer to the trailing NUL.
 * @par Side Effects:
 *   Writes only into `buf`.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### u_utoa_le3_p

/**
 * @anchor spec_u_utoa_le3_p
 * @brief Write a 1-, 2-, or 3-digit unsigned value (0..999).
 *
 * @details Uses a branch for 2-digit values (10..99), then one for 1-digit
 *          values, then a 3-digit path that asserts `num <= 999` (to catch
 *          violations in debug builds) and writes hundreds/tens/ones plus NUL.
 *          Returns a pointer to the trailing NUL. Callers with unbounded values
 *          must use u_utoa_p instead.
 * @pre `buf` has at least 4 writable bytes; `num <= 999` (asserted in the
 *      3-digit branch).
 * @param num value to stringify (0..999).
 * @param buf destination buffer.
 * @post Returns a pointer to the trailing NUL.
 * @par Side Effects:
 *   Writes only into `buf`; may assert on out-of-contract input.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### u_isdigit

/**
 * @anchor spec_u_isdigit
 * @brief Inline ASCII digit test without locale overhead.
 *
 * @details Returns nonzero iff `c` is between '0' and '9', computed as
 *          `((unsigned)c - '0' < 10)`. Pure; reads no globals.
 * @pre none.
 * @param c integer character code to test.
 * @post Returns 1 for a decimal digit, 0 otherwise.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### u_strtoull10

/**
 * @anchor spec_u_strtoull10
 * @brief Parse a run of ASCII decimal digits into an unsigned long long.
 *
 * @details Walks `p` while u_isdigit is true, accumulating `n = n*10 + digit`
 *          (no overflow checking, wrapping on overflow), then writes the
 *          address of the first non-digit into `*endp` and returns `n`. If the
 *          first character is not a digit it returns 0 with `*endp == p`.
 *          `p` must be readable up to the terminating non-digit; `endp` must be
 *          writable.
 * @pre `p` points to a readable byte sequence; `endp` is a valid output pointer.
 * @param p start of the digit run.
 * @param endp output pointer receiving the first unconsumed character.
 * @post Returns the parsed value; `*endp` identifies where parsing stopped.
 * @par Side Effects:
 *   Writes `*endp` only.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with respect to inputs.
 */

### u_strtou10

/**
 * @anchor spec_u_strtou10
 * @brief Parse a decimal run into an unsigned int via u_strtoull10.
 *
 * @details Forwards to u_strtoull10 and truncates the 64-bit result to
 *          unsigned int. Inherits the end-pointer contract and lack of
 *          overflow checking.
 * @pre `p` readable; `endp` writable.
 * @param p start of the digit run.
 * @param endp output pointer for the first unconsumed character.
 * @post Returns the (truncated) parsed value; `*endp` updated.
 * @par Side Effects:
 *   Writes `*endp`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant.
 */

### u_atoull10

/**
 * @anchor spec_u_atoull10
 * @brief Parse leading decimal digits into a 64-bit value, ignoring the end pointer.
 *
 * @details Calls u_strtoull10 with a local dummy `endp` that is discarded, so
 *          it returns the numeric value of the leading digit run only. No
 *          validation of trailing characters and no overflow checking.
 * @pre `p` points to a readable byte sequence.
 * @param p start of the digit run.
 * @post Returns the parsed unsigned long long value.
 * @par Side Effects:
 *   None visible to the caller.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### u_atou10

/**
 * @anchor spec_u_atou10
 * @brief Parse leading decimal digits into an unsigned int via u_atoull10.
 *
 * @details Forwards to u_atoull10 and truncates the result to unsigned int.
 *          Used for small values such as PIDs parsed from /proc directory
 *          names.
 * @pre `p` points to a readable byte sequence.
 * @param p start of the digit run.
 * @post Returns the parsed (truncated) unsigned int value.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### u_stpcpy_len

/**
 * @anchor spec_u_stpcpy_len
 * @brief Copy exactly n bytes from src to dst, NUL-terminate, return end pointer.
 *
 * @details With HAVE_MEMPCPY it uses mempcpcy(dst,src,n) and then writes
 *          `dst[n] = '\0'`; otherwise it uses memcpy and advances manually.
 *          `src` and `dst` must not overlap. It returns a pointer to the
 *          terminating NUL. No length check is performed, so `dst` must hold at
 *          least n+1 bytes.
 * @pre `src` has at least n readable bytes; `dst` has at least n+1 writable
 *      bytes; the ranges do not overlap.
 * @param dst destination buffer.
 * @param src source bytes (need not be NUL-terminated).
 * @param n exact number of bytes to copy.
 * @post Returns a pointer to the NUL written at `dst + n`.
 * @par Side Effects:
 *   Writes n bytes plus a NUL into `dst`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private destination.
 */

### u_mempcpy

/**
 * @anchor spec_u_mempcpy
 * @brief Copy exactly n bytes and return a pointer past the last byte written.
 *
 * @details Uses mempcpcy when available, otherwise memcpy plus pointer advance.
 *          Unlike u_stpcpy_len it does not write a NUL. `src`/`dst` must not
 *          overlap and `dst` must hold n bytes.
 * @pre `src` has n readable bytes; `dst` has n writable bytes; no overlap.
 * @param dst destination buffer.
 * @param src source bytes.
 * @param n exact byte count.
 * @post Returns `dst + n`.
 * @par Side Effects:
 *   Writes n bytes into `dst`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private destination.
 */

### u_stpcpy

/**
 * @anchor spec_u_stpcpy
 * @brief Copy a NUL-terminated string and return a pointer to its terminator.
 *
 * @details With HAVE_STPCPY it calls stpcpy(dst, src); otherwise it strlen's
 *          `src`, memcpy's that many bytes, writes the NUL, and returns a
 *          pointer to it. `dst` must be large enough for strlen(src)+1 bytes;
 *          no overlap allowed.
 * @pre `src` is NUL-terminated; `dst` has room for strlen(src)+1 bytes.
 * @param dst destination buffer.
 * @param src NUL-terminated source string.
 * @post Returns a pointer to the NUL at the end of the copied text.
 * @par Side Effects:
 *   Writes the copied string and NUL into `dst`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private destination.
 */

### u_strstr_len

/**
 * @anchor spec_u_strstr_len
 * @brief Length-aware substring search.
 *
 * @details With HAVE_MEMMEM it calls memmem(hs, hs_len, ne, ne_len); otherwise
 *          it falls back to strstr((char*)hs, (char*)ne) and ignores the length
 *          arguments. Returns a pointer into `hs` at the first match, or NULL.
 *          The caller owns `hs`/`ne`; neither is modified.
 * @pre `hs` points to at least hs_len readable bytes; `ne` to ne_len bytes (or
 *      a NUL-terminated string on the fallback path).
 * @param hs haystack bytes.
 * @param hs_len length of the haystack.
 * @param ne needle bytes.
 * @param ne_len length of the needle.
 * @post Returns a pointer to the first match in `hs`, or NULL if none.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### u_humanize

/**
 * @anchor spec_u_humanize
 * @brief Scale a byte count in place to a binary unit and return the unit letter.
 *
 * @details Reads `*size` and, by thresholds (KiB, MiB, GiB, TiB, PiB, EiB),
 *          divides it in place by the matching power of 1024 and returns the
 *          unit character 'K','M','G','T','P','E'. Below 1 KiB it returns '\0'
 *          and leaves `*size` unchanged. At or above 1 EiB it divides by EiB
 *          and returns 'E'. Only `*size` is modified.
 * @pre `size` points to a writable unsigned long long.
 * @param size in/out byte count, replaced by the scaled value.
 * @post Returns the unit character (or '\0' for bytes) consistent with the new
 *       `*size`.
 * @par Side Effects:
 *   Mutates `*size`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant given a private `size` object.
 */

### u_write_humanized

/**
 * @anchor spec_u_write_humanized
 * @brief Format a byte count as "<scaled><unit>" into dst, NUL-terminated.
 *
 * @details Calls u_humanize(&size) to scale the value and obtain a unit letter,
 *          writes the scaled number via u_ulltoa_p, appends the unit character
 *          when it is non-NUL, writes a final NUL, and returns a pointer to it.
 *          `dst` must be large enough for the number plus optional unit plus
 *          NUL (production rows use G_STATUSBLOCKLEN).
 * @pre `dst` has sufficient writable space (at least ~24 bytes).
 * @param dst destination buffer.
 * @param size byte count to humanize (passed by value; caller's value unchanged).
 * @post Returns a pointer to the trailing NUL; `dst` holds the formatted text.
 * @par Side Effects:
 *   Writes only into `dst`.
 * @par Threading and Reentrancy:
 *   Pure and reentrant with a private buffer.
 */

---

## File: `path.h` (header-defined function)

### path_sysfs_resolve

/**
 * @anchor spec_path_sysfs_resolve
 * @brief Resolve a stale sysfs hwmon/thermal path to an existing glob match.
 *
 * @details If `access(filename, F_OK)` succeeds, it returns the same `filename`
 *          pointer (no allocation). Otherwise it compiles a regex that splits
 *          a path of the form `/sys/devices/platform.../<name>[0-9]*/<tail>`,
 *          builds a glob pattern replacing the numeric component with
 *          `[0-9]*`, and calls glob(). On a match it mallocs and returns a
 *          NUL-terminated copy of `g.gl_pathv[0]` (caller owns it); on
 *          GLOB_NOMATCH, no regex match, glob error, or malloc failure it
 *          returns NULL. DBG traces are emitted under -DDEBUG. The intended
 *          input prefix is /sys/devices/platform (per AGENTS.md).
 * @pre `filename` is a NUL-terminated path, typically starting with
 *      /sys/devices/platform; NAME_MAX/PATH_MAX are available or defaulted.
 * @param filename sysfs path to resolve.
 * @post Returns the original pointer if the file exists, a malloc'd resolved
 *       path on a successful glob, or NULL on failure; on success via glob the
 *       caller owns the returned buffer.
 * @par Side Effects:
 *   May malloc a returned string; uses the regex/glob APIs; emits DBG traces.
 * @par Threading and Reentrancy:
 *   Pure with respect to global state; uses only stack locals and libc calls.
 */

---

## File: `blocks/procfs.h` (header-defined function)

### b_proc_iter_init

/**
 * @anchor spec_b_proc_iter_init
 * @brief Initialize a b_proc_iter over a line buffer.
 *
 * @details Sets `iter->pos = buf` and `iter->end = buf + len`, preparing the
 *          iterator for b_proc_iter_next. It reads only its inputs and writes
 *          only `*iter`; the underlying `buf` is not copied or modified.
 * @pre `iter` points to a writable b_proc_iter; `buf` points to `len` readable
 *      bytes that stay valid for the iterator's lifetime.
 * @param iter iterator object to initialize.
 * @param buf start of the buffer to iterate.
 * @param len number of bytes in the buffer.
 * @post `*iter` spans exactly [buf, buf+len).
 * @par Side Effects:
 *   Writes `*iter` only.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private iterator.
 */

---

## File: `blocks/audio-alsa.c`

### b_audio_alsa_cleanup_one

/**
 * @anchor spec_b_audio_alsa_cleanup_one
 * @brief Close and free the ALSA resources held by one mixer descriptor.
 *
 * @details If `audio_alsa->handle` is non-NULL it calls snd_mixer_close and
 *          NULLs the field; if `audio_alsa->sid` is non-NULL it calls
 *          snd_mixer_selem_id_free and NULLs the field. It then sets
 *          `audio_alsa->init = 0`. Other fields (elem, ret, v-range, caches)
 *          are left as-is. It reads and writes only the pointed-to struct.
 * @pre `audio_alsa` points to a valid b_audio_alsa_ty object.
 * @param audio_alsa mixer descriptor to clean up.
 * @post The handle and sid are NULL and `init == 0`; no double-close occurs on
 *       repeated calls.
 * @par Side Effects:
 *   Releases ALSA handle/id resources and mutates `*audio_alsa`.
 * @par Threading and Reentrancy:
 *   Block/module state only; not synchronized for concurrent callers.
 */

### b_audio_alsa_cleanup

/**
 * @anchor spec_b_audio_alsa_cleanup
 * @brief Clean up both global ALSA descriptors (speaker and mic).
 *
 * @details Calls b_audio_alsa_cleanup_one on the two global descriptors
 *          b_audio_alsa_speaker and b_audio_alsa_mic. It takes no arguments and
 *          reads/writes only those two globals (through the helper).
 * @pre none (safe to call even if the descriptors were never initialized).
 * @post Both global descriptors have NULL handle/sid and `init == 0`.
 * @par Side Effects:
 *   Releases ALSA resources for both mixer descriptors.
 * @par Threading and Reentrancy:
 *   Not synchronized; intended for the single owner thread / error path.
 */

### b_audio_alsa_err

/**
 * @anchor spec_b_audio_alsa_err
 * @brief Print the last ALSA error for speaker and mic, then clean up.
 *
 * @details Uses snd_strerror on b_audio_alsa_speaker.ret and
 *          b_audio_alsa_mic.ret to print two stderr diagnostic lines, then
 *          calls b_audio_alsa_cleanup(). It is the callback passed to DIE_DO
 *          after a failed ALSA call.
 * @pre The `ret` fields hold the ALSA error codes to report.
 * @post Two lines are printed to stderr and both descriptors are cleaned up.
 * @par Side Effects:
 *   Writes to stderr and releases ALSA resources via b_audio_alsa_cleanup.
 * @par Threading and Reentrancy:
 *   Error path only; not synchronized.
 */

### b_audio_alsa_init_internal

/**
 * @anchor spec_b_audio_alsa_init_internal
 * @brief Open and configure an ALSA mixer element for one descriptor.
 *
 * @details Calls snd_mixer_open, snd_mixer_attach(using `card`),
 *          snd_mixer_selem_register, and snd_mixer_load, invoking DIE_DO with
 *          b_audio_alsa_err on any failure. It then allocates an selem id,
 *          sets its index 0 and name to the descriptor's `selem_name`, and
 *          finds the element with snd_mixer_find_selem; a NULL element triggers
 *          b_audio_alsa_cleanup_one and returns -1. Based on
 *          `playback_or_capture` it reads the playback or capture volume range
 *          and has_mute flag; an invalid selector triggers DIE. On success it
 *          sets `init = 1` and returns 0. Writes only `*audio_alsa` (plus ALSA
 *          handles it owns).
 * @pre `audio_alsa` is valid; `card` is a usable ALSA card name;
 *      `playback_or_capture` is PLAYBACK or CAPTURE.
 * @param audio_alsa descriptor to initialize.
 * @param card ALSA card name to attach (typically "default").
 * @param playback_or_capture selector: B_AUDIO_ALSA_PLAYBACK or _CAPTURE.
 * @post On success (0) the descriptor is initialized (`init == 1`) with element,
 *       volume range and mute capability cached; on failure -1 (element not
 *       found) or DIE abort.
 * @par Side Effects:
 *   Allocates ALSA handle/id stored in `*audio_alsa`; prints diagnostics and
 *   may abort via DIE; may clean up on element-not-found.
 * @par Threading and Reentrancy:
 *   Not thread-safe; manages process-level ALSA state.
 */

### b_audio_alsa_init

/**
 * @anchor spec_b_audio_alsa_init
 * @brief Initialize one ALSA descriptor using its own card and direction.
 *
 * @details Thin wrapper that calls b_audio_alsa_init_internal(audio_alsa,
 *          audio_alsa->card, audio_alsa->playback_or_capture). It reads those
 *          two fields and returns the helper's result without additional
 *          state changes.
 * @pre `audio_alsa` is valid and its `card`/`playback_or_capture` fields are set.
 * @param audio_alsa descriptor to initialize.
 * @post Returns 0 on success, -1 on failure (see b_audio_alsa_init_internal).
 * @par Side Effects:
 *   Those of b_audio_alsa_init_internal.
 * @par Threading and Reentrancy:
 *   Not thread-safe; same as the internal initializer.
 */

### b_read_audio_alsa_vol

/**
 * @anchor spec_b_read_audio_alsa_vol
 * @brief Read a mixer's volume as a 0-100 percentage.
 *
 * @details Lazily initializes `audio_alsa` (via b_audio_alsa_init) if `init ==
 *          0`, returning -1 if initialization fails. It pumps events with
 *          snd_mixer_handle_events (DIE_DO on error), reads the FRONT_LEFT
 *          playback or capture volume according to `playback_or_capture`, and
 *          returns -1/DIEs on errors. If max_vol == min_vol it returns 0;
 *          otherwise it maps curr_vol into [0,100] with floating-point math and
 *          truncates to int. Caches `ret`, `curr_vol` and the range in
 *          `*audio_alsa`.
 * @pre `audio_alsa` is a valid descriptor; negative return values must be
 *      treated as errors by callers.
 * @param audio_alsa descriptor whose volume is read.
 * @post Returns a percentage in [0,100], or -1 on init failure; `curr_vol`/`ret`
 *       in the descriptor are refreshed.
 * @par Side Effects:
 *   Mutates `*audio_alsa` caches; may initialize ALSA and abort via DIE.
 * @par Threading and Reentrancy:
 *   Not thread-safe; shares ALSA mixer state.
 */

### b_read_audio_alsa_muted

/**
 * @anchor spec_b_read_audio_alsa_muted
 * @brief Read a mixer's mute state (1 = muted, 0 = unmuted, -1 = error).
 *
 * @details Lazily initializes `audio_alsa` if needed, returning -1 on failure.
 *          If the element has no mute switch (`has_mute == 0`) it returns 0.
 *          Otherwise it pumps events, reads the FRONT_LEFT playback or capture
 *          switch into `i = 1` (DIE_DO on error), and returns `!i`. Updates
 *          `ret` in the descriptor.
 * @pre `audio_alsa` is valid; negative returns are errors.
 * @param audio_alsa descriptor whose mute state is read.
 * @post Returns 1 if muted, 0 if unmuted, -1 if initialization failed.
 * @par Side Effects:
 *   Mutates `*audio_alsa.ret`; may initialize ALSA and abort via DIE.
 * @par Threading and Reentrancy:
 *   Not thread-safe; shares ALSA mixer state.
 */

### b_read_mic_vol

/**
 * @anchor spec_b_read_mic_vol
 * @brief Read the global capture (mic) volume percentage.
 *
 * @details Forwards to b_read_audio_alsa_vol(&b_audio_alsa_mic). No additional
 *          logic or state.
 * @pre none.
 * @post Returns b_read_audio_alsa_vol's result for the mic descriptor.
 * @par Side Effects:
 *   Those of b_read_audio_alsa_vol on the mic descriptor.
 * @par Threading and Reentrancy:
 *   Not thread-safe; global ALSA state.
 */

### b_read_speaker_vol

/**
 * @anchor spec_b_read_speaker_vol
 * @brief Read the global playback (speaker) volume percentage.
 *
 * @details Forwards to b_read_audio_alsa_vol(&b_audio_alsa_speaker).
 * @pre none.
 * @post Returns b_read_audio_alsa_vol's result for the speaker descriptor.
 * @par Side Effects:
 *   Those of b_read_audio_alsa_vol on the speaker descriptor.
 * @par Threading and Reentrancy:
 *   Not thread-safe; global ALSA state.
 */

### b_read_mic_muted

/**
 * @anchor spec_b_read_mic_muted
 * @brief Read the global capture (mic) mute state.
 *
 * @details Forwards to b_read_audio_alsa_muted(&b_audio_alsa_mic).
 * @pre none.
 * @post Returns b_read_audio_alsa_muted's result for the mic descriptor.
 * @par Side Effects:
 *   Those of b_read_audio_alsa_muted on the mic descriptor.
 * @par Threading and Reentrancy:
 *   Not thread-safe; global ALSA state.
 */

### b_read_speaker_muted

/**
 * @anchor spec_b_read_speaker_muted
 * @brief Read the global playback (speaker) mute state.
 *
 * @details Forwards to b_read_audio_alsa_muted(&b_audio_alsa_speaker).
 * @pre none.
 * @post Returns b_read_audio_alsa_muted's result for the speaker descriptor.
 * @par Side Effects:
 *   Those of b_read_audio_alsa_muted on the speaker descriptor.
 * @par Threading and Reentrancy:
 *   Not thread-safe; global ALSA state.
 */

---

## File: `blocks/audio.c`

### b_write_speaker_vol

/**
 * @anchor spec_b_write_speaker_vol
 * @brief Render speaker icon plus volume percentage; back off on ALSA errors.
 *
 * @details Compiled only under USE_ALSA. Reads b_read_speaker_muted(): when
 *          unmuted it appends ICON_AUDIO_SPEAKER_ON, otherwise (mute == -1) it
 *          sets `*interval = 60` and returns `dst` (empty), else appends
 *          ICON_AUDIO_SPEAKER_OFF. Appends a space, then b_read_speaker_vol();
 *          a negative volume sets `*interval = 60` and returns `dst`. On
 *          success appends the 1-3 digit volume via u_utoa_le3_p and returns
 *          the end pointer. `dst_size` and `unused` are ignored; `dst` must be
 *          at least G_STATUSBLOCKLEN bytes.
 * @pre `dst` has ample writable space; `interval` points to a writable short.
 * @param dst destination buffer.
 * @param dst_size ignored (buffer assumed large enough).
 * @param unused ignored block arg.
 * @param interval in/out countdown rewritten on error (to 60).
 * @post Returns an end pointer into `dst`; on error returns `dst` and lengthens
 *       the interval so ALSA is retried less often.
 * @par Side Effects:
 *   Writes `dst` and may write `*interval`; reads ALSA state via b_read_*.
 * @par Threading and Reentrancy:
 *   Called by the main scheduler loop; not thread-safe (global ALSA state).
 */

### b_write_mic_vol

/**
 * @anchor spec_b_write_mic_vol
 * @brief Render mic icon plus volume percentage; back off on ALSA errors.
 *
 * @details Compiled only under USE_ALSA. Reads b_read_mic_muted(): when
 *          unmuted appends ICON_AUDIO_MIC_ON. When muted it sets
 *          `*interval = 4`, returns `dst` if the mute read failed (-1) or if
 *          ICON_AUDIO_MIC_OFF is empty, otherwise appends ICON_AUDIO_MIC_OFF.
 *          Then reads b_read_mic_vol(): a negative value sets `*interval = 4`
 *          and returns `dst`. On success appends a space and the 1-3 digit
 *          volume via u_utoa_le3_p and returns the end pointer. `dst_size` and
 *          `unused` are ignored.
 * @pre `dst` has ample writable space; `interval` is writable.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param unused ignored block arg.
 * @param interval in/out countdown rewritten to 4 on error/mute paths.
 * @post Returns an end pointer into `dst`; error/mute paths may return `dst`.
 * @par Side Effects:
 *   Writes `dst` and possibly `*interval`; reads ALSA mic state.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; not thread-safe (global ALSA state).
 */

### b_write_mic_exists

/**
 * @anchor spec_b_write_mic_exists
 * @brief Emit `name` if it appears in /proc/asound/cards, else empty.
 *
 * @details Reads /proc/asound/cards into a B_PAGE_SIZE+1 stack buffer via
 *          b_proc_read_file (DIE/NULL on read failure). Computes `strlen(name)`
 *          and searches the first `read_sz` bytes with u_strstr_len; on a match
 *          it copies `name` to `dst` via u_stpcpy_len and returns that end
 *          pointer; otherwise it returns `dst` unchanged (empty output).
 *          `dst_size` and `interval` are ignored. `name` must be NUL-terminated.
 * @pre `name` is a NUL-terminated string; `dst` has room for strlen(name)+1.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param name substring to look for in /proc/asound/cards.
 * @param interval ignored.
 * @post Returns an end pointer: `dst + strlen(name)` on a match, `dst` on no
 *       match, or NULL on a fatal read error (after DIE).
 * @par Side Effects:
 *   Writes `dst`; opens/reads /proc/asound/cards; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; reads filesystem state, no global writes.
 */

---

## File: `blocks/cat.c`

### b_write_cat

/**
 * @anchor spec_b_write_cat
 * @brief Read the first line of a file into dst and return its end pointer.
 *
 * @details Returns `dst` immediately if `dst_size == 0`. Otherwise opens
 *          `filename` O_RDONLY (DIE/NULL on failure), reads up to
 *          `dst_size - 1` bytes into `dst`, closes the fd (DIE/NULL on failure),
 *          and DIEs if read failed. It then truncates at the first '\n' found
 *          via memchr, NUL-terminates at the resulting offset, and returns
 *          `dst + read_sz`. `interval` is ignored.
 * @pre `filename` is a valid path; `dst` has at least dst_size writable bytes.
 * @param dst destination buffer.
 * @param dst_size capacity of `dst` including room for the NUL.
 * @param filename path of the file to read.
 * @param interval ignored.
 * @post Returns a pointer to the NUL terminating the first line (or `dst` when
 *       dst_size == 0); `dst` holds the NUL-terminated line.
 * @par Side Effects:
 *   Opens/reads/closes a file, writes `dst`, may assert via DIE.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; no global state, not otherwise synchronized.
 */

---

## File: `blocks/cpu.c`

### b_cpu_init

/**
 * @anchor spec_b_cpu_init
 * @brief Open a procfs/sysfs file read-only for a CPU block.
 *
 * @details Static single-attempt helper: returns open(filename, O_RDONLY),
 *          i.e. a file descriptor or -1. There is no retry loop; a missing file
 *          is reported to the caller, which renders a placeholder or disables
 *          itself. Reads no globals.
 * @pre `filename` is a valid NUL-terminated path.
 * @param filename path to open.
 * @post Returns a file descriptor on success, -1 on failure.
 * @par Side Effects:
 *   Opens a file descriptor (caller must eventually close it).
 * @par Threading and Reentrancy:
 *   Pure wrapper around open; no global state.
 */

### b_read_cpu_usage

/**
 * @anchor spec_b_read_cpu_usage
 * @brief Compute CPU usage percentage from two /proc/stat snapshots.
 *
 * @details Lazily opens /proc/stat into the static fd_cpu_usage (DIE on
 *          failure), reads it via b_proc_read_filefd into a stack buffer, and
 *          parses the aggregate `cpu` line's user/nice/system/idle/iowait/irq/
 *          softirq fields with u_strtoull10. It forms total `time` and busy
 *          `cpu_time`, stores them with `last`, and returns the percentage
 *          change since the previous call. A zero total or zero time delta
 *          returns 0 (updating `last` in the delta case). Uses the file offset 0
 *          each read via pread. Reads/writes statics fd_cpu_usage and `last`.
 * @pre /proc/stat is readable; calls occur periodically.
 * @post Returns an integer usage percentage (>= 0), or 0 on the first sample /
 *       same-jiffy sample; `last` holds the latest counters.
 * @par Side Effects:
 *   Lazily opens /proc/stat and mutates static `last`; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; static state makes it non-reentrant.
 */

### b_cpu_energy_diff

/**
 * @anchor spec_b_cpu_energy_diff
 * @brief Compute a wrapped-safe delta between two RAPL energy counters.
 *
 * @details Pure arithmetic: returns `curr - prev` when `curr >= prev`, otherwise
 *          `curr + max_range_uj - prev` to account for the counter wrapping at
 *          its maximum range. It reads only its three arguments and touches no
 *          globals or buffers.
 * @pre All arguments are unsigned long long values; `max_range_uj` is the
 *      counter's maximum range.
 * @param curr current energy counter snapshot (uJ).
 * @param prev previous energy counter snapshot (uJ).
 * @param max_range_uj counter wrap point (uJ).
 * @post Returns a non-negative delta no larger than max_range_uj (barring
 *       overflow of the sum).
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### b_read_cpu_usage_power

/**
 * @anchor spec_b_read_cpu_usage_power
 * @brief Estimate package power in watts from RAPL energy counters.
 *
 * @details Lazily opens the intel-rapl energy_uj and max_energy_range_uj files
 *          into statics fd_cpu_usage_power / energy_max_range; if either is
 *          unavailable it sets fd_cpu_usage_power = -2 and returns 0 (graceful
 *          degradation, no fatal DIE). On each call it preads the current
 *          energy, reads CLOCK_MONOTONIC, computes the wrapped-safe delta via
 *          b_cpu_energy_diff, updates statics last_energy/last_clock, and
 *          returns delta / (clock_diff * 1e6) truncated to int. Returns 0 when
 *          the clock delta is non-positive (same tick).
 * @pre RAPL sysfs files may be absent (handled); prior state initialized.
 * @post Returns an estimated watt value (>= 0), or 0 when unavailable or when
 *       called twice within one tick; statics are refreshed.
 * @par Side Effects:
 *   Opens/reads RAPL files, mutates static fd/range/energy/clock state; may
 *   assert via DIE on read/clock failures.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; static state makes it non-reentrant.
 */

### b_write_cpu_usage

/**
 * @anchor spec_b_write_cpu_usage
 * @brief Render the CPU usage percentage into dst.
 *
 * @details Calls b_read_cpu_usage(); a return of -1 (or any <= -1) triggers DIE
 *          (returns NULL). Otherwise writes the 1-3 digit value via
 *          u_utoa_le3_p and returns the end pointer. `dst_size`, `unused` and
 *          `interval` are ignored; `dst` must be at least G_STATUSBLOCKLEN bytes.
 * @pre `dst` has ample writable space.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param unused ignored block arg.
 * @param interval ignored.
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   Writes `dst`; reads CPU stat state; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; uses static state via b_read_cpu_usage.
 */

### b_write_cpu_usage_power

/**
 * @anchor spec_b_write_cpu_usage_power
 * @brief Render estimated CPU package power in watts into dst.
 *
 * @details Calls b_read_cpu_usage_power(). For values < 1000 it uses the
 *          3-digit fast path u_utoa_le3_p; otherwise it uses the unbounded
 *          u_utoa_p (Watts can exceed 999 on HEDT). Returns the end pointer.
 *          `dst_size`, `unused` and `interval` are ignored.
 * @pre `dst` has ample writable space.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param unused ignored block arg.
 * @param interval ignored.
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   Writes `dst`; reads RAPL state via b_read_cpu_usage_power.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; uses static state.
 */

### b_write_cpu_temp

/**
 * @anchor spec_b_write_cpu_temp
 * @brief Render CPU temperature from a sysfs millidegree file.
 *
 * @details Lazily opens `temp_file` into the static fd_cpu_temp. If the open
 *          fails it writes the "?" placeholder via u_stpcpy_len and returns
 *          that end pointer, retrying the open on a later tick. On success it
 *          delegates to b_write_tempfd(dst, dst_size, fd_cpu_temp, interval).
 *          `temp_file` is ignored after the fd is cached.
 * @pre `temp_file` is a valid path (or NULL only if fd already cached); `dst`
 *      has ample writable space.
 * @param dst destination buffer.
 * @param dst_size capacity forwarded to b_write_tempfd (ignored there).
 * @param temp_file sysfs temperature path used for the lazy open.
 * @param interval forwarded to b_write_tempfd.
 * @post Returns an end pointer into `dst`, or a "?" placeholder on open failure.
 * @par Side Effects:
 *   Lazily opens a file descriptor in static fd_cpu_temp and writes `dst`.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; static fd makes it non-reentrant.
 */

---

## File: `blocks/disk.c`

### b_fd_init

/**
 * @anchor spec_b_fd_init
 * @brief Lazily open a file into an fd slot and return the fd.
 *
 * @details If `*fdp == -1` it assigns `*fdp = open(file, O_RDONLY)`; then it
 *          returns `*fdp`. It reads/writes only the pointed-to int and opens a
 *          descriptor at most once.
 * @pre `fdp` points to a writable int (initially -1); `file` is a valid path.
 * @param file path to open on first call.
 * @param fdp pointer to the cached descriptor slot.
 * @post Returns the cached/new descriptor (or -1 on open failure); `*fdp`
 *       reflects it.
 * @par Side Effects:
 *   May open a file descriptor and mutate `*fdp`.
 * @par Threading and Reentrancy:
 *   Not synchronized; used with module-global fd slots.
 */

### b_mountpoint_getfd

/**
 * @anchor spec_b_mountpoint_getfd
 * @brief Return a cached directory fd for "/" or "/home", else 0.
 *
 * @details Compares `mountpoint` with "/" and "/home"; for those it returns
 *          b_fd_init(mountpoint, &b_mountpoint_root_fd) or
 *          b_fd_init(mountpoint, &b_mountpoint_home_fd) respectively. For any
 *          other mountpoint it returns 0 (a sentinel meaning "no cached fd").
 *          Reads/writes the two global fd slots.
 * @pre `mountpoint` is a NUL-terminated string.
 * @param mountpoint filesystem mountpoint being queried.
 * @post Returns an open fd, -1 on open failure, or 0 for unrecognized mounts.
 * @par Side Effects:
 *   May open and cache a descriptor in the global fd slots.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global state.
 */

### b_read_statvfs

/**
 * @anchor spec_b_read_statvfs
 * @brief Refresh and cache filesystem statistics when time or mountpoint changes.
 *
 * @details Uses the global g_time and b_statvfs_time plus b_mountpoint pointer
 *          identity to decide whether cached b_statvfs is stale. When stale (or
 *          the mountpoint pointer differs) it records the new mountpoint/time,
 *          calls b_mountpoint_getfd(): on fd 0 it calls statvfs(mountpoint, sfs),
 *          on fd > 0 it calls fstatvfs(fd, sfs), on fd < 0 it DIEs. A statvfs
 *          failure also DIEs. On a cache hit it writes nothing. Note the
 *          cache key compares pointer identity, not string contents.
 * @pre `sfs` points to a writable struct statvfs; g_time is maintained by the
 *      scheduler.
 * @param mountpoint mountpoint string whose pointer identity keys the cache.
 * @param sfs output struct statvfs to fill (may remain untouched on a hit).
 * @post Returns 0 on success (fresh cache or cache hit), -1 via DIE on errors.
 * @par Side Effects:
 *   Writes globals b_mountpoint, b_statvfs_time and possibly b_statvfs; may
 *   open fds and assert via DIE.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; relies on global cache, not thread-safe.
 */

### b_read_disk_usage_percent

/**
 * @anchor spec_b_read_disk_usage_percent
 * @brief Compute used-space percentage for a mountpoint.
 *
 * @details Calls b_read_statvfs(mountpoint, &b_statvfs) (DIE/return -1 on
 *          failure). If f_blocks == 0 it returns 0. Otherwise it computes
 *          `100 - (f_bfree / f_blocks) * 100` as an unsigned int percentage and
 *          returns it. Reads the global b_statvfs cache via b_read_statvfs.
 * @pre `mountpoint` is a valid mountpoint; b_statvfs cache may be refreshed.
 * @param mountpoint mountpoint string to query.
 * @post Returns a percentage in [0,100], or 0 for an empty filesystem, or
 *       (unsigned int)-1 on fatal error.
 * @par Side Effects:
 *   May refresh global statvfs cache/fds via b_read_statvfs.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; uses global cache.
 */

### b_write_disk_usage_free

/**
 * @anchor spec_b_write_disk_usage_free
 * @brief Render humanized free space (f_bsize * f_bavail) into dst.
 *
 * @details Calls b_read_statvfs(mountpoint, &b_statvfs) (DIE/NULL on failure),
 *          then returns u_write_humanized(dst, b_statvfs.f_bsize *
 *          b_statvfs.f_bavail). `dst_size` and `interval` are ignored; `dst`
 *          must be at least G_STATUSBLOCKLEN bytes.
 * @pre `dst` has ample writable space; mountpoint is valid.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param mountpoint mountpoint string to query.
 * @param interval ignored.
 * @post Returns an end pointer into `dst` holding "<n><unit>" or plain "<n>".
 * @par Side Effects:
 *   May refresh statvfs cache; writes `dst`; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; uses global cache.
 */

### b_write_disk_usage_percent

/**
 * @anchor spec_b_write_disk_usage_percent
 * @brief Render disk used-space percentage into dst.
 *
 * @details Calls b_read_disk_usage_percent(mountpoint); a result of
 *          (unsigned int)-1 triggers DIE (returns NULL). Otherwise writes the
 *          value with u_ulltoa_p and returns the end pointer. `dst_size` and
 *          `interval` are ignored.
 * @pre `dst` has ample writable space; mountpoint is valid.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param mountpoint mountpoint string to query.
 * @param interval ignored.
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   May refresh statvfs cache; writes `dst`; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; uses global cache.
 */

---

## File: `blocks/gpu-nvidia.c`

### b_gpu_cleanup

/**
 * @anchor spec_b_gpu_cleanup
 * @brief Shut down NVML (if initialized) and free the per-device buffer.
 *
 * @details If `b_gpu.init` is nonzero it calls nvmlShutdown(). It then calls
 *          free(b_gpu.buf) (safe when NULL) and sets b_gpu.buf = NULL. It does
 *          not reset b_gpu.init or deviceCount. Reads/writes only the global
 *          b_gpu struct.
 * @pre none (safe to call on a never-initialized b_gpu).
 * @post The NVML connection is shut down (if it was up) and b_gpu.buf is NULL.
 * @par Side Effects:
 *   Releases NVML and heap resources held by global b_gpu.
 * @par Threading and Reentrancy:
 *   Called on init/error paths; not synchronized.
 */

### b_gpu_err

/**
 * @anchor spec_b_gpu_err
 * @brief Print the last NVML error and clean up GPU resources.
 *
 * @details Prints an stderr line using nvmlErrorString(b_gpu.ret), then calls
 *          b_gpu_cleanup(). It is the callback passed to DIE_DO after a failed
 *          NVML call. Reads b_gpu.ret and triggers cleanup side effects.
 * @pre b_gpu.ret holds the NVML error to report.
 * @post A diagnostic line is printed and global b_gpu is cleaned up.
 * @par Side Effects:
 *   Writes to stderr and releases NVML/heap resources.
 * @par Threading and Reentrancy:
 *   Error path only; not synchronized.
 */

### b_gpu_nvmlDeviceGetTemperature

/**
 * @anchor spec_b_gpu_nvmlDeviceGetTemperature
 * @brief Read a device temperature via the versioned NVML API when available.
 *
 * @details Compiled under USE_CUDA. When USE_NVML_DEVICEGETTEMPERATUREV is
 *          enabled it fills an nvmlTemperature_v1 struct (`sensorType`,
 *          version), calls nvmlDeviceGetTemperatureV(dev, &tmp), assigns
 *          `*temp = tmp.temperature`, and returns the NVML status. Otherwise it
 *          directly returns nvmlDeviceGetTemperature(dev, sensorType, temp).
 *          Writes `*temp` (in both paths) and no globals; the caller stores the
 *          status in b_gpu.ret.
 * @pre `dev` is a valid device handle; `temp` points to a writable unsigned int.
 * @param dev NVML device handle.
 * @param sensorType which temperature sensor to read.
 * @param temp output for the temperature value (degrees C).
 * @post Returns the NVML return code and writes `*temp`.
 * @par Side Effects:
 *   Writes `*temp` only.
 * @par Threading and Reentrancy:
 *   Stateless wrapper; safe subject to NVML's own thread rules.
 */

### b_gpu_init

/**
 * @anchor spec_b_gpu_init
 * @brief Initialize NVML, enumerate devices, and cache their handles.
 *
 * @details Calls nvmlInit and nvmlDeviceGetCount (DIE_DO/b_gpu_err on failure),
 *          calloc's b_gpu.deviceCount b_gpu_mon_ty entries into b_gpu.buf
 *          (DIE_DO on allocation failure), and fetches a handle for each device
 *          with nvmlDeviceGetHandleByIndex (DIE_DO on failure). Finally sets
 *          b_gpu.init = 1. Reads/writes only the global b_gpu.
 * @pre NVML is installed and at least one GPU may be present.
 * @post On success, b_gpu.init == 1, b_gpu.buf holds device handles, and
 *       b_gpu.deviceCount is set; on failure DIE aborts after cleanup.
 * @par Side Effects:
 *   Initializes NVML, allocates b_gpu.buf, mutates global b_gpu; may print and
 *   abort via DIE.
 * @par Threading and Reentrancy:
 *   Called once (lazily) by the scheduler; not synchronized.
 */

### b_gpu_read_temp

/**
 * @anchor spec_b_gpu_read_temp
 * @brief Read one device's GPU temperature through NVML, caching the result.
 *
 * @details Calls b_gpu_nvmlDeviceGetTemperature(dev, NVML_TEMPERATURE_GPU,
 *          temp), stores the status in b_gpu.ret (DIE_DO/b_gpu_err on failure),
 *          and returns `*temp`. Writes `*temp` and global b_gpu.ret.
 * @pre `dev` is a valid handle; `temp` is writable; b_gpu is initialized.
 * @param dev NVML device handle.
 * @param temp output for the temperature in degrees C.
 * @post Returns the temperature value; `*temp` and b_gpu.ret are updated.
 * @par Side Effects:
 *   Writes `*temp` and b_gpu.ret; may abort via DIE on NVML error.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global b_gpu.ret.
 */

### b_gpu_read_usage

/**
 * @anchor spec_b_gpu_read_usage
 * @brief Read one device's GPU utilization percentage via NVML.
 *
 * @details Calls nvmlDeviceGetUtilizationRates(dev, utilization), stores the
 *          status in b_gpu.ret (DIE_DO on failure), and returns
 *          `utilization->gpu`. Writes `*utilization` and global b_gpu.ret.
 * @pre `dev` valid; `utilization` writable; b_gpu initialized.
 * @param dev NVML device handle.
 * @param utilization output nvmlUtilization_t structure.
 * @post Returns the GPU utilization percentage; `*utilization`/b_gpu.ret updated.
 * @par Side Effects:
 *   Writes `*utilization` and b_gpu.ret; may abort via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global b_gpu.ret.
 */

### b_gpu_read_usage_vram

/**
 * @anchor spec_b_gpu_read_usage_vram
 * @brief Compute VRAM usage percentage for one device via NVML.
 *
 * @details Calls nvmlDeviceGetMemoryInfo(dev, memory), stores the status in
 *          b_gpu.ret (DIE_DO on failure), and returns
 *          `100 - (memory->free / memory->total) * 100` as an unsigned int.
 *          Writes `*memory` and global b_gpu.ret.
 * @pre `dev` valid; `memory` writable; memory->total > 0; b_gpu initialized.
 * @param dev NVML device handle.
 * @param memory output nvmlMemory_t structure.
 * @post Returns a VRAM usage percentage; `*memory`/b_gpu.ret updated.
 * @par Side Effects:
 *   Writes `*memory` and b_gpu.ret; may abort via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global b_gpu.ret.
 */

### b_gpu_read_usage_power

/**
 * @anchor spec_b_gpu_read_usage_power
 * @brief Read one device's instantaneous power in watts via NVML.
 *
 * @details Calls nvmlDeviceGetPowerUsage(dev, power) (the field-values path is
 *          compiled out with `#if 0`), divides the milliwatt value by 1000,
 *          stores the result back into `*power`, stores the status in
 *          b_gpu.ret (DIE_DO on failure), and returns `*power`. Writes
 *          `*power` and global b_gpu.ret.
 * @pre `dev` valid; `power` writable; b_gpu initialized.
 * @param dev NVML device handle.
 * @param power in/out milliwatt value replaced by watts.
 * @post Returns the power in watts; `*power`/b_gpu.ret updated.
 * @par Side Effects:
 *   Writes `*power` and b_gpu.ret; may abort via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global b_gpu.ret.
 */

### b_write_gpus

/**
 * @anchor spec_b_write_gpus
 * @brief Aggregate a chosen metric across all GPUs and render it into dst.
 *
 * @details Lazily calls b_gpu_init() if b_gpu.init == 0. For each device it
 *          accumulates the metric selected by `mon_type` using
 *          b_gpu_read_temp / _usage / _usage_vram / _usage_power, caching values
 *          in the corresponding b_gpu.buf[i] fields. When more than one device
 *          exists and `max_digits == 3`, it averages by dividing by
 *          deviceCount. It writes the result via u_utoa_le3_p when
 *          `max_digits == 3`, otherwise via u_utoa_p, and returns the end
 *          pointer. `dst_size`, `unused` and `interval` are ignored.
 * @pre `dst` has ample writable space; b_gpu may be uninitialized (initialized
 *      on first call); at least one device expected.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param unused ignored block arg.
 * @param interval ignored.
 * @param mon_type which metric to aggregate (B_GPU_MON_* enum).
 * @param max_digits 3 selects the 3-digit writer and averaging; other values
 *                   select the unbounded writer.
 * @post Returns an end pointer into `dst` holding the aggregate value.
 * @par Side Effects:
 *   Lazily initializes NVML, mutates b_gpu.buf caches and b_gpu.ret via the
 *   readers, and writes `dst`; may abort via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global b_gpu state.
 */

### b_write_gpu_temp

/**
 * @anchor spec_b_write_gpu_temp
 * @brief Render GPU temperature from nvspeed file (or NVML fallback).
 *
 * @details With USE_NVSPEED it lazily opens `temp_file` into the global
 *          b_gpu_temp_fd; on open failure it writes the "?" placeholder and
 *          returns that end pointer (retrying the open next tick). On success
 *          it delegates to b_write_tempfd(dst, dst_size, b_gpu_temp_fd,
 *          interval). Without USE_NVSPEED it calls
 *          b_write_gpus(..., B_GPU_MON_TEMP, 3).
 * @pre `temp_file` is a valid path when USE_NVSPEED; `dst` has ample space.
 * @param dst destination buffer.
 * @param dst_size forwarded to b_write_tempfd / b_write_gpus.
 * @param temp_file temperature file path (used when USE_NVSPEED).
 * @param interval forwarded to the delegate.
 * @post Returns an end pointer into `dst`, or "?" on open failure.
 * @par Side Effects:
 *   Lazily opens global b_gpu_temp_fd; writes `dst`; may initialize NVML.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; static/global state.
 */

### b_write_gpu_usage

/**
 * @anchor spec_b_write_gpu_usage
 * @brief Render aggregate GPU utilization percentage.
 *
 * @details Delegates to b_write_gpus(dst, dst_size, unused, interval,
 *          B_GPU_MON_USAGE, 3). No additional logic.
 * @pre `dst` has ample writable space.
 * @param dst destination buffer.
 * @param dst_size forwarded.
 * @param unused ignored block arg.
 * @param interval forwarded/ignored.
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   Those of b_write_gpus for the usage metric.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global b_gpu state.
 */

### b_write_gpu_usage_vram

/**
 * @anchor spec_b_write_gpu_usage_vram
 * @brief Render aggregate VRAM usage percentage.
 *
 * @details Delegates to b_write_gpus(dst, dst_size, unused, interval,
 *          B_GPU_MON_VRAM, 3). No additional logic.
 * @pre `dst` has ample writable space.
 * @param dst destination buffer.
 * @param dst_size forwarded.
 * @param unused ignored block arg.
 * @param interval forwarded/ignored.
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   Those of b_write_gpus for the VRAM metric.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global b_gpu state.
 */

### b_write_gpu_usage_power

/**
 * @anchor spec_b_write_gpu_usage_power
 * @brief Render aggregate GPU power in watts using the unbounded writer.
 *
 * @details Delegates to b_write_gpus(dst, dst_size, unused, interval,
 *          B_GPU_MON_POWER_USAGE, (unsigned int)-1). The non-3 `max_digits`
 *          selects u_utoa_p (no averaging, unbounded digits) since power may
 *          exceed three digits.
 * @pre `dst` has ample writable space.
 * @param dst destination buffer.
 * @param dst_size forwarded.
 * @param unused ignored block arg.
 * @param interval forwarded/ignored.
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   Those of b_write_gpus for the power metric.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global b_gpu state.
 */

---

## File: `blocks/obs.c`

### b_write_obs

/**
 * @anchor spec_b_write_obs
 * @brief Render an OBS on/off icon by locating/caching its process PID.
 *
 * @details When `*pid_cache == 0` it scans /proc via b_proc_exist for
 *          `proc_name`; a return of (unsigned int)-1 makes it return NULL
 *          (note: the source line has a stray `)` — see notes), and 0 means the
 *          process is absent: it then sets `*interval` to `proc_interval` only
 *          when this is the recording cache and the OBS-open pid is set,
 *          otherwise to (unsigned short)-1 (stop checking), copies
 *          `proc_icon_off` into `dst`, and returns. When a cached pid exists it
 *          builds /proc/<pid>/(comm|status) via b_proc_pid_path and verifies it
 *          with b_proc_exist_at; a missing process clears the cache, sets
 *          `*interval = -1`, and returns `proc_icon_off`, while an error (-1)
 *          DIEs. If still present (or newly found) it copies `proc_icon_on`,
 *          sets `*interval = proc_interval`, and returns the end pointer.
 *          `unused`/`dst_size` are ignored.
 * @pre `proc_name`/icons are valid strings; `pid_cache` points to one of the
 *      global pid caches; b_proc_* helpers are available.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param unused ignored block arg.
 * @param interval in/out countdown rewritten to proc_interval or -1.
 * @param proc_name process name to search for.
 * @param proc_name_len length of `proc_name`.
 * @param pid_cache pointer to the cached pid for this process.
 * @param proc_interval interval to use while the process is being watched.
 * @param proc_icon_on icon string when the process exists.
 * @param proc_icon_off icon string when the process does not exist.
 * @post Returns an end pointer into `dst` (or NULL on a b_proc_exist error),
 *       with `*pid_cache` and `*interval` updated.
 * @par Side Effects:
 *   Writes `dst`, `*pid_cache`, `*interval`; reads /proc; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; relies on global pid caches and their ordering.
 */

### b_write_obs_on

/**
 * @anchor spec_b_write_obs_on
 * @brief Render the OBS-running icon using the b_obs_open_pid cache.
 *
 * @details Delegates to b_write_obs with proc name "obs" (len via S_LITERAL),
 *          cache &b_obs_open_pid, interval INTERVAL_OBS_ON, and icons
 *          ICON_OBS_ON / ICON_OBS_OFF. Passes `unused`/`dst_size`/`interval`
 *          through unchanged.
 * @pre `dst` has ample writable space; OBS order constraint (this block before
 *      b_write_obs_recording) is respected in g_blocks[].
 * @param dst destination buffer.
 * @param dst_size forwarded.
 * @param unused ignored block arg.
 * @param interval forwarded (may be rewritten by b_write_obs).
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   Those of b_write_obs using the OBS-open pid cache.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global pid cache.
 */

### b_write_obs_recording

/**
 * @anchor spec_b_write_obs_recording
 * @brief Render the OBS-recording icon using the b_obs_recording_pid cache.
 *
 * @details Delegates to b_write_obs with proc name "obs-ffmpeg-mux", cache
 *          &b_obs_recording_pid, interval INTERVAL_OBS_RECORDING, and icons
 *          ICON_OBS_RECORDING_ON / ICON_OBS_RECORDING_OFF. Passes the common
 *          arguments through unchanged.
 * @pre `dst` has ample writable space; this block follows b_write_obs_on so
 *      b_obs_open_pid is available for the stop-checking decision.
 * @param dst destination buffer.
 * @param dst_size forwarded.
 * @param unused ignored block arg.
 * @param interval forwarded (may be rewritten by b_write_obs).
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   Those of b_write_obs using the OBS-recording pid cache.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; global pid caches.
 */

---

## File: `blocks/procfs.c`

### value_get

/**
 * @anchor spec_value_get
 * @brief Locate a `key<delimiter>` token inside a procfs buffer (static helper).
 *
 * @details Scans `procfs_buf[0..procfs_buf_len)` looking for a position where
 *          the next `key_len` bytes equal `key` and the following byte equals
 *          `delimiter`. It advances by searching for the first byte of `key`
 *          with memchr and jumping by key_len. Returns a pointer into the
 *          buffer at the key start, or NULL if not found. Reads only inputs;
 *          writes nothing.
 * @pre `procfs_buf` has at least procfs_buf_len readable bytes; `key` has
 *      key_len readable bytes.
 * @param procfs_buf buffer to search.
 * @param procfs_buf_len length of the buffer.
 * @param key key bytes to find.
 * @param key_len length of `key`.
 * @param delimiter byte that must follow the key.
 * @post Returns a pointer to the matched key inside `procfs_buf`, or NULL.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with respect to inputs.
 */

### b_proc_value_get

/**
 * @anchor spec_b_proc_value_get
 * @brief Return a pointer to the value following a procfs key.
 *
 * @details Calls value_get to find `key<delimiter>`; returns NULL if not found.
 *          Otherwise it advances past the key and skips spaces (`*value != ' '`)
 *          within the remaining buffer length, then returns a pointer to the
 *          first non-space value byte. Both `procfs_buf` and `key` are only
 *          read; the returned pointer aliases `procfs_buf`.
 * @pre `procfs_buf` has procfs_buf_len readable bytes; `key` has key_len bytes.
 * @param procfs_buf buffer to search.
 * @param procfs_buf_len length of the buffer.
 * @param key key to find.
 * @param key_len length of the key.
 * @param delimiter byte that must follow the key.
 * @post Returns a pointer into `procfs_buf` at the value, or NULL if not found.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure/reentrant.
 */

### b_proc_value_getull

/**
 * @anchor spec_b_proc_value_getull
 * @brief Parse the unsigned-integer value following a procfs key.
 *
 * @details Calls b_proc_value_get; returns (unsigned long long)-1 if the key is
 *          absent. Otherwise it computes the remaining length, skips leading
 *          bytes equal to `space` (typically ' '), and parses digits with
 *          u_atoull10, returning the value. Reads only its inputs.
 * @pre Input buffers valid; a missing key is reported by the -1 sentinel.
 * @param procfs_buf buffer to search.
 * @param procfs_buf_len length of the buffer.
 * @param key key to find.
 * @param key_len length of the key.
 * @param delimiter byte that must follow the key.
 * @param space byte character to skip before the number (e.g. ' ').
 * @post Returns the parsed unsigned long long, or (unsigned long long)-1 if the
 *       key was not found.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure/reentrant.
 */

### b_proc_read_filefd

/**
 * @anchor spec_b_proc_read_filefd
 * @brief pread a file descriptor into dst from offset 0 and NUL-terminate.
 *
 * @details Returns (unsigned int)-1 immediately if `dst_size == 0`. Otherwise
 *          it preads up to `dst_size - 1` bytes from offset 0 of `fd`, returns
 *          -1 on error, otherwise writes `dst[read_sz] = '\0'` and returns
 *          read_sz. The fd's own file offset is not changed (pread).
 * @pre `fd` is a readable descriptor; `dst` has dst_size writable bytes.
 * @param dst destination buffer.
 * @param dst_size capacity of `dst`.
 * @param fd descriptor to read from.
 * @post Returns the byte count read, or (unsigned int)-1 on error/zero size;
 *       `dst` is NUL-terminated on success.
 * @par Side Effects:
 *   Writes `dst`; does not change `fd`'s offset.
 * @par Threading and Reentrancy:
 *   Reentrant with a private buffer; pread is offset-safe.
 */

### b_proc_read_file

/**
 * @anchor spec_b_proc_read_file
 * @brief Open a file, read it into dst, close, and NUL-terminate.
 *
 * @details Returns (unsigned int)-1 if `dst_size == 0` or open fails. On open
 *          it reads up to `dst_size - 1` bytes, closes the fd (returning -1 if
 *          close fails or read fails), writes `dst[read_sz] = '\0'`, and returns
 *          read_sz.
 * @pre `filename` is a valid path; `dst` has dst_size writable bytes.
 * @param dst destination buffer.
 * @param dst_size capacity of `dst`.
 * @param filename path to read.
 * @post Returns the byte count read, or (unsigned int)-1 on any failure;
 *       `dst` is NUL-terminated on success.
 * @par Side Effects:
 *   Opens/reads/closes a file and writes `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant with a private buffer.
 */

### b_proc_pid_path

/**
 * @anchor spec_b_proc_pid_path
 * @brief Build "/proc/<pid><suffix>" into dst, NUL-terminated.
 *
 * @details Uses u_stpcpy_len to copy "/proc/", u_utoa_p for the decimal pid,
 *          and u_stpcpy_len for the suffix. The documented contract is that
 *          `dst` must hold S_LEN("/proc/") + up to 10 digits + suffix_len + 1
 *          bytes. Writes only `dst`.
 * @pre `dst` has sufficient writable capacity; `suffix` has suffix_len bytes.
 * @param dst destination buffer.
 * @param pid process id to insert.
 * @param suffix path suffix (e.g. "/comm" or "/status").
 * @param suffix_len length of the suffix.
 * @post `dst` holds the NUL-terminated composed path.
 * @par Side Effects:
 *   Writes only `dst`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private buffer.
 */

### b_proc_name_match

/**
 * @anchor spec_b_proc_name_match
 * @brief Check whether a procfs comm/status buffer matches a process name.
 *
 * @details With HAVE_PROCFS_PID_COMM it compares `proc_buf_sz - 1` to
 *          proc_name_len and requires the first proc_name_len bytes to equal
 *          `proc_name` followed by '\n'. Otherwise it searches for "Name:\t"
 *          in the buffer with u_strstr_len and requires the following name plus
 *          '\n'. Returns 1 on a match, 0 otherwise. Reads only inputs.
 * @pre `proc_buf` has proc_buf_sz readable bytes; `proc_name` has proc_name_len
 *      bytes.
 * @param proc_buf contents of /proc/<pid>/(comm|status).
 * @param proc_buf_sz number of bytes in `proc_buf`.
 * @param proc_name process name to match.
 * @param proc_name_len length of `proc_name`.
 * @post Returns 1 if the process name matches, 0 otherwise.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure/reentrant.
 */

### b_proc_exist_at

/**
 * @anchor spec_b_proc_exist_at
 * @brief Test whether a specific /proc/<pid> entry has the given process name.
 *
 * @details Opens `pid_status_path` (setting errno = 0 first). An open failure
 *          with errno != ENOMEM returns 0 (not found); with ENOMEM returns -1.
 *          It reads up to B_PAGE_SIZE bytes, treats a read failure (process may
 *          have vanished) as 0, NUL-terminates, and returns the result of
 *          b_proc_name_match(buf, read_sz, proc_name, proc_name_len). Uses a
 *          stack buffer of B_PAGE_SIZE+1 bytes.
 * @pre `pid_status_path` and `proc_name` are valid strings.
 * @param proc_name process name expected at that pid.
 * @param proc_name_len length of `proc_name`.
 * @param pid_status_path path to /proc/<pid>/(comm|status).
 * @post Returns 1 on a name match, 0 on not-found/vanished, -1 on ENOMEM.
 * @par Side Effects:
 *   Opens/reads/closes a procfs file; no globals.
 * @par Threading and Reentrancy:
 *   Reentrant with a stack buffer; no shared state.
 */

### b_proc_iter_next

/**
 * @anchor spec_b_proc_iter_next
 * @brief Advance a b_proc_iter to the next key/value line.
 *
 * @details Walks `iter->pos` until `iter->end`, extracting one line at a time
 *          (splitting on '\n', or treating the final unterminated line as the
 *          last). Lines without the `delimiter` byte are skipped. It trims
 *          leading/trailing spaces from key and value, writes the four output
 *          pointers/lengths, advances iter->pos past the line, and returns 1.
 *          When no further pairs exist it returns 0. All key/value pointers
 *          alias the original buffer; nothing is copied or modified.
 * @pre `iter` was initialized by b_proc_iter_init; all four output pointers are
 *      writable.
 * @param iter iterator whose pos/end are advanced.
 * @param key output pointer to the trimmed key.
 * @param key_len output length of the key.
 * @param val output pointer to the trimmed value.
 * @param val_len output length of the value.
 * @param delimiter byte separating key from value (e.g. ':').
 * @post Returns 1 with outputs set for the next pair, or 0 at end of input;
 *       `iter->pos` advances past the consumed line.
 * @par Side Effects:
 *   Mutates `*iter` and the four outputs only.
 * @par Threading and Reentrancy:
 *   Reentrant with a private iterator and buffer.
 */

### b_proc_exist

/**
 * @anchor spec_b_proc_exist
 * @brief Search /proc for a process by name and return its pid.
 *
 * @details Opens /proc/ (returns (unsigned int)-1 on failure), iterates
 *          readdir entries, skips those starting with '.' or a non-digit, and
 *          parses the pid with u_atou10. For each it builds
 *          /proc/<pid>/(comm|status) with b_proc_pid_path and calls
 *          b_proc_exist_at; a -1 aborts the scan with closedir and returns -1,
 *          a match returns the pid immediately. After the loop it returns -1 on
 *          errno == EBADF or closedir failure, otherwise 0 (not found). Uses a
 *          stack path buffer sized for /proc/, 10 pid digits, the suffix and NUL.
 * @pre `proc_name`/`proc_name_len` describe the process to find.
 * @param proc_name process name to search for.
 * @param proc_name_len length of `proc_name`.
 * @post Returns the matching pid, 0 if not found, or (unsigned int)-1 on error.
 * @par Side Effects:
 *   Opens/reads/closes /proc and per-pid files; no global state.
 * @par Threading and Reentrancy:
 *   Reentrant with stack locals; no shared state.
 */

---

## File: `blocks/ram.c`

### b_ram_init

/**
 * @anchor spec_b_ram_init
 * @brief Open /proc/meminfo-style file read-only for RAM blocks.
 *
 * @details Static helper that calls open(filename, O_RDONLY) and returns the
 *          descriptor, or -1 on failure. No retry, no globals touched.
 * @pre `filename` is a valid path.
 * @param filename path to open.
 * @post Returns an open descriptor or -1.
 * @par Side Effects:
 *   Opens a file descriptor (caller must close).
 * @par Threading and Reentrancy:
 *   Pure wrapper around open.
 */

### b_meminfo_read

/**
 * @anchor spec_b_meminfo_read
 * @brief Refresh the cached /proc/meminfo buffer once per g_time tick.
 *
 * @details When `g_time != b_meminfo_time`, it records the new time, lazily
 *          opens /proc/meminfo into static fd_ram (DIE on failure), reads it via
 *          b_proc_read_filefd into `meminfo`, and stores the size in static
 *          b_meminfo_sz (DIE on read failure). On a same-tick call it does
 *          nothing. Reads global g_time and mutates statics b_meminfo_time,
 *          fd_ram, b_meminfo_sz.
 * @pre `meminfo` has meminfo_sz writable bytes; g_time is maintained by the
 *      scheduler.
 * @param meminfo destination buffer for /proc/meminfo contents.
 * @param meminfo_sz capacity of `meminfo`.
 * @post Returns 0 on success (fresh or cached), -1 via DIE on errors; on a
 *       refresh `meminfo`/b_meminfo_sz hold the new contents/size.
 * @par Side Effects:
 *   Lazily opens fd_ram and mutates static cache state; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; static cache, not reentrant.
 */

### b_read_ram_usage_percent

/**
 * @anchor spec_b_read_ram_usage_percent
 * @brief Compute RAM used percentage from MemTotal/MemAvailable.
 *
 * @details Calls b_meminfo_read(b_meminfo, sizeof) (DIE on failure), then uses
 *          b_proc_iter_init/b_proc_iter_next with delimiter ':' to find
 *          "MemTotal" and "MemAvailable" keys, parsing each value with
 *          u_atoull10. Missing keys trigger DIE. Returns
 *          `100 - (avail/total)*100` truncated to int. Reads/writes the static
 *          meminfo cache via b_meminfo_read.
 * @pre /proc/meminfo contains MemTotal and MemAvailable lines.
 * @post Returns a used-RAM percentage, or -1 via DIE on missing data.
 * @par Side Effects:
 *   May refresh the static meminfo cache via b_meminfo_read; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; static cache.
 */

### b_read_ram_usage_available

/**
 * @anchor spec_b_read_ram_usage_available
 * @brief Return available RAM in bytes from MemAvailable.
 *
 * @details Calls b_meminfo_read (DIE/-1 on failure), then
 *          b_proc_value_getull(b_meminfo, sizeof, "MemAvailable", ':', ' ')
 *          (DIE/-1 if the key is absent). Multiplies the KiB value by U_KIB and
 *          returns the byte count.
 * @pre /proc/meminfo contains a MemAvailable line.
 * @post Returns available bytes, or (unsigned long long)-1 via DIE on error.
 * @par Side Effects:
 *   May refresh the static meminfo cache; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; static cache.
 */

### b_write_ram_usage_percent

/**
 * @anchor spec_b_write_ram_usage_percent
 * @brief Render RAM used percentage into dst.
 *
 * @details Calls b_read_ram_usage_percent(); a -1 triggers DIE (returns NULL).
 *          Otherwise writes the 1-3 digit value via u_utoa_le3_p and returns
 *          the end pointer. `dst_size`, `unused` and `interval` are ignored;
 *          `dst` must be at least G_STATUSBLOCKLEN bytes.
 * @pre `dst` has ample writable space.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param unused ignored block arg.
 * @param interval ignored.
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   Writes `dst`; may refresh meminfo cache and assert via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; static cache.
 */

### b_write_ram_usage_available

/**
 * @anchor spec_b_write_ram_usage_available
 * @brief Render humanized available RAM into dst.
 *
 * @details Calls b_read_ram_usage_available(); a (unsigned long long)-1
 *          triggers DIE (returns NULL). Otherwise returns
 *          u_write_humanized(dst, usage). `dst_size`, `unused` and `interval`
 *          are ignored.
 * @pre `dst` has ample writable space.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param unused ignored block arg.
 * @param interval ignored.
 * @post Returns an end pointer into `dst` holding "<n><unit>".
 * @par Side Effects:
 *   Writes `dst`; may refresh meminfo cache and assert via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; static cache.
 */

---

## File: `blocks/shell.c`

### b_write_shell

/**
 * @anchor spec_b_write_shell
 * @brief Execute a shell command and render its first output line.
 *
 * @details Compiled only when HAVE_POPEN/HAVE_PCLOSE/HAVE_FILENO are defined.
 *          Calls popen(cmd, "r") (DIE/NULL on failure), obtains the fd via
 *          io_fileno(fp) (closes via pclose and DIEs if -1), reads up to
 *          `dst_size - 1` bytes, pcloses (DIE on failure), and DIEs on a failed
 *          read. It trims output at the first '\n' via memchr, NUL-terminates
 *          there (or at the end of the read data), and returns a pointer to that
 *          NUL. `interval` is ignored; if `dst_size == 0` the `dst_size - 1`
 *          read count underflows (caller must pass a nonzero size).
 * @pre `cmd` is a valid shell command string; `dst_size > 0`; `dst` has
 *      dst_size writable bytes.
 * @param dst destination buffer.
 * @param dst_size capacity of `dst`.
 * @param cmd shell command passed to popen.
 * @param interval ignored.
 * @post Returns a pointer to the NUL ending the first output line; `dst` holds
 *       that NUL-terminated line.
 * @par Side Effects:
 *   Forks a shell via popen/pclose, writes `dst`, may assert via DIE.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; popen has process-global child state.
 */

---

## File: `blocks/temp.c`

### b_write_temp_placeholder

/**
 * @anchor spec_b_write_temp_placeholder
 * @brief Write the "?" temperature placeholder into dst.
 *
 * @details Static helper that calls u_stpcpy_len(dst, S_LITERAL("?")) and
 *          returns the end pointer. Used whenever a temperature sensor is
 *          missing or a read is too short. Reads no globals.
 * @pre `dst` has at least 2 writable bytes.
 * @param dst destination buffer.
 * @post Returns a pointer to the NUL after "?"; `dst` holds "?".
 * @par Side Effects:
 *   Writes only `dst`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant.
 */

### b_temp_format

/**
 * @anchor spec_b_temp_format
 * @brief Format a raw millidegree sysfs read into a whole-degree string.
 *
 * @details Static helper: if `read_sz <= 3` it returns
 *          b_write_temp_placeholder(dst). Otherwise it strips a trailing '\n'
 *          (decrementing read_sz) and removes the three millidigits
 *          (`read_sz -= S_LEN("000")`), NUL-terminates at that offset, and
 *          returns `dst + read_sz`. It modifies `dst` in place and reads only
 *          its arguments.
 * @pre `dst` holds at least `read_sz` bytes of a raw sysfs temperature read.
 * @param dst buffer holding the raw read (modified in place).
 * @param read_sz number of raw bytes read.
 * @post Returns an end pointer: the whole-degree string, or "?" for short reads.
 * @par Side Effects:
 *   Writes only into `dst`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private buffer.
 */

### b_write_tempfd_internal

/**
 * @anchor spec_b_write_tempfd_internal
 * @brief Read temperature from a cached fd and format it.
 *
 * @details Static inline helper that preads up to
 *          S_LEN("100")+S_LEN("000")+S_LEN("\n") bytes from `fd` at offset 0
 *          into `dst`, then returns b_temp_format(dst, read_sz). `dst_size` is
 *          ignored. Short/failed reads degrade to the placeholder through
 *          b_temp_format.
 * @pre `fd` is a readable descriptor; `dst` has room for the raw read (~7 bytes).
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param fd descriptor of a sysfs millidegree temperature file.
 * @post Returns an end pointer into `dst` with the formatted temperature.
 * @par Side Effects:
 *   Writes `dst`; pread does not change `fd`'s offset.
 * @par Threading and Reentrancy:
 *   Reentrant with a private buffer; pread is offset-safe.
 */

### b_write_temp_internal

/**
 * @anchor spec_b_write_temp_internal
 * @brief Open a temperature file, read it, and format the value.
 *
 * @details Opens `temp_file` O_RDONLY; on failure returns
 *          b_write_temp_placeholder(dst). Reads the raw millidegree bytes,
 *          closes the fd (placeholder on close failure), and if the read is
 *          <= 3 bytes returns the placeholder; otherwise returns
 *          b_temp_format(dst, read_sz). `dst_size` is ignored.
 * @pre `temp_file` is a valid path; `dst` has room for the raw read.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param temp_file path of the sysfs temperature file.
 * @post Returns an end pointer into `dst` with the temperature or "?".
 * @par Side Effects:
 *   Opens/reads/closes a file and writes `dst`.
 * @par Threading and Reentrancy:
 *   Reentrant with a private buffer.
 */

### b_write_temp

/**
 * @anchor spec_b_write_temp
 * @brief Block writer wrapper around b_write_temp_internal.
 *
 * @details Calls b_write_temp_internal(dst, dst_size, temp_file) and returns
 *          its result. `dst_size` is passed through (ignored by the internal
 *          function) and `interval` is ignored. No extra state.
 * @pre `temp_file` is a valid path; `dst` has room for the temperature.
 * @param dst destination buffer.
 * @param dst_size forwarded (ignored internally).
 * @param temp_file path of the temperature file.
 * @param interval ignored.
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   Those of b_write_temp_internal.
 * @par Threading and Reentrancy:
 *   Reentrant with a private buffer.
 */

### b_write_tempfd

/**
 * @anchor spec_b_write_tempfd
 * @brief Block writer wrapper around b_write_tempfd_internal.
 *
 * @details Calls b_write_tempfd_internal(dst, dst_size, fd) and returns its
 *          result. `dst_size` is forwarded (ignored internally) and `interval`
 *          is ignored. No extra state.
 * @pre `fd` is a readable temperature descriptor; `dst` has room for the read.
 * @param dst destination buffer.
 * @param dst_size forwarded (ignored internally).
 * @param fd descriptor of a sysfs millidegree temperature file.
 * @param interval ignored.
 * @post Returns an end pointer into `dst`.
 * @par Side Effects:
 *   Those of b_write_tempfd_internal.
 * @par Threading and Reentrancy:
 *   Reentrant with a private buffer; pread is offset-safe.
 */

---

## File: `blocks/time.c`

### b_time_init

/**
 * @anchor spec_b_time_init
 * @brief Determine the local UTC offset (seconds east of UTC).
 *
 * @details Calls time(NULL) (returns -1 on failure), then localtime(&t)
 *          (returns NULL on failure), and returns `tm->tm_gmtoff`. Reads no
 *          globals; uses libc time/localtime.
 * @pre libc time facilities are available.
 * @post Returns the UTC offset in seconds, or -1 on failure.
 * @par Side Effects:
 *   Reads the current time/environment (via localtime); no globals modified.
 * @par Threading and Reentrancy:
 *   localtime is not thread-safe; called once from b_read_time.
 */

### b_read_time

/**
 * @anchor spec_b_read_time
 * @brief Obtain a struct tm for local time, caching the UTC offset.
 *
 * @details On first use (`utc_off == -1`) it calls b_time_init and caches the
 *          result; a -1 result makes it return NULL. It then calls time(NULL)
 *          (NULL on -1), adds utc_off to the epoch value, and returns
 *          gmtime_r(&t, &g_tm) — a pointer to the static g_tm filled with the
 *          local-time broken-down fields. Reads/writes statics utc_off and g_tm.
 * @pre TZ/localtime state is set before first call (cache is one-shot).
 * @post Returns a pointer to the filled static g_tm, or NULL on a time error.
 * @par Side Effects:
 *   Mutates static utc_off (once) and static g_tm on every call.
 * @par Threading and Reentrancy:
 *   Not thread-safe; shared static g_tm and one-shot offset cache.
 */

### b_write_time

/**
 * @anchor spec_b_write_time
 * @brief Render local time as "H:MM AM/PM" and schedule the next minute update.
 *
 * @details Calls b_read_time() (DIE/NULL on failure). Converts tm_hour to a
 *          12-hour value with 'A'/'P' meridiem (0 -> 12 AM, 12 -> 12 PM),
 *          writes the hour via u_utoa_le2_p, ':', zero-padded minutes, a space
 *          and "AM"/"PM", then NUL-terminates. Sets `*interval = 60 -
 *          tm->tm_sec` so the block refreshes when the minute changes.
 *          `dst_size`/`unused` are ignored; `dst` must be at least
 *          G_STATUSBLOCKLEN bytes.
 * @pre `dst` has ample writable space; `interval` is writable.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param unused ignored block arg.
 * @param interval out: seconds until the next minute boundary.
 * @post Returns an end pointer into `dst`; `*interval` in (0, 60].
 * @par Side Effects:
 *   Writes `dst` and `*interval`; mutates time statics via b_read_time; may
 *   assert via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; shared time statics.
 */

### b_write_date

/**
 * @anchor spec_b_write_date
 * @brief Render the date as "Day, DD Mon YYYY" and schedule the next-day update.
 *
 * @details Calls b_read_time() (DIE/NULL on failure). Writes the weekday from a
 *          7-entry array using S_LEN("Day, "), the 1-2 digit day via
 *          u_utoa_le2_p, a space, the 3-letter month from a 12-entry array via
 *          S_LEN("Mon "), and the year (`tm_year + 1900`) via u_utoa_p.
 *          Computes seconds until midnight and sets `*interval` to the min of
 *          that value and (unsigned short)-1 to avoid wraparound. `dst_size`/
 *          `unused` are ignored; `dst` must be at least G_STATUSBLOCKLEN bytes.
 * @pre `dst` has ample writable space; `interval` is writable; tm_wday/tm_mon
 *      are in range.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param unused ignored block arg.
 * @param interval out: seconds until the next day (clamped to USHRT_MAX).
 * @post Returns an end pointer into `dst`; `*interval` is positive and clamped.
 * @par Side Effects:
 *   Writes `dst` and `*interval`; mutates time statics via b_read_time; may
 *   assert via DIE.
 * @par Threading and Reentrancy:
 *   Single scheduler thread; shared time statics.
 */

---

## File: `blocks/webcam.c`

### b_write_webcam_on

/**
 * @anchor spec_b_write_webcam_on
 * @brief Render the webcam icon if the uvcvideo module is loaded.
 *
 * @details Compiled under HAVE_PROCFS. Reads /proc/modules into a
 *          B_PAGE_SIZE+1 stack buffer via b_proc_read_file (DIE/NULL on
 *          failure). Searches the first `read_sz` bytes for "uvcvideo" with
 *          u_strstr_len; on a match writes ICON_WEBCAM_ON into `dst` via
 *          u_stpcpy_len and returns the new end pointer; otherwise returns
 *          `dst` unchanged (empty output). `dst_size`, `interval` and `unused`
 *          are ignored.
 * @pre `dst` has room for ICON_WEBCAM_ON plus a NUL.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param unused ignored block arg.
 * @param interval ignored.
 * @post Returns an end pointer into `dst` (advanced only when uvcvideo is found).
 * @par Side Effects:
 *   Opens/reads /proc/modules and writes `dst`; may assert via DIE.
 * @par Threading and Reentrancy:
 *   Called by the scheduler; reads filesystem state, no global writes.
 */

---

## File: `tests/bench-blocks.c` (microbenchmark stubs and harness)

### w_cpu

/**
 * @anchor spec_w_cpu
 * @brief Benchmark stub writer emitting a two-digit CPU value.
 *
 * @details Writes "46\0" into `dst`, sets `*interval = 29`, and returns
 *          `dst + 2`. `arg`/`dst_size` are ignored. Shaped like a real writer
 *          for the dispatch microbenchmark; touches no globals.
 * @pre `dst` has at least 3 writable bytes; `interval` is writable.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param arg ignored.
 * @param interval out: set to 29.
 * @post Returns `dst + 2` with "46\0" written.
 * @par Side Effects:
 *   Writes `dst` and `*interval`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private buffer.
 */

### w_time

/**
 * @anchor spec_w_time
 * @brief Benchmark stub writer emitting a time-like string.
 *
 * @details memcpy's "9:41 PM" plus a NUL into `dst`, sets `*interval = 89`,
 *          and returns `dst + 7`. `arg`/`dst_size` are ignored.
 * @pre `dst` has at least 8 writable bytes; `interval` writable.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param arg ignored.
 * @param interval out: set to 89.
 * @post Returns `dst + 7` with the string written.
 * @par Side Effects:
 *   Writes `dst` and `*interval`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private buffer.
 */

### w_disk

/**
 * @anchor spec_w_disk
 * @brief Benchmark stub writer emitting a short disk value with unit.
 *
 * @details Writes "82M\0" into `dst`, sets `*interval = 29`, and returns
 *          `dst + 3`. `arg`/`dst_size` are ignored.
 * @pre `dst` has at least 4 writable bytes; `interval` writable.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param arg ignored.
 * @param interval out: set to 29.
 * @post Returns `dst + 3` with "82M\0" written.
 * @par Side Effects:
 *   Writes `dst` and `*interval`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private buffer.
 */

### w_date

/**
 * @anchor spec_w_date
 * @brief Benchmark stub writer emitting a date-like string.
 *
 * @details memcpy's "Sat, 23 Aug 2026" plus a NUL into `dst`, sets
 *          `*interval = 3599`, and returns `dst + 16`. `arg`/`dst_size` are
 *          ignored.
 * @pre `dst` has at least 17 writable bytes; `interval` writable.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param arg ignored.
 * @param interval out: set to 3599.
 * @post Returns `dst + 16` with the string written.
 * @par Side Effects:
 *   Writes `dst` and `*interval`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private buffer.
 */

### w_icon_off

/**
 * @anchor spec_w_icon_off
 * @brief Benchmark stub writer emitting an empty (icon-off) result.
 *
 * @details Writes a NUL at `dst[0]`, sets `*interval = 65534`, and returns
 *          `dst`. `arg`/`dst_size` are ignored.
 * @pre `dst` has at least 1 writable byte; `interval` writable.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param arg ignored.
 * @param interval out: set to 65534.
 * @post Returns `dst` with `dst[0] == '\0'`.
 * @par Side Effects:
 *   Writes `dst` and `*interval`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private buffer.
 */

### w_power

/**
 * @anchor spec_w_power
 * @brief Benchmark stub writer emitting a short power value.
 *
 * @details memcpy's "15W" plus a NUL into `dst`, sets `*interval = 1`, and
 *          returns `dst + 3`. `arg`/`dst_size` are ignored.
 * @pre `dst` has at least 4 writable bytes; `interval` writable.
 * @param dst destination buffer.
 * @param dst_size ignored.
 * @param arg ignored.
 * @param interval out: set to 1.
 * @post Returns `dst + 3` with "15W\0" written.
 * @par Side Effects:
 *   Writes `dst` and `*interval`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private buffer.
 */

### iv_of

/**
 * @anchor spec_iv_of
 * @brief Return a deterministic pseudo-interval for benchmark block i.
 *
 * @details Static helper using a fixed pattern array indexed by
 *          `i % pattern_length`. Pure: reads only the constant table and `i`,
 *          writes nothing.
 * @pre none.
 * @param i block index.
 * @post Returns an unsigned short interval from the pattern.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### sig_of

/**
 * @anchor spec_sig_of
 * @brief Return a deterministic pseudo-signal for benchmark block i.
 *
 * @details Static helper using a fixed pattern array indexed by
 *          `i % pattern_length`. Pure: reads only the constant table and `i`.
 * @pre none.
 * @param i block index.
 * @post Returns an unsigned char signal from the pattern.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### run_aos

/**
 * @anchor spec_run_aos
 * @brief Benchmark the array-of-structs dispatch layout.
 *
 * @details For `ticks` iterations over `n` blocks, decrements each block's
 *          `sleep`; when it reaches zero it resets to `interval - 1`, calls the
 *          block's function into a stack tmp[ROWLEN], and accumulates the
 *          returned length plus the block index into the global `sink`. Purely
 *          a measurement loop; mutates the sleep fields of `b[]` and the global
 *          sink.
 * @pre `b` points to `n` initialized aos_ty rows; `ticks`/`n` bounded by caller.
 * @param b array of blocks to dispatch.
 * @param n number of blocks.
 * @param ticks number of scheduler ticks to simulate.
 * @post b[*].sleep and global sink are advanced; no return value.
 * @par Side Effects:
 *   Mutates `b[*].sleep` and the global `sink`.
 * @par Threading and Reentrancy:
 *   Benchmark harness; single-threaded, not reentrant (global sink).
 */

### run_soa

/**
 * @anchor spec_run_soa
 * @brief Benchmark the structure-of-arrays dispatch layout.
 *
 * @details For `ticks` iterations over `n` blocks stored in parallel arrays,
 *          decrements `sleep[i]`; when zero it resets from `itv[i] - 1`, calls
 *          `f[i]` into a stack tmp[ROWLEN] with `arg[i]`, and accumulates the
 *          returned length plus `idx[i]` into global `sink`. Mutates the sleep
 *          array and sink.
 * @pre All arrays have at least `n` valid entries.
 * @param f array of writer function pointers.
 * @param arg array of opaque arguments.
 * @param sleep array of countdowns (mutated).
 * @param itv array of intervals.
 * @param idx array of original indices.
 * @param n number of blocks.
 * @param ticks number of ticks to simulate.
 * @post sleep[] and global sink advanced; no return value.
 * @par Side Effects:
 *   Mutates `sleep[]` and global `sink`.
 * @par Threading and Reentrancy:
 *   Benchmark harness; single-threaded, not reentrant.
 */

### run_soa_mod

/**
 * @anchor spec_run_soa_mod
 * @brief Benchmark SoA layout using global-time modulo scheduling.
 *
 * @details For `ticks` iterations it advances a local `gtime` and, for each
 *          block whose `gtime % itv[i] == 0`, calls `f[i]` with a dummy interval
 *          into a stack tmp[ROWLEN] and accumulates length plus idx[i] into
 *          global sink. Unlike run_soa it writes no state on the skip path,
 *          paying a modulo per block instead.
 * @pre All arrays have at least `n` valid entries; every `itv[i] > 0`.
 * @param f array of writer function pointers.
 * @param arg array of opaque arguments.
 * @param itv array of intervals (moduli).
 * @param idx array of original indices.
 * @param n number of blocks.
 * @param ticks number of ticks to simulate.
 * @post Global sink advanced; no block state mutated.
 * @par Side Effects:
 *   Mutates global `sink` only.
 * @par Threading and Reentrancy:
 *   Benchmark harness; single-threaded, not reentrant.
 */

### now_ns

/**
 * @anchor spec_now_ns
 * @brief Return CLOCK_MONOTONIC time as a floating-point nanosecond count.
 *
 * @details Static harness helper that calls clock_gettime(CLOCK_MONOTONIC)
 *          and returns tv_sec*1e9 + tv_nsec as a double. Reads only the clock.
 * @pre CLOCK_MONOTONIC available.
 * @post Returns a monotonic nanosecond timestamp as a double.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure/reentrant.
 */

### cmp_u

/**
 * @anchor spec_cmp_u
 * @brief qsort comparator for ascending doubles.
 *
 * @details Reads two `const double *` and returns (x>y)-(x<y), i.e. -1/0/1.
 *          Used by median(). No side effects.
 * @pre `a`/`b` point to valid doubles.
 * @param a pointer to first double.
 * @param b pointer to second double.
 * @post Returns the ordering of the two values.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### cmp_blk

/**
 * @anchor spec_cmp_blk
 * @brief qsort comparator for benchmark aos_ty rows by (interval, signal).
 *
 * @details Casts `a`/`b` to `const aos_ty *`, compares `interval` then `signal`
 *          ascending using (x>y)-(x<y), and returns the result. No side effects.
 * @pre `a`/`b` point to valid aos_ty rows.
 * @param a pointer to first row.
 * @param b pointer to second row.
 * @post Returns the ordering of the two rows.
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Pure and reentrant.
 */

### median

/**
 * @anchor spec_median
 * @brief Return the median of an array of doubles by sorting in place.
 *
 * @details Calls qsort(v, n, sizeof(v[0]), cmp_u) and returns `v[n/2]`. It
 *          reorders `v` in place; `n` must be > 0.
 * @pre `v` points to `n` writable doubles; `n > 0`.
 * @param v array of timing samples (reordered).
 * @param n number of samples.
 * @post Returns the upper-middle element; `v` is sorted ascending.
 * @par Side Effects:
 *   Reorders `v`.
 * @par Threading and Reentrancy:
 *   Not reentrant on the same buffer; single-threaded harness.
 */

### main

/**
 * @anchor spec_main_bench_blocks
 * @brief Benchmark harness entry point: run dispatch layouts and print medians.
 *
 * @details Parses an optional rounds count from argv[1] (default 11), allocates
 *          timing arrays and aligned block arrays for each n in a fixed size
 *          list, builds identical logical blocks (AoS, sorted AoS, and SoA
 *          views), warms up all four dispatch variants, and times repeated runs
 *          of run_aos/run_aos_sorted/run_soa/run_soa_mod. It prints median and
 *          minimum ns/tick per layout, frees allocations, and returns 0.
 * @pre Standard argc/argv; aligned_alloc/malloc succeed.
 * @param argc number of arguments.
 * @param argv optional rounds count in argv[1].
 * @post Returns 0 after printing results and freeing memory.
 * @par Side Effects:
 *   Allocates/frees heap, writes global sink, prints to stdout/stderr.
 * @par Threading and Reentrancy:
 *   Single-threaded benchmark process.
 */

---

## File: `tests/test-edge-cases.c`

### test_null_arg

/**
 * @anchor spec_test_null_arg
 * @brief Verify b_write_time accepts a NULL arg on a writer that ignores it.
 *
 * @details Calls b_write_time(buf, sizeof(buf), NULL, &interval) with a 64-byte
 *          buffer and checks via CHECK that the return is non-NULL and greater
 *          than buf (data written). Increments the global nfail on failure.
 * @pre none beyond a writable local buffer/interval.
 * @post Returns 0; nfail reflects whether checks passed.
 * @par Side Effects:
 *   Prints a PASS/FAIL line and may increment global nfail.
 * @par Threading and Reentrancy:
 *   Test function; single-threaded, uses global nfail.
 */

### test_empty_arg

/**
 * @anchor spec_test_empty_arg
 * @brief Verify b_write_date accepts an empty-string arg.
 *
 * @details Calls b_write_date with arg "" and checks for a non-NULL return
 *          with data written, using CHECK (which increments nfail on failure).
 * @pre none.
 * @post Returns 0; nfail reflects check results.
 * @par Side Effects:
 *   Prints PASS/FAIL and may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global nfail.
 */

### test_interval_modified

/**
 * @anchor spec_test_interval_modified
 * @brief Verify b_write_time rewrites its interval to a value in (0, 90].
 *
 * @details Calls b_write_time with interval initially 999 and CHECKs that the
 *          resulting interval is > 0 and <= 90.
 * @pre none.
 * @post Returns 0; nfail reflects check results.
 * @par Side Effects:
 *   Prints PASS/FAIL and may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global nfail.
 */

### test_disk_valid_path

/**
 * @anchor spec_test_disk_valid_path
 * @brief Verify b_write_disk_usage_percent on a valid mountpoint ("/").
 *
 * @details Calls the writer with a 64-byte buffer and path "/" and CHECKs for
 *          a non-NULL return, data written, and a percent string of length
 *          1..3. Notes that real writers need adequately sized dst.
 * @pre "/" is a readable/stat-able mountpoint.
 * @post Returns 0; nfail reflects check results.
 * @par Side Effects:
 *   Prints PASS/FAIL, may refresh disk cache, and may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global nfail.
 */

### test_consecutive_calls

/**
 * @anchor spec_test_consecutive_calls
 * @brief Verify two same-second b_write_time calls produce identical output.
 *
 * @details Calls b_write_time twice into separate buffers and CHECKs that the
 *          full buffer contents compare equal (assuming both calls occur in
 *          the same second).
 * @pre Both calls occur within the same wall-clock second.
 * @post Returns 0; nfail reflects check results.
 * @par Side Effects:
 *   Prints PASS/FAIL and may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global nfail.
 */

### test_procfs_iterator

/**
 * @anchor spec_test_procfs_iterator
 * @brief Exercise b_proc_iter_init/b_proc_iter_next against synthetic key:value text.
 *
 * @details Initializes an iterator over a fixed multi-line string and checks,
 *          via CHECK, that seven expected key/value pairs are returned with the
 *          correct trimmed lengths/content, that delimiter-less and empty lines
 *          are skipped, and that a final call returns 0. Increments nfail on any
 *          mismatch.
 * @pre none (uses a constant test buffer).
 * @post Returns 0; nfail reflects check results.
 * @par Side Effects:
 *   Prints PASS/FAIL and may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global nfail.
 */

### test_u_strtoull10

/**
 * @anchor spec_test_u_strtoull10
 * @brief Regression test that u_strtoull10 parses full 64-bit values.
 *
 * @details Parses "262143328850" with u_strtoull10 and CHECKs that the result
 *          equals the full 64-bit value and exceeds UINT32_MAX (guarding against
 *          a past truncation regression affecting RAPL energy_uj).
 * @pre none.
 * @post Returns 0; nfail reflects check results.
 * @par Side Effects:
 *   Prints PASS/FAIL and may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global nfail.
 */

### test_cpu_energy_wrap

/**
 * @anchor spec_test_cpu_energy_wrap
 * @brief Regression test for wrap-safe b_cpu_energy_diff.
 *
 * @details Checks normal deltas, wrap deltas near max_range, that wrap results
 *          stay small/positive, that watt computation is non-negative, equal
 *          snapshots yield 0, and deltas never exceed the range. Uses CHECK on
 *          each assertion.
 * @pre none (pure arithmetic inputs).
 * @post Returns 0; nfail reflects check results.
 * @par Side Effects:
 *   Prints PASS/FAIL and may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global nfail.
 */

### test_proc_value_get

/**
 * @anchor spec_test_proc_value_get
 * @brief Regression test that b_proc_value_getull finds late keys.
 *
 * @details Uses three synthetic buffers to check parsing of a key late in a
 *          buffer (requiring one memchr jump), a meminfo-shaped buffer, and the
 *          (unsigned long long)-1 sentinel for a missing key. Uses CHECK.
 * @pre none.
 * @post Returns 0; nfail reflects check results.
 * @par Side Effects:
 *   Prints PASS/FAIL and may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global nfail.
 */

### test_utils_matrix

/**
 * @anchor spec_test_utils_matrix
 * @brief Boundary matrix for integer/humanize helpers in utils.h.
 *
 * @details Checks u_utoa_p (0 and UINT_MAX), u_ulltoa_p (ULLONG_MAX, 20 digits),
 *          u_utoa_le2_p/le3_p widths and bounds (including the num<=999 contract),
 *          u_write_humanized across KiB..TiB boundaries, and u_stpcpy_len with
 *          an empty string, using CHECK on each case.
 * @pre none.
 * @post Returns 0; nfail reflects check results.
 * @par Side Effects:
 *   Prints PASS/FAIL and may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global nfail.
 */

### main

/**
 * @anchor spec_main_edge_cases
 * @brief Edge-case test entry point: run all edge tests and report pass/fail.
 *
 * @details Prints a header, calls each test_* function in sequence, then prints
 *          a final PASS/FAIL summary based on the global nfail and returns 1 if
 *          any check failed, else 0.
 * @pre none.
 * @post Returns 0 on all-pass, 1 otherwise.
 * @par Side Effects:
 *   Prints to stdout/stderr; reads/sets global nfail.
 * @par Threading and Reentrancy:
 *   Single-threaded test process.
 */

---

## File: `tests/test-status.c` (engine tests)

Note: this translation unit `#include`s the production `../dwmblocks-fast.c`
with `main` renamed to `dwmblocks_fast_production_main`, so all production
static functions are also compiled here but are not re-documented.

### test_comparator

/**
 * @anchor spec_test_comparator
 * @brief Verify compare_interval_and_signal ordering via qsort.
 *
 * @details Builds a small g_block_ty array and qsorts it with the production
 *          comparator, then CHECKs that intervals are ascending and that signal
 *          breaks ties. Uses global nfail.
 * @pre none.
 * @post nfail reflects check results; no return value.
 * @par Side Effects:
 *   Prints PASS/FAIL and may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global nfail.
 */

### test_init_layout

/**
 * @anchor spec_test_init_layout
 * @brief Verify g_getcmds_init sorting, tostatus permutation, and OBS order.
 *
 * @details Snapshots each block's (func, arg), calls g_getcmds_init, then
 *          CHECKs that intervals are non-decreasing, that B_TOSTATUS is a
 *          permutation mapping back to the original block identity, and (under
 *          HAVE_PROCFS) that b_write_obs_on precedes b_write_obs_recording in
 *          iteration order. Uses global nfail.
 * @pre Production g_blocks[] is defined.
 * @post nfail reflects check results; no return value.
 * @par Side Effects:
 *   Mutates production scheduler state via g_getcmds_init; prints PASS/FAIL and
 *   may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global state, single-threaded.
 */

### test_status_builder

/**
 * @anchor spec_test_status_builder
 * @brief Verify g_status_get slow-path composition of pads and rows.
 *
 * @details Resets row lengths, populates rows 1 and 3 with pads/content, forces
 *          the slow path (g_status_changed = 2), calls g_status_get, and CHECKs
 *          the composed g_status_str against an expected string built with
 *          strncat, plus length/buffer bounds and that empty rows leak nothing.
 * @pre g_status_str/g_statusblocks state is writable.
 * @post nfail reflects check results; composer state (g_status_start_idx) reset.
 * @par Side Effects:
 *   Mutates production composer globals and prints PASS/FAIL; may increment nfail.
 * @par Threading and Reentrancy:
 *   Test function; global state, single-threaded.
 */

### main

/**
 * @anchor spec_main_status
 * @brief Engine test entry point: run status tests and report pass/fail.
 *
 * @details Prints a header, calls the three test_* functions, prints a final
 *          PASS/FAIL summary from global nfail, and returns 1 on failure else 0.
 * @pre none.
 * @post Returns 0 on all-pass, 1 otherwise.
 * @par Side Effects:
 *   Prints to stdout/stderr; reads global nfail.
 * @par Threading and Reentrancy:
 *   Single-threaded test process.
 */

---

## File: `tests/test-stress.c`

### reset_rt_handlers

/**
 * @anchor spec_reset_rt_handlers
 * @brief Reset all RT signal dispositions to SIG_DFL.
 *
 * @details Builds a zeroed struct sigaction with handler SIG_DFL and an empty
 *          mask, then loops over SIGRTMIN..SIGRTMAX calling sigaction(s, &sa,
 *          NULL). Used before fork so the child starts with default handlers.
 * @pre none.
 * @post All RT signals have default dispositions in the calling process.
 * @par Side Effects:
 *   Mutates process-wide RT signal dispositions.
 * @par Threading and Reentrancy:
 *   Process-global side effects; called before fork.
 */

### probe_binary

/**
 * @anchor spec_probe_binary
 * @brief Probe whether the real dwmblocks-fast binary runs successfully.
 *
 * @details Caches its result in globals binary_check_done/binary_ok. It saves
 *          the current signal mask, forks; the child resets RT handlers,
 *          restores the mask, redirects stdout/stderr to /dev/null, and execs
 *          the binary with "-p". The parent sleeps 150 ms, sends SIGTERM,
 *          waitpid's, and sets binary_ok based on a clean exit 0.
 * @pre The binary exists at ./bin/dwmblocks-fast or on PATH.
 * @post binary_check_done is set and binary_ok reflects whether the child
 *       exited 0; returns binary_ok.
 * @par Side Effects:
 *   Forks/execs a process, reads/writes global probe state, sends signals.
 * @par Threading and Reentrancy:
 *   Not thread-safe (globals, fork); single-threaded test process.
 */

### handler_signal

/**
 * @anchor spec_handler_signal
 * @brief Test-local signal handler that records a bit for the user signal.
 *
 * @details Computes `sig_num = signum - SIGPLUS` and, if it is in
 *          (0, G_SIGNAL_MAX], ORs `(1u << sig_num)` into the test-local global
 *          g_signal_mask. Mirrors the production g_handler_sig.
 * @pre Registered via sigaction in the test.
 * @param signum delivered signal number.
 * @post The corresponding bit is set in the test g_signal_mask.
 * @par Side Effects:
 *   Mutates global g_signal_mask.
 * @par Threading and Reentrancy:
 *   Async-signal-safe; accumulates multiple signals.
 */

### read_and_clear_mask

/**
 * @anchor spec_read_and_clear_mask
 * @brief Atomically-ish read and clear the test signal bitmask.
 *
 * @details Saves the global g_signal_mask into a local `m`, sets it to 0, and
 *          returns `m`. In the test this models the production read-and-clear
 *          (which uses an atomic builtin).
 * @pre none.
 * @post g_signal_mask is cleared; returns the previous mask.
 * @par Side Effects:
 *   Mutates global g_signal_mask.
 * @par Threading and Reentrancy:
 *   Not truly atomic; relied upon under a blocked-signal test setup.
 */

### unblock_rt_signals

/**
 * @anchor spec_unblock_rt_signals
 * @brief Unblock all RT signals in the calling process.
 *
 * @details Builds a sigset with every signal in SIGRTMIN..SIGRTMAX via
 *          sigemptyset/sigaddset and calls sigprocmask(SIG_UNBLOCK, &rt_set,
 *          NULL).
 * @pre none.
 * @post RT signals are unblocked in the process mask.
 * @par Side Effects:
 *   Mutates the process signal mask.
 * @par Threading and Reentrancy:
 *   Process-global side effect; single-threaded test.
 */

### test_signal_delivery

/**
 * @anchor spec_test_signal_delivery
 * @brief Test single-signal delivery, two-signal accumulation, and index-0 ignore.
 *
 * @details Installs handler_signal on SIGPLUS+1..+4 with all signals blocked in
 *          the handler, unblocks RT signals, then raises signals and checks via
 *          read_and_clear_mask that: SIGPLUS+3 sets bit 3; raising +1 and +4
 *          sets both bits; and raising SIGPLUS+0 (reserved) sets no bit 0.
 *          Returns 1 on any failure, else 0.
 * @pre sigaction/raise are available.
 * @post Returns 0 on success, 1 on failure; g_signal_mask is left cleared.
 * @par Side Effects:
 *   Installs handlers, sends signals, mutates signal mask and g_signal_mask,
 *   prints results.
 * @par Threading and Reentrancy:
 *   Single-threaded test with async signal handlers.
 */

### run_forkkill

/**
 * @anchor spec_run_forkkill
 * @brief Fork the real binary and rapid-fire signals at it, then verify clean exit.
 *
 * @details Skips when probe_binary fails. Otherwise creates a pipe, saves the
 *          mask, forks; the child resets RT handlers, redirects stdout to the
 *          pipe and stderr to /dev/null, and execs the binary. The parent sends
 *          `rounds` groups of `multi ? 4 : 2` configured signals plus one noise
 *          signal (SIGPLUS+5, handled by the dummy handler), sleeps, sends
 *          SIGTERM, waitpid's, and checks the child was not killed by an
 *          unexpected signal. Returns 1 on failure or 0 on pass/skip.
 * @pre binary available (else skip); multi selects 2 or 4 signals.
 * @param label test label printed in the output.
 * @param rounds number of signal bursts.
 * @param multi nonzero to send four signals per round.
 * @post Returns 0 on pass/skip, 1 on failure.
 * @par Side Effects:
 *   Forks/execs a process, creates/closes pipes, sends signals, prints results.
 * @par Threading and Reentrancy:
 *   Single-threaded test; process-global fork/signal side effects.
 */

### test_fork_kill_stress

/**
 * @anchor spec_test_fork_kill_stress
 * @brief Run the fork/kill stress test with 100 rounds of two signals.
 *
 * @details Delegates to run_forkkill("2", 100, 0). No extra state.
 * @pre none.
 * @post Returns run_forkkill's result.
 * @par Side Effects:
 *   Those of run_forkkill.
 * @par Threading and Reentrancy:
 *   Single-threaded test.
 */

### test_rapid_resignal

/**
 * @anchor spec_test_rapid_resignal
 * @brief Run the fork/kill stress test with 50 rounds of four signals.
 *
 * @details Delegates to run_forkkill("3", 50, 1). No extra state.
 * @pre none.
 * @post Returns run_forkkill's result.
 * @par Side Effects:
 *   Those of run_forkkill.
 * @par Threading and Reentrancy:
 *   Single-threaded test.
 */

### test_edge_cases

/**
 * @anchor spec_test_edge_cases
 * @brief Test reserved index 0 and top-of-range RT signal acceptance.
 *
 * @details Installs handler_signal, unblocks RT signals, checks that SIGPLUS+0
 *          sets no bit, and that a signal at the top of the valid RT range sets
 *          its bit. Returns the number of failed checks.
 * @pre RT signal range has at least one valid index.
 * @post Returns 0 on success or the count of failures.
 * @par Side Effects:
 *   Installs handlers, sends signals, mutates signal mask/g_signal_mask, prints.
 * @par Threading and Reentrancy:
 *   Single-threaded test with async handlers.
 */

### mock_init

/**
 * @anchor spec_mock_init
 * @brief Initialize the mock block-signal array for mock_getcmds_sig.
 *
 * @details Assigns mock_signal[0..3] = 1..4. Writes only the global mock array;
 *          defined with MOCK_NBLOCKS = 4.
 * @pre none.
 * @post mock_signal holds values 1,2,3,4.
 * @par Side Effects:
 *   Mutates global mock_signal.
 * @par Threading and Reentrancy:
 *   Single-threaded test; global state.
 */

### mock_getcmds_sig

/**
 * @anchor spec_mock_getcmds_sig
 * @brief Mock of g_getcmds_sig returning whether a signal matches any mock block.
 *
 * @details Returns 0 immediately if `signal > G_SIGNAL_MAX`; otherwise loops
 *          mock_signal[0..MOCK_NBLOCKS-1] and returns 1 on the first match, else
 *          0. Reads only the global mock array.
 * @pre mock_init was called.
 * @param signal signal number to test.
 * @post Returns 1 if a mock block matches, 0 otherwise (including out-of-range).
 * @par Side Effects:
 *   None.
 * @par Threading and Reentrancy:
 *   Single-threaded test; reads global mock_signal.
 */

### test_mock_edge

/**
 * @anchor spec_test_mock_edge
 * @brief Verify mock_getcmds_sig on out-of-range, valid, and timer-only signals.
 *
 * @details CHECKs that signal 99 returns 0 (above max), signal 1 returns 1
 *          (matches block 0), and signal 0 returns 0 (no signal-0 block).
 * @pre mock_init was called.
 * @post Returns the number of failed checks.
 * @par Side Effects:
 *   Prints PASS/FAIL and may count failures.
 * @par Threading and Reentrancy:
 *   Single-threaded test.
 */

### main

/**
 * @anchor spec_main_stress
 * @brief Stress/edge test entry point: block signals, run all tests, report.
 *
 * @details Blocks all signals except SIGTERM/SIGINT, runs the signal-delivery,
 *          fork/kill stress, rapid re-signal, edge-case, and mock-edge tests,
 *          summing their failures, then restores the original mask, prints a
 *          PASS/FAIL summary, and returns 1 on any failure else 0.
 * @pre none.
 * @post Returns 0 on all-pass, 1 otherwise.
 * @par Side Effects:
 *   Mutates the process signal mask and test globals; prints results.
 * @par Threading and Reentrancy:
 *   Single-threaded test process.
 */

---

## File: `tests/test-time.c`

### set_tz_east

/**
 * @anchor spec_set_tz_east
 * @brief Set the process TZ to an east-of-UTC POSIX offset.
 *
 * @details Builds a "UTC-N" string (POSIX TZ offsets are sign-inverted so N
 *          hours east) with snprintf, calls setenv("TZ", tz, 1) and tzset().
 *          Mutates process environment/timezone state only.
 * @pre `hours` is a small non-negative hour count.
 * @param hours hours east of UTC to select.
 * @post TZ/tzset reflect the requested offset for subsequent time calls.
 * @par Side Effects:
 *   Mutates environment variable TZ and libc timezone state.
 * @par Threading and Reentrancy:
 *   Process-global; called in forked children.
 */

### expect_time

/**
 * @anchor spec_expect_time
 * @brief Render an expected "H:MM AM/PM" oracle string for a local hour/minute.
 *
 * @details Converts `h` to 12-hour form with 'A'/'P' meridiem (0->12 AM,
 *          12->12 PM) and writes it with snprintf("%u:%02u %cM"). Writes only
 *          `out`.
 * @pre `out` has at least out_sz writable bytes; h in [0,23], m in [0,59].
 * @param out output buffer.
 * @param out_sz capacity of `out`.
 * @param h local hour (0-23).
 * @param m local minute (0-59).
 * @post `out` holds the expected time string.
 * @par Side Effects:
 *   Writes only `out`.
 * @par Threading and Reentrancy:
 *   Pure/reentrant with a private buffer.
 */

### case_time_hour

/**
 * @anchor spec_case_time_hour
 * @brief Check b_write_time output for a forced local hour against an oracle.
 *
 * @details Retries up to 32 times: picks a TZ offset making the current UTC
 *          hour equal `want_hour`, skips attempts where the clock ticked mid-
 *          sample or the second is > 56, calls b_write_time, and CHECKs the
 *          rendered string against expect_time and that interval is in (0,90].
 *          Increments nfail if no stable sample is found.
 * @pre TZ manipulation and b_write_time available.
 * @param want_hour local hour to force (0-23).
 * @post nfail reflects check results; no return value.
 * @par Side Effects:
 *   Mutates TZ/timezone state, prints PASS/FAIL-related CHECK messages, may
 *   increment nfail.
 * @par Threading and Reentrancy:
 *   Called in a forked child; uses global nfail.
 */

### case_date_content

/**
 * @anchor spec_case_date_content
 * @brief Check b_write_date output content against a localtime-based oracle.
 *
 * @details Sets TZ to UTC, retries up to 8 times: samples time, calls
 *          b_write_date, skips (with sleep(1)) stale samples where the clock
 *          ticked or second > 56, and CHECKs the rendered date against an
 *          independently built oracle plus interval positivity and the
 *          wrapped-interval regression bound.
 * @pre TZ manipulation and b_write_date available.
 * @post nfail reflects check results; no return value.
 * @par Side Effects:
 *   Mutates TZ/timezone state, may sleep, prints CHECK messages, may increment
 *   nfail.
 * @par Threading and Reentrancy:
 *   Called in a forked child; uses global nfail.
 */

### run_isolated

/**
 * @anchor spec_run_isolated
 * @brief Run a test case in a forked child for a fresh time-cache state.
 *
 * @details Forks; the child calls `fn()` and _Exits(1) if nfail else 0. The
 *          parent waitpid's and returns 0 if the child exited cleanly with 0,
 *          else 1. Fork isolation ensures b_read_time's one-shot utc_off cache
 *          starts clean per case.
 * @pre `fn` is a valid void(void) test function.
 * @param fn test case to run in isolation.
 * @post Returns 0 on child success, 1 on failure/fork error.
 * @par Side Effects:
 *   Forks a child and waits for it; no global mutation in the parent.
 * @par Threading and Reentrancy:
 *   Single-threaded test; uses fork.
 */

### case_midnight

/**
 * @anchor spec_case_midnight
 * @brief Force local hour 0 and check the time block renders 12:MM AM.
 *
 * @details Delegates to case_time_hour(0). No extra state.
 * @pre none.
 * @post nfail reflects check results.
 * @par Side Effects:
 *   Those of case_time_hour(0).
 * @par Threading and Reentrancy:
 *   Fork-isolated test case.
 */

### case_noon

/**
 * @anchor spec_case_noon
 * @brief Force local hour 12 and check the time block renders 12:MM PM.
 *
 * @details Delegates to case_time_hour(12). No extra state.
 * @pre none.
 * @post nfail reflects check results.
 * @par Side Effects:
 *   Those of case_time_hour(12).
 * @par Threading and Reentrancy:
 *   Fork-isolated test case.
 */

### case_afternoon

/**
 * @anchor spec_case_afternoon
 * @brief Force local hour 13 and check the time block renders 1:MM PM.
 *
 * @details Delegates to case_time_hour(13). No extra state.
 * @pre none.
 * @post nfail reflects check results.
 * @par Side Effects:
 *   Those of case_time_hour(13).
 * @par Threading and Reentrancy:
 *   Fork-isolated test case.
 */

### main

/**
 * @anchor spec_main_time
 * @brief Time/date test entry point: run isolated cases and report results.
 *
 * @details Prints a header, runs case_midnight, case_noon, case_afternoon and
 *          case_date_content via run_isolated, accumulates failures, prints a
 *          PASS/FAIL summary, and returns the failure count (0 on success).
 * @pre none.
 * @post Returns 0 on all-pass, otherwise the number of failed cases.
 * @par Side Effects:
 *   Forks children, prints results, reads nfail.
 * @par Threading and Reentrancy:
 *   Single-threaded test process using fork isolation.
 */

---

## Notes and ambiguities observed while speccing

- `blocks/obs.c` line 35 contains `return NULL);` with an unmatched closing
  parenthesis in the `b_write_obs` error branch; the spec describes the evident
  intent (return NULL on a b_proc_exist error), but the source as written would
  not compile. This should be confirmed/fixed before tests target that path.
- AGENTS.md refers to `G_SIGNAL_BITMASK_MAX` in `b_init()` validation, but the
  code actually uses the macro `G_SIGNAL_MAX` (derived from SIGRTMAX-SIGRTMIN or
  fixed at 31). Specs use the code's `G_SIGNAL_MAX`.
- In non-X11 builds `g_write_dst` is declared `static const ... = G_WRITE_STDOUT`,
  yet `main()` still assigns `g_write_dst = G_WRITE_STDOUT` when it sees `-p`,
  which would be a compile error. The `main` spec notes this; it is likely only
  built with USE_X11 enabled.
- `g_status_write_stdout` writes a newline at `status[status_len]`; the caller
  relies on G_STATUSLEN's headroom rather than an explicit bounds check.
- `b_proc_exist` compares mountpoint/path caches by pointer identity (RAM/disk
  caches compare `b_mountpoint != mountpoint` / `g_time`), so string-equal but
  distinct pointers cause a refresh — reflected in the disk spec.
