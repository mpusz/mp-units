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

import argparse
import difflib
import re
import subprocess
import sys
import tempfile
from pathlib import Path

FUNCTIONS = (
    ("mp_units_speed", "plain_speed"),
    ("mp_units_area", "plain_area"),
)


def function_instructions(assembly: str, name: str) -> list[str]:
    """Return a function's instructions, ignoring assembler metadata and labels."""
    match = re.search(rf"(?m)^{re.escape(name)}:[ \t]*(?:#.*)?$", assembly)
    if match is None:
        raise ValueError(f"could not find function {name!r} in generated assembly")

    instructions = []
    for line in assembly[match.end() :].splitlines():
        instruction = line.partition("#")[0].strip()
        if instruction.startswith((".Lfunc_end", ".size ")):
            break
        if not instruction or instruction.startswith(".") or instruction.endswith(":"):
            continue
        instructions.append(" ".join(instruction.split()))
    return instructions


def main() -> int:
    parser = argparse.ArgumentParser(
        description="compare mp-units code with plain C++ assembly"
    )
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--source", required=True, type=Path)
    parser.add_argument("--core-include", required=True, type=Path)
    parser.add_argument("--systems-include", required=True, type=Path)
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix="mp-units-assembly-") as temp_dir:
        assembly_file = Path(temp_dir) / "assembly.s"
        command = [
            args.compiler,
            "-std=c++23",
            "-O2",
            "-march=x86-64",
            "-stdlib=libc++",
            "-fno-asynchronous-unwind-tables",
            "-fno-unwind-tables",
            "-fno-stack-protector",
            "-DMP_UNITS_API_CONTRACTS=0",
            f"-I{args.core_include}",
            f"-I{args.systems_include}",
            "-S",
            str(args.source),
            "-o",
            str(assembly_file),
        ]
        result = subprocess.run(command, capture_output=True, text=True, check=False)
        if result.returncode != 0:
            sys.stderr.write(result.stdout)
            sys.stderr.write(result.stderr)
            return result.returncode

        assembly = assembly_file.read_text(encoding="utf-8")

    failed = False
    for mp_units_name, plain_name in FUNCTIONS:
        mp_units_instructions = function_instructions(assembly, mp_units_name)
        plain_instructions = function_instructions(assembly, plain_name)
        if not mp_units_instructions or not plain_instructions:
            print(
                f"{mp_units_name} and {plain_name} must both contain instructions",
                file=sys.stderr,
            )
            failed = True
            continue

        if mp_units_instructions == plain_instructions:
            print(f"PASS: {mp_units_name} matches {plain_name}")
            continue

        print(f"FAIL: {mp_units_name} differs from {plain_name}", file=sys.stderr)
        diff = difflib.unified_diff(
            plain_instructions,
            mp_units_instructions,
            fromfile=plain_name,
            tofile=mp_units_name,
            lineterm="",
        )
        print("\n".join(diff), file=sys.stderr)
        failed = True

    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
