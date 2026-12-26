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

if(NOT MP_UNITS_API_FREESTANDING)
    add_subdirectory(runtime)
    # MSVC disables exceptions differently (`/EHs-c-` with `_HAS_EXCEPTIONS=0`), and the `std`
    # module is built with exceptions, so `import std` cannot be combined with `-fno-exceptions`
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" AND NOT MP_UNITS_BUILD_IMPORT_STD)
        add_subdirectory(no_exceptions)
    endif()
endif()
add_subdirectory(static)

# Keep the assembly comparison on the single Clang 23, libc++, Linux x86-64
# reference configuration used by CI. The script supplies its own -O2 flags.
if(
    CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
    AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "23"
    AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS "24"
    AND CMAKE_SYSTEM_NAME STREQUAL "Linux"
    AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$"
)
    add_subdirectory(zero_overhead)
endif()
