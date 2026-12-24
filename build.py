#!/usr/bin/env python3
from __future__ import annotations

import argparse
import difflib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
from collections.abc import Callable, Iterable, Mapping, Sequence
from dataclasses import dataclass, field
from pathlib import Path
from typing import TypeVar, TypedDict, cast

BASE_CFLAGS: str = (
    "-g -O2 -flto -Wpedantic -pedantic -Wall -Wextra -Wuninitialized "
    "-Wshadow -Warray-bounds -Wnull-dereference -Wformat -Wunused -Wwrite-strings"
)
RELEASE_CFLAGS: str = ""
TEST_CFLAGS: str = "-DENABLE_ASSERTS"
BLOCK_SOURCES: tuple[str, ...] = (
    "blocks/cat.c",
    "blocks/time.c",
    "blocks/ram.c",
    "blocks/disk.c",
    "blocks/obs.c",
    "blocks/webcam.c",
    "blocks/audio-alsa.c",
    "blocks/audio.c",
    "blocks/gpu-nvidia.c",
    "blocks/cpu.c",
)
REQ_SOURCES: tuple[str, ...] = (
    "blocks/temp.c",
    "blocks/procfs.c",
    "blocks/shell.c",
)
HEADERS: tuple[str, ...] = (
    "config.h",
    "blocks.h",
    "cpu-temp-file.generated.h",
    "macros.h",
    "utils.h",
    "path.h",
    "dwmblocks-fast.h",
    "lib/binaryfs/binaryfs.h",
)
CONFIG_FILES: tuple[str, ...] = ("config.h", "blocks.h", "config.mk")
DISABLE_MACROS: Mapping[str, str] = {
    "cuda": "USE_CUDA",
    "x11": "USE_X11",
    "alsa": "USE_ALSA",
}
DISABLE_VARS: Mapping[str, str] = {
    "cuda": "LDFLAGS_CUDA",
    "x11": "LDFLAGS_X11",
    "alsa": "LDFLAGS_ALSA",
}
ASSIGN_RE: re.Pattern[str] = re.compile(
    r"^(?P<name>[A-Za-z_][A-Za-z0-9_]*)\s*(?P<op>\+=|\?=|:=|=)\s*(?P<value>.*)$"
)
VAR_REF_RE: re.Pattern[str] = re.compile(
    r"\$\((?P<name>[A-Za-z_][A-Za-z0-9_]*)\)"
)
LOCAL_C_INCLUDE_RE: re.Pattern[str] = re.compile(
    r'^[ \t]*#[ \t]*include[ \t]+"(?:\.\./)?(?P<include>[^"\n]+\.c)"', re.MULTILINE
)
TEST_ENGINE_STUB_RE: re.Pattern[str] = re.compile(
    r'^[ \t]*#[ \t]*include[ \t]+"test-engine-stubs\.h"', re.MULTILINE
)
SPEC_ANCHOR_RE: re.Pattern[str] = re.compile(r"@anchor\s+(spec_[A-Za-z0-9_]+)")
SPEC_SOURCE_SUFFIXES: frozenset[str] = frozenset((".c", ".h"))
SPEC_TEST_SUFFIXES: frozenset[str] = frozenset((".c", ".h"))
SPEC_SKIP_DIRS: frozenset[str] = frozenset(
    ("test", "tests", "__pycache__", ".cache", ".mypy_cache")
)
TEST_INCLUDE_FLAGS: str = "-I . -I test/include"
TEST_BUILD_DIR: str = "test/build"
GENERATED_DIR: str = "test/build/generated"
COVERAGE_BUILD_DIR: str = "test/build/coverage"
COVERAGE_CFLAGS: str = "-O0 -g -DENABLE_ASSERTS --coverage -DCOVERAGE=1 -ffunction-sections -fdata-sections"
COVERAGE_LDFLAGS_EXTRA: str = "-Wl,--gc-sections"
COVERAGE_EXIT_FLUSH_SOURCE: str = "test/support/coverage-exit-flush.c"
COVERAGE_CHILD_BIN_ENV: str = "DWM_BLOCKS_FAST_BIN"
GCOVR_TRACEFILE_FORMAT_VERSION: str = "0.14"
SANITIZER_BUILD_DIR: str = "test/build/asan-ubsan"
SANITIZER_CFLAGS: str = (
    "-O1 -g -DENABLE_ASSERTS -fno-omit-frame-pointer -fsanitize=address,undefined "
    "-ffunction-sections -fdata-sections"
)
SANITIZER_LDFLAGS_EXTRA: str = "-Wl,--gc-sections"
CLANG_TIDY_CHECKS: str = "-*,clang-analyzer-*"
COVERAGE_FILTERS: tuple[str, ...] = (
    r"dwmblocks-fast\.c$",
    r"dwmblocks-fast\.h$",
    r"blocks/",
    r"lib/",
    r"[^/]+\.h$",
)
COVERAGE_EXCLUDES: tuple[str, ...] = ("test/",)
# Explicit exemptions: each entry names a contract with no directly testable
# runtime unit. Reasons are printed by `spec-check --list-exemptions`.
SPEC_EXEMPTIONS: Mapping[str, str] = {
    "spec_ASSERT_FUNC": "compiler-provided assert macro; no runtime entity",
    "spec_ATTR_INLINE": "compiler attribute fallback; no runtime entity",
    "spec_ATTR_MAYBE_UNUSED": "compiler attribute fallback; no runtime entity",
    "spec_B_ASSERT": "assert wrapper; the disabled path is compile-time and the abort path mirrors tested DIE aborts",
    "spec_DBG": "debug-only macro compiled out of test binaries",
    "spec_DIE_DO": "internal fatal-error macro; DIE abort paths are tested",
    "spec_HAS_ATTRIBUTE": "preprocessor capability probe",
    "spec_HAS_BUILTIN": "preprocessor capability probe",
    "spec_HAVE_RT_SIGNALS": "platform feature gate fixed at compile time",
    "spec_XGLIBC_PREREQ": "preprocessor capability probe",
    "spec_macros_have_features": "platform compatibility gate fixed at compile time",
    "spec_b_audio_alsa_ty": "struct type; behavior tested through its functions",
    "spec_b_gpu_mon_ty": "enum type; behavior tested through its functions",
    "spec_b_gpu_ty": "struct type; behavior tested through its functions",
    "spec_b_gpus_ty": "enum type; behavior tested through its functions",
    "spec_time_ty": "struct type; behavior tested through its functions",
    "spec_b_read_temp": "declaration-only prototype with no definition to call",
    "spec_b_write_gpu_all": "declaration-only prototype with no definition to call",
    "spec_g_paths_sysfs_resolve": "thin wrapper; path_sysfs_resolve is tested directly",
}
T = TypeVar("T")


class BuildError(Exception):
    pass


@dataclass(frozen=True)
class TestSpec:
    name: str
    source: str
    binary: str
    runner: str | None
    link_inputs: tuple[str, ...]
    ldflags: str


@dataclass(frozen=True)
class ResolvedConfig:
    cc: str
    cppflags: str
    cflags: str
    compile_cflags: str
    ldflags: str
    dev: bool
    ccache_mode: str
    ccache_launcher: str
    link_launcher: str
    ccache_available: bool
    scripts: tuple[str, ...]
    tests: tuple[TestSpec, ...]
    test_inputs: tuple[str, ...]


@dataclass(frozen=True)
class NoOptions:
    pass


@dataclass(frozen=True)
class BuildOptions:
    targets: tuple[str, ...]
    jobs: int | None
    verbose: bool
    cc: str
    ccache_mode: str
    ccache_link: bool
    dev: bool


@dataclass(frozen=True)
class InstallOptions:
    destdir: str
    prefix: str


@dataclass(frozen=True)
class EditOptions:
    allow_dirty: bool
    backup: bool
    apply: bool


