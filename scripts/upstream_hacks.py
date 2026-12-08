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

"""Report which compiler and library workarounds can go.

Every workaround carries one `UPSTREAM(...)` line per report and affected compiler, in
the format given at the top of `src/core/include/mp-units/bits/hacks.h`. This script
reads those lines from `src/`, the CMake files, and `conanfile.py`, and prints:

- the workarounds to remove, because every compiler they apply to is older than the
  oldest one `docs/getting_started/cpp_compiler_support.md` supports or is excluded there,
- the reports closed upstream whose line has no `fixed in` yet,
- the reports still open,
- the reports to check by hand, those on Developer Community, which has no public API,
  and those whose query failed.

Reports are looked up on GitHub (`llvm#N` and GitHub URLs), GCC Bugzilla (`gcc#N`), and
Kitware's GitLab (its URLs). Set `GITHUB_TOKEN` or `GH_TOKEN` to raise GitHub's rate
limit. `--offline` checks only the lines and the supported versions.

The exit status is 1 when there is a workaround to remove or a closed report with no
`fixed in`, and 2 when an `UPSTREAM` line does not follow the format.
"""

import argparse
import json
import os
import pathlib
import re
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request
from dataclasses import dataclass, field

ROOT = pathlib.Path(__file__).resolve().parent.parent
SUPPORT_PAGE = ROOT / "docs/getting_started/cpp_compiler_support.md"
SOURCES = ["src", "cmake", "CMakeLists.txt", "conanfile.py"]

COMPILERS = ["gcc", "clang", "apple-clang", "msvc", "libstdc++", "libc++"]
# The support page lists compilers only, so a standard library counts as supported as
# long as the compiler of the same version is.
SUPPORT_COLUMN = {"libstdc++": "gcc", "libc++": "clang"}

LINE = re.compile(
    r"UPSTREAM\((?P<compiler>[\w+-]+) (?P<versions>[\d.]*(?:\.\.[\d.]+)?), "
    r"(?P<report>[^,\s)]+)(?:, fixed in (?P<fixed>[\d.]+))?\)"
)
SWITCH = re.compile(r"^#ifndef (MP_UNITS_\w+)")
VERSION = re.compile(r"\d+(?:\.\d+)*")


def version(text):
    return tuple(int(part) for part in text.split("."))


def msvc_version(text):
    """`_MSC_VER` of a version the support page writes as `19.5`."""
    major, _, minor = text.partition(".")
    return (int(major) * 100 + int(minor.ljust(2, "0")),)


@dataclass
class Line:
    path: str
    no: int
    compiler: str
    low: tuple | None
    high: tuple
    report: str
    fixed: str | None
    owner: str  # the hack's switch, or `path:no` outside `bits/hacks.h`
    status: str = ""
    detail: str = ""

    @property
    def where(self):
        return f"{self.path}:{self.no}"

    @property
    def text(self):
        versions = (
            ".".join(map(str, self.high))
            if self.low == self.high
            else (".".join(map(str, self.low)) if self.low else "")
            + ".."
            + ".".join(map(str, self.high))
        )
        fixed = f", fixed in {self.fixed}" if self.fixed else ""
        return f"UPSTREAM({self.compiler} {versions}, {self.report}{fixed})"


@dataclass
class Support:
    oldest: tuple
    excluded: set = field(default_factory=set)


# ---------------------------------------------------------------------------
# the lines


def read_lines():
    lines, errors = [], []
    out = subprocess.run(
        ["git", "grep", "-n", "UPSTREAM(", "--", *SOURCES],
        cwd=ROOT,
        capture_output=True,
        text=True,
    ).stdout
    for hit in out.splitlines():
        path, no, text = hit.split(":", 2)
        if "<compiler>" in text:  # the format description in `bits/hacks.h`
            continue
        m = LINE.search(text)
        if not m or m.group("compiler") not in COMPILERS or not m.group("versions"):
            errors.append(
                f"{path}:{no}: not `UPSTREAM(<compiler> <versions>, <report>"
                f"[, fixed in <version>])`: {text.strip()}"
            )
            continue
        low, _, high = m.group("versions").rpartition("..")
        if ".." not in m.group("versions"):
            low = high
        lines.append(
            Line(
                path,
                int(no),
                m.group("compiler"),
                version(low) if low else None,
                version(high),
                m.group("report"),
                m.group("fixed"),
                owner(path, int(no)) or f"{path}:{no}",
            )
        )
    return lines, errors


def owner(path, no):
    """The switch of the hack whose `UPSTREAM` line is at `path:no`, if any."""
    if not path.endswith("bits/hacks.h"):
        return None
    text = (ROOT / path).read_text().splitlines()
    for line in text[no:]:
        if m := SWITCH.match(line):
            return m.group(1)
        if not line.startswith("//"):
            return None
    return None


# ---------------------------------------------------------------------------
# the supported versions


def read_support():
    """Map each compiler to the oldest version the support page lists and its exclusions."""
    rows = [
        line for line in SUPPORT_PAGE.read_text().splitlines() if line.startswith("|")
    ]
    header = [cell.strip().lower() for cell in rows[0].strip("|").split("|")]
    for row in rows:
        cells = [cell.strip() for cell in row.strip("|").split("|")]
        if cells[0] == "**Minimum support**":
            break
    else:
        sys.exit(f"{SUPPORT_PAGE}: no `Minimum support` row")
    support = {}
    for name, cell in zip(header, cells):
        if name not in COMPILERS:
            continue
        convert = msvc_version if name == "msvc" else version
        oldest, *excluded = cell.split("&&")
        support[name] = Support(
            convert(VERSION.search(oldest).group()),
            {convert(VERSION.search(e).group()) for e in excluded},
        )
    for library, compiler in SUPPORT_COLUMN.items():
        support[library] = support[compiler]
    return support


