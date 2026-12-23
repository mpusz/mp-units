# The MIT License (MIT)
#
# Copyright (c) 2026 Mateusz Pusz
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

import argparse
import subprocess
from collections import defaultdict
from pathlib import Path

SOURCE_ROOT = Path(__file__).resolve().parents[2] / "src"


def run(*command):
    return subprocess.run(command, check=True, text=True, stdout=subprocess.PIPE).stdout


def read_lcov(trace):
    files = defaultdict(dict)
    lines = None
    branches_found = branches_hit = 0
    for record in trace.splitlines():
        tag, _, value = record.partition(":")
        if tag == "SF":
            source = Path(value).resolve()
            lines = files[source] if source.is_relative_to(SOURCE_ROOT) else None
        elif tag == "end_of_record":
            lines = None
        elif lines is not None:
            if tag == "DA":
                line, hits, *_ = value.split(",")
                lines[int(line)] = int(hits) > 0
            elif tag == "BRF":
                branches_found += int(value)
            elif tag == "BRH":
                branches_hit += int(value)
    return files, (branches_hit, branches_found)


def format_metric(hits, found):
    return f"{hits}/{found} ({hits / found:.2%})" if found else "—"


def write_line_coverage(output, files):
    with output.open("w") as stream:
        for source, lines in sorted(files.items()):
            if lines:
                print(f"SF:{source.relative_to(SOURCE_ROOT.parent)}", file=stream)
                for line, covered in sorted(lines.items()):
                    print(f"DA:{line},{int(covered)}", file=stream)
                print(
                    f"LF:{len(lines)}\nLH:{sum(lines.values())}\nend_of_record",
                    file=stream,
                )


def main():
    parser = argparse.ArgumentParser(description="Report mp-units runtime coverage")
    parser.add_argument("coverage_dir", type=Path)
    parser.add_argument("--llvm-cov", default="llvm-cov")
    parser.add_argument("--llvm-profdata", default="llvm-profdata")
    args = parser.parse_args()

    report = args.coverage_dir / "report"
    report.mkdir(parents=True, exist_ok=True)
    binaries = (args.coverage_dir / "binaries.txt").read_text().splitlines()
    if not binaries:
        raise SystemExit("No coverage test binaries were configured")

    combined = defaultdict(dict)
    rows = []
    for binary in map(Path, binaries):
        profile_dir = args.coverage_dir / "profiles" / binary.name
        raw_profiles = sorted(profile_dir.glob("*.profraw"))
        if not raw_profiles:
            raise SystemExit(f"No coverage profiles for {binary.name}")
        profile = profile_dir / "merged.profdata"
        run(args.llvm_profdata, "merge", *raw_profiles, "-o", profile)
        options = [binary, f"-instr-profile={profile}"]
        files, branches = read_lcov(
            run(args.llvm_cov, "export", "-format=lcov", *options)
        )
        found = sum(map(len, files.values()))
        if not found:
            raise SystemExit(f"No project source lines in coverage for {binary.name}")
        run(
            args.llvm_cov,
            "show",
            "-format=html",
            "-show-branches=count",
            "-show-instantiations=false",
            f"-output-dir={report / binary.name}",
            *options,
            "--sources",
            *sorted(files),
        )
        hits = 0
        for source, lines in files.items():
            hits += sum(lines.values())
            for line, covered in lines.items():
                combined[source][line] = combined[source].get(line, False) or covered
        rows.append(
            f"| `{binary.name}` | {format_metric(hits, found)} | {format_metric(*branches)} |"
        )

    write_line_coverage(report / "lines.info", combined)
    hits = sum(sum(lines.values()) for lines in combined.values())
    found = sum(map(len, combined.values()))
    print("## Runtime coverage\n")
    print(f"**Combined line coverage: {format_metric(hits, found)}**\n")
    print("| Test executable | Lines | Branches |")
    print("| --- | ---: | ---: |")
    print("\n".join(rows))
    print(
        "\nCombined coverage counts each mapped line under `src/` once. Branches are reported per executable."
    )


if __name__ == "__main__":
    main()
