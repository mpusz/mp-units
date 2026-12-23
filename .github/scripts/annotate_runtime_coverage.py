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
import re
from itertools import groupby
from pathlib import Path

from runtime_coverage import SOURCE_ROOT, read_lcov, run

HUNK = re.compile(r"^@@ -[0-9]+(?:,[0-9]+)? \+([0-9]+)(?:,([0-9]+))? @@", re.MULTILINE)
DIFF = (
    "git",
    "--literal-pathspecs",
    "diff",
    "--no-ext-diff",
    "--no-textconv",
    "--find-renames",
)


def changed_files(base):
    records = run(*DIFF, "--name-status", "-z", "--diff-filter=AMR", base, "HEAD")
    fields = iter(records.split("\0")[:-1])
    for status in fields:
        source = next(fields)
        if status.startswith("R"):
            yield next(fields), source
        else:
            yield source, None


def uncovered_ranges(patch, coverage):
    for start, count in HUNK.findall(patch):
        start = int(start)
        changed = range(start, start + int(count or 1))
        for uncovered, group in groupby(
            changed, lambda line: coverage.get(line) is False
        ):
            if uncovered:
                first = next(group)
                yield first, max(group, default=first)


def escape_property(value):
    for character, escape in (
        ("%", "%25"),
        ("\r", "%0D"),
        ("\n", "%0A"),
        (":", "%3A"),
        (",", "%2C"),
    ):
        value = value.replace(character, escape)
    return value


def main():
    parser = argparse.ArgumentParser(
        description="Annotate uncovered lines added by a pull request"
    )
    parser.add_argument("lcov", type=Path)
    parser.add_argument("base_sha")
    args = parser.parse_args()

    files, _ = read_lcov(args.lcov.read_text())
    base = run("git", "merge-base", "HEAD", args.base_sha).strip()
    count = 0
    for filename, previous_name in changed_files(base):
        coverage = files.get((SOURCE_ROOT.parent / filename).resolve())
        if not coverage:
            continue
        paths = [previous_name, filename] if previous_name else [filename]
        patch = run(*DIFF, "--no-color", "--unified=0", base, "HEAD", "--", *paths)
        for first, last in uncovered_ranges(patch, coverage):
            print(
                f"::warning file={escape_property(filename)},line={first},endLine={last},"
                "title=Missing runtime coverage::Changed code was not executed by the runtime tests."
            )
            count += last - first + 1
    print(f"Changed lines without runtime coverage: {count}")


if __name__ == "__main__":
    main()
