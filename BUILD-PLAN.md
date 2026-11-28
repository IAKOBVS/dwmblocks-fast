# BUILD-PLAN.md — dwmblocks-fast

## Scope

Planning only. This document defines the migration from GNU Make to `python3 build.py` generating `build.ninja`, with strict Python typing, ccache launcher integration, and preserved build/test behavior. No build files/source/tests are modified by this plan.

## Current Build Inventory

### Make entry points

| Target | Current behavior | Preserve |
|---|---|---|
| `all` | default; `options $(PROG_BIN) $(SCRIPTS)` | yes |
| `options` | prints CPPFLAGS/CFLAGS/LDFLAGS/CC | yes |
| `config` | prints disable-cuda/x11/alsa help | yes |
| `disable-cuda` | comments `USE_CUDA` in config.h and `LDFLAGS_CUDA` in config.mk | yes, but preserve dirty tree/user config rules |
| `disable-x11` | comments `USE_X11` and `LDFLAGS_X11` | yes |
| `disable-alsa` | comments `USE_ALSA` and `LDFLAGS_ALSA` | yes |
| `clean` | removes bin/scripts/objs/req objs/src objs/test objs and depfiles | yes; extend for ninja/py caches as requested by ignore/clean policy |
| `install` | chmod 755, mkdir prefix/bin, rsync/cp, setcap | yes |
| `uninstall` | removes installed prog and scripts | yes |
| `check` | builds test.o + test-run-bin, setcap, runs `tests/test-run`, removes test artifacts | yes; wrapper semantics improved by TEST-PLAN |
| `test-stress` | builds stress bin, runs wrapper | yes |
| `test-edge-cases` | builds edge bin, runs wrapper | yes |
| `test-time` | builds/runs time bin | yes |
| `test-status` | builds/runs status bin | yes |
| `test-all` | check + stress + edge + time + status | yes |
| `bench-blocks` | builds/runs bench with `BENCH_ROUNDS` | yes |

### Current flags and link inputs

- CFLAGS baseline: `-g -O2 -flto -Wpedantic -pedantic -Wall -Wextra -Wuninitialized -Wshadow -Warray-bounds -Wnull-dereference -Wformat -Wunused -Wwrite-strings` plus `CFLAGS_OPTIMIZE` from `config.mk` (default `-march=native`).
- CPPFLAGS from `config.mk` currently empty/commented; preserve support.
- LDFLAGS baseline: `$(LDFLAGS_OPTIMIZE) $(LDFLAGS_ALSA) $(LDFLAGS_X11) $(LDFLAGS_CUDA) $(LDFLAGS_FREEBSD) $(LDFLAGS_OPENBSD)` where optimize defaults to `-flto` and feature libs from config.
- `config.def.mk`/`config.mk` also contain `-lasound -lX11 -L/opt/cuda/lib64 -lnvidia-ml` in feature vars; preserve effective final link.
- Test bins link `$(OBJS) $(REQ) $(LDFLAGS)` except stress (only `-lrt`) and status/time/edge-cases per Makefile.

### Current config/generated behavior

- `config.h`, `blocks.h`, `config.mk` are user copies copied from `*.def.*` only if missing.
- `cpu-temp-file.generated.h` generated via `./getcpufile > $@`.
- `bin/dwmblocks-fast-*` generated via `./updatesig $(BIN) scripts/dwmblocks-fast-*`, depends on `config.h` and `updatesig`.
- `test.o` compiled from `dwmblocks-fast.c` with `-DTEST=1`.
- `test-status.c` includes `dwmblocks-fast.c` directly; link objects needed are block objs + req objs, not `dwmblocks-fast.o`.
- Depfiles are `-MMD -MP`.

## Dirty Tree / Preservation Rules

