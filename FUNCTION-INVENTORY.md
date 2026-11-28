# FUNCTION-INVENTORY.md — dwmblocks-fast contract inventory

Planning-only document. No source, test, build, or note file was modified. Nothing was built.

## Scope and method

This inventory enumerates every function definition, header-defined function, declared-but-undefined function, type, global/state object, and macro in the in-scope sources:

- `dwmblocks-fast.c`, `dwmblocks-fast.h`
- `macros.h`, `utils.h`, `path.h`, `blocks-struct.h`, `blocks.h`
- `blocks/*.c`, `blocks/*.h`

Out of scope (excluded deliberately, not omitted by accident): `tests/**`, `scripts/**`, `bin/**`, benchmark sources, `config.h`/`config.def.h`/`config.def.mk`/`config.mk`, `cpu-temp-file.generated.h`, generated objects/depfiles, and all Markdown notes (`SPECS.md`, `TODO.md`, `IMPROVEMENTS.md`, `AGENTS.md`, `README.md`). Header *prototypes* whose definitions exist in a `.c` file are mapped to that definition and are not separate contract items; header-only definitions are separate items.

### Reconciliation with the provided context

- The context cites "31 functions" in `dwmblocks-fast.c`. The source contains **29 function definitions** (lines 155–665) plus 13 forward declarations (lines 112–135). The two additional named functions in the context list are accounted for in other in-scope files: `path_sysfs_resolve` (`path.h`) and `b_proc_iter_init` (`blocks/procfs.h`). No definition is missing.
- The context cites "173 @anchor spec_* contract drafts" in `SPECS.md`. The file actually contains **172** anchors: 118 source-function drafts and 54 test/bench drafts. The 54 test/bench anchors are excluded as out of scope. The 118 source drafts are used as input only: several lack the required `@return` and `@note` tags, a few misstate observable behavior, and none cover types/globals/macros.
- Verified by direct tag search: **zero** Doxygen tags and **zero** `@anchor spec_*` occurrences exist in any in-scope `.c`/`.h` file. Ordinary comments (SPDX headers, `/* Run command ... */`, etc.) do not count as contracts.

### Legend

- **Status**: `NONE; PLAN <anchor>` means no contract exists today and a paste-ready block is provided in `SPEC-PLAN.md` under the stated anchor.
- **Scope**: `static` (translation-unit local), `static inline`/`ATTR_INLINE` (header or TU inline), `extern` (external linkage), `decl-only` (prototype with no definition), `macro`, `type`, `object`.
- **Category**: `core`, `util`, `path`, `block`, `scheduler`, `signal`, `x11`, `output`, `state`, `type`, `macro`, `config`, `decl`.
- **ID** is the stable cross-reference key used by all three documents.

---

## 1. `dwmblocks-fast.c`

### 1.1 Function definitions

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| F01 | `dwmblocks-fast.c:156` | `static ATTR_INLINE char *g_getcmd(char *dst, char *(*func)(char *, unsigned int, const char *, unsigned short *), const char *arg, unsigned short *interval)` | static inline | core | NONE; PLAN `spec_g_getcmd` |
| F02 | `dwmblocks-fast.c:162` | `int compare_interval_and_signal(const void *a, const void *b)` | extern | core | NONE; PLAN `spec_compare_interval_and_signal` |
| F03 | `dwmblocks-fast.c:178` | `static int b_init(void)` | static | core | NONE; PLAN `spec_b_init` |
| F04 | `dwmblocks-fast.c:208` | `static void g_getcmds_init(void)` | static | core | NONE; PLAN `spec_g_getcmds_init` |
| F05 | `dwmblocks-fast.c:231` | `static inline int g_internal_getcmds(int use_signal, unsigned int signal)` | static inline | core | NONE; PLAN `spec_g_internal_getcmds` |
| F06 | `dwmblocks-fast.c:279` | `static int g_getcmds(void)` | static | core | NONE; PLAN `spec_g_getcmds` |
| F07 | `dwmblocks-fast.c:289` | `static int g_getcmds_sig(unsigned int signal)` | static | core | NONE; PLAN `spec_g_getcmds_sig` |
| F08 | `dwmblocks-fast.c:295` | `static int g_sigaction(int signum, void (handler)(int))` | static | signal | NONE; PLAN `spec_g_sigaction` |
| F09 | `dwmblocks-fast.c:309` | `static ATTR_INLINE void g_sig_block(void)` | static inline | signal | NONE; PLAN `spec_g_sig_block` |
| F10 | `dwmblocks-fast.c:315` | `static int g_init_signals(void)` | static | signal | NONE; PLAN `spec_g_init_signals` |
| F11 | `dwmblocks-fast.c:361` | `static char *g_status_get(char *dst)` | static | core | NONE; PLAN `spec_g_status_get` |
| F12 | `dwmblocks-fast.c:395` | `static ATTR_INLINE unsigned long long g_mono_ns(void)` | static inline | scheduler | NONE; PLAN `spec_g_mono_ns` |
| F13 | `dwmblocks-fast.c:413` | `static void g_ticks_advance(unsigned long long now)` | static | scheduler | NONE; PLAN `spec_g_ticks_advance` |
| F14 | `dwmblocks-fast.c:433` | `static ATTR_INLINE unsigned long long g_next_deadline(void)` | static inline | scheduler | NONE; PLAN `spec_g_next_deadline` |
| F15 | `dwmblocks-fast.c:444` | `static ATTR_INLINE int g_sleep_till(unsigned long long deadline)` | static inline | scheduler | NONE; PLAN `spec_g_sleep_till` |
| F16 | `dwmblocks-fast.c:458` | `static ATTR_INLINE int g_XStoreNameLen(Display *dpy, Window w, const char *name, int len)` | static inline | x11 | NONE; PLAN `spec_g_XStoreNameLen` |
| F17 | `dwmblocks-fast.c:465` | `static int g_init_x11(void)` | static | x11 | NONE; PLAN `spec_g_init_x11` |
| F18 | `dwmblocks-fast.c:480` | `static void g_status_write_x11(const char *status, int status_len)` | static | x11 | NONE; PLAN `spec_g_status_write_x11` |
| F19 | `dwmblocks-fast.c:488` | `static int g_status_write_stdout(char *status, int status_len)` | static | output | NONE; PLAN `spec_g_status_write_stdout` |
| F20 | `dwmblocks-fast.c:498` | `static int g_status_write(char *status)` | static | output | NONE; PLAN `spec_g_status_write` |
| F21 | `dwmblocks-fast.c:522` | `static int g_paths_sysfs_resolve(void)` | static | path | NONE; PLAN `spec_g_paths_sysfs_resolve` |
| F22 | `dwmblocks-fast.c:542` | `static int g_status_init(void)` | static | core | NONE; PLAN `spec_g_status_init` |
| F23 | `dwmblocks-fast.c:557` | `static void g_status_cleanup(void)` | static | x11 | NONE; PLAN `spec_g_status_cleanup` |
| F24 | `dwmblocks-fast.c:566` | `static int g_status_mainloop(void)` | static | core | NONE; PLAN `spec_g_status_mainloop` |
| F25 | `dwmblocks-fast.c:612` | `static void g_handler_sig_dummy(int signum)` | static | signal | NONE; PLAN `spec_g_handler_sig_dummy` |
| F26 | `dwmblocks-fast.c:628` | `static void g_handler_sig(int signum)` | static | signal | NONE; PLAN `spec_g_handler_sig` |
| F27 | `dwmblocks-fast.c:636` | `static void g_handler_term(int signum)` | static | signal | NONE; PLAN `spec_g_handler_term` |
| F28 | `dwmblocks-fast.c:644` | `static void g_handler_restart(int signum)` | static | signal | NONE; PLAN `spec_g_handler_restart` |
| F29 | `dwmblocks-fast.c:652` | `int main(int argc, char **argv)` | extern | core | NONE; PLAN `spec_main` |