def still_supported(line, support):
    """Whether any version `line` names is one the library still supports."""
    s = support[line.compiler]
    if line.high < s.oldest or (line.low == line.high and line.high in s.excluded):
        return False
    low = max(line.low or s.oldest, s.oldest)
    if len(low) == 1 and len(line.high) == 1:
        return any((v,) not in s.excluded for v in range(low[0], line.high[0] + 1))
    return True


# ---------------------------------------------------------------------------
# the reports


def fetch(url, headers=None):
    request = urllib.request.Request(
        url, headers={"User-Agent": "mp-units", **(headers or {})}
    )
    with urllib.request.urlopen(request, timeout=30) as response:
        return json.load(response)


def github(repo, number):
    headers = {"Accept": "application/vnd.github+json"}
    if token := os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN"):
        headers["Authorization"] = f"Bearer {token}"
    issue = fetch(f"https://api.github.com/repos/{repo}/issues/{number}", headers)
    if issue["state"] == "open":
        return "open", ""
    if (
        issue.get("pull_request", {}).get("merged_at")
        or issue.get("state_reason") == "completed"
    ):
        milestone = (issue.get("milestone") or {}).get("title")
        return "closed", f"milestone {milestone}" if milestone else ""
    return "closed", f"closed as {issue.get('state_reason') or 'not merged'}"


def bugzilla(number):
    bug = fetch(
        f"https://gcc.gnu.org/bugzilla/rest/bug/{number}"
        "?include_fields=status,resolution,target_milestone"
    )["bugs"][0]
    if bug["status"] not in ("RESOLVED", "VERIFIED", "CLOSED"):
        return "open", bug["status"]
    milestone = bug.get("target_milestone")
    if bug["resolution"] == "FIXED":
        return "closed", (
            f"target {milestone}" if milestone and milestone != "---" else ""
        )
    return "closed", f"resolved as {bug['resolution']}"


def gitlab(host, project, kind, number):
    kind = "merge_requests" if kind == "merge_requests" else "issues"
    item = fetch(
        f"https://{host}/api/v4/projects/{urllib.parse.quote(project, safe='')}/{kind}/{number}"
    )
    if item["state"] == "opened":
        return "open", ""
    milestone = (item.get("milestone") or {}).get("title")
    return "closed", f"milestone {milestone}" if milestone else ""


def query(report):
    """`(status, detail)` of a report: open, closed, by hand, or none."""
    if report == "none":
        return "none", ""
    if m := re.fullmatch(r"llvm#(\d+)", report):
        return github("llvm/llvm-project", m.group(1))
    if m := re.fullmatch(r"gcc#(\d+)", report):
        return bugzilla(m.group(1))
    if m := re.fullmatch(
        r"https://github\.com/([^/]+/[^/]+)/(?:issues|pull)/(\d+)", report
    ):
        return github(m.group(1), m.group(2))
    if m := re.fullmatch(
        r"https://(gitlab\.kitware\.com)/(.+?)/-/(issues|merge_requests)/(\d+)", report
    ):
        return gitlab(*m.groups())
    return "by hand", ""


# ---------------------------------------------------------------------------
# the report


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument(
        "--offline", action="store_true", help="don't look the reports up"
    )
    args = parser.parse_args()

    lines, errors = read_lines()
    for error in errors:
        print(error, file=sys.stderr)
    support = read_support()

    owners = {}
    for line in lines:
        owners.setdefault(line.owner, []).append(line)
    to_remove = [
        (name, group)
        for name, group in owners.items()
        if not any(still_supported(line, support) for line in group)
    ]

    statuses = {}
    if not args.offline:
        for report in sorted({line.report for line in lines}):
            try:
                statuses[report] = query(report)
            except (urllib.error.URLError, OSError, KeyError, ValueError) as e:
                statuses[report] = ("by hand", f"query failed: {e}")
    for line in lines:
        line.status, line.detail = statuses.get(line.report, ("", ""))

    closed = [line for line in lines if line.status == "closed" and not line.fixed]
    still_open = [line for line in lines if line.status == "open"]
    by_hand = [line for line in lines if line.status == "by hand"]

    def section(title, items):
        print(f"{title}: {len(items) or 'none'}")
        for item in items:
            print(f"  {item}")
        print()

    section(
        "Workarounds to remove (no supported compiler needs them)",
        [
            f"{name}: " + "; ".join(f"{line.text} at {line.where}" for line in group)
            for name, group in to_remove
        ],
    )
    if args.offline:
        print("Reports not looked up (--offline).")
    else:
        section(
            "Closed reports with no `fixed in`",
            [
                f"{line.where}: {line.text}"
                + (f" ({line.detail})" if line.detail else "")
                for line in closed
            ],
        )
        section(
            "Open reports",
            [
                f"{line.where}: {line.text}"
                + (" (marked fixed, still open)" if line.fixed else "")
                for line in still_open
            ],
        )
        section(
            "Reports to check by hand",
            [
                f"{line.where}: {line.text}"
                + (f" ({line.detail})" if line.detail else "")
                for line in by_hand
            ],
        )

    if errors:
        return 2
    return 1 if to_remove or closed else 0


if __name__ == "__main__":
    sys.exit(main())