@dataclass(frozen=True)
class BenchOptions:
    rounds: int


@dataclass(frozen=True)
class SpecCheckOptions:
    list_exemptions: bool


@dataclass(frozen=True)
class CommandContext:
    root: Path
    cli: CliArgs


class CliArgs(argparse.Namespace):
    def __init__(self) -> None:
        super().__init__()
        self.command: str = ""
        self.targets: list[str] = []
        self.jobs: int | None = None
        self.verbose: bool = False
        self.cc: str = os.environ.get("CC", "cc")
        self.ccache_mode: str = "auto"
        self.ccache_link: bool = False
        self.destdir: str = ""
        self.prefix: str = "/usr/local"
        self.allow_dirty_config_edit: bool = False
        self.backup: bool = False
        self.apply: bool = False
        self.rounds: int = 11
        self.dev: bool = False
        self.list_exemptions: bool = False


def _default_jobs() -> int | None:
    raw = os.environ.get("JOBS")
    if raw is None:
        return None
    try:
        return int(raw)
    except ValueError:
        return None


def _default_rounds() -> int:
    raw = os.environ.get("BENCH_ROUNDS")
    if raw is None:
        return 11
    try:
        return int(raw)
    except ValueError:
        return 11


def _command_names() -> tuple[str, ...]:
    return (
        "generate",
        "build",
        "all",
        "options",
        "spec-check",
        "config",
        "init-config",
        "disable-cuda",
        "disable-x11",
        "disable-alsa",
        "clean",
        "install",
        "uninstall",
        "check",
        "test-stress",
        "test-edge-cases",
        "test-time",
        "test-status",
        "test-all",
        "bench-blocks",
        "bench-contract",
        "typecheck",
        "coverage",
        "safety",
        "asan-ubsan",
    )


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="build.py", description="Generate and drive the dwmblocks-fast Ninja build."
    )
    common = argparse.ArgumentParser(add_help=False)
    common.add_argument("--cc", default=os.environ.get("CC", "cc"))
    common.add_argument(
        "--ccache",
        dest="ccache_mode",
        choices=("auto", "always", "never"),
        default="auto",
    )
    common.add_argument("--ccache-link", action="store_true")
    common.add_argument(
        "--dev",
        action="store_true",
        help="opt-in dev profile: omit -flto and -march=native from compile flags",
    )
    common.add_argument(
        "--list-exemptions",
        action="store_true",
        help="spec-check: print the documented exemption list",
    )
    common.add_argument("-j", "--jobs", type=int, default=_default_jobs())
    common.add_argument("-v", "--verbose", action="store_true")
    common.add_argument("--destdir", default="")
    common.add_argument("--prefix", default="/usr/local")
    common.add_argument("--allow-dirty-config-edit", action="store_true")
    common.add_argument("--backup", action="store_true")
    common.add_argument("--apply", action="store_true")
    common.add_argument("--rounds", type=int, default=_default_rounds())
    subparsers = parser.add_subparsers(dest="command", required=True)
    for name in _command_names():
        subparser = subparsers.add_parser(name, parents=[common])
        subparser.set_defaults(command=name)
        if name in ("build", "all"):
            subparser.add_argument("targets", nargs="*")
    return parser


def _parse_cli(argv: Sequence[str]) -> CliArgs:
    cli = CliArgs()
    parsed = _build_parser().parse_args(list(argv), namespace=cli)
    if not isinstance(parsed, CliArgs):
        raise BuildError("invalid argument namespace")
    return parsed


def _as_options(value: object, kind: type[T]) -> T:
    if not isinstance(value, kind):
        raise BuildError("internal command option mismatch")
    return value


def _options_for(cli: CliArgs) -> object:
    if cli.command in ("build", "all"):
        return BuildOptions(
            targets=tuple(cli.targets),
            jobs=cli.jobs,
            verbose=cli.verbose,
            cc=cli.cc,
            ccache_mode=cli.ccache_mode,
            ccache_link=cli.ccache_link,
            dev=cli.dev,
        )
    if cli.command == "spec-check":
        return SpecCheckOptions(list_exemptions=cli.list_exemptions)
    if cli.command in ("install", "uninstall"):
        return InstallOptions(destdir=cli.destdir, prefix=cli.prefix)
    if cli.command.startswith("disable-"):
        return EditOptions(
            allow_dirty=cli.allow_dirty_config_edit,
            backup=cli.backup,
            apply=cli.apply,
        )
    if cli.command == "bench-blocks":
        return BenchOptions(rounds=cli.rounds)
    return NoOptions()


def _obj_path(source: str) -> str:
    return source[:-2] + ".o"


BLOCK_OBJS: tuple[str, ...] = tuple(_obj_path(source) for source in BLOCK_SOURCES)
REQ_OBJS: tuple[str, ...] = tuple(_obj_path(source) for source in REQ_SOURCES)


def _replace_var(match: re.Match[str], variables: Mapping[str, str]) -> str:
    groups = match.groupdict("")
    return variables.get(groups["name"], "")


def _expand_vars(value: str, variables: Mapping[str, str]) -> str:
    current = value
    for _ in range(16):
        def replace(match: re.Match[str]) -> str:
            return _replace_var(match, variables)

        expanded = VAR_REF_RE.sub(replace, current)
        if expanded == current:
            return expanded
        current = expanded
    return current


def _parse_make_vars(text: str) -> dict[str, str]:
    variables: dict[str, str] = {}
    for raw_line in text.splitlines():
        line = raw_line.split("#", 1)[0].strip()
        if not line:
            continue
        match = ASSIGN_RE.match(line)
        if match is None:
            continue
        groups = match.groupdict("")
        name = groups["name"]
        operator = groups["op"]
        value = _expand_vars(groups["value"].strip(), variables)
        previous = variables.get(name, "")
        if operator == "+=":
            variables[name] = f"{previous} {value}".strip()
        else:
            variables[name] = value
    return variables


def _included_c_objects(source: Path) -> frozenset[str]:
    text = source.read_text(encoding="utf-8", errors="replace")
    objects: set[str] = set()
    for match in LOCAL_C_INCLUDE_RE.finditer(text):
        included = match.groupdict("")["include"]
        if included.startswith("blocks/"):
            objects.add(_obj_path(included))
    return frozenset(objects)


def _uses_engine_stubs(source: Path) -> bool:
    text = source.read_text(encoding="utf-8", errors="replace")
    return TEST_ENGINE_STUB_RE.search(text) is not None


def _discover_scripts(root: Path) -> tuple[str, ...]:
    scripts_dir = root / "scripts"
    names = sorted(
        path.name for path in scripts_dir.glob("dwmblocks-fast-*") if path.is_file()
    )
    return tuple(f"bin/{name}" for name in names)


def _generated_runner_source(root: Path, slug: str) -> str:
    path = root / GENERATED_DIR / f"{slug}.c"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(f'#include "test/support/{slug}-runner.h"\n', encoding="utf-8")
    return path.relative_to(root).as_posix()


def _fixture_link_inputs(fixture: Path, slug: str) -> tuple[tuple[str, ...], str]:
    text = fixture.read_text(encoding="utf-8", errors="replace")
    included = {
        match.groupdict("")["include"]
        for match in LOCAL_C_INCLUDE_RE.finditer(text)
    }
    ldflags = "-lrt" if slug == "integration-signals" else ""
    if slug == "integration-signals" or "test-engine-stubs.h" in text:
        return (), ldflags
    excluded = {_obj_path(path) for path in included if path.startswith("blocks/")}
    return (
        tuple(obj for obj in (*BLOCK_OBJS, *REQ_OBJS) if obj not in excluded),
        ldflags,
    )