### 1.2 Types, state objects, and macros

| ID | Item (file:line) | Signature / definition | Scope | Category | Contract status |
|---|---|---|---|---|---|
| T01 | `dwmblocks-fast.c:70` | `typedef enum { G_WRITE_STATUSBAR = 0, G_WRITE_STDOUT } g_write_ty;` | type | type | NONE; PLAN `spec_g_write_ty` |
| G01 | `dwmblocks-fast.c:58` | `unsigned int g_time;` | extern object | state | NONE; PLAN `spec_g_time` |
| G02 | `dwmblocks-fast.c:75` | `static unsigned short b_sleeps[LEN(g_blocks)];` | static object | state | NONE; PLAN `spec_b_sleeps` |
| G03 | `dwmblocks-fast.c:79` | `static unsigned int g_wake_min;` | static object | scheduler | NONE; PLAN `spec_g_wake_min` |
| G04 | `dwmblocks-fast.c:80` | `static struct { char *(*func)(char *, unsigned int, const char *, unsigned short *); const char *arg; } b_blocks[LEN(g_blocks)];` | static object | state | NONE; PLAN `spec_b_blocks` |
| G05 | `dwmblocks-fast.c:84` | `static unsigned short b_intervals[LEN(g_blocks)];` | static object | state | NONE; PLAN `spec_b_intervals` |
| G06 | `dwmblocks-fast.c:86` | `static unsigned char b_tostatus_idxs[LEN(g_blocks)];` | static object | state | NONE; PLAN `spec_b_tostatus_idxs` |
| G07 | `dwmblocks-fast.c:88` | `static unsigned char b_statusblocks_len[LEN(g_blocks)];` | static object | state | NONE; PLAN `spec_b_statusblocks_len` |
| G08 | `dwmblocks-fast.c:89` | `static struct { const char *pad_left; const char *pad_right; } b_statuses[LEN(g_blocks)];` | static object | state | NONE; PLAN `spec_b_statuses` |
| G09 | `dwmblocks-fast.c:93` | `static unsigned char b_signals[LEN(g_blocks)];` | static object | state | NONE; PLAN `spec_b_signals` |
| G10 | `dwmblocks-fast.c:95` | `static char g_statusblocks[LEN(g_blocks)][G_STATUSBLOCKLEN];` | static object | state | NONE; PLAN `spec_g_statusblocks` |
| G11 | `dwmblocks-fast.c:96` | `static char g_status_str[G_STATUSLEN];` | static object | state | NONE; PLAN `spec_g_status_str` |
| G12 | `dwmblocks-fast.c:97` | `static unsigned int g_status_str_len;` | static object | state | NONE; PLAN `spec_g_status_str_len` |
| G13 | `dwmblocks-fast.c:137` | `static Display *g_dpy;` (`USE_X11`) | static object | x11 | NONE; PLAN `spec_g_dpy` |
| G14 | `dwmblocks-fast.c:138` | `static int g_screen;` (`USE_X11`) | static object | x11 | NONE; PLAN `spec_g_screen` |
| G15 | `dwmblocks-fast.c:139` | `static Window g_win_root;` (`USE_X11`) | static object | x11 | NONE; PLAN `spec_g_win_root` |
| G16 | `dwmblocks-fast.c:140`/`142` | `static g_write_ty g_write_dst = G_WRITE_STATUSBAR;` (`USE_X11`) / `static const g_write_ty g_write_dst = G_WRITE_STDOUT;` (otherwise) | static object | output | NONE; PLAN `spec_g_write_dst` |
| G17 | `dwmblocks-fast.c:144` | `static volatile sig_atomic_t g_signal_mask;` | static object | signal | NONE; PLAN `spec_g_signal_mask` |
| G18 | `dwmblocks-fast.c:145` | `static volatile sig_atomic_t g_restart;` | static object | signal | NONE; PLAN `spec_g_restart` |
| G19 | `dwmblocks-fast.c:146` | `static int g_status_changed;` | static object | state | NONE; PLAN `spec_g_status_changed` |
| G20 | `dwmblocks-fast.c:147` | `static int g_status_changed_len;` | static object | state | NONE; PLAN `spec_g_status_changed_len` |
| G21 | `dwmblocks-fast.c:148` | `static unsigned int g_status_start_idx;` | static object | state | NONE; PLAN `spec_g_status_start_idx` |
| G22 | `dwmblocks-fast.c:149` | `static unsigned char g_status_idx[LEN(g_blocks)];` | static object | state | NONE; PLAN `spec_g_status_idx` |
| G23 | `dwmblocks-fast.c:151` | `static sigset_t sigset_rt;` | static object | signal | NONE; PLAN `spec_sigset_rt` |
| G24 | `dwmblocks-fast.c:152` | `static sigset_t sigset_empty;` | static object | signal | NONE; PLAN `spec_sigset_empty` |
| G25 | `dwmblocks-fast.c:402` | `static unsigned long long g_sched_ns;` | static object | scheduler | NONE; PLAN `spec_g_sched_ns` |
| G26 | `dwmblocks-fast.c:403` | `static unsigned long long g_last_ns;` | static object | scheduler | NONE; PLAN `spec_g_last_ns` |
| G27 | `dwmblocks-fast.c:404` | `static unsigned long long g_rem_ns;` | static object | scheduler | NONE; PLAN `spec_g_rem_ns` |
| M01 | `dwmblocks-fast.c:35` | `#if defined _POSIX_REALTIME_SIGNALS && (_POSIX_REALTIME_SIGNALS > 0) #define HAVE_RT_SIGNALS 1 #endif` | macro | config | NONE; PLAN `spec_HAVE_RT_SIGNALS` |
| M02 | `dwmblocks-fast.c:41` | `#define G_SIGNAL_MAX ((int)SIGRTMAX - (int)SIGRTMIN)` / `31` | macro | config | NONE; PLAN `spec_G_SIGNAL_MAX` |
| M03 | `dwmblocks-fast.c:61` | `#define SIGMINUS (SIGRTMIN)` / `(SIGUSR1 - 1)` | macro | config | NONE; PLAN `spec_SIGMINUS` |
| M04 | `dwmblocks-fast.c:66` | `#define G_STATUSBLOCKLEN 32` | macro | config | NONE; PLAN `spec_G_STATUSBLOCKLEN` |
| M05 | `dwmblocks-fast.c:68` | `#define G_STATUSLEN (S_LEN(G_STATUS_PAD_LEFT) + sizeof(g_statusblocks) + sizeof(g_statusblocks) + S_LEN(G_STATUS_PAD_RIGHT) + 1)` | macro | config | NONE; PLAN `spec_G_STATUSLEN` |
| M06 | `dwmblocks-fast.c:99` | `#define B_FUNC(idx) (b_blocks[(idx)].func)` | macro | macro | NONE; PLAN `spec_B_FUNC` |
| M07 | `dwmblocks-fast.c:100` | `#define B_ARG(idx) (b_blocks[(idx)].arg)` | macro | macro | NONE; PLAN `spec_B_ARG` |
| M08 | `dwmblocks-fast.c:102` | `#define B_PAD_LEFT(idx) (b_statuses[(idx)].pad_left)` | macro | macro | NONE; PLAN `spec_B_PAD_LEFT` |
| M09 | `dwmblocks-fast.c:103` | `#define B_PAD_RIGHT(idx) (b_statuses[(idx)].pad_right)` | macro | macro | NONE; PLAN `spec_B_PAD_RIGHT` |
| M10 | `dwmblocks-fast.c:105` | `#define B_SLEEP(idx) (b_sleeps[(idx)])` | macro | macro | NONE; PLAN `spec_B_SLEEP` |
| M11 | `dwmblocks-fast.c:106` | `#define B_INTERVAL(idx) (b_intervals[(idx)])` | macro | macro | NONE; PLAN `spec_B_INTERVAL` |
| M12 | `dwmblocks-fast.c:107` | `#define B_TOSTATUS(idx) (b_tostatus_idxs[(idx)])` | macro | macro | NONE; PLAN `spec_B_TOSTATUS` |
| M13 | `dwmblocks-fast.c:108` | `#define B_STATUSBLOCKS_LEN(idx) (b_statusblocks_len[(idx)])` | macro | macro | NONE; PLAN `spec_B_STATUSBLOCKS_LEN` |
| M14 | `dwmblocks-fast.c:109` | `#define B_SIGNAL(idx) (b_signals[(idx)])` | macro | macro | NONE; PLAN `spec_B_SIGNAL` |

