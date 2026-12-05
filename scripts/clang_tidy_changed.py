#!/usr/bin/env python3
# The MIT License (MIT)
#
# Copyright (c) 2018 Mateusz Pusz
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

"""Run clang-tidy on the translation units that a change touches.

A changed source file is analyzed itself. A changed header is analyzed through one
translation unit that includes it, the one with the fewest dependencies, found in
the dependency log of an existing build. `.clang-tidy` lets findings in our headers
through (`HeaderFilterRegex`), so that one unit reports them.

The files come from the command line, or else from `git diff` against the merge base
with `origin/master`, which covers committed and uncommitted changes. The build
directory needs a `compile_commands.json` and must have been built once, since the
dependency log is written by the build. With Ninja Multi-Config the database lists
every configuration, so only the entries of `--config` are kept: another
configuration may have no dependencies installed, and its entries would report
missing headers instead of findings.

    python3 scripts/clang_tidy_changed.py
    python3 scripts/clang_tidy_changed.py -p build/clang-21-26 src/core/include/mp-units/math.h

Without `-p`, the build directory under `build/` with the newest Clang is used, as
clang-tidy reads the flags and the standard library paths that Clang was given.

The exit status is non-zero when clang-tidy reports anything, as `.clang-tidy` treats
every warning as an error.
"""

import argparse
import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE_SUFFIXES = {".cpp", ".cc", ".cxx"}
HEADER_SUFFIXES = {".h", ".hpp"}
ANALYZED_DIRS = ("src/", "test/", "example/")


def newest_clang_tidy():
    """The `clang-tidy-N` with the highest N on PATH, or plain `clang-tidy`."""
    found = []
    for directory in os.environ.get("PATH", "").split(os.pathsep):
        try:
            names = os.listdir(directory)
        except OSError:
            continue
        for name in names:
            if match := re.fullmatch(r"clang-tidy-(\d+)", name):
                found.append((int(match[1]), name))
    if found:
        return max(found)[1]
    return shutil.which("clang-tidy")


def clang_build_dir():
    """The build directory under build/ with the newest Clang, the most recently built on a tie.

    clang-tidy reads the flags and the standard library paths that this Clang was given, so
    the closer its version to the clang-tidy one, the fewer headers it fails to find.
    """
    found = []
    for database in (ROOT / "build").glob("*/compile_commands.json"):
        try:
            first = json.loads(database.read_text())[0]
        except (OSError, ValueError, IndexError):
            continue
        compiler = Path(
            (first.get("command") or " ".join(first.get("arguments", []))).split()[0]
        )
        if compiler.name.startswith("clang"):
            # the version is in the name (clang++-21) or in the install path (/usr/lib/llvm-21/bin)
            version = re.search(r"clang\+*-(\d+)$", compiler.name) or re.search(
                r"llvm-(\d+)", str(compiler)
            )
            log = database.parent / ".ninja_log"
            built = (log if log.exists() else database).stat().st_mtime
            found.append((int(version[1]) if version else 0, built, database.parent))
    return max(found)[2] if found else None


def changed_files(base):
    """Files that differ from the merge base with `base`, in the working tree."""
    merge_base = subprocess.run(
        ["git", "merge-base", "HEAD", base],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
    ).stdout.strip()
    out = subprocess.run(
        ["git", "diff", "--name-only", "--diff-filter=d", merge_base],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
    ).stdout
    return [line for line in out.splitlines() if line]


def analyzed(path):
    """True for a C++ file under one of the directories clang-tidy reports on."""
    return path.suffix in SOURCE_SUFFIXES | HEADER_SUFFIXES and any(
        path.relative_to(ROOT).as_posix().startswith(d) for d in ANALYZED_DIRS
    )


def config_entries(build_dir, config):
    """The compilation database entries of one configuration."""
    database = json.loads((build_dir / "compile_commands.json").read_text())
    marker = f"/{config}/"
    entries = [e for e in database if marker in e.get("output", e.get("command", ""))]
    # a single-configuration generator names no configuration in its object paths
    return entries or database


