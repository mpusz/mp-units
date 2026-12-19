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

"""Claude Code `PostToolUse` hook: ask the agent to judge quantity names it just wrote.

The documentation italicizes a quantity name in prose (_sound pressure_), but not a
unit with the same name, a part of a longer name, a quotation, or the same word in
ordinary English ("the length of the buffer"). A script can't tell these apart, so
after each edit of a page under `docs/`, this hook lists the quantity names that the
edit wrote in plain text, and the agent decides about each one.

Only the lines the edit wrote are searched, so the rest of the page is never judged
again. A line and a name once listed are remembered in the repository's git directory,
shared by all its worktrees, and not listed again: the agent either italicized the
name or left it plain on purpose. A line whose text changes is new text.

The candidates come from `quantity-italics` in `scripts/check_conventions.py`.
"""

import hashlib
import json
import pathlib
import subprocess
import sys


def edited_texts(tool_name, tool_input):
    if tool_name == "Write":
        return [tool_input.get("content", "")]
    if tool_name == "Edit":
        return [tool_input.get("new_string", "")]
    if tool_name == "MultiEdit":
        return [edit.get("new_string", "") for edit in tool_input.get("edits", [])]
    return []


def written_lines(text, pieces):
    """The numbers of the lines of `text` that some piece of the edit wrote."""
    lines = set()
    for piece in pieces:
        if not piece.strip():
            continue
        start = text.find(piece)
        while start != -1:
            first = text.count("\n", 0, start) + 1
            lines.update(range(first, first + piece.count("\n") + 1))
            start = text.find(piece, start + 1)
    return lines


def seen_file(root):
    common = subprocess.run(
        ["git", "rev-parse", "--path-format=absolute", "--git-common-dir"],
        cwd=root,
        capture_output=True,
        text=True,
        check=True,
    ).stdout.strip()
    return pathlib.Path(common) / "mp-units" / "quantity-italics-seen"


def main():
    event = json.load(sys.stdin)
    path = pathlib.Path(event.get("tool_input", {}).get("file_path", ""))
    root = pathlib.Path(event.get("cwd", ".")).resolve()
    try:
        root = pathlib.Path(
            subprocess.run(
                ["git", "rev-parse", "--show-toplevel"],
                cwd=path.parent if path.parent.is_dir() else root,
                capture_output=True,
                text=True,
                check=True,
            ).stdout.strip()
        )
        rel = path.resolve().relative_to(root).as_posix()
    except (subprocess.CalledProcessError, ValueError):
        return 0

    sys.path.insert(0, str(root / "scripts"))
    import check_conventions

    if not check_conventions.is_checked_doc(rel) or not path.is_file():
        return 0
    text = path.read_text(encoding="utf-8")
    lines = written_lines(
        text, edited_texts(event.get("tool_name"), event.get("tool_input", {}))
    )
    if not lines:
        return 0

    page = text.splitlines()
    seen_path = seen_file(root)
    seen = set(seen_path.read_text().split()) if seen_path.is_file() else set()
    found = []
    for no, name in check_conventions.plain_quantity_names(
        text, check_conventions.quantity_names(), lines
    ):
        key = hashlib.sha1(
            f"{page[no - 1].strip()}\0{name.lower()}".encode()
        ).hexdigest()
        if key not in seen:
            seen.add(key)
            found.append((no, name, key))
    if not found:
        return 0

    seen_path.parent.mkdir(parents=True, exist_ok=True)
    with seen_path.open("a") as f:
        f.writelines(key + "\n" for _, _, key in found)

    listed = "\n".join(
        f'- {rel}:{no}: "{name}" in: {page[no - 1].strip()}' for no, name, _ in found
    )
    reason = (
        "Your edit wrote these quantity names in plain text. Judge each one in its "
        "sentence: italicize it (_name_) where it names the quantity; leave it plain where "
        "it is a unit with the same name, part of a longer quantity name, a quotation, or "
        "ordinary English. This list is shown once.\n" + listed
    )
    print(json.dumps({"decision": "block", "reason": reason}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