## 2. `dwmblocks-fast.h`

| ID | Item (file:line) | Signature / definition | Scope | Category | Contract status |
|---|---|---|---|---|---|
| XH1 | `dwmblocks-fast.h:4` | `extern unsigned int g_time;` | extern declaration | decl | NONE; no second anchor — same entity as `spec_g_time`, contract pasted at `dwmblocks-fast.c:58` |

No function definitions exist in this header. It is included by `blocks/disk.c` and `blocks/ram.c` for the coarse `g_time` cache key.

## 3. `macros.h`

| ID | Item (file:line) | Signature / definition | Scope | Category | Contract status |
|---|---|---|---|---|---|
| MH01 | `macros.h:33`/`35` | `#define DBG(x) x` (`DEBUG`) / empty | macro | macro | NONE; PLAN `spec_DBG` |
| MH02 | `macros.h:38` | `#define DIE(x) do { if (errno) perror("errno error:"); assert(0); x; } while (0)` | macro | macro | NONE; PLAN `spec_DIE` |
| MH03 | `macros.h:46` | `#define DIE_DO(x) do { x; if (errno) perror("errno error:"); assert(0); } while (0)` | macro | macro | NONE; PLAN `spec_DIE_DO` |
| MH04 | `macros.h:55`/`57`/`59` | `#define HAS_BUILTIN(name) __glibc_has_builtin(name)` / `__has_builtin(name)` / `0` | macro | macro | NONE; PLAN `spec_HAS_BUILTIN` |
| MH05 | `macros.h:63`/`66`/`69` | `#define likely(x) __glibc_likely(x)` / `__builtin_expect((x), 1)` / `(x)` | macro | macro | NONE; PLAN `spec_likely` |
| MH06 | `macros.h:64`/`67`/`70` | `#define unlikely(x) __glibc_unlikely(x)` / `__builtin_expect((x), 0)` / `(x)` | macro | macro | NONE; PLAN `spec_unlikely` |
| MH07 | `macros.h:73` | `#define ATTR_INLINE __inline` / `inline` / empty | macro | macro | NONE; PLAN `spec_ATTR_INLINE` |
| MH08 | `macros.h:84`/`86`/`88` | `#define HAS_ATTRIBUTE(attr) __glibc_has_attribute(attr)` / `__has_attribute(attr)` / `0` | macro | macro | NONE; PLAN `spec_HAS_ATTRIBUTE` |
| MH09 | `macros.h:92`/`94`/`96` | `#define ATTR_MAYBE_UNUSED __attribute_maybe_unused__` / `__attribute__((__unused__))` / empty | macro | macro | NONE; PLAN `spec_ATTR_MAYBE_UNUSED` |
| MH10 | `macros.h:99` | `#define MAX(x, y) (((x) > (y)) ? (x) : (y))` | macro | macro | NONE; PLAN `spec_MAX` |
| MH11 | `macros.h:100` | `#define MIN(x, y) (((x) < (y)) ? (x) : (y))` | macro | macro | NONE; PLAN `spec_MIN` |
| MH12 | `macros.h:101` | `#define S_LEN(s) (sizeof(s) - 1)` | macro | macro | NONE; PLAN `spec_S_LEN` |
| MH13 | `macros.h:102` | `#define S_LITERAL(s) s, S_LEN(s)` | macro | macro | NONE; PLAN `spec_S_LITERAL` |
| MH14 | `macros.h:103` | `#define LEN(a) (sizeof(a) / sizeof((a)[0]))` | macro | macro | NONE; PLAN `spec_LEN` |
| MH15 | `macros.h:106`/`108` | `#define XGLIBC_PREREQ(maj, min) __GLIBC_PREREQ(maj, min)` / `((__GLIBC__ << 16) + __GLIBC_MINOR__ >= ((maj) << 16) + (min))` | macro | macro | NONE; PLAN `spec_XGLIBC_PREREQ` |
| MH16 | `macros.h:138` | `#define io_fileno(stream) fileno(stream)` | macro | macro | NONE; PLAN `spec_io_fileno` |
| MH17 | `macros.h:26` | `#define ASSERT_FUNC __ASSERT_FUNCTION` / `__func__` | macro | macro | NONE; PLAN `spec_ASSERT_FUNC` |
| MH18 | `macros.h:113`–`151` | grouped feature gates: `HAVE_POPEN`, `HAVE_PCLOSE`, `HAVE_FILENO`, `HAVE_STPCPY`, `HAVE_MEMMEM`, `HAVE_MEMRCHR`, `HAVE_STRCHRNUL`, `HAVE_WMEMPCPY`, `HAVE_MEMPCPY`, `HAVE_STRCASESTR`, `HAVE_PROCFS`, `HAVE_SYSINFO`, `HAVE_SYSFS`, `HAVE_PROCFS_PID_COMM`, `HAVE_POWERCAP` | macro | config | NONE; PLAN `spec_macros_have_features` |