def _discover_tests(root: Path) -> tuple[tuple[TestSpec, ...], tuple[str, ...]]:
    support_dir = root / "test/support"
    runner_headers = sorted(support_dir.glob("*-runner.h"))
    specs: list[TestSpec] = []
    for header in runner_headers:
        slug = header.name[: -len("-runner.h")]
        source = _generated_runner_source(root, slug)
        fixture = support_dir / f"{slug}-fixture.h"
        link_inputs, ldflags = _fixture_link_inputs(fixture, slug)
        specs.append(
            TestSpec(
                name=slug,
                source=source,
                binary=f"{TEST_BUILD_DIR}/{slug}-bin",
                runner=None,
                link_inputs=link_inputs,
                ldflags=ldflags,
            )
        )
    inputs: list[str] = []
    for path in sorted((root / "test").rglob("*")):
        if path.is_file() and (path.suffix in (".c", ".h") or path.name == "test-run"):
            inputs.append(path.relative_to(root).as_posix())
    return tuple(specs), tuple(inputs)


def _validate_config(ctx: CommandContext) -> None:
    missing = [
        name for name in CONFIG_FILES if not (ctx.root / name).is_file()
    ]
    if missing:
        joined = ", ".join(missing)
        raise BuildError(
            f"missing user config file(s): {joined}; copy config.def.* manually "
            "or run 'python3 build.py init-config'"
        )


def _resolved_config(ctx: CommandContext) -> ResolvedConfig:
    config_path = ctx.root / "config.mk"
    if not config_path.is_file():
        raise BuildError(
            "missing config.mk; copy config.def.mk manually or run "
            "'python3 build.py init-config'"
        )
    variables = _parse_make_vars(config_path.read_text(encoding="utf-8"))
    cflags_optimize = variables.get("CFLAGS_OPTIMIZE", "")
    ldflags_optimize = variables.get("LDFLAGS_OPTIMIZE", "")
    ldparts = (
        ldflags_optimize,
        variables.get("LDFLAGS_ALSA", ""),
        variables.get("LDFLAGS_X11", ""),
        variables.get("LDFLAGS_CUDA", ""),
        variables.get("LDFLAGS_FREEBSD", ""),
        variables.get("LDFLAGS_OPENBSD", ""),
    )
    ccache_available = shutil.which("ccache") is not None
    mode = ctx.cli.ccache_mode
    if mode == "always":
        launcher = "ccache"
    elif mode == "never":
        launcher = ""
    elif ccache_available:
        launcher = "ccache"
    else:
        launcher = ""
    link_launcher = launcher if ctx.cli.ccache_link else ""
    cflags = " ".join(part for part in (cflags_optimize, BASE_CFLAGS) if part)
    # Dev profile changes compile flags only; the link rule keeps release flags.
    compile_cflags = (
        " ".join(
            part
            for part in cflags.split()
            if not part.startswith("-flto") and not part.startswith("-march=native")
        )
        if ctx.cli.dev
        else cflags
    )
    tests, test_inputs = _discover_tests(ctx.root)
    return ResolvedConfig(
        cc=ctx.cli.cc,
        cppflags=variables.get("CPPFLAGS", ""),
        cflags=cflags,
        compile_cflags=compile_cflags,
        ldflags=" ".join(part for part in ldparts if part),
        dev=ctx.cli.dev,
        ccache_mode=mode,
        ccache_launcher=launcher,
        link_launcher=link_launcher,
        ccache_available=ccache_available,
        scripts=_discover_scripts(ctx.root),
        tests=tests,
        test_inputs=test_inputs,
    )


def _option_args(config: ResolvedConfig) -> str:
    parts = [
        f"--cc {shlex.quote(config.cc)}",
        f"--ccache {config.ccache_mode}",
    ]
    if config.link_launcher:
        parts.append("--ccache-link")
    if config.dev:
        parts.append("--dev")
    return " ".join(parts)


def _ninja_lines(ctx: CommandContext, config: ResolvedConfig) -> list[str]:
    header_deps = " ".join(HEADERS)
    req_deps = " ".join(REQ_OBJS)
    block_link = " ".join((*BLOCK_OBJS, *REQ_OBJS))
    prog_link = " ".join(("dwmblocks-fast.o", *BLOCK_OBJS, *REQ_OBJS))
    scripts = config.scripts
    tests = config.tests
    test_deps = " ".join(config.test_inputs)
    regenerate_command = (
        "python3 build.py generate --dev" if config.dev else "python3 build.py generate"
    )
    lines = [
        "ninja_required_version = 1.11",
        f"cc = {shlex.quote(config.cc)}",
        "cppflags = " + config.cppflags,
        "cflags = " + config.cflags,
        "compile_cflags = " + config.compile_cflags,
        "release_cflags = " + RELEASE_CFLAGS,
        "ldflags = " + config.ldflags,
        "ldflags_rt = -lrt",
        f"testincludeflags = {TEST_INCLUDE_FLAGS}",
        f"generated_dir = {GENERATED_DIR}",
        f"test_build_dir = {TEST_BUILD_DIR}",
        "bin_dir = bin",
        f"cc_launcher = {config.ccache_launcher}",
        f"link_launcher = {config.link_launcher}",
        "outdir = .",
        "ldflags_extra =",
        "post_link = true",
        "extra_args =",
        "subcommand = options",
        "",
        "rule regenerate_ninja",
        f"  command = {regenerate_command}",
        "  description = REGENERATE build.ninja",
        "  generator = 1",
        "",
        "rule cc_obj",
        "  command = $cc_launcher $cc -MMD -MP -MT $out -MF $out.d $compile_cflags $release_cflags $cppflags $testincludeflags -c $src -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = CC $out",
        "",
        "rule cc_obj_test",
        f"  command = $cc_launcher $cc -DTEST=1 -MMD -MP -MT $out -MF $out.d $compile_cflags {TEST_CFLAGS} $cppflags $testincludeflags -c $src -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = CC $out",
        "",
        "rule link",
        "  command = mkdir -p $outdir && $link_launcher $cc $cflags $test_cflags $cppflags $testincludeflags $in -o $out $ldflags $ldflags_extra && $post_link",
        "  description = LINK $out",
        "",
        "rule link_bench",
        "  command = mkdir -p $test_build_dir && $cc $cflags $release_cflags $cppflags $testincludeflags $in -o $out",
        "  description = LINK $out",
        "",
        "rule generate_cpu_temp",
        "  command = ./getcpufile > $out",
        "  description = GENERATE $out",
        "",
        "rule generate_scripts",
        "  command = ./updatesig $bin_dir scripts/dwmblocks-fast-*",
        "  description = GENERATE SCRIPTS",
        "",
        "rule call_build_py",
        "  command = python3 build.py $subcommand $extra_args",
        "  description = BUILD.PY $subcommand",
        "",
        f"build build.ninja: regenerate_ninja build.py config.mk config.h blocks.h test scripts {test_deps}",
        "build config.stamp: phony " + " ".join(CONFIG_FILES),
    ]
    if not (ctx.root / "cpu-temp-file.generated.h").is_file():
        lines.append("build cpu-temp-file.generated.h: generate_cpu_temp getcpufile")
    for source, obj in zip(BLOCK_SOURCES, BLOCK_OBJS):
        lines.extend(
            [
                f"build {obj}: cc_obj {source} {header_deps} | {req_deps}",
                f"  src = {source}",
            ]
        )
    for source in REQ_SOURCES:
        obj = _obj_path(source)
        lines.extend(
            [
                f"build {obj}: cc_obj {source} {header_deps}",
                f"  src = {source}",
            ]
        )
    lines.extend(
        [
            f"build dwmblocks-fast.o: cc_obj dwmblocks-fast.c {header_deps} | {req_deps}",
            "  src = dwmblocks-fast.c",
        ]
    )
    lines.extend(
        [
            f"build test.o: cc_obj_test dwmblocks-fast.c {header_deps} "
            f"bin/dwmblocks-fast | {req_deps}",
            "  src = dwmblocks-fast.c",
        ]
    )
    lines.extend(
        [
            f"build bin/dwmblocks-fast: link {prog_link} | {header_deps}",
            "  outdir = bin",
            "  post_link = command -v setcap >/dev/null 2>&1 && sudo -n setcap cap_dac_read_search+ep bin/dwmblocks-fast 2>/dev/null || true",
        ]
    )
    if scripts:
        script_outputs = " ".join(scripts)
        script_inputs = " ".join(f"scripts/{Path(script).name}" for script in scripts)
        lines.append(
            f"build {script_outputs}: generate_scripts config.h updatesig | {script_inputs}"
        )
    for spec in tests:
        line_inputs = " ".join((spec.source, *spec.link_inputs))
        lines.append(f"build {spec.binary}: link {line_inputs} | {header_deps}")
        lines.append(f"  outdir = {TEST_BUILD_DIR}")
        lines.append(f"  test_cflags = {TEST_CFLAGS}")
        if spec.ldflags:
            lines.append(f"  ldflags = {spec.ldflags}")
    lines.extend(
        [
            f"build {TEST_BUILD_DIR}/check-bin: link test.o {block_link} | {header_deps}",
            f"  outdir = {TEST_BUILD_DIR}",
            f"  test_cflags = {TEST_CFLAGS}",
            f"  post_link = command -v setcap >/dev/null 2>&1 && sudo -n setcap cap_dac_read_search+ep {TEST_BUILD_DIR}/check-bin 2>/dev/null || true",
        ]
    )
    lines.append(
        f"build {TEST_BUILD_DIR}/bench-blocks-bin: link_bench test/bench/bench-blocks.c | config.h blocks.h"
    )
    lines.extend(
        [
            "build options: call_build_py",
            "  subcommand = options",
            f"  extra_args = {_option_args(config)}",
            "build config: call_build_py",
            "  subcommand = config",
            "build generate: call_build_py",
            "  subcommand = generate",
            "build typecheck: call_build_py",
            "  subcommand = typecheck",
            "build spec-check: call_build_py",
            "  subcommand = spec-check",
            "build init-config: call_build_py",
            "  subcommand = init-config",
            "build clean: call_build_py",
            "  subcommand = clean",
            "build install: call_build_py",
            "  subcommand = install",
            "build uninstall: call_build_py",
            "  subcommand = uninstall",
        ]
    )
    for feature in ("cuda", "x11", "alsa"):
        lines.extend(
            [
                f"build disable-{feature}: call_build_py",
                f"  subcommand = disable-{feature}",
            ]
        )
    all_targets = ["options", "bin/dwmblocks-fast", *scripts]
    lines.append("build all: phony " + " ".join(all_targets))
    lines.append(f"build check: phony bin/dwmblocks-fast test.o {TEST_BUILD_DIR}/check-bin")
    for spec in tests:
        lines.append(f"build {spec.name}: phony {spec.binary}")
    test_all_targets = ["check", *(spec.name for spec in tests)]
    lines.append("build test-all: phony " + " ".join(test_all_targets))
    lines.append(f"build bench-blocks: phony {TEST_BUILD_DIR}/bench-blocks-bin")
    lines.append("default all")
    return lines


