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

"""Check the repository conventions that a compiler and a formatter don't see.

Each check is a pre-commit hook of its own (see `.pre-commit-config.yaml`), run as
`check_conventions.py <check> [files...]`. The rules behind them are in `AGENTS.md`
and `.claude/rules/`.

Some checks look only at the lines a change adds, so that the existing code is not
reported: the hundreds of short names already in the tests stay until a compiler
complains about one. Those read the staged diff (`git diff --cached`), or the diff
between `PRE_COMMIT_FROM_REF` and `PRE_COMMIT_TO_REF` when pre-commit runs with
`--from-ref`/`--to-ref`, or between `--from-ref` and `--to-ref` given here. Under
`pre-commit run --all-files` with nothing staged they have nothing to check.

- `unit-symbol-names` (added lines): a new local, parameter, or lambda capture under
  `src/`, `test/`, or `example/` named after a unit symbol or one lowercase letter. MSVC reports
  the shadowing (C4456-C4459) where GCC and Clang never do.
- `include-at-top` (whole file): an `#include` after the first line of code.
- `contract-pairs` (whole file): an `MP_UNITS_PRE` predicate without a token-identical
  `MP_UNITS_EXPECTS` in the body, or an `MP_UNITS_PRE_DEFERRED` one without its
  `MP_UNITS_PRE_DEFERRED_COMPAT`. The `MP_UNITS_POST` copies are not compared: the
  body names the result differently.
- `noexcept-pre` (whole file): `noexcept` on a declaration that carries a precondition.
- `license-header` (added files): a new source file without the MIT license block.
- `storage-member` (added lines): a new read of the storage member of `quantity`
  outside the framework code that constructs and casts quantities.
- `hack-version-branch` (whole file, `bits/hacks.h`): a hack's branch on a compiler with
  an upper bound while an `UPSTREAM` report for it is open, or without one when every
  report for it says `fixed in`.
- `comment-alignment` (added lines): two consecutive lines of a C++ sample whose
  trailing comments start one or two columns apart.
- `changelog-terse` (added lines): a CHANGELOG entry longer than two lines.
- `learning-counts` (whole file): the tutorials and workshops the learning-resources
  blog post lists, counts, and times differ from `docs/tutorials/` and
  `docs/workshops/`.
- `quantity-italics` (added lines): a quantity name in plain text in the prose of the
  documentation. The names come from every `QuantitySpec` the library, the examples, and
  the documentation samples define. These are candidates, not errors: a unit can share
  its name with a quantity ("elementary charge"), a name can be part of a longer one
  ("sound pressure level"), and a word can be ordinary English ("the length of the
  buffer"). So this check is no pre-commit hook. The Claude Code hook
  `.claude/hooks/quantity_italics.py` hands the candidates to the agent to judge.
"""

import argparse
import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# ---------------------------------------------------------------------------
# the diff


def git(*args):
    return subprocess.run(
        ["git", *args], cwd=ROOT, capture_output=True, text=True, check=True
    ).stdout


def diff_range(args):
    from_ref = args.from_ref or os.environ.get("PRE_COMMIT_FROM_REF")
    to_ref = args.to_ref or os.environ.get("PRE_COMMIT_TO_REF")
    if from_ref and to_ref:
        return [f"{from_ref}...{to_ref}"]
    return ["--cached"]


def added_lines(args, files, removed=None):
    """Map each of `files` to {line number: text} of the lines the change adds.

    When `removed` is a dict, it receives each file's removed lines as a list.
    """
    if not files:
        return {}
    out = git(
        "diff", "-U0", "--no-color", "--no-ext-diff", *diff_range(args), "--", *files
    )
    result = {}
    path = None
    line_no = 0
    for line in out.splitlines():
        if line.startswith("+++ "):
            path = line[6:] if line.startswith("+++ b/") else None
            if path is not None:
                result.setdefault(path, {})
        elif line.startswith("--- "):
            continue
        elif line.startswith("@@"):
            m = re.match(r"@@ -\S+ \+(\d+)(?:,\d+)? @@", line)
            line_no = int(m.group(1))
        elif line.startswith("+") and path is not None:
            result[path][line_no] = line[1:]
            line_no += 1
        elif line.startswith("-") and path is not None and removed is not None:
            removed.setdefault(path, []).append(line[1:])
    return result