## 4. `utils.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| U01 | `utils.h:27` | `static ATTR_MAYBE_UNUSED char *u_ulltoa_p(unsigned long long num, char *buf)` | static | util | NONE; PLAN `spec_u_ulltoa_p` |
| U02 | `utils.h:45` | `static ATTR_MAYBE_UNUSED char *u_utoa_p(unsigned int num, char *buf)` | static | util | NONE; PLAN `spec_u_utoa_p` |
| U03 | `utils.h:51` | `static ATTR_MAYBE_UNUSED char *u_utoa_le2_p(unsigned int num, char *buf)` | static | util | NONE; PLAN `spec_u_utoa_le2_p` |
| U04 | `utils.h:67` | `static ATTR_MAYBE_UNUSED char *u_utoa_le3_p(unsigned int num, char *buf)` | static | util | NONE; PLAN `spec_u_utoa_le3_p` |
| U05 | `utils.h:94` | `static ATTR_INLINE int u_isdigit(int c)` | static inline | util | NONE; PLAN `spec_u_isdigit` |
| U06 | `utils.h:100` | `static ATTR_MAYBE_UNUSED unsigned long long u_strtoull10(const char *p, const char **endp)` | static | util | NONE; PLAN `spec_u_strtoull10` |
| U07 | `utils.h:111` | `static ATTR_INLINE unsigned int u_strtou10(const char *p, const char **endp)` | static inline | util | NONE; PLAN `spec_u_strtou10` |
| U08 | `utils.h:117` | `static ATTR_INLINE unsigned long long u_atoull10(const char *p)` | static inline | util | NONE; PLAN `spec_u_atoull10` |
| U09 | `utils.h:124` | `static ATTR_INLINE unsigned int u_atou10(const char *p)` | static inline | util | NONE; PLAN `spec_u_atou10` |
| U10 | `utils.h:130` | `static ATTR_INLINE char *u_stpcpy_len(char *dst, const char *src, size_t n)` | static inline | util | NONE; PLAN `spec_u_stpcpy_len` |
| U11 | `utils.h:144` | `static ATTR_INLINE char *u_mempcpy(char *dst, const char *src, size_t n)` | static inline | util | NONE; PLAN `spec_u_mempcpy` |
| U12 | `utils.h:156` | `static ATTR_INLINE char *u_stpcpy(char *dst, const char *src)` | static inline | util | NONE; PLAN `spec_u_stpcpy` |
| U13 | `utils.h:169` | `static ATTR_INLINE char *u_strstr_len(const char *hs, size_t hs_len, const char *ne, size_t ne_len)` | static inline | util | NONE; PLAN `spec_u_strstr_len` |
| U14 | `utils.h:188` | `static ATTR_MAYBE_UNUSED unsigned long long u_humanize(unsigned long long *size)` | static | util | NONE; PLAN `spec_u_humanize` |
| U15 | `utils.h:219` | `static ATTR_MAYBE_UNUSED char *u_write_humanized(char *dst, unsigned long long size)` | static | util | NONE; PLAN `spec_u_write_humanized` |
| UC1 | `utils.h:180` | `#define U_KIB 1024ULL`; `U_MIB`, `U_GIB`, `U_TIB`, `U_PIB`, `U_EIB` derived | macro | config | NONE; PLAN `spec_U_units` |

## 5. `path.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| P01 | `path.h:44` | `static char *path_sysfs_resolve(const char *filename)` | static | path | NONE; PLAN `spec_path_sysfs_resolve` |