def _write_compdb(ctx: CommandContext) -> None:
    """Export ninja's compile database for clangd/LSP."""
    result = subprocess.run(
        ("ninja", "-t", "compdb", "cc_obj", "cc_obj_test"),
        cwd=ctx.root,
        check=True,
        capture_output=True,
        text=True,
    )
    path = ctx.root / "compile_commands.json"
    if not path.exists() or path.read_text(encoding="utf-8") != result.stdout:
        path.write_text(result.stdout, encoding="utf-8")


def _write_ninja(ctx: CommandContext) -> ResolvedConfig:
    _validate_config(ctx)
    config = _resolved_config(ctx)
    text = "\n".join(_ninja_lines(ctx, config)) + "\n"
    (ctx.root / "build.ninja").write_text(text, encoding="utf-8")
    _write_compdb(ctx)
    return config


def _run(ctx: CommandContext, args: tuple[str, ...]) -> int:
    try:
        completed = subprocess.run(args, cwd=ctx.root, check=False)
    except OSError as exc:
        raise BuildError(str(exc)) from exc
    return completed.returncode


def _spec_source_paths(root: Path) -> tuple[Path, ...]:
    paths: list[Path] = []
    for path in root.rglob("*"):
        if not path.is_file() or path.suffix not in SPEC_SOURCE_SUFFIXES:
            continue
        parts = path.relative_to(root).parts[:-1]
        if any(part in SPEC_SKIP_DIRS or part.startswith(".git") for part in parts):
            continue
        paths.append(path)
    return tuple(sorted(paths))


def _spec_test_paths(root: Path) -> tuple[Path, ...]:
    test_dir = root / "test"
    return tuple(
        sorted(
            path
            for path in test_dir.rglob("*")
            if path.is_file()
            and (path.suffix in SPEC_TEST_SUFFIXES or path.name == "test-run")
        )
    )


def _spec_collect_anchors(
    root: Path, sources: tuple[Path, ...]
) -> tuple[dict[str, list[str]], list[str]]:
    anchors: dict[str, list[str]] = {}
    for path in sources:
        text = path.read_text(encoding="utf-8", errors="replace")
        rel = path.relative_to(root).as_posix()
        for match in SPEC_ANCHOR_RE.finditer(text):
            anchor = match.group(1)
            line = text.count("\n", 0, match.start()) + 1
            anchors.setdefault(anchor, []).append(f"{rel}:{line}")
    duplicates = sorted(name for name, places in anchors.items() if len(places) > 1)
    return anchors, duplicates


def _spec_mentions(
    root: Path, anchors: Mapping[str, list[str]], tests: tuple[Path, ...]
) -> dict[str, list[str]]:
    texts = tuple(
        (path, path.read_text(encoding="utf-8", errors="replace")) for path in tests
    )
    mentions: dict[str, list[str]] = {}
    for anchor in anchors:
        pattern = re.compile(
            r"(?<![A-Za-z0-9_])" + re.escape(anchor) + r"(?![A-Za-z0-9_])"
        )
        mentions[anchor] = [
            path.relative_to(root).as_posix()
            for path, text in texts
            if pattern.search(text) is not None
        ]
    return mentions


def _cmd_spec_check(ctx: CommandContext, options: SpecCheckOptions) -> int:
    sources = _spec_source_paths(ctx.root)
    tests = _spec_test_paths(ctx.root)
    anchors, duplicates = _spec_collect_anchors(ctx.root, sources)
    mentions = _spec_mentions(ctx.root, anchors, tests)

    errors: list[str] = []
    for anchor in duplicates:
        errors.append(f"duplicate anchor {anchor}: {', '.join(anchors[anchor])}")
    untraced = sorted(
        anchor
        for anchor in anchors
        if not mentions[anchor] and anchor not in SPEC_EXEMPTIONS
    )
    for anchor in untraced:
        errors.append(f"{anchor}: no exact mention in any test file")
    stale = sorted(anchor for anchor in SPEC_EXEMPTIONS if anchor not in anchors)
    for anchor in stale:
        errors.append(f"stale exemption for missing anchor {anchor}")

    traced = sum(1 for places in mentions.values() if places)
    print(
        f"spec-check: {len(anchors)} anchors, {len(tests)} test files, "
        f"{traced} traced, {len(SPEC_EXEMPTIONS)} exempted"
    )
    if options.list_exemptions:
        for anchor, reason in sorted(SPEC_EXEMPTIONS.items()):
            print(f"  exempt {anchor}: {reason}")
    for error in errors:
        print(f"error: {error}", file=sys.stderr)
    if errors:
        return 1
    print("spec-check: OK")
    return 0


def _cmd_generate(ctx: CommandContext, options: NoOptions) -> int:
    _write_ninja(ctx)
    print("generated build.ninja")
    return 0


