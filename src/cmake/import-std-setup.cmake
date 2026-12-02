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

# Compiler-specific setup needed when consuming `import std;`.
#
# CMake builds the std module BMI as a separate internal target
# (`__cmake_cxx_std_NN`, or `@cmake_cxx_std` since CMake 4.5) that doesn't
# link mp-units and therefore doesn't inherit mp-units' target-level compile
# options. So whatever flags the BMI needs to be compatible with consumer
# translation units must be applied project-wide (via `add_compile_options`)
# instead of target-locally. This
# script is included from every entry point (the dev top-level CMakeLists,
# the installed mp-unitsConfig.cmake, and Conan-generated configs via Conan's
# `cmake_build_modules`), so all consumption paths converge here. Each of
# them includes it only for an `import std;` build (`MP_UNITS_BUILD_IMPORT_STD`).

if(CMAKE_VERSION VERSION_LESS "4.5")
    # Before CMake 4.5 `import std;` is experimental and has to be enabled per target.
    if(NOT CMAKE_CXX_MODULE_STD)
        message(
            FATAL_ERROR
            "`import std;` with CMake ${CMAKE_VERSION} needs `CMAKE_CXX_MODULE_STD=ON` and "
            "`CMAKE_EXPERIMENTAL_CXX_IMPORT_STD` set to the UUID of this CMake release"
        )
    endif()
else()
    # CMake 4.5 provides the `std` module to every scanned C++20 target, and an empty
    # `CMAKE_CXX_STDLIB_MODULES_JSON` means the toolchain cannot provide it.
    if(CMAKE_CXX_COMPILER_IMPORT_STD_ERROR_MESSAGE OR NOT CMAKE_CXX_STDLIB_MODULES_JSON)
        message(
            FATAL_ERROR
            "`import std;` is not available for this toolchain: ${CMAKE_CXX_COMPILER_IMPORT_STD_ERROR_MESSAGE}"
        )
    endif()
    # CMake 4.5 builds only the BMI of the `std` module with Clang, never its object file.
    # Clang 18 still calls the module initializer of every imported module, so the link
    # fails with "undefined reference to `initializer for module std'". Clang 19 and later
    # omit the call for a module that initializes nothing.
    # https://gitlab.kitware.com/cmake/cmake/-/issues/28352
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS "19")
        message(FATAL_ERROR "`import std;` with Clang ${CMAKE_CXX_COMPILER_VERSION} needs CMake older than 4.5")
    endif()
endif()

if(MSVC)
    # C5050: the BMI must be built with the same `_UTF8` preprocessor state as
    # consumer TUs. `/utf-8` defines `_UTF8`; without this consumers compiled
    # with `/utf-8` would mismatch a BMI built without it.
    add_compile_options(/utf-8)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_VERSION VERSION_LESS "4.5")
    # CMake 4.5 adds this option to the `std` module build itself.
    #
    # Clang reports `export module std;` in libc++'s own std.cppm and
    # std.compat.cppm as `-Wreserved-module-identifier` (default-on since
    # Clang 21), because CMake compiles the stdlib module with the project's
    # compiler flags. The name is reserved for exactly this declaration, so the
    # diagnostic is noise here and is silenced rather than merely downgraded
    # from an error - nothing the project itself declares can trigger it.
    add_compile_options(-Wno-reserved-module-identifier)
endif()