## 6. `blocks-struct.h` and `blocks.h`

| ID | Item (file:line) | Signature / definition | Scope | Category | Contract status |
|---|---|---|---|---|---|
| T02 | `blocks-struct.h:22` | `typedef struct { char *(*func)(char *, unsigned int, const char *, unsigned short *); const char *arg; const char *pad_left; const char *pad_right; unsigned short interval; const unsigned char signal; unsigned char internal_tostatus_idx; } g_block_ty;` | type | type | NONE; PLAN `spec_g_block_ty` |
| G28 | `blocks.h:40` | `static ATTR_MAYBE_UNUSED g_block_ty g_blocks[] = { ... };` (entries at lines 62–122) | static object | config | NONE; PLAN `spec_g_blocks` |

## 7. `blocks/audio-alsa.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A01 | `blocks/audio-alsa.c:48` | `void b_audio_alsa_cleanup_one(b_audio_alsa_ty *audio_alsa)` | extern | block | NONE; PLAN `spec_b_audio_alsa_cleanup_one` |
| A02 | `blocks/audio-alsa.c:62` | `void b_audio_alsa_cleanup(void)` | extern | block | NONE; PLAN `spec_b_audio_alsa_cleanup` |
| A03 | `blocks/audio-alsa.c:69` | `void b_audio_alsa_err(void)` | extern | block | NONE; PLAN `spec_b_audio_alsa_err` |
| A04 | `blocks/audio-alsa.c:77` | `int b_audio_alsa_init_internal(b_audio_alsa_ty *audio_alsa, const char *card, int playback_or_capture)` | extern | block | NONE; PLAN `spec_b_audio_alsa_init_internal` |
| A05 | `blocks/audio-alsa.c:115` | `int b_audio_alsa_init(b_audio_alsa_ty *audio_alsa)` | extern | block | NONE; PLAN `spec_b_audio_alsa_init` |
| A06 | `blocks/audio-alsa.c:123` | `int b_read_audio_alsa_vol(b_audio_alsa_ty *audio_alsa)` | extern | block | NONE; PLAN `spec_b_read_audio_alsa_vol` |
| A07 | `blocks/audio-alsa.c:146` | `int b_read_audio_alsa_muted(b_audio_alsa_ty *audio_alsa)` | extern | block | NONE; PLAN `spec_b_read_audio_alsa_muted` |
| A08 | `blocks/audio-alsa.c:170` | `int b_read_mic_vol(void)` | extern | block | NONE; PLAN `spec_b_read_mic_vol` |
| A09 | `blocks/audio-alsa.c:176` | `int b_read_speaker_vol(void)` | extern | block | NONE; PLAN `spec_b_read_speaker_vol` |
| A10 | `blocks/audio-alsa.c:182` | `int b_read_mic_muted(void)` | extern | block | NONE; PLAN `spec_b_read_mic_muted` |
| A11 | `blocks/audio-alsa.c:188` | `int b_read_speaker_muted(void)` | extern | block | NONE; PLAN `spec_b_read_speaker_muted` |
| AM01 | `blocks/audio-alsa.c:27` | `#define B_AUDIO_ALSA_PLAYBACK 1` | macro | config | NONE; PLAN `spec_B_AUDIO_ALSA_PLAYBACK` |
| AM02 | `blocks/audio-alsa.c:28` | `#define B_AUDIO_ALSA_CAPTURE 2` | macro | config | NONE; PLAN `spec_B_AUDIO_ALSA_CAPTURE` |
| AT01 | `blocks/audio-alsa.c:30` | `typedef struct { const char *card; const char *selem_name; snd_mixer_t *handle; snd_mixer_selem_id_t *sid; snd_mixer_elem_t *elem; long min_vol, max_vol, curr_vol; int ret; int init; int playback_or_capture; int has_mute; int last_vol; int last_muted; } b_audio_alsa_ty;` | type | type | NONE; PLAN `spec_b_audio_alsa_ty` |
| AG01 | `blocks/audio-alsa.c:44` | `b_audio_alsa_ty b_audio_alsa_speaker = { .card = "default", .selem_name = "Master", .playback_or_capture = B_AUDIO_ALSA_PLAYBACK };` | extern object | state | NONE; PLAN `spec_b_audio_alsa_speaker` |
| AG02 | `blocks/audio-alsa.c:45` | `b_audio_alsa_ty b_audio_alsa_mic = { .card = "default", .selem_name = "Capture", .playback_or_capture = B_AUDIO_ALSA_CAPTURE };` | extern object | state | NONE; PLAN `spec_b_audio_alsa_mic` |

`blocks/audio-alsa.h:28`–`35` contains prototypes for A08–A11 only; those contracts are pasted at the definitions.

## 8. `blocks/audio.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A12 | `blocks/audio.c:28` | `char *b_write_speaker_vol(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_speaker_vol` |
| A13 | `blocks/audio.c:54` | `char *b_write_mic_vol(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_mic_vol` |
| A14 | `blocks/audio.c:83` | `char *b_write_mic_exists(char *dst, unsigned int dst_size, const char *name, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_mic_exists` |

## 9. `blocks/cat.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A15 | `blocks/cat.c:26` | `char *b_write_cat(char *dst, unsigned int dst_size, const char *filename, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_cat` |