def _cmd_build(ctx: CommandContext, options: BuildOptions) -> int:
    _write_ninja(ctx)
    targets = options.targets or ("all",)
    args: list[str] = ["ninja", "-v"]
    if options.jobs is not None:
        args.extend(("-j", str(options.jobs)))
    args.extend(targets)
    if options.verbose:
        print(" ".join(args))
    return _run(ctx, tuple(args))


def _cmd_options(ctx: CommandContext, options: NoOptions) -> int:
    config = _resolved_config(ctx)
    profile = "dev" if config.dev else "release"
    print(f"dwmblocks-fast build options ({profile} profile):")
    print(f"CPPFLAGS = {config.cppflags}")
    print(f"CFLAGS   = {config.cflags}")
    print(f"COMPILE  = {config.compile_cflags}")
    print(f"LDFLAGS  = {config.ldflags}")
    print(f"CC       = {config.cc}")
    if config.ccache_launcher:
        print(f"ccache   = {config.ccache_launcher} ({config.ccache_mode})")
    else:
        print(f"ccache   = disabled ({config.ccache_mode})")
    print(f"ninja    = {ctx.root / 'build.ninja'}")
    return 0


def _cmd_config(ctx: CommandContext, options: NoOptions) -> int:
    _validate_config(ctx)
    print("Automated configuration:")
    print("Usage: python3 build.py [OPTION]...")
    print("")
    print("disable-cuda")
    print("disable-x11")
    print("disable-alsa")
    print("")
    print("For example, to disable CUDA, run:")
    print("python3 build.py disable-cuda --apply")
    return 0


def _cmd_init_config(ctx: CommandContext, options: NoOptions) -> int:
    pairs = (
        ("config.def.h", "config.h"),
        ("blocks.def.h", "blocks.h"),
        ("config.def.mk", "config.mk"),
    )
    for source_name, target_name in pairs:
        source = ctx.root / source_name
        target = ctx.root / target_name
        if target.exists():
            print(f"kept {target_name}")
            continue
        if not source.is_file():
            raise BuildError(f"missing {source_name}")
        shutil.copyfile(source, target)
        target.chmod(0o644)
        print(f"created {target_name}")
    return 0


def _git_status(ctx: CommandContext) -> str:
    try:
        completed = subprocess.run(
            (
                "git",
                "status",
                "--porcelain",
                "--untracked-files=all",
                "--",
                "config.h",
                "config.mk",
            ),
            cwd=ctx.root,
            capture_output=True,
            text=True,
            check=False,
        )
    except OSError:
        return "unavailable"
    if completed.returncode != 0:
        return "unavailable"
    return completed.stdout.strip()


def _comment_config_h(text: str, macro: str) -> str:
    pattern = re.compile(r"(?m)^(#.*define.*" + re.escape(macro) + r".*1)$")
    return pattern.sub(r"/* \1 */", text)


def _comment_config_mk(text: str, variable: str) -> str:
    pattern = re.compile(r"(?m)^(" + re.escape(variable) + r".*)$")
    return pattern.sub(r"# \1", text)


def _cmd_disable(
    ctx: CommandContext, options: EditOptions, feature: str
) -> int:
    if feature not in DISABLE_MACROS:
        raise BuildError(f"unknown feature: {feature}")
    config_h = ctx.root / "config.h"
    config_mk = ctx.root / "config.mk"
    if not config_h.is_file() or not config_mk.is_file():
        raise BuildError("config.h and config.mk must exist before disabling a feature")
    status = _git_status(ctx)
    if status and not options.allow_dirty:
        raise BuildError(
            "config.h/config.mk are dirty or git is unavailable; pass "
            "--allow-dirty-config-edit to proceed"
        )
    print(f"affected files: {config_h}, {config_mk}")
    old_h = config_h.read_text(encoding="utf-8")
    old_mk = config_mk.read_text(encoding="utf-8")
    new_h = _comment_config_h(old_h, DISABLE_MACROS[feature])
    new_mk = _comment_config_mk(old_mk, DISABLE_VARS[feature])
    if old_h == new_h and old_mk == new_mk:
        print(f"{feature} is already disabled")
        return 0
    diffs = (
        difflib.unified_diff(
            old_h.splitlines(keepends=True),
            new_h.splitlines(keepends=True),
            fromfile=str(config_h),
            tofile=f"{config_h} (disabled)",
        ),
        difflib.unified_diff(
            old_mk.splitlines(keepends=True),
            new_mk.splitlines(keepends=True),
            fromfile=str(config_mk),
            tofile=f"{config_mk} (disabled)",
        ),
    )
    for diff in diffs:
        for line in diff:
            print(line, end="")
    if not options.apply:
        print("preview only; pass --apply to write changes")
        return 0
    if options.backup:
        config_h.with_suffix(config_h.suffix + ".bak").write_text(
            old_h, encoding="utf-8"
        )
        config_mk.with_suffix(config_mk.suffix + ".bak").write_text(
            old_mk, encoding="utf-8"
        )
    config_h.write_text(new_h, encoding="utf-8")
    config_mk.write_text(new_mk, encoding="utf-8")
    print(f"disabled {feature}")
    return 0


def _remove_paths(paths: Iterable[Path]) -> None:
    for path in paths:
        if path.is_dir() and not path.is_symlink():
            shutil.rmtree(path, ignore_errors=True)
        else:
            path.unlink(missing_ok=True)


def _cmd_clean(ctx: CommandContext, options: NoOptions) -> int:
    paths: list[Path] = []
    patterns = (
        "*.o",
        "*.d",
        "blocks/*.o",
        "blocks/*.d",
        "tests/*-bin",
        "tests/*.o",
        "tests/*.d",
        f"{TEST_BUILD_DIR}/*.o",
        f"{TEST_BUILD_DIR}/*.d",
        TEST_BUILD_DIR,
        "bin/dwmblocks-fast",
        "bin/dwmblocks-fast-*",
        ".ninja_deps",
        ".ninja_log",
        ".ninja_lock",
        "build.ninja",
    )
    for pattern in patterns:
        paths.extend(ctx.root.glob(pattern))
    paths.extend(ctx.root / name for name in ("__pycache__", ".mypy_cache"))
    _remove_paths(paths)
    print("cleaned build artifacts")
    return 0


def _install_root(destdir: str, prefix: str) -> Path:
    prefix_path = Path(prefix)
    if not destdir:
        return prefix_path
    if prefix_path.is_absolute():
        relative = prefix_path.relative_to(prefix_path.anchor)
        return Path(destdir) / relative
    return Path(destdir) / prefix_path


def _cmd_install(ctx: CommandContext, options: InstallOptions) -> int:
    config = _write_ninja(ctx)
    targets = ("bin/dwmblocks-fast", *config.scripts)
    ret = _run(ctx, ("ninja", "-v", *targets))
    if ret != 0:
        return ret
    sources = tuple(ctx.root / target for target in targets)
    for source in sources:
        source.chmod(0o755)
    install_bin = _install_root(options.destdir, options.prefix) / "bin"
    install_bin.mkdir(parents=True, exist_ok=True)
    source_names = tuple(str(source) for source in sources)
    if shutil.which("rsync") is not None:
        copy_command = ("rsync", "-parc", *source_names, str(install_bin))
    else:
        copy_command = ("cp", "-paf", *source_names, str(install_bin))
    ret = _run(ctx, copy_command)
    if ret != 0:
        return ret
    for source in sources:
        (install_bin / source.name).chmod(0o755)
    setcap = shutil.which("setcap")
    sudo = shutil.which("sudo")
    if setcap is not None and sudo is not None:
        _run(
            ctx,
            (
                sudo,
                "-n",
                setcap,
                "cap_dac_read_search+ep",
                str(install_bin / "dwmblocks-fast"),
            ),
        )
    return 0