def added_files(args, files):
    if not files:
        return []
    out = git("diff", "--name-only", "--diff-filter=A", *diff_range(args), "--", *files)
    return out.split()


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


# ---------------------------------------------------------------------------
# C++ text helpers

STRING = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')


def code_part(line):
    """The line without string and character literals and without a `//` comment."""
    line = STRING.sub('""', line)
    return line.split("//", 1)[0]


def strip_comments(text):
    """Blank out comments and literals, keeping every offset and line break."""

    def blank(m):
        return re.sub(r"[^\n]", " ", m.group(0))

    return re.sub(
        r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'',
        blank,
        text,
        flags=re.S,
    )


def balanced(text, start, open_ch="(", close_ch=")"):
    """Index just past the bracket that closes the one at `start`, or None."""
    depth = 0
    for i in range(start, len(text)):
        if text[i] == open_ch:
            depth += 1
        elif text[i] == close_ch:
            depth -= 1
            if depth == 0:
                return i + 1
    return None


def line_of(text, offset):
    return text.count("\n", 0, offset) + 1


def squash(text):
    return re.sub(r"\s+", "", text)


# ---------------------------------------------------------------------------
# unit-symbol-names

UNIT_SYMBOLS_NS = re.compile(r"namespace ([a-z_]+::)*unit_symbols")
SYMBOL_DECL = re.compile(
    r"inline constexpr (?:auto|struct [A-Za-z_0-9]+) ([A-Za-z_][A-Za-z_0-9]*)(?: =|;)"
)


def unit_symbols():
    """Every unit symbol the systems define (what the awk recipe in AGENTS.md printed)."""
    names = set()
    for path in (ROOT / "src" / "systems" / "include").rglob("*.h"):
        in_ns = False
        for line in path.read_text(encoding="utf-8").splitlines():
            if UNIT_SYMBOLS_NS.search(line):
                in_ns = True
            if in_ns and line.startswith("}"):
                in_ns = False
            if in_ns:
                m = SYMBOL_DECL.search(line)
                if m:
                    names.add(m.group(1))
    return names


NOT_A_TYPE = {
    "return",
    "co_return",
    "co_yield",
    "co_await",
    "throw",
    "case",
    "goto",
    "new",
    "delete",
    "typename",
    "class",
    "struct",
    "union",
    "enum",
    "using",
    "namespace",
    "template",
    "concept",
    "friend",
    "else",
    "do",
    "sizeof",
    "alignof",
    "decltype",
    "operator",
    "export",
    "import",
    "module",
    "requires",
    "static_assert",
    "public",
    "private",
    "protected",
}
IDENT = r"[A-Za-z_]\w*"
# clang-format puts `*` and `&` next to the type (`T* p`), so `a * b;` is an expression
DECLARATION = re.compile(
    rf"(?<![\w.>:])({IDENT}(?:::{IDENT})*(?:<[^;(){{}}]*>)?)(?:\s+const)?[&*]{{0,2}}\s+"
    rf"({IDENT})\s*(?==|\{{|;|,|\)|:(?!:)|\[\d*\]\s*[=;{{])"
)
BINDING = re.compile(r"\bauto\s*&{0,2}\s*\[([^\]]*)\]")
LAMBDA = re.compile(
    r"(?:^|[(=,{;]|\breturn)\s*\[([^\[\]]*)\]\s*(?:\(|\{|<|mutable\b|->)"
)


def declared_names(code):
    names = []
    for m in DECLARATION.finditer(code):
        type_name, name = m.group(1), m.group(2)
        if type_name.split("<")[0] in NOT_A_TYPE:
            continue
        names.append(name)
    for m in BINDING.finditer(code):
        names += [n.strip() for n in m.group(1).split(",")]
    for m in LAMBDA.finditer(code):
        for capture in m.group(1).split(","):
            capture = capture.strip().lstrip("&").strip()
            capture = capture.split("=")[0].strip()
            if capture.endswith("..."):
                capture = capture[:-3]
            if re.fullmatch(IDENT, capture) and capture != "this":
                names.append(capture)
    return names