## 10. `blocks/cpu.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A16 | `blocks/cpu.c:41` | `static int b_cpu_init(const char *filename)` | static | block | NONE; PLAN `spec_b_cpu_init` |
| A17 | `blocks/cpu.c:54` | `static int b_read_cpu_usage(void)` | static | block | NONE; PLAN `spec_b_read_cpu_usage` |
| A18 | `blocks/cpu.c:100` | `unsigned long long b_cpu_energy_diff(unsigned long long curr, unsigned long long prev, unsigned long long max_range_uj)` | extern | block | NONE; PLAN `spec_b_cpu_energy_diff` |
| A19 | `blocks/cpu.c:106` | `static int b_read_cpu_usage_power(void)` | static | block | NONE; PLAN `spec_b_read_cpu_usage_power` |
| A20 | `blocks/cpu.c:155` | `char *b_write_cpu_usage(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_cpu_usage` |
| A21 | `blocks/cpu.c:171` | `char *b_write_cpu_usage_power(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_cpu_usage_power` |
| A22 | `blocks/cpu.c:188` | `char *b_write_cpu_temp(char *dst, unsigned int dst_size, const char *temp_file, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_cpu_temp` |
| AM03 | `blocks/cpu.c:31` | `#define SIZE_T_MAX_DIGITS 20` | macro | config | NONE; PLAN `spec_SIZE_T_MAX_DIGITS` |
| AT02 | `blocks/cpu.c:46` | `typedef struct { unsigned long long user, nice, system, idle, iowait, irq, softirq; unsigned long long time; unsigned long long cpu_time; } time_ty;` | type | type | NONE; PLAN `spec_time_ty` |
| AG03 | `blocks/cpu.c:33` | `static int fd_cpu_usage = -1;` | static object | state | NONE; PLAN `spec_fd_cpu_usage` |
| AG04 | `blocks/cpu.c:34` | `static int fd_cpu_usage_power = -1;` | static object | state | NONE; PLAN `spec_fd_cpu_usage_power` |
| AG05 | `blocks/cpu.c:35` | `static int fd_cpu_temp = -1;` | static object | state | NONE; PLAN `spec_fd_cpu_temp` |
| AG06 | `blocks/cpu.c:51` | `static time_ty last;` | static object | state | NONE; PLAN `spec_last_cpu` |
| AG07 | `blocks/cpu.c:92` | `static unsigned long long last_energy;` | static object | state | NONE; PLAN `spec_last_energy` |
| AG08 | `blocks/cpu.c:93` | `static unsigned long long energy_max_range;` | static object | state | NONE; PLAN `spec_energy_max_range` |
| AG09 | `blocks/cpu.c:94` | `static struct timespec last_clock;` | static object | state | NONE; PLAN `spec_last_clock` |

## 11. `blocks/disk.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A23 | `blocks/disk.c:35` | `static int b_fd_init(const char *file, int *fdp)` | static | block | NONE; PLAN `spec_b_fd_init` |
| A24 | `blocks/disk.c:43` | `static int b_mountpoint_getfd(const char *mountpoint)` | static | block | NONE; PLAN `spec_b_mountpoint_getfd` |
| A25 | `blocks/disk.c:53` | `static int b_read_statvfs(const char *mountpoint, struct statvfs *sfs)` | static | block | NONE; PLAN `spec_b_read_statvfs` |
| A26 | `blocks/disk.c:73` | `unsigned int b_read_disk_usage_percent(const char *mountpoint)` | extern | block | NONE; PLAN `spec_b_read_disk_usage_percent` |
| A27 | `blocks/disk.c:84` | `char *b_write_disk_usage_free(char *dst, unsigned int dst_size, const char *mountpoint, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_disk_usage_free` |
| A28 | `blocks/disk.c:94` | `char *b_write_disk_usage_percent(char *dst, unsigned int dst_size, const char *mountpoint, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_disk_usage_percent` |
| AG10 | `blocks/disk.c:28` | `static struct statvfs b_statvfs;` | static object | state | NONE; PLAN `spec_b_statvfs` |
| AG11 | `blocks/disk.c:29` | `static const char *b_mountpoint;` | static object | state | NONE; PLAN `spec_b_mountpoint` |
| AG12 | `blocks/disk.c:30` | `static unsigned int b_statvfs_time = (unsigned int)-1;` | static object | state | NONE; PLAN `spec_b_statvfs_time` |
| AG13 | `blocks/disk.c:31` | `static int b_mountpoint_root_fd = -1;` | static object | state | NONE; PLAN `spec_b_mountpoint_root_fd` |
| AG14 | `blocks/disk.c:32` | `static int b_mountpoint_home_fd = -1;` | static object | state | NONE; PLAN `spec_b_mountpoint_home_fd` |

## 12. `blocks/gpu-nvidia.c` / `gpu.h` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A29 | `blocks/gpu-nvidia.c:63` | `void b_gpu_cleanup(void)` | extern | block | NONE; PLAN `spec_b_gpu_cleanup` |
| A30 | `blocks/gpu-nvidia.c:72` | `void b_gpu_err(void)` | extern | block | NONE; PLAN `spec_b_gpu_err` |
| A31 | `blocks/gpu-nvidia.c:80` | `static ATTR_INLINE nvmlReturn_t b_gpu_nvmlDeviceGetTemperature(nvmlDevice_t dev, nvmlTemperatureSensors_t sensorType, unsigned int *temp)` | static inline | block | NONE; PLAN `spec_b_gpu_nvmlDeviceGetTemperature` |
| A32 | `blocks/gpu-nvidia.c:95` | `void b_gpu_init(void)` | extern | block | NONE; PLAN `spec_b_gpu_init` |
| A33 | `blocks/gpu-nvidia.c:115` | `static ATTR_INLINE unsigned int b_gpu_read_temp(nvmlDevice_t dev, unsigned int *temp)` | static inline | block | NONE; PLAN `spec_b_gpu_read_temp` |
| A34 | `blocks/gpu-nvidia.c:124` | `static ATTR_INLINE unsigned int b_gpu_read_usage(nvmlDevice_t dev, nvmlUtilization_t *utilization)` | static inline | block | NONE; PLAN `spec_b_gpu_read_usage` |
| A35 | `blocks/gpu-nvidia.c:133` | `static ATTR_INLINE unsigned int b_gpu_read_usage_vram(nvmlDevice_t dev, nvmlMemory_t *memory)` | static inline | block | NONE; PLAN `spec_b_gpu_read_usage_vram` |
| A36 | `blocks/gpu-nvidia.c:142` | `static ATTR_INLINE unsigned int b_gpu_read_usage_power(nvmlDevice_t dev, unsigned int *power)` | static inline | block | NONE; PLAN `spec_b_gpu_read_usage_power` |
| A37 | `blocks/gpu-nvidia.c:159` | `static ATTR_INLINE char *b_write_gpus(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval, b_gpus_ty mon_type, unsigned int max_digits)` | static inline | block | NONE; PLAN `spec_b_write_gpus` |
| A38 | `blocks/gpu-nvidia.c:194` | `char *b_write_gpu_temp(char *dst, unsigned int dst_size, const char *temp_file, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_gpu_temp` |
| A39 | `blocks/gpu-nvidia.c:211` | `char *b_write_gpu_usage(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_gpu_usage` |
| A40 | `blocks/gpu-nvidia.c:217` | `char *b_write_gpu_usage_vram(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_gpu_usage_vram` |
| A41 | `blocks/gpu-nvidia.c:223` | `char *b_write_gpu_usage_power(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_gpu_usage_power` |
| AT03 | `blocks/gpu-nvidia.c:37` | `typedef struct { nvmlDevice_t dev; unsigned int temp; unsigned int power; nvmlUtilization_t utilization; nvmlMemory_t memory; } b_gpu_mon_ty;` | type | type | NONE; PLAN `spec_b_gpu_mon_ty` |
| AT04 | `blocks/gpu-nvidia.c:45` | `typedef struct { b_gpu_mon_ty *buf; nvmlReturn_t ret; unsigned int deviceCount; int init; } b_gpu_ty;` | type | type | NONE; PLAN `spec_b_gpu_ty` |
| AT05 | `blocks/gpu-nvidia.c:53` | `typedef enum { B_GPU_MON_TEMP = 0, B_GPU_MON_USAGE, B_GPU_MON_VRAM, B_GPU_MON_POWER_USAGE } b_gpus_ty;` | type | type | NONE; PLAN `spec_b_gpus_ty` |
| AG15 | `blocks/gpu-nvidia.c:51` | `b_gpu_ty b_gpu;` | extern object | state | NONE; PLAN `spec_b_gpu` |
| AG16 | `blocks/gpu-nvidia.c:60` | `int b_gpu_temp_fd = -1;` | extern object | state | NONE; PLAN `spec_b_gpu_temp_fd` |
| AM04 | `blocks/gpu-nvidia.c:25` | `#define NVML_HEADER "/opt/cuda/include/nvml.h"` | macro | config | NONE; PLAN `spec_NVML_HEADER` |