def _cmd_uninstall(ctx: CommandContext, options: InstallOptions) -> int:
    install_bin = _install_root(options.destdir, options.prefix) / "bin"
    paths: list[Path] = [install_bin / "dwmblocks-fast"]
    paths.extend(install_bin.glob("dwmblocks-fast-*"))
    _remove_paths(paths)
    return 0


def _test_spec(ctx: CommandContext, name: str) -> TestSpec:
    for spec in _resolved_config(ctx).tests:
        if spec.name == name:
            return spec
    raise BuildError(f"unknown test: {name}")


def _run_test(ctx: CommandContext, spec: TestSpec) -> int:
    command = spec.runner if spec.runner is not None else spec.binary
    ret = _run(ctx, (f"./{command}",))
    label = "PASS" if ret == 0 else "FAIL"
    print(f"{label}: {command}")
    return ret


def _cmd_check(ctx: CommandContext, options: NoOptions) -> int:
    _write_ninja(ctx)
    check_bin = f"{TEST_BUILD_DIR}/check-bin"
    ret = _run(ctx, ("ninja", "-v", check_bin))
    try:
        if ret == 0:
            ret = _run_test(
                ctx,
                TestSpec(
                    name="test-run",
                    source="dwmblocks-fast.c",
                    binary=check_bin,
                    runner="test/support/test-run",
                    link_inputs=(),
                    ldflags="",
                ),
            )
    finally:
        _remove_paths((ctx.root / "test.o", ctx.root / check_bin))
    return ret


def _cmd_named_test(ctx: CommandContext, options: NoOptions, name: str) -> int:
    _write_ninja(ctx)
    spec = _test_spec(ctx, name)
    ret = _run(ctx, ("ninja", "-v", spec.binary))
    if ret != 0:
        return ret
    return _run_test(ctx, spec)


def _cmd_test_all(ctx: CommandContext, options: NoOptions) -> int:
    _write_ninja(ctx)
    ret = _run(ctx, ("ninja", "-v", "test-all"))
    if ret != 0:
        return ret
    ret = _cmd_check(ctx, NoOptions())
    if ret != 0:
        return ret
    for spec in _resolved_config(ctx).tests:
        ret = _run_test(ctx, spec)
        if ret != 0:
            return ret
    return 0


def _coverage_obj(source: str) -> str:
    return f"{COVERAGE_BUILD_DIR}/{_obj_path(source)}"


def _coverage_ninja_lines(config: ResolvedConfig) -> list[str]:
    header_deps = " ".join(HEADERS)
    # LTO is dropped for coverage, so its link flag must go too; it also lets
    # the linker resolve block globals the same way the LTO build does.
    link_flags = " ".join(
        part for part in config.ldflags.split() if not part.startswith("-flto")
    )
    lines = [
        "ninja_required_version = 1.11",
        f"cc = {shlex.quote(config.cc)}",
        f"cppflags = {config.cppflags}",
        f"covflags = {COVERAGE_CFLAGS}",
        f"testincludeflags = {TEST_INCLUDE_FLAGS}",
        f"ldflags = {link_flags}",
        f"covldflags = {COVERAGE_LDFLAGS_EXTRA}",
        "",
        "rule cc_cov",
        "  command = $cc $covflags $cppflags $testincludeflags -MMD -MP -MT $out -MF $out.d -c $src -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = COV-CC $out",
        "",
        "rule link_cov",
        "  command = $cc $covflags $in -o $out $ldflags $covldflags",
        "  description = COV-LINK $out",
        "",
    ]
    for source in (*BLOCK_SOURCES, *REQ_SOURCES):
        obj = _coverage_obj(source)
        lines.extend(
            [f"build {obj}: cc_cov {source} {header_deps}", f"  src = {source}"]
        )
    # The child engine is intentionally not instrumented: the integration test
    # TUs already cover dwmblocks-fast.c, and a second CFG for the same source
    # would only duplicate branches in the gcovr merge. Block objects stay
    # instrumented so the exec'd child contributes their real coverage.
    engine_obj = _coverage_obj("dwmblocks-fast.c")
    flush_obj = _coverage_obj(COVERAGE_EXIT_FLUSH_SOURCE)
    engine_cflags = " ".join(
        part for part in COVERAGE_CFLAGS.split() if part != "--coverage"
    )
    lines.extend(
        [
            f"build {engine_obj}: cc_cov dwmblocks-fast.c {header_deps}",
            "  src = dwmblocks-fast.c",
            f"  covflags = {engine_cflags}",
            f"build {flush_obj}: cc_cov {COVERAGE_EXIT_FLUSH_SOURCE} {header_deps}",
            f"  src = {COVERAGE_EXIT_FLUSH_SOURCE}",
        ]
    )
    child_bin = f"{COVERAGE_BUILD_DIR}/dwmblocks-fast-bin"
    child_inputs = " ".join(
        [
            engine_obj,
            flush_obj,
            *(_coverage_obj(source) for source in (*BLOCK_SOURCES, *REQ_SOURCES)),
        ]
    )
    lines.append(f"build {child_bin}: link_cov {child_inputs} | {header_deps}")
    binaries: list[str] = [child_bin]
    for spec in config.tests:
        obj = f"{COVERAGE_BUILD_DIR}/{spec.name}.o"
        binary = f"{COVERAGE_BUILD_DIR}/{spec.name}-bin"
        binaries.append(binary)
        lines.extend(
            [f"build {obj}: cc_cov {spec.source} {header_deps}", f"  src = {spec.source}"]
        )
        link_inputs = " ".join(
            [obj, *(f"{COVERAGE_BUILD_DIR}/{path}" for path in spec.link_inputs)]
        )
        lines.append(f"build {binary}: link_cov {link_inputs} | {header_deps}")
        if spec.ldflags:
            lines.append(f"  ldflags = {spec.ldflags}")
    lines.append("build coverage: phony " + " ".join(binaries))
    return lines


class _GcovBranch(TypedDict, total=False):
    count: int
    fallthrough: bool
    throw: bool
    source_block_id: int
    destination_block_id: int


class _GcovLine(TypedDict, total=False):
    line_number: int
    function_name: str
    count: int
    branches: list[_GcovBranch]


class _GcovFunction(TypedDict, total=False):
    name: str
    demangled_name: str
    lineno: int
    execution_count: int
    blocks_percent: int


class _GcovFile(TypedDict, total=False):
    file: str
    lines: list[_GcovLine]
    functions: list[_GcovFunction]


class _GcovJson(TypedDict):
    files: list[_GcovFile]


@dataclass
class _CoverageBranchData:
    count: int = 0
    fallthrough: bool = False
    throw: bool = False


@dataclass
class _CoverageLineData:
    count: int = 0
    function_name: str | None = None
    branches: dict[tuple[int, int], _CoverageBranchData] = field(
        default_factory=dict
    )


@dataclass
class _CoverageFunctionData:
    name: str
    demangled_name: str | None = None
    lineno: int | None = None
    execution_count: int = 0
    blocks_percent: int = 0


@dataclass
class _CoverageFileData:
    lines: dict[int, _CoverageLineData] = field(default_factory=dict)
    functions: dict[str, _CoverageFunctionData] = field(default_factory=dict)


def _coverage_source_path(raw: str, root: Path) -> str | None:
    path = Path(raw)
    if path.is_absolute():
        try:
            path = path.relative_to(root)
        except ValueError:
            return None
        return path.as_posix()
    normalized = Path(os.path.normpath(raw))
    if normalized.parts and normalized.parts[0] == "..":
        return None
    return normalized.as_posix()