def check_unit_symbol_names(args, files):
    files = [f for f in files if re.match(r"(src|test|example)/.*\.(h|cpp)$", f)]
    symbols = unit_symbols()
    problems = []
    removed = {}
    for path, lines in sorted(added_lines(args, files, removed).items()):
        # a name the change only carries over from an edited line is not new
        kept = {
            n for line in removed.get(path, []) for n in declared_names(code_part(line))
        }
        for no, text in sorted(lines.items()):
            stripped = text.strip()
            if stripped.startswith(
                ("#", "//", "*", "/*", "inline constexpr", "using ")
            ):
                continue
            for name in declared_names(code_part(text)):
                # an uppercase name is a template parameter (`T`, `QS`), which is fine
                if not name[0].islower() or name in kept:
                    continue
                if re.fullmatch(r"[a-z]", name):
                    why = "is one lowercase letter"
                elif name in symbols:
                    why = "is a unit symbol"
                else:
                    continue
                problems.append(
                    f"{path}:{no}: `{name}` {why}; MSVC warns when a name shadows a unit "
                    "symbol, so pick a descriptive name"
                )
    return problems


# ---------------------------------------------------------------------------
# include-at-top


MACRO_CALL = re.compile(r"[A-Z_][A-Z0-9_]*\s*(\(.*)?$")


def check_include_at_top(args, files):
    """An include after code, in the same preprocessor branch or after a closed block.

    The alternative branches of one `#if` are independent, and a line that only invokes
    a macro (`MP_UNITS_DIAGNOSTIC_PUSH`, `MP_UNITS_DEPRECATED_HEADER(...)`) is not code.
    """
    problems = []
    for path in files:
        if not path.endswith(".h"):
            continue
        text = strip_comments(read(path))
        # one frame per open `#if`: the first line of code in its current branch, and in
        # any branch of it that has ended
        stack = [{"seen": None, "block": None}]
        continued = False
        open_parens = 0
        for no, line in enumerate(text.splitlines(), 1):
            stripped = line.strip()
            if continued:
                continued = stripped.endswith("\\")
                continue
            if open_parens:
                open_parens += stripped.count("(") - stripped.count(")")
                continue
            if not stripped:
                continue
            if stripped.startswith("#"):
                continued = stripped.endswith("\\")
                directive = re.match(r"#\s*(\w+)", stripped)
                directive = directive.group(1) if directive else ""
                if directive.startswith("if"):
                    stack.append({"seen": None, "block": None})
                elif directive in ("elif", "elifdef", "elifndef", "else"):
                    stack[-1]["block"] = stack[-1]["block"] or stack[-1]["seen"]
                    stack[-1]["seen"] = None
                elif directive == "endif" and len(stack) > 1:
                    frame = stack.pop()
                    seen = frame["block"] or frame["seen"]
                    stack[-1]["seen"] = stack[-1]["seen"] or seen
                elif directive == "include":
                    seen = next((f["seen"] for f in stack if f["seen"]), None)
                    if seen:
                        problems.append(
                            f"{path}:{no}: `#include` after the code at line {seen}; "
                            "every include sits at the top of a header"
                        )
                continue
            if re.match(r"(export\s+)?import\s+[\w.:]+\s*;", stripped):
                continue
            if MACRO_CALL.match(stripped):
                open_parens = stripped.count("(") - stripped.count(")")
                continue
            stack[-1]["seen"] = stack[-1]["seen"] or no
    return problems


# ---------------------------------------------------------------------------
# contract-pairs and noexcept-pre

PAIRS = {
    "MP_UNITS_PRE": "MP_UNITS_EXPECTS",
    "MP_UNITS_PRE_DEFERRED": "MP_UNITS_PRE_DEFERRED_COMPAT",
}
SIGNATURE_CONTRACT = re.compile(
    r"(?<!define )\b(MP_UNITS_PRE|MP_UNITS_PRE_DEFERRED)\s*\("
)


def contracts(text):
    """Yield (macro, predicate, offset, end) for each precondition on a declaration."""
    for m in SIGNATURE_CONTRACT.finditer(text):
        open_at = m.end() - 1
        end = balanced(text, open_at)
        if end is None:
            continue
        yield m.group(1), text[open_at + 1 : end - 1], m.start(), end