`blocks/gpu.h:24`–`26` includes `gpu-nvidia.h` under `USE_CUDA`; no definitions. `blocks/gpu-nvidia.h:29` also declares `b_write_gpu_all` (see X02).

## 13. `blocks/obs.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A42 | `blocks/obs.c:28` | `char *b_write_obs(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval, const char *proc_name, unsigned int proc_name_len, unsigned int *pid_cache, unsigned int proc_interval, const char *proc_icon_on, const char *proc_icon_off)` | extern | block | NONE; PLAN `spec_b_write_obs` |
| A43 | `blocks/obs.c:73` | `char *b_write_obs_on(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_obs_on` |
| A44 | `blocks/obs.c:79` | `char *b_write_obs_recording(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_obs_recording` |
| AG17 | `blocks/obs.c:24` | `unsigned int b_obs_recording_pid;` | extern object | state | NONE; PLAN `spec_b_obs_recording_pid` |
| AG18 | `blocks/obs.c:25` | `unsigned int b_obs_open_pid;` | extern object | state | NONE; PLAN `spec_b_obs_open_pid` |

## 14. `blocks/procfs.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A45 | `blocks/procfs.c:34` | `static char *value_get(const char *procfs_buf, unsigned int procfs_buf_len, const char *key, unsigned int key_len, int delimiter)` | static | block | NONE; PLAN `spec_value_get` |
| A46 | `blocks/procfs.c:50` | `char *b_proc_value_get(const char *procfs_buf, unsigned int procfs_buf_len, const char *key, unsigned int key_len, int delimiter)` | extern | block | NONE; PLAN `spec_b_proc_value_get` |
| A47 | `blocks/procfs.c:63` | `unsigned long long b_proc_value_getull(const char *procfs_buf, unsigned int procfs_buf_len, const char *key, unsigned int key_len, int delimiter, int space)` | extern | block | NONE; PLAN `spec_b_proc_value_getull` |
| A48 | `blocks/procfs.c:75` | `unsigned int b_proc_read_filefd(char *dst, unsigned int dst_size, int fd)` | extern | block | NONE; PLAN `spec_b_proc_read_filefd` |
| A49 | `blocks/procfs.c:87` | `unsigned int b_proc_read_file(char *dst, unsigned int dst_size, const char *filename)` | extern | block | NONE; PLAN `spec_b_proc_read_file` |
| A50 | `blocks/procfs.c:108` | `void b_proc_pid_path(char *dst, unsigned int pid, const char *suffix, unsigned int suffix_len)` | extern | block | NONE; PLAN `spec_b_proc_pid_path` |
| A51 | `blocks/procfs.c:116` | `int b_proc_name_match(const char *proc_buf, unsigned int proc_buf_sz, const char *proc_name, unsigned int proc_name_len)` | extern | block | NONE; PLAN `spec_b_proc_name_match` |
| A52 | `blocks/procfs.c:135` | `int b_proc_exist_at(const char *proc_name, unsigned int proc_name_len, const char *pid_status_path)` | extern | block | NONE; PLAN `spec_b_proc_exist_at` |
| A53 | `blocks/procfs.c:158` | `int b_proc_iter_next(struct b_proc_iter *iter, const char **key, unsigned int *key_len, const char **val, unsigned int *val_len, int delimiter)` | extern | block | NONE; PLAN `spec_b_proc_iter_next` |
| A54 | `blocks/procfs.c:198` | `unsigned int b_proc_exist(const char *proc_name, unsigned int proc_name_len)` | extern | block | NONE; PLAN `spec_b_proc_exist` |
| A55 | `blocks/procfs.h:49` | `static ATTR_INLINE void b_proc_iter_init(struct b_proc_iter *iter, const char *buf, unsigned int len)` | static inline | block | NONE; PLAN `spec_b_proc_iter_init` |
| AT06 | `blocks/procfs.h:43` | `struct b_proc_iter { const char *pos; const char *end; };` | type | type | NONE; PLAN `spec_b_proc_iter` |
| AM05 | `blocks/procfs.h:26` | `#define B_PAGE_SIZE 4096` | macro | config | NONE; PLAN `spec_B_PAGE_SIZE` |