- **Do not overwrite user config files**: never regenerate `config.h`, `blocks.h`, `config.mk` if present. Only create missing files when an explicit `configure`/compat target requests it, and default build should fail with a clear message if required user config is missing rather than silently replacing.
- **Preserve dirty modifications**: current modified `blocks.h`, `blocks/obs.c`, `blocks/temp.c` must not be touched by build migration. Build scripts read them as-is.
- **No forced config regeneration**: `disable-*` commands in new build system must be opt-in subcommands and must refuse to run on dirty config files unless `--force` is explicitly passed; default behavior is dry-run/patch preview or explicit error. Plan default: require clean config file or `--allow-dirty-config-edit` to avoid accidental clobber.
- **Do not commit generated/untracked artifacts**: `bin/*`, `*.o`, `*.d`, `cpu-temp-file.generated.h`, `compile_commands.json`, `tests/*-bin`, `.cache`, `build.ninja`, `.ninja_*`, `__pycache__`, `.mypy_cache`.

## Python/Ninja Migration Design

### Entry point

`build.py` at repo root, executable via `python3 build.py <command> [args]`.

Recommended CLI (argparse, fully typed wrappers):

| Command | Purpose | Make mapping |
|---|---|---|
| `python3 build.py generate` | generate/regenerate `build.ninja` | implicit in all build targets |
| `python3 build.py build [target...]` | build Ninja targets (default all) | `make`, `make <obj>` |
| `python3 build.py options` | print resolved build options | `make options` |
| `python3 build.py config` | print config help | `make config` |
| `python3 build.py disable-cuda` | opt-in config.mk/config.h edit | `make disable-cuda` |
| `python3 build.py disable-x11` | opt-in edit | `make disable-x11` |
| `python3 build.py disable-alsa` | opt-in edit | `make disable-alsa` |
| `python3 build.py clean` | remove build artifacts | `make clean` |
| `python3 build.py install [--destdir ... --prefix ...]` | install bins/scripts | `make install` |
| `python3 build.py uninstall [...]` | uninstall | `make uninstall` |
| `python3 build.py check` | build+run check | `make check` |
| `python3 build.py test-stress` | build+run stress | `make test-stress` |
| `python3 build.py test-edge-cases` | build+run edge cases | `make test-edge-cases` |
| `python3 build.py test-time` | build+run time | `make test-time` |
| `python3 build.py test-status` | build+run status | `make test-status` |
| `python3 build.py test-all` | all correctness tests | `make test-all` |
| `python3 build.py bench-blocks [--rounds N]` | build+run bench | `make bench-blocks` |
| `python3 build.py typecheck` | run mypy | new, required by plan |
| `python3 build.py all` | alias for default build | `make all` |

### Typed argparse design

- No `Any`, no `type: ignore`, no untyped globals/defs.
- Use `argparse.ArgumentParser`/`_SubParsersAction[ArgumentParser]` wrappers with explicit return types.
- Define typed dataclasses/TypedDicts for parsed command options, e.g. `@dataclass(frozen=True) class BuildOptions: targets: tuple[str, ...]; verbose: bool; jobs: int | None`.
- Isolate unavoidable dynamic argparse attribute access behind narrow wrapper functions that return typed values after `isinstance` checks; wrappers contain no `Any`.
- Central command dispatch table: `Mapping[str, Callable[[CommandContext, object], int]]` with per-command typed option classes and explicit narrowing.

## Ninja Rule Layout

Generated `build.ninja` should be deterministic and minimal.

### Variables

- `cc = cc` (or detected `$CC` env override, preserving Make behavior)
- `cflags_optimize = -march=native` (from config.mk parsing/default)
- `ldflags_optimize = -flto`
- `cflags_base = -g -O2 -flto -Wpedantic -pedantic -Wall -Wextra -Wuninitialized -Wshadow -Warray-bounds -Wnull-dereference -Wformat -Wunused -Wwrite-strings`
- `cflags = $cflags_optimize $cflags_base`
- `cppflags =` (from config.mk)
- `ldflags = $ldflags_optimize $ldflags_alsa $ldflags_x11 $ldflags_cuda $ldflags_freebsd $ldflags_openbsd`
- `ccache = ccache` when available and enabled
- `cc_launcher = $ccache` or empty