def body_after(text, pos):
    """The function body that follows the declaration ending at `pos`, or None.

    Parentheses (a postcondition, a member initializer) are skipped whole, and so is a
    brace that follows a name inside a member initializer list (`num{n}`).
    """
    i = pos
    in_initializers = False
    while i < len(text):
        ch = text[i]
        if ch == "(":
            i = balanced(text, i) or len(text)
            continue
        if ch == ";":
            return None
        if ch == ":" and text[i : i + 2] != "::" and text[i - 1] != ":":
            in_initializers = True
        if ch == "{":
            end = balanced(text, i, "{", "}")
            if end is None:
                return None
            if in_initializers and re.search(r"[\w>]\s*$", text[:i]):
                i = end
                continue
            return text[i:end]
        i += 1
    return None


def unparenthesized(expr):
    while expr.startswith("(") and balanced(expr, 0) == len(expr):
        expr = expr[1:-1]
    return expr


def check_contract_pairs(args, files):
    problems = []
    for path in files:
        text = strip_comments(read(path))
        for macro, predicate, offset, end in contracts(text):
            body = body_after(text, end)
            if body is None:
                continue
            copy = PAIRS[macro]
            copies = []
            for m in re.finditer(rf"\b{copy}\s*\(", body):
                close = balanced(body, m.end() - 1)
                if close:
                    copies.append(unparenthesized(squash(body[m.end() : close - 1])))
            if unparenthesized(squash(predicate)) not in copies:
                problems.append(
                    f"{path}:{line_of(text, offset)}: `{macro}({' '.join(predicate.split())})` "
                    f"has no token-identical `{copy}` in the body; the two copies must say "
                    "the same thing, since each is live on some contract backends only"
                )
    return problems


def check_noexcept_pre(args, files):
    problems = []
    for path in files:
        text = strip_comments(read(path))
        for macro, _, offset, _ in contracts(text):
            start = max(text.rfind(";", 0, offset), text.rfind("}", 0, offset))
            declaration = text[start + 1 : offset]
            # a `consteval` function has no run time, so no handler can throw out of it
            if re.search(r"\bnoexcept\b", declaration) and not re.search(
                r"\bconsteval\b", declaration
            ):
                problems.append(
                    f"{path}:{line_of(text, offset)}: `noexcept` on a function with a "
                    "precondition (the Lakos rule): a violation handler that throws "
                    "would end in `std::terminate`"
                )
    return problems


# ---------------------------------------------------------------------------
# license-header


def check_license_header(args, files):
    files = [
        f for f in files if re.search(r"(\.h|\.cpp|\.py|(^|/)CMakeLists\.txt)$", f)
    ]
    problems = []
    for path in added_files(args, files):
        head = read(path).splitlines()[:5]
        if not any("The MIT License (MIT)" in line for line in head):
            problems.append(
                f"{path}: a new file starts with the MIT license block; copy it from a "
                "neighboring file"
            )
    return problems


# ---------------------------------------------------------------------------
# storage-member

STORAGE_READERS = {
    "src/core/include/mp-units/framework/quantity.h",
    "src/core/include/mp-units/framework/quantity_point.h",
    "src/core/include/mp-units/framework/quantity_cast.h",
    "src/core/include/mp-units/framework/quantity_spec_definitions.h",
    "src/core/include/mp-units/framework/reference_operators.h",
    "src/core/include/mp-units/bits/sudo_cast.h",
}


def check_storage_member(args, files):
    problems = []
    for path, lines in sorted(added_lines(args, files).items()):
        if path in STORAGE_READERS:
            continue
        for no, text in sorted(lines.items()):
            if "numerical_value_is_an_implementation_detail_" in text:
                problems.append(
                    f"{path}:{no}: reads the storage member of `quantity`; use "
                    "`numerical_value_ref_in` or `numerical_value_in`"
                )
    return problems


# ---------------------------------------------------------------------------
# hack-version-branch


COMPILER_MACRO = {
    "gcc": "MP_UNITS_COMP_GCC",
    "clang": "MP_UNITS_COMP_CLANG",
    "apple-clang": "MP_UNITS_COMP_APPLE_CLANG",
    "msvc": "MP_UNITS_COMP_MSVC",
}
UPSTREAM_LINE = re.compile(r"^// UPSTREAM\((\S+) [^,]*, ([^,)]+)(, fixed in [^)]+)?\)")