## 15. `blocks/ram.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A56 | `blocks/ram.c:39` | `static int b_ram_init(const char *filename)` | static | block | NONE; PLAN `spec_b_ram_init` |
| A57 | `blocks/ram.c:48` | `static int b_meminfo_read(char *meminfo, unsigned int meminfo_sz)` | static | block | NONE; PLAN `spec_b_meminfo_read` |
| A58 | `blocks/ram.c:65` | `static int b_read_ram_usage_percent(void)` | static | block | NONE; PLAN `spec_b_read_ram_usage_percent` |
| A59 | `blocks/ram.c:98` | `static unsigned long long b_read_ram_usage_available(void)` | static | block | NONE; PLAN `spec_b_read_ram_usage_available` |
| A60 | `blocks/ram.c:110` | `char *b_write_ram_usage_percent(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_ram_usage_percent` |
| A61 | `blocks/ram.c:124` | `char *b_write_ram_usage_available(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_ram_usage_available` |
| AG19 | `blocks/ram.c:33` | `static int fd_ram = -1;` | static object | state | NONE; PLAN `spec_fd_ram` |
| AG20 | `blocks/ram.c:34` | `static char b_meminfo[B_PAGE_SIZE + 1];` | static object | state | NONE; PLAN `spec_b_meminfo` |
| AG21 | `blocks/ram.c:35` | `static unsigned int b_meminfo_time = (unsigned int)-1;` | static object | state | NONE; PLAN `spec_b_meminfo_time` |
| AG22 | `blocks/ram.c:36` | `static unsigned int b_meminfo_sz;` | static object | state | NONE; PLAN `spec_b_meminfo_sz` |

## 16. `blocks/shell.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A62 | `blocks/shell.c:29` | `char *b_write_shell(char *dst, unsigned int dst_size, const char *cmd, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_shell` |

## 17. `blocks/temp.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A63 | `blocks/temp.c:32` | `static char *b_write_temp_placeholder(char *dst)` | static | block | NONE; PLAN `spec_b_write_temp_placeholder` |
| A64 | `blocks/temp.c:41` | `static char *b_temp_format(char *dst, int read_sz)` | static | block | NONE; PLAN `spec_b_temp_format` |
| A65 | `blocks/temp.c:55` | `static inline char *b_write_tempfd_internal(char *dst, unsigned int dst_size, int fd)` | static inline | block | NONE; PLAN `spec_b_write_tempfd_internal` |
| A66 | `blocks/temp.c:63` | `char *b_write_temp_internal(char *dst, unsigned int dst_size, const char *temp_file)` | extern | block | NONE; PLAN `spec_b_write_temp_internal` |
| A67 | `blocks/temp.c:78` | `char *b_write_temp(char *dst, unsigned int dst_size, const char *temp_file, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_temp` |
| A68 | `blocks/temp.c:88` | `char *b_write_tempfd(char *dst, unsigned int dst_size, int fd, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_tempfd` |
| AM06 | `blocks/temp.c:26` | `#define B_TEMP_PLACEHOLDER "?"` | macro | config | NONE; PLAN `spec_B_TEMP_PLACEHOLDER` |

`blocks/temp.h:29` declares `b_read_temp(const char *temp_file)` — see X01.

## 18. `blocks/time.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A69 | `blocks/time.c:28` | `time_t b_time_init(void)` | extern | block | NONE; PLAN `spec_b_time_init` |
| A70 | `blocks/time.c:42` | `static struct tm *b_read_time(void)` | static | block | NONE; PLAN `spec_b_read_time` |
| A71 | `blocks/time.c:59` | `char *b_write_time(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_time` |
| A72 | `blocks/time.c:104` | `char *b_write_date(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_date` |
| AG23 | `blocks/time.c:25` | `static time_t utc_off = -1;` | static object | state | NONE; PLAN `spec_utc_off` |
| AG24 | `blocks/time.c:39` | `static struct tm g_tm;` | static object | state | NONE; PLAN `spec_g_tm_block` |

## 19. `blocks/webcam.c` / `.h`

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| A73 | `blocks/webcam.c:33` | `char *b_write_webcam_on(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval)` | extern | block | NONE; PLAN `spec_b_write_webcam_on` |

## 20. Declared but not defined (header-only prototypes)

| ID | Item (file:line) | Signature | Scope | Category | Contract status |
|---|---|---|---|---|---|
| X01 | `blocks/temp.h:29` | `int b_read_temp(const char *temp_file);` | decl-only | decl | NONE; PLAN `spec_b_read_temp` (declaration-side contract; no definition exists — flag for implementation/traceability) |
| X02 | `blocks/gpu-nvidia.h:29` | `char *b_write_gpu_all(char *dst, unsigned int dst_size, const char *unused, unsigned short *interval);` | decl-only | decl | NONE; PLAN `spec_b_write_gpu_all` (declaration-side contract; no definition exists — flag for implementation/traceability) |

---

## 21. Counts and cross-document consistency

| Group | Items |
|---|---|
| `dwmblocks-fast.c` function definitions | 29 (F01–F29) |
| `dwmblocks-fast.c` types/objects/macros | 1 type + 27 objects + 14 macros = 42 (T01, G01–G27, M01–M14) |
| `dwmblocks-fast.h` declaration alias | 1 (XH1, no new anchor) |
| `macros.h` macros | 18 (MH01–MH18) |
| `utils.h` functions + constants | 15 + 1 (U01–U15, UC1) |
| `path.h` function | 1 (P01) |
| `blocks-struct.h` / `blocks.h` | 1 type + 1 object (T02, G28) |
| `blocks/*.c` + `blocks/procfs.h` functions | 73 (A01–A73, including A55 in `procfs.h`) |
| `blocks/*.c` / `.h` types, objects, macros | 6 types + 24 objects + 6 macros = 36 (AT01–AT06, AG01–AG24, AM01–AM06) |
| Declared-only prototypes | 2 (X01, X02) |
| **Total inventory rows** | **29 + 42 + 1 + 18 + 16 + 1 + 2 + 73 + 36 + 2 = 220** |

`SPEC-ANALYSIS.md` contains one analysis entry per row (XH1 is analyzed together with G01 and cross-referenced). `SPEC-PLAN.md` contains one paste-ready block per anchorable row; XH1 is explicitly not anchorable because it is the same entity as G01.
