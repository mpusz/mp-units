#!/usr/bin/env bash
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

# Builds the given targets once for each compiler-bug hack in `bits/hacks.h` that is on for this
# compiler, with that hack switched off, and writes to the job summary whether the compiler still
# needs it. A hack is on when its switch, the macro tested by the `#ifndef` under its `UPSTREAM`
# lines, is 1 for the compiler and flags of the build that is already configured.
#
# The switch is defined through `CMAKE_PROJECT_INCLUDE`, so that it reaches every translation unit
# and the module interface. `CMAKE_CXX_FLAGS` would drop the flags Conan's toolchain adds, such as
# `-stdlib=libc++`, and with `CXXFLAGS` CMake detects the compiler without them and picks the wrong
# standard library modules for `import std;`.
#
# A failed build means that the hack is still needed, so it doesn't fail the script. A build that
# cannot be configured does.
#
# Usage: bash .github/scripts/hacks_off.sh <configured build dir> <config> <target>... -- <cmake configure args>
set -euo pipefail

build_dir=$1 config=$2
shift 2
targets=()
while [[ $# -gt 0 && $1 != -- ]]; do
  targets+=("$1")
  shift
done
shift
configure=("$@")

hacks=src/core/include/mp-units/bits/hacks.h
switches=$(awk '/^\/\/ UPSTREAM\(/ { upstream = 1; next } upstream && /^#ifndef MP_UNITS_/ { print $2 } { upstream = 0 }' "$hacks" | tr '\n' ' ')

# Every hack condition tests the compiler and standard library versions only, so C++20 is enough
# for the probe.
cxx=$(sed -n 's/^set(CMAKE_CXX_COMPILER "\(.*\)")$/\1/p' "$build_dir"/CMakeFiles/*/CMakeCXXCompiler.cmake | head -1)
read -r -a flags <<<"$(sed -n 's/^CMAKE_CXX_FLAGS:[A-Z]*=//p' "$build_dir/CMakeCache.txt")"
active=$(printf '#include <version>\n#include <mp-units/bits/hacks.h>\n' |
  "$cxx" "${flags[@]}" -std=c++20 -Isrc/core/include -x c++ -dM -E - |
  awk -v switches=" $switches " '$1 == "#define" && index(switches, " " $2 " ") && $3 == "1" { print $2 }')
compiler="$("$cxx" --version | head -1)"

{
  echo "## Hacks switched off: $compiler"
  echo
  if [[ -z "$active" ]]; then
    echo "No hack in \`bits/hacks.h\` is on for this compiler."
  else
    echo "| Switch | Built with the switch at 0 |"
    echo "|--------|----------------------------|"
  fi
} >>"$GITHUB_STEP_SUMMARY"

for switch in $active; do
  dir="build/hacks-off/$switch"
  mkdir -p "$dir"
  echo "add_compile_definitions($switch=0)" >"$dir/../$switch.cmake"
  echo "::group::$switch=0"
  cmake "${configure[@]}" -B "$dir" "-DCMAKE_PROJECT_INCLUDE=$PWD/build/hacks-off/$switch.cmake"
  if cmake --build "$dir" --config "$config" --target "${targets[@]}"; then
    result="passes: the hack is no longer needed"
    echo "::warning::$compiler builds with $switch=0, so the hack is no longer needed"
  else
    result="fails: the hack is still needed"
  fi
  echo "::endgroup::"
  echo "| \`$switch\` | $result |" >>"$GITHUB_STEP_SUMMARY"
done