def check_hack_version_branch(args, files):
    """Each hack's `#if` against its `UPSTREAM` lines, per compiler it names.

    A report on file without `fixed in` means no release fixes the bug, so the branch
    has no upper bound; with `fixed in` on every line, it has one. A compiler named only
    with `none` reports is not checked, and neither is a standard library.
    """
    problems = []
    for path in files:
        if not path.endswith("bits/hacks.h"):
            continue
        lines = read(path).splitlines()
        upstream = []
        for no, line in enumerate(lines, 1):
            if m := UPSTREAM_LINE.match(line):
                upstream.append((no, m.group(1), m.group(2), bool(m.group(3))))
                continue
            if not upstream or line.startswith("#ifndef"):
                continue
            if not line.startswith("#if "):
                upstream = []
                continue
            condition, i = line, no
            while condition.endswith("\\"):
                condition = condition[:-1] + lines[i]
                i += 1
            for compiler, macro in COMPILER_MACRO.items():
                entries = [e for e in upstream if e[1] == compiler]
                if not entries or not re.search(rf"\b{macro}\b", condition):
                    continue
                bounded = re.search(rf"\b{macro}\s*(==|<=?)\s*\d", condition)
                open_reports = [e for e in entries if e[2] != "none" and not e[3]]
                if open_reports and bounded:
                    problems.append(
                        f"{path}:{no}: `{macro}` has an upper bound while the report on line "
                        f"{open_reports[0][0]} is open; leave the branch open until a release "
                        "fixes the bug"
                    )
                elif all(e[3] for e in entries) and not bounded:
                    problems.append(
                        f"{path}:{no}: `{macro}` has no upper bound while every `UPSTREAM` line "
                        "for it says `fixed in`; end the branch below the fixing release"
                    )
            upstream = []
    return problems


# ---------------------------------------------------------------------------
# comment-alignment

FENCE = re.compile(r"^\s*(```+|~~~+)\s*(\S*)")


def sample_lines(path, text):
    """Yield runs of (line number, code) for each C++ sample in a page or a header."""
    lines = text.splitlines()
    if path.endswith(".md"):
        run, fence = None, None
        for no, line in enumerate(lines, 1):
            m = FENCE.match(line)
            if run is None and m and m.group(2).lstrip("{.").startswith("cpp"):
                run, fence = [], m.group(1)
            elif (
                run is not None
                and m
                and m.group(1).startswith(fence)
                and not m.group(2)
            ):
                yield run
                run = None
            elif run is not None:
                run.append((no, line))
    else:
        run = None
        for no, line in enumerate(lines, 1):
            body = re.sub(r"^\s*(\*|///?)", "", line)
            if "@code" in line:
                run = []
            elif "@endcode" in line and run is not None:
                yield run
                run = None
            elif run is not None:
                run.append((no, body))


def comment_column(code):
    """The column of a trailing `//` comment that follows code, or None."""
    blanked = STRING.sub(lambda m: " " * len(m.group(0)), code)
    at = blanked.find("//")
    if at <= 0 or not blanked[:at].strip():
        return None
    return at


def check_comment_alignment(args, files):
    files = [f for f in files if re.search(r"\.(md|h)$", f)]
    problems = []
    for path, added in sorted(added_lines(args, files).items()):
        for run in sample_lines(path, read(path)):
            for (no1, code1), (no2, code2) in zip(run, run[1:]):
                if no1 not in added and no2 not in added:
                    continue
                col1, col2 = comment_column(code1), comment_column(code2)
                if col1 is not None and col2 is not None and 0 < abs(col1 - col2) <= 2:
                    problems.append(
                        f"{path}:{no2}: its trailing comment starts {abs(col1 - col2)} "
                        f"column(s) away from the one on line {no1}; align the comments "
                        "of a block to one column"
                    )
    return problems


# ---------------------------------------------------------------------------
# changelog-terse


def check_changelog_terse(args, files):
    files = [f for f in files if f == "CHANGELOG.md"]
    problems = []
    for path, added in sorted(added_lines(args, files).items()):
        entry = None
        for no, line in enumerate(read(path).splitlines() + [""], 1):
            if re.match(r"- ", line) or not line.startswith("  "):
                if entry and len(entry) > 2 and any(n in added for n in entry):
                    problems.append(
                        f"{path}:{entry[0]}: the entry takes {len(entry)} lines; keep it to "
                        "one or two, and put the rationale in the commit message or the docs"
                    )
                entry = [no] if line.startswith("- ") else None
            elif entry is not None:
                entry.append(no)
    return problems


# ---------------------------------------------------------------------------
# quantity-italics