def dependency_log(build_dir, config):
    """Each translation unit's source file mapped to every file it read."""
    ninja_file = build_dir / f"build-{config}.ninja"
    if not ninja_file.exists():
        ninja_file = build_dir / "build.ninja"
    if not ninja_file.exists() or not shutil.which("ninja"):
        return {}
    out = subprocess.run(
        ["ninja", "-C", str(build_dir), "-f", ninja_file.name, "-t", "deps"],
        capture_output=True,
        text=True,
    ).stdout
    # one block per object: a "<object>: #deps N, ..." line, then one indented file per line
    blocks = []
    for line in out.splitlines():
        if line and not line[0].isspace():
            blocks.append([])
        elif blocks and line.strip():
            blocks[-1].append(Path(line.strip()).resolve())
    # the first dependency of an object is its source file
    return {files[0]: set(files) for files in blocks if files}


def pick_units(files, sources, deps):
    """The translation units to analyze, and the files no unit covers."""
    units, uncovered = set(), []
    # sources first, so that a header read by a changed source costs no unit of its own
    for path in sorted(files, key=lambda p: p.suffix not in SOURCE_SUFFIXES):
        if path.suffix in SOURCE_SUFFIXES:
            if path in sources:
                units.add(path)
            else:
                uncovered.append(path)
            continue
        candidates = [
            src for src, read in deps.items() if path in read and src in sources
        ]
        if not candidates:
            uncovered.append(path)
            continue
        # a unit already chosen costs nothing more, otherwise the smallest one
        chosen = [src for src in candidates if src in units]
        units.add(
            chosen[0] if chosen else min(candidates, key=lambda src: len(deps[src]))
        )
    return sorted(units), uncovered


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument(
        "files", nargs="*", help="files to check (default: the changed ones)"
    )
    ap.add_argument(
        "-p",
        "--build-dir",
        type=Path,
        help="a built build directory (default: the one with the newest Clang under build/)",
    )
    ap.add_argument(
        "--config",
        default="Release",
        help="the configuration to analyze (default: Release)",
    )
    ap.add_argument(
        "--base", default="origin/master", help="the branch to diff against"
    )
    ap.add_argument(
        "--clang-tidy", default=newest_clang_tidy(), help="the clang-tidy to run"
    )
    ap.add_argument(
        "-j", "--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2)
    )
    args = ap.parse_args()

    if not args.clang_tidy:
        sys.exit("clang-tidy not found; pass --clang-tidy")
    build_dir = args.build_dir.resolve() if args.build_dir else clang_build_dir()
    if build_dir is None:
        sys.exit(
            "no build directory with a Clang compile_commands.json under build/; pass -p"
        )
    if not (build_dir / "compile_commands.json").exists():
        sys.exit(f"{build_dir} has no compile_commands.json")

    names = args.files or changed_files(args.base)
    files = [
        p for p in ((ROOT / n).resolve() for n in names) if p.exists() and analyzed(p)
    ]
    if not files:
        print("no changed C++ files to analyze")
        return 0

    entries = config_entries(build_dir, args.config)
    sources = {Path(e["directory"], e["file"]).resolve() for e in entries}
    deps = dependency_log(build_dir, args.config)
    units, uncovered = pick_units(files, sources, deps)
    for path in uncovered:
        print(
            f"not analyzed, no translation unit of {build_dir.name} reads it: {path.relative_to(ROOT)}"
        )
    if not units:
        return 0

    with tempfile.TemporaryDirectory() as tmp:
        (Path(tmp) / "compile_commands.json").write_text(json.dumps(entries))

        def tidy(unit):
            r = subprocess.run(
                [args.clang_tidy, "-p", tmp, "--quiet", str(unit)],
                capture_output=True,
                text=True,
            )
            return unit, r

        print(
            f"{args.clang_tidy} on {len(units)} translation unit(s) of {build_dir.name}, {args.jobs} at a time"
        )
        failed = False
        with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
            for unit, r in pool.map(tidy, units):
                rel = unit.relative_to(ROOT)
                report = "\n".join(
                    line
                    for line in (r.stdout + r.stderr).splitlines()
                    if "warnings generated" not in line
                ).strip()
                if r.returncode or report:
                    failed = failed or r.returncode != 0
                    print(f"--- {rel}\n{report}")
                else:
                    print(f"ok  {rel}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