### Rules

| Rule | Command | Notes |
|---|---|---|
| `cc_obj` | `$cc_launcher $cc -MMD -MT $out -MF $out.d $cflags $cppflags -c $in -o $out` | `depfile = $out.d`, `deps = gcc` |
| `cc_obj_test` | same but includes `-DTEST=1` and compiles `dwmblocks-fast.c` to `test.o` | preserve exact Make semantics |
| `link` | `$cc_launcher $cc $cflags $cppflags $in -o $out $ldflags` | keep flags order close to Make; verify |
| `link_nocache` | `$cc $cflags $cppflags $in -o $out $ldflags` | optional; default can still use launcher only for compile rules if desired, but simplest is launcher for cc invocations. Plan: **ccache launcher for compile rules**; link rules may omit launcher unless benchmarked harmless. |
| `generate_cpu_temp` | `./getcpufile > $out` | explicit generator rule |
| `generate_scripts` | `./updatesig $bin_dir scripts/dwmblocks-fast-*` | produces multiple outputs |
| `run_test` | `./$in` or wrapper command | for check/test targets as phony/console |

### Build edges

- `build cpu-temp-file.generated.h: generate_cpu_temp getcpufile`
- `build config.stamp: phony config.h blocks.h config.mk` (no copy; validation only)
- Compile edges for `OBJS`, `REQ`, `dwmblocks-fast.o`, `test.o`.
- `build bin/dwmblocks-fast: link dwmblocks-fast.o $OBJS $REQ | config.h blocks.h cpu-temp-file.generated.h ...headers`
- Script outputs: `build bin/dwmblocks-fast-audio-mute ...: generate_scripts config.h updatesig | scripts/...`
- Test bins: `tests/test-run-bin`, `tests/test-stress-bin`, `tests/test-edge-cases-bin`, `tests/test-time-bin`, `tests/test-status-bin`.
- Phony targets: `all`, `options`, `config`, `check`, `test-stress`, `test-edge-cases`, `test-time`, `test-status`, `test-all`, `bench-blocks`, `clean`, `install`, `uninstall`, `disable-cuda`, `disable-x11`, `disable-alsa`.

## ccache Strategy

- Detect `ccache` with `shutil.which("ccache")`; record boolean in build metadata.
- Default: enabled when found. CLI flags: `--ccache=auto|always|never` (default `auto`).
- Apply as compiler launcher for C compile rules: `ccache cc ... -c ...`.
- Do not wrap `./getcpufile`, `./updatesig`, install, or test runners.
- Keep link behavior deterministic; plan default is **no ccache on link commands** to avoid LTO/cache oddities, unless explicitly enabled by `--ccache-link` after validation.
- Print ccache status in `options`.

## mypy Strict Config

Add `mypy.ini`:

```ini
[mypy]
python_version = 3.14
files = build.py
strict = True
disallow_any_expr = True
disallow_any_explicit = True
disallow_untyped_globals = True
extra_checks = True
no_implicit_reexport = True
warn_unreachable = True
```

Policy:
- No `Any`, no `type: ignore`.
- Use `typing`/`collections.abc` precise types; `object` + narrowing where argparse/subprocess/json is dynamic.
- `subprocess.run` wrappers return typed `CompletedProcess[str]` or `CompletedProcess[bytes]` as needed.
- File path values typed as `pathlib.Path`.
- Command maps typed with Protocol/callable signatures.

## .gitignore / Ignore Rules

Update `.gitignore` to include generated Python/Ninja artifacts while preserving existing C/build ignores:

- `build.ninja`
- `.ninja_deps`
- `.ninja_log`
- `.ninja_*` (or explicit entries; explicit preferred over broad pattern)
- `__pycache__/`
- `.mypy_cache/`
- `.cache/` (already useful for clangd; confirm desired)
- `tests/build/` if adopted for logs/tmp bins

Do not ignore user config copies (`config.h`, `blocks.h`, `config.mk`) unless repo policy already dictates; currently they are tracked/untracked user files — preserve current behavior.

