#!/usr/bin/env python3
"""Check that the output shown on each example page is what the program prints.

A page under `docs/examples/` embeds its program with `--8<-- "example/<name>.cpp..."`
and shows what it prints in ```` ```text ```` blocks. The page is the only place that
output is written down. This script runs the built `<name>-headers` executable and
checks every `text` block on the page against it:

- a block is a run of consecutive output lines, and the blocks appear in the
  output in the order they appear on the page;
- a line that holds nothing but `...` stands for any number of omitted lines;
- trailing whitespace is ignored, since editors strip it from the page.

A trailing comment on a statement of the program that prints, as in
`std::cout << v1 << '\\n';  // 110 km/h`, is checked too, by the rule of
`check_doc_snippets.py`: it is a whole line of the output, and the comments come in the
order of the output.

A page that embeds no program, or shows no `text` block and embeds a program with no
such comment, is skipped. A page that embeds two programs is reported because its
blocks could belong to either.

It needs the examples built, so it is not a pre-commit hook. CI runs it in one
configuration (the Documentation workflow), and it does not check that the output
is the same on other compilers or platforms. `--list-targets` prints the CMake targets
it needs, to build only those.

The exit status is non-zero while any page differs from its program.
"""

import argparse
import difflib
import pathlib
import re
import subprocess
import sys

from check_doc_snippets import output_comments

ROOT = pathlib.Path(__file__).resolve().parent.parent
PAGES = ROOT / "docs" / "examples"

INCLUDE = re.compile(r'--8<--\s+"example/([A-Za-z0-9_]+)\.cpp[:"]')
FENCE_OPEN = re.compile(r"^(\s*)```text\s*$")
FENCE_CLOSE = re.compile(r"^\s*```\s*$")
ELISION = "..."


class Block:
    def __init__(self, line, lines):
        self.line = line  # 1-based line of the opening fence
        self.lines = lines


class Page:
    def __init__(self, path):
        self.path = path
        text = path.read_text(encoding="utf-8").splitlines()
        self.programs = sorted(
            {m.group(1) for line in text for m in INCLUDE.finditer(line)}
        )
        self.blocks = []
        i = 0
        while i < len(text):
            m = FENCE_OPEN.match(text[i])
            if m:
                indent = len(m.group(1))
                start = i
                body = []
                i += 1
                while i < len(text) and not FENCE_CLOSE.match(text[i]):
                    body.append(text[i][indent:].rstrip())
                    i += 1
                self.blocks.append(Block(start + 1, body))
            i += 1

    def comments(self):
        """The output comments of the page's program, by 0-based source line."""
        if len(self.programs) != 1:
            return {}
        source = ROOT / "example" / f"{self.programs[0]}.cpp"
        return output_comments(source.read_text(encoding="utf-8").splitlines())

    @property
    def rel(self):
        return self.path.relative_to(ROOT).as_posix()


def segments(block):
    """Split a block at its `...` lines into the runs of lines between them."""
    runs = [[]]
    for line in block.lines:
        if line.strip() == ELISION:
            runs.append([])
        else:
            runs[-1].append(line)
    return runs


def find(run, output, start):
    """Return the index of the first occurrence of `run` in `output` at or after `start`."""
    for k in range(start, len(output) - len(run) + 1):
        if output[k : k + len(run)] == run:
            return k
    return None


def match_block(block, output, start):
    """Match one block at or after `start`.

    Return the index just past it, or None with the run that was not found. A block is
    itself an excerpt, and a `...` is what separates two runs, so each run may begin
    anywhere after the previous one ends.
    """
    for run in segments(block):
        if not run:
            continue
        k = find(run, output, start)
        if k is None:
            return None, run, start
        start = k + len(run)
    return start, None, start


def closest(run, output, start):
    """The part of `output` to diff `run` against in a report.

    It starts where the longest leading part of `run` occurs, so the diff opens at the
    first line the page gets wrong. When not even the first line occurs, it is the
    window that looks most like `run`.
    """
    for length in range(len(run) - 1, 0, -1):
        k = find(run[:length], output, start)
        if k is not None:
            return output[k : k + len(run)]
    best, best_ratio = start, -1.0
    width = len(run)
    for k in range(start, max(start, len(output) - width) + 1):
        ratio = difflib.SequenceMatcher(None, run, output[k : k + width]).ratio()
        if ratio > best_ratio:
            best, best_ratio = k, ratio
    return output[best : best + width]