def _gcov_json(ctx: CommandContext, gcno: Path) -> _GcovJson:
    try:
        completed = subprocess.run(
            (
                "gcov",
                "-j",
                "-t",
                "-b",
                "-c",
                "-o",
                gcno.parent.as_posix(),
                gcno.as_posix(),
            ),
            cwd=ctx.root,
            capture_output=True,
            text=True,
            check=False,
        )
    except OSError as exc:
        raise BuildError(f"gcov not found: {exc}") from exc
    if completed.returncode != 0:
        source = gcno.relative_to(ctx.root).as_posix()
        raise BuildError(f"gcov failed for {source}: {completed.stderr.strip()}")
    return cast(_GcovJson, json.loads(completed.stdout))


def _coverage_branch_key(branch_data: _GcovBranch, index: int) -> tuple[int, int]:
    # Branch identity is the CFG edge, not the position in gcov's list: the
    # same source file compiled into several TUs can have different branch
    # orderings/counts, and positional max() then credits one edge with
    # another's execution. Older gcov JSON lacks block ids; fall back to the
    # position so those inputs still merge deterministically.
    source = branch_data.get("source_block_id")
    destination = branch_data.get("destination_block_id")
    if source is None or destination is None:
        return (-1, index)
    return (source, destination)


def _coverage_union_sources(
    ctx: CommandContext, coverage_dir: Path
) -> dict[str, _CoverageFileData]:
    sources: dict[str, _CoverageFileData] = {}
    for gcno in sorted(coverage_dir.rglob("*.gcno")):
        data = _gcov_json(ctx, gcno)
        for entry in data["files"]:
            raw_source = entry.get("file")
            if raw_source is None:
                continue
            source = _coverage_source_path(raw_source, ctx.root)
            if source is None:
                continue
            file_data = sources.setdefault(source, _CoverageFileData())
            for line_data in entry.get("lines", []):
                lineno = line_data.get("line_number")
                if lineno is None:
                    continue
                line = file_data.lines.setdefault(lineno, _CoverageLineData())
                line.count = max(line.count, line_data.get("count") or 0)
                function_name = line_data.get("function_name")
                if function_name is not None:
                    line.function_name = function_name
                for index, branch_data in enumerate(line_data.get("branches", [])):
                    key = _coverage_branch_key(branch_data, index)
                    branch = line.branches.setdefault(key, _CoverageBranchData())
                    branch.count = max(branch.count, branch_data.get("count") or 0)
                    branch.fallthrough = branch.fallthrough or bool(
                        branch_data.get("fallthrough")
                    )
                    branch.throw = branch.throw or bool(branch_data.get("throw"))
            for function_data in entry.get("functions", []):
                name = function_data.get("name")
                if name is None:
                    continue
                function = file_data.functions.setdefault(
                    name,
                    _CoverageFunctionData(
                        name=name,
                        demangled_name=function_data.get("demangled_name"),
                        lineno=function_data.get("lineno"),
                    ),
                )
                if function.lineno is None:
                    function.lineno = function_data.get("lineno")
                function.execution_count = max(
                    function.execution_count,
                    function_data.get("execution_count") or 0,
                )
                function.blocks_percent = max(
                    function.blocks_percent,
                    function_data.get("blocks_percent") or 0,
                )
    return sources


def _coverage_function_name(function: _CoverageFunctionData) -> str:
    return function.name


def _coverage_tracefile(
    sources: Mapping[str, _CoverageFileData], format_version: str
) -> dict[str, object]:
    files: list[dict[str, object]] = []
    for source, file_data in sorted(sources.items()):
        lines: list[dict[str, object]] = []
        for lineno, line in sorted(file_data.lines.items()):
            lines.append(
                {
                    "line_number": lineno,
                    "function_name": line.function_name,
                    "count": line.count,
                    "branches": [
                        {
                            "branchno": index,
                            "count": branch.count,
                            "fallthrough": branch.fallthrough,
                            "throw": branch.throw,
                        }
                        for index, branch in enumerate(
                            line.branches[key] for key in sorted(line.branches)
                        )
                    ],
                }
            )
        functions: list[dict[str, object]] = []
        for function in sorted(
            file_data.functions.values(), key=_coverage_function_name
        ):
            function_lineno = function.lineno
            if function_lineno is None:
                function_lineno = next(
                    (
                        line_number
                        for line_number, line in sorted(file_data.lines.items())
                        if line.function_name == function.name
                    ),
                    None,
                )
            if function_lineno is None:
                continue
            functions.append(
                {
                    "name": function.name,
                    "demangled_name": function.demangled_name,
                    "lineno": function_lineno,
                    "execution_count": function.execution_count,
                    "blocks_percent": function.blocks_percent,
                }
            )
        files.append({"file": source, "lines": lines, "functions": functions})
    return {"gcovr/format_version": format_version, "files": files}


def _coverage_union_tracefile(ctx: CommandContext, coverage_dir: Path) -> Path:
    sources = _coverage_union_sources(ctx, coverage_dir)
    tracefile = coverage_dir / "union.json"
    tracefile.write_text(
        json.dumps(_coverage_tracefile(sources, GCOVR_TRACEFILE_FORMAT_VERSION)),
        encoding="utf-8",
    )
    return tracefile


def _cmd_coverage(ctx: CommandContext, options: NoOptions) -> int:
    _validate_config(ctx)
    gcovr = shutil.which("gcovr")
    if gcovr is None:
        raise BuildError("gcovr not found; install gcovr to report coverage")
    config = _resolved_config(ctx)
    coverage_dir = ctx.root / COVERAGE_BUILD_DIR
    _remove_paths((coverage_dir,))
    coverage_dir.mkdir(parents=True, exist_ok=True)
    ninja_file = coverage_dir / "build.ninja"
    ninja_file.write_text(
        "\n".join(_coverage_ninja_lines(config)) + "\n", encoding="utf-8"
    )
    ret = _run(
        ctx,
        (
            "ninja",
            "-v",
            "-f",
            ninja_file.relative_to(ctx.root).as_posix(),
            "coverage",
        ),
    )
    if ret != 0:
        return ret
    child_bin = (ctx.root / COVERAGE_BUILD_DIR / "dwmblocks-fast-bin").as_posix()
    for spec in config.tests:
        ret = _run(
            ctx,
            (
                "env",
                f"{COVERAGE_CHILD_BIN_ENV}={child_bin}",
                f"./{COVERAGE_BUILD_DIR}/{spec.name}-bin",
            ),
        )
        if ret != 0:
            print(f"FAIL: {spec.name}")
            return ret
        print(f"PASS: {spec.name}")
    tracefile = _coverage_union_tracefile(ctx, coverage_dir)
    args: list[str] = [
        gcovr,
        "--root",
        ".",
        "--txt",
        "--txt-summary",
        "--add-tracefile",
        tracefile.relative_to(ctx.root).as_posix(),
    ]
    for pattern in COVERAGE_FILTERS:
        args.extend(("--filter", pattern))
    for pattern in COVERAGE_EXCLUDES:
        args.extend(("--exclude", pattern))
    return _run(ctx, tuple(args))


def _sanitizer_obj(source: str) -> str:
    return f"{SANITIZER_BUILD_DIR}/{_obj_path(source)}"