QUANTITY_DEFINITION = re.compile(
    r"QUANTITY_SPEC\(\s*(\w+)|struct\s+(\w+)\s+(?:final\s*)?:\s*quantity_spec\s*<"
)
# names that the definitions yield but that never name a quantity in prose
NOT_QUANTITY_NAMES = {"name"}
GENERATED_DOCS = re.compile(
    r"^docs/(reference/systems_reference|reference/api_reference/mrdocs)/"
)


def quantity_names():
    """Every quantity the library, the examples, and the docs samples define, in words.

    `sound_pressure` becomes "sound pressure" and `SamplingRate` "sampling rate". A name
    with a one-letter word (`length_a`) or a `_spec` suffix names a sample's variable,
    not a quantity, and is left out.
    """
    sources = [
        *ROOT.glob("src/**/*.h"),
        *ROOT.glob("example/**/*.h"),
        *ROOT.glob("example/**/*.cpp"),
        *ROOT.glob("docs/**/*.md"),
    ]
    names = set()
    for path in sources:
        if GENERATED_DOCS.match(path.relative_to(ROOT).as_posix()):
            continue
        for m in QUANTITY_DEFINITION.finditer(path.read_text(encoding="utf-8")):
            ident = (m.group(1) or m.group(2)).strip("_")
            ident = re.sub(r"(?<=[a-z])(?=[A-Z])", "_", ident)
            words = ident.split("_")
            if any(len(w) < 2 for w in words) or words[-1] == "spec":
                continue
            name = " ".join(words).lower()
            if name not in NOT_QUANTITY_NAMES:
                names.add(name)
    return names


# the parts of a Markdown line that aren't prose to italicize
NOT_PROSE = re.compile(
    r"`[^`]*`"  # inline code
    r"|\]\([^)]*\)"  # a link target (the link text stays)
    r"|\$\$?[^$]*\$\$?"  # math
    r"|<[^>]*>"  # an HTML tag
    r"|!\[[^\]]*\]\([^)]*\)"  # an image
    r"|\{[^}]*\}"  # an attribute list
    r"|\*\*[^*]+\*\*"  # bold
    r"|(?<![\w*])\*[^*\s][^*]*\*(?![\w*])"  # italic with asterisks
    r"|(?<!\w)_[^_\s][^_]*_(?!\w)"  # italic with underscores
)


def prose_text(text):
    """The prose of a Markdown page, with the same lines, everything else blanked out.

    Code blocks, front matter, headings, and admonition titles become empty lines.
    Within each paragraph, inline code, links targets, math, markup, and the words
    already in italics or bold become spaces, so that a name broken across two lines
    is still found and its line number stays right.
    """
    fence = None
    lines = text.splitlines()
    start = 0
    if lines and lines[0].strip() == "---":
        end = next((i for i in range(1, len(lines)) if lines[i].strip() == "---"), 0)
        start = end + 1
    prose = [""] * len(lines)
    for i in range(start, len(lines)):
        stripped = lines[i].lstrip()
        m = re.match(r"(```+|~~~+)", stripped)
        if fence:
            if m and m.group(1)[0] == fence[0] and len(m.group(1)) >= len(fence):
                fence = None
            continue
        if m:
            fence = m.group(1)
            continue
        if not stripped.startswith(("#", "!!!", "???")):
            prose[i] = lines[i]
    paragraphs = re.split(r"(\n\s*\n)", "\n".join(prose))
    return "".join(
        NOT_PROSE.sub(lambda g: re.sub(r"[^\n]", " ", g.group(0)), part)
        for part in paragraphs
    )


def quantity_name_pattern(names):
    alternatives = "|".join(
        re.escape(n).replace(r"\ ", r"\s+")
        for n in sorted(names, key=len, reverse=True)
    )
    return re.compile(rf"(?<![\w-])(?:{alternatives})(?![\w-])", re.IGNORECASE)


def plain_quantity_names(text, names, lines=None):
    """Yield (line number, name) for each quantity name in plain prose.

    The longest name wins, so "kinetic energy" is one finding, not "energy" too. A name
    broken across two lines is reported at its first line. With `lines`, only the names
    on those line numbers are reported.
    """
    prose = prose_text(text)
    for m in quantity_name_pattern(names).finditer(prose):
        first = prose.count("\n", 0, m.start()) + 1
        last = first + m.group(0).count("\n")
        if lines is None or any(no in lines for no in range(first, last + 1)):
            yield first, " ".join(m.group(0).split())