def check(page, bin_dir, timeout):
    """Return a list of problems with `page`, each a (title, details) pair."""
    if len(page.programs) != 1:
        return [
            (f"embeds {len(page.programs)} programs ({', '.join(page.programs)})", "")
        ]
    exe = bin_dir / f"{page.programs[0]}-headers"
    if not exe.is_file():
        return [(f"`{exe}` is not built", "")]
    try:
        proc = subprocess.run(
            [str(exe)], cwd=bin_dir, capture_output=True, text=True, timeout=timeout
        )
    except subprocess.TimeoutExpired:
        return [(f"`{exe.name}` did not finish in {timeout} s", "")]
    if proc.returncode != 0:
        return [(f"`{exe.name}` exited with {proc.returncode}", proc.stderr)]

    output = [line.rstrip() for line in proc.stdout.splitlines()]
    problems = []
    found = 0
    for i, want in sorted(page.comments().items()):
        want = want.rstrip()
        k = next((j for j in range(found, len(output)) if output[j] == want), None)
        if k is None:
            where = "anywhere" if want not in output else "in the order of the comments"
            problems.append(
                (
                    f"the comment at `example/{page.programs[0]}.cpp:{i + 1}` says `{want}`, "
                    f"which the program does not print {where}",
                    "",
                )
            )
        else:
            found = k + 1
    start = 0
    for block in page.blocks:
        end, run, at = match_block(block, output, start)
        if end is not None:
            start = end
            continue
        diff = difflib.unified_diff(
            run, closest(run, output, at), "page", "program", lineterm=""
        )
        problems.append(
            (
                f"the block at line {block.line} is not what `{exe.name}` prints",
                "\n".join(diff),
            )
        )
    return problems


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument(
        "--bin-dir",
        type=pathlib.Path,
        help="the directory holding the built `<name>-headers` example executables",
    )
    ap.add_argument(
        "--list-targets",
        action="store_true",
        help="print the CMake targets to build, one per line, and exit",
    )
    ap.add_argument("--timeout", type=int, default=60, help="seconds per program")
    ap.add_argument(
        "--summary", help="append the differences, as GitHub Markdown, to this file"
    )
    ap.add_argument(
        "pages", nargs="*", type=pathlib.Path, help="pages to check (default: all)"
    )
    args = ap.parse_args()

    paths = [p.resolve() for p in args.pages] or sorted(PAGES.glob("*.md"))
    pages = [
        pg for pg in map(Page, paths) if pg.programs and (pg.blocks or pg.comments())
    ]

    if args.list_targets:
        for name in sorted({p for pg in pages for p in pg.programs}):
            print(f"{name}-headers")
        return 0
    if args.bin_dir is None:
        ap.error("--bin-dir is required unless --list-targets is given")

    bad = {}
    for page in pages:
        problems = check(page, args.bin_dir.resolve(), args.timeout)
        status = "FAIL" if problems else "ok"
        print(f"{status:4}  {page.rel}")
        for title, details in problems:
            print(f"      {title}")
            for line in details.splitlines():
                print(f"        {line}")
        if problems:
            bad[page.rel] = problems

    print(f"\n{len(pages) - len(bad)} of {len(pages)} pages match their programs.")
    if args.summary and bad:
        with open(args.summary, "a", encoding="utf-8") as fh:
            fh.write("## Example output differs from its docs page\n\n")
            for rel, problems in bad.items():
                for title, details in problems:
                    fh.write(f"- `{rel}`: {title}\n")
                    if details:
                        fh.write("\n  ```diff\n")
                        for line in details.splitlines():
                            fh.write(f"  {line}\n")
                        fh.write("  ```\n")
            fh.write(
                "\nFix the program if it prints the wrong thing, otherwise update the page's "
                "`text` block. To reproduce, build the examples and run "
                "`python3 scripts/check_example_output.py --bin-dir <build>/example/Release`.\n"
            )
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