## Command-by-Command Mapping

| Make command | New command | Implementation notes |
|---|---|---|
| `make` / `make all` | `python3 build.py build` or `build all` | generate ninja then `ninja -v <targets>` |
| `make options` | `python3 build.py options` | print resolved flags, cc, ccache, ninja path |
| `make config` | `python3 build.py config` | print same help text/behavior |
| `make disable-cuda` | `python3 build.py disable-cuda` | opt-in, preserve dirty-tree guard |
| `make disable-x11` | `python3 build.py disable-x11` | same guard |
| `make disable-alsa` | `python3 build.py disable-alsa` | same guard |
| `make clean` | `python3 build.py clean` | remove Make clean set + ninja/py caches optionally; keep user configs |
| `make install` | `python3 build.py install` | rsync/cp fallback, chmod, setcap best-effort |
| `make uninstall` | `python3 build.py uninstall` | remove installed files |
| `make check` | `python3 build.py check` | build test-run-bin, run wrapper, assert stdout contract per TEST-PLAN |
| `make test-stress` | `python3 build.py test-stress` | build+run wrapper |
| `make test-edge-cases` | `python3 build.py test-edge-cases` | build+run wrapper |
| `make test-time` | `python3 build.py test-time` | build+run bin |
| `make test-status` | `python3 build.py test-status` | build+run bin |
| `make test-all` | `python3 build.py test-all` | run check, stress, edge, time, status |
| `make bench-blocks` | `python3 build.py bench-blocks --rounds N` | preserve BENCH_ROUNDS env/arg |

## Preservation Rules for User Config and Dirty Tree

1. **Read-only by default**: build/generate never writes `config.h`, `blocks.h`, `config.mk`.
2. **Explicit opt-in edits**: only `disable-*` subcommands may edit config files, and they must:
   - require explicit invocation;
   - print affected files;
   - refuse when file has uncommitted changes unless `--allow-dirty-config-edit`;
   - create `.bak` only with `--backup`;
   - preserve comments/format as much as possible.
3. **Missing config behavior**: if missing, command errors with "copy config.def.* manually" or runs `init-config` subcommand only when explicitly requested; never implicit overwrite.
4. **Generated file policy**: `cpu-temp-file.generated.h` may be regenerated because it is generated; `bin/*` regenerated; no user source edits.
5. **Dirty source files**: build plan assumes `blocks/obs.c`, `blocks/temp.c`, `blocks.h` may contain user work and must be compiled as-is.

## Verification Commands

Run after implementation (not during planning):

```sh
# type/build generation
python3 -m mypy --config-file mypy.ini
python3 build.py generate
python3 build.py options

# clean build
python3 build.py clean
python3 build.py build

# tests
python3 build.py check
python3 build.py test-stress
python3 build.py test-edge-cases
python3 build.py test-time
python3 build.py test-status
python3 build.py test-all
python3 build.py bench-blocks --rounds 3

# ninja direct sanity
ninja -n
ninja -v bin/dwmblocks-fast

# artifact hygiene
git status --short
```

Expected verification outcomes:
- mypy passes with strict config and no ignores/Any.
- Ninja regenerates deterministically; ccache used for compile rules when available.
- All preserved targets run through `build.py`.
- No user config overwrite; dirty user files untouched.
- Generated artifacts remain untracked/ignored.

## Risks / Notes

- `dwmblocks-fast.c` includes `config.h` first; Ninja deps must capture this.
- `test.o` has special `-DTEST=1` compile rule from same source; ensure separate output path and depfile.
- `updatesig` produces multiple outputs; model as Ninja multi-output edge or a stamp file to avoid repeated regeneration.
- `setcap` requires sudo and may be unavailable in CI; keep best-effort/non-fatal where current Make allows.
- X11/ALSA/CUDA link flags come from `config.mk`; build.py must parse or evaluate them faithfully, including commented/optional FreeBSD/OpenBSD lines.
- The repo currently has dirty source/config-like user files; migration must not normalize or revert them.