def is_checked_doc(path):
    return (
        path.startswith("docs/")
        and path.endswith(".md")
        and not GENERATED_DOCS.match(path)
    )


def check_quantity_italics(args, files):
    files = [f for f in files if is_checked_doc(f)]
    names = quantity_names()
    problems = []
    for path, added in sorted(added_lines(args, files).items()):
        for no, name in plain_quantity_names(read(path), names, set(added)):
            problems.append(
                f'{path}:{no}: "{name}" may name a quantity; italicize it if so'
            )
    return problems


# ---------------------------------------------------------------------------
# learning-counts

POST = "docs/blog/posts/interactive-learning-tutorials-and-workshops.md"
SECTION_TIME = re.compile(r"^#+\s*(\d+)\.\s*([^(]+?)\s*\(~?(\d+)\s*minutes\)", re.M)


def pages(kind):
    return {
        p.relative_to(ROOT / "docs").as_posix()
        for p in (ROOT / "docs" / kind).glob("*/*.md")
        if p.name != "index.md"
    }


def check_learning_counts(args, files):
    post = read(POST)
    problems = []
    linked = set(
        re.findall(r"\]\(\.\./\.\./((?:tutorials|workshops)/[^/)#]+/[^)#]+\.md)", post)
    )
    for kind in ("tutorials", "workshops"):
        actual = pages(kind)
        listed = {p for p in linked if p.startswith(kind + "/")}
        for p in sorted(actual - listed):
            problems.append(f"{POST}: doesn't list docs/{p}")
        for p in sorted(listed - actual):
            problems.append(f"{POST}: lists docs/{p}, which doesn't exist")
    n_tutorials, n_workshops = len(pages("tutorials")), len(pages("workshops"))
    for m in re.finditer(r"(\d+) step-by-step tutorials|all (\d+) lessons", post):
        said = int(m.group(1) or m.group(2))
        if said != n_tutorials:
            problems.append(
                f"{POST}: says {said} tutorials, the docs have {n_tutorials}"
            )
    for m in re.finditer(r"\*\*(\d+) workshops\*\*", post):
        if int(m.group(1)) != n_workshops:
            problems.append(
                f"{POST}: says {m.group(1)} workshops, the docs have {n_workshops}"
            )
    index = read("docs/tutorials/index.md")
    times = {int(n): int(t) for n, _, t in SECTION_TIME.findall(index)}
    for n, name, t in SECTION_TIME.findall(post):
        if int(n) in times and times[int(n)] != int(t):
            problems.append(
                f"{POST}: section {n} ({name}) takes ~{t} minutes there and "
                f"~{times[int(n)]} in docs/tutorials/index.md"
            )
    total = sum(times.values())
    for m in re.finditer(r"~(\d+) minutes to complete all tutorials", index):
        if int(m.group(1)) != total:
            problems.append(
                f"docs/tutorials/index.md: says ~{m.group(1)} minutes in total, the "
                f"sections add up to {total}"
            )
    for m in re.finditer(r"~(\d+(?:\.\d+)?) hours", post):
        if abs(float(m.group(1)) - total / 60) > 0.25:
            problems.append(
                f"{POST}: says ~{m.group(1)} hours, the sections add up to {total} minutes"
            )
    return problems


# ---------------------------------------------------------------------------

CHECKS = {
    "unit-symbol-names": check_unit_symbol_names,
    "include-at-top": check_include_at_top,
    "contract-pairs": check_contract_pairs,
    "noexcept-pre": check_noexcept_pre,
    "license-header": check_license_header,
    "storage-member": check_storage_member,
    "hack-version-branch": check_hack_version_branch,
    "comment-alignment": check_comment_alignment,
    "changelog-terse": check_changelog_terse,
    "learning-counts": check_learning_counts,
    "quantity-italics": check_quantity_italics,
}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("check", choices=sorted(CHECKS))
    ap.add_argument("files", nargs="*", help="the files to check (paths from the root)")
    ap.add_argument("--from-ref", help="check the lines added since this revision")
    ap.add_argument("--to-ref", help="... up to this one")
    args = ap.parse_args()
    files = [pathlib.Path(f).as_posix() for f in args.files]
    problems = CHECKS[args.check](args, files)
    for problem in problems:
        print(problem)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