def _sanitizer_ninja_lines(config: ResolvedConfig) -> list[str]:
    header_deps = " ".join(HEADERS)
    # LTO objects cannot be mixed into a sanitizer link, so drop -flto.
    link_flags = " ".join(
        part for part in config.ldflags.split() if not part.startswith("-flto")
    )
    lines = [
        "ninja_required_version = 1.11",
        f"cc = {shlex.quote(config.cc)}",
        f"cppflags = {config.cppflags}",
        f"sanflags = {SANITIZER_CFLAGS}",
        f"testincludeflags = {TEST_INCLUDE_FLAGS}",
        f"ldflags = {link_flags}",
        f"sanldflags = {SANITIZER_LDFLAGS_EXTRA}",
        "",
        "rule cc_san",
        "  command = $cc $sanflags $cppflags $testincludeflags -MMD -MP -MT $out -MF $out.d -c $src -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = SAN-CC $out",
        "",
        "rule link_san",
        "  command = $cc $sanflags $in -o $out $ldflags $sanldflags",
        "  description = SAN-LINK $out",
        "",
    ]
    for source in (*BLOCK_SOURCES, *REQ_SOURCES):
        obj = _sanitizer_obj(source)
        lines.extend(
            [f"build {obj}: cc_san {source} {header_deps}", f"  src = {source}"]
        )
    binaries: list[str] = []
    for spec in config.tests:
        if not spec.name.startswith("unit-"):
            continue
        obj = f"{SANITIZER_BUILD_DIR}/{spec.name}.o"
        binary = f"{SANITIZER_BUILD_DIR}/{spec.name}-bin"
        binaries.append(binary)
        lines.extend(
            [f"build {obj}: cc_san {spec.source} {header_deps}", f"  src = {spec.source}"]
        )
        link_inputs = " ".join(
            [obj, *(f"{SANITIZER_BUILD_DIR}/{path}" for path in spec.link_inputs)]
        )
        lines.append(f"build {binary}: link_san {link_inputs} | {header_deps}")
        if spec.ldflags:
            lines.append(f"  ldflags = {spec.ldflags}")
    lines.append("build asan-ubsan: phony " + " ".join(binaries))
    return lines


def _cmd_safety(ctx: CommandContext, options: NoOptions) -> int:
    clang_tidy = shutil.which("clang-tidy")
    if clang_tidy is None:
        raise BuildError(
            "clang-tidy not found; install clang-tidy to run static analysis"
        )
    if not (ctx.root / "compile_commands.json").is_file():
        raise BuildError(
            "missing compile_commands.json; run 'python3 build.py generate' first"
        )
    sources = ("dwmblocks-fast.c", *BLOCK_SOURCES, *REQ_SOURCES)
    return _run(
        ctx,
        (clang_tidy, "-p", ".", f"--checks={CLANG_TIDY_CHECKS}", *sources),
    )


def _cmd_asan_ubsan(ctx: CommandContext, options: NoOptions) -> int:
    _validate_config(ctx)
    config = _resolved_config(ctx)
    build_dir = ctx.root / SANITIZER_BUILD_DIR
    _remove_paths((build_dir,))
    build_dir.mkdir(parents=True, exist_ok=True)
    ninja_file = build_dir / "build.ninja"
    ninja_file.write_text(
        "\n".join(_sanitizer_ninja_lines(config)) + "\n", encoding="utf-8"
    )
    ret = _run(
        ctx,
        (
            "ninja",
            "-v",
            "-f",
            ninja_file.relative_to(ctx.root).as_posix(),
            "asan-ubsan",
        ),
    )
    if ret != 0:
        return ret
    failed: list[str] = []
    for spec in config.tests:
        if not spec.name.startswith("unit-"):
            continue
        ret = _run(ctx, (f"./{SANITIZER_BUILD_DIR}/{spec.name}-bin",))
        if ret != 0:
            failed.append(spec.name)
            print(f"FAIL: {spec.name}")
        else:
            print(f"PASS: {spec.name}")
    if failed:
        print("asan-ubsan failures: " + " ".join(failed))
        return 1
    return 0


def _cmd_bench(ctx: CommandContext, options: BenchOptions) -> int:
    _write_ninja(ctx)
    bench_bin = f"{TEST_BUILD_DIR}/bench-blocks-bin"
    ret = _run(ctx, ("ninja", "-v", bench_bin))
    try:
        if ret == 0:
            ret = _run(ctx, (f"./{bench_bin}", str(options.rounds)))
    finally:
        (ctx.root / bench_bin).unlink(missing_ok=True)
    return ret


def _cmd_bench_contract(ctx: CommandContext, options: NoOptions) -> int:
    del options
    out = f"{TEST_BUILD_DIR}/bench-contract-bin"
    (ctx.root / TEST_BUILD_DIR).mkdir(parents=True, exist_ok=True)
    ret = _run(
        ctx,
        (
            ctx.cli.cc,
            "-O2",
            "-g",
            "-Wall",
            "-Wextra",
            *TEST_INCLUDE_FLAGS.split(),
            "-I",
            "test/bench",
            "test/bench/bench-contract.c",
            "-o",
            out,
        ),
    )
    try:
        if ret == 0:
            ret = _run(ctx, (f"./{out}",))
    finally:
        (ctx.root / out).unlink(missing_ok=True)
    return ret


def _cmd_typecheck(ctx: CommandContext, options: NoOptions) -> int:
    return _run(
        ctx, (sys.executable, "-m", "mypy", "--config-file", "mypy.ini")
    )


def _run_no_options(
    handler: Callable[[CommandContext, NoOptions], int]
) -> Callable[[CommandContext, object], int]:
    def wrapped(ctx: CommandContext, options: object) -> int:
        return handler(ctx, _as_options(options, NoOptions))

    return wrapped


def _run_build(ctx: CommandContext, options: object) -> int:
    return _cmd_build(ctx, _as_options(options, BuildOptions))


def _run_install(ctx: CommandContext, options: object) -> int:
    return _cmd_install(ctx, _as_options(options, InstallOptions))


def _run_uninstall(ctx: CommandContext, options: object) -> int:
    return _cmd_uninstall(ctx, _as_options(options, InstallOptions))


def _run_disable(
    feature: str,
) -> Callable[[CommandContext, object], int]:
    def wrapped(ctx: CommandContext, options: object) -> int:
        return _cmd_disable(ctx, _as_options(options, EditOptions), feature)

    return wrapped


def _run_named_test(
    name: str,
) -> Callable[[CommandContext, object], int]:
    def wrapped(ctx: CommandContext, options: object) -> int:
        _as_options(options, NoOptions)
        return _cmd_named_test(ctx, NoOptions(), name)

    return wrapped


def _run_bench(ctx: CommandContext, options: object) -> int:
    return _cmd_bench(ctx, _as_options(options, BenchOptions))


def _run_spec_check(ctx: CommandContext, options: object) -> int:
    return _cmd_spec_check(ctx, _as_options(options, SpecCheckOptions))


def _handlers() -> Mapping[str, Callable[[CommandContext, object], int]]:
    return {
        "generate": _run_no_options(_cmd_generate),
        "build": _run_build,
        "all": _run_build,
        "options": _run_no_options(_cmd_options),
        "spec-check": _run_spec_check,
        "config": _run_no_options(_cmd_config),
        "init-config": _run_no_options(_cmd_init_config),
        "disable-cuda": _run_disable("cuda"),
        "disable-x11": _run_disable("x11"),
        "disable-alsa": _run_disable("alsa"),
        "clean": _run_no_options(_cmd_clean),
        "install": _run_install,
        "uninstall": _run_uninstall,
        "check": _run_no_options(_cmd_check),
        "test-stress": _run_named_test("unit-signals"),
        "test-edge-cases": _run_named_test("unit-edge_cases"),
        "test-time": _run_named_test("unit-time_tz"),
        "test-status": _run_named_test("unit-engine_status"),
        "test-all": _run_no_options(_cmd_test_all),
        "bench-blocks": _run_bench,
        "bench-contract": _run_no_options(_cmd_bench_contract),
        "typecheck": _run_no_options(_cmd_typecheck),
        "coverage": _run_no_options(_cmd_coverage),
        "safety": _run_no_options(_cmd_safety),
        "asan-ubsan": _run_no_options(_cmd_asan_ubsan),
    }


def main(argv: Sequence[str] | None = None) -> int:
    args = list(sys.argv[1:] if argv is None else argv)
    cli = _parse_cli(args)
    ctx = CommandContext(root=Path(__file__).resolve().parent, cli=cli)
    handler = _handlers().get(cli.command)
    if handler is None:
        print(f"build.py: unknown command: {cli.command}", file=sys.stderr)
        return 2
    try:
        return handler(ctx, _options_for(cli))
    except BuildError as exc:
        print(f"build.py: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
