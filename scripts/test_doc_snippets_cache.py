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
"""Regression test: an outcome compiled while a file it read changed is not cached.

A header outside the work directory is hashed by the first compile. It then changes
during the run, and a sample compiled after the change fails. That failure must not
be stored under the header's earlier contents, or restoring the header replays it.
"""

import os
import shutil
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check_doc_snippets as m  # noqa: E402

FIRST = '#include "dep.h"\nstatic_assert(v == 1);\n'
SECOND = '#include "dep.h"\nstatic_assert(v == 1);\n// second sample\n'


def run(tmp):
    work = tmp / "work"
    work.mkdir()
    cache_dir = tmp / "cache"
    cache_dir.mkdir()
    header = tmp / "dep.h"  # outside `work`, so it is kept as a dependency
    header.write_text("constexpr int v = 1;\n", encoding="utf-8")
    past = time.time() - 3600
    os.utime(header, (past, past))
    cxx = shutil.which("g++")
    assert cxx, "g++ is needed to run this test"
    cmd = [cxx, "-std=c++20", f"-I{tmp}", "-fsyntax-only"]

    first = m.ResultCache(cache_dir, work, cxx)
    r = first.compile(cmd, work / "a.cpp", FIRST, "", None, lambda: None)
    assert r.returncode == 0, f"the first sample should compile:\n{r.stderr}"

    # The header changes during the run, and the second sample fails on it.
    header.write_text("constexpr int v = 2;\n", encoding="utf-8")
    r = first.compile(cmd, work / "b.cpp", SECOND, "", None, lambda: None)
    assert r.returncode != 0, "the second sample should fail with the changed header"

    # Restored, the second sample compiles. Its stored failure must not be replayed.
    header.write_text("constexpr int v = 1;\n", encoding="utf-8")
    second = m.ResultCache(cache_dir, work, cxx)
    r = second.compile(cmd, work / "c.cpp", SECOND, "", None, lambda: None)
    assert r.returncode == 0, (
        "the restored header compiles, but the cache replayed a stale outcome:\n"
        f"{r.stderr}"
    )

    assert (
        str(header) in first.changed
    ), f"the changed header is not named: {first.changed}"
    assert first.affected == 1, f"one compile was affected, not {first.affected}"


def main():
    tmp = Path(tempfile.mkdtemp(prefix="doc-snippets-cache-test-"))
    try:
        run(tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print("ok")


if __name__ == "__main__":
    main()
