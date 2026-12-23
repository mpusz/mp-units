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

cmake_minimum_required(VERSION 3.25)
project(mp-units-dev LANGUAGES CXX)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/src/cmake")
include(CheckCacheVarValues)
# Compiler-specific setup needed when consuming `import std;`. Must be at this
# (top) scope so that CMake's implicit `__cmake_cxx_std_NN` BMI target, which is
# materialized in the first consumer directory it sees (typically `example/`),
# picks the flags up. See the file for details.
option(MP_UNITS_BUILD_IMPORT_STD "Use `import std;` instead of the standard library headers" OFF)
if(MP_UNITS_BUILD_IMPORT_STD)
    include(import-std-setup)
endif()

option(MP_UNITS_DEV_IWYU "Enables include-what-you-use" OFF)
option(MP_UNITS_DEV_CLANG_TIDY "Enables clang-tidy" OFF)
option(MP_UNITS_DEV_COVERAGE "Enable Clang source-based coverage for runtime tests" OFF)
set(MP_UNITS_DEV_TIME_TRACE
    NONE
    CACHE STRING
    "Enables `-ftime-trace` for a selected scope: NONE, ALL, MODULES, HEADERS. MODULES and HEADERS do not affect unit tests."
)
check_cache_var_values(MP_UNITS_DEV_TIME_TRACE NONE ALL MODULES HEADERS)

message(STATUS "MP_UNITS_DEV_IWYU: ${MP_UNITS_DEV_IWYU}")
message(STATUS "MP_UNITS_DEV_CLANG_TIDY: ${MP_UNITS_DEV_CLANG_TIDY}")
message(STATUS "MP_UNITS_DEV_COVERAGE: ${MP_UNITS_DEV_COVERAGE}")
message(STATUS "MP_UNITS_DEV_TIME_TRACE: ${MP_UNITS_DEV_TIME_TRACE}")

if(MP_UNITS_DEV_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang)$" OR CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        message(FATAL_ERROR "MP_UNITS_DEV_COVERAGE requires Clang with a GNU-style driver")
    endif()
    if(MP_UNITS_API_FREESTANDING OR MP_UNITS_BUILD_CXX_MODULES OR MP_UNITS_BUILD_IMPORT_STD)
        message(FATAL_ERROR "MP_UNITS_DEV_COVERAGE requires a hosted header build")
    endif()
endif()

# make sure that the file is being used as an entry point
include(modern_project_structure)
ensure_entry_point()

# use ccache if available
include(ccache)
enable_ccache(BASE_DIR ${PROJECT_SOURCE_DIR})

if(MP_UNITS_DEV_IWYU)
    include(include-what-you-use)
    enable_iwyu(
        REQUIRED
        MAPPING_FILE "${PROJECT_SOURCE_DIR}/.mp-units.imp"
        NO_FORWARD_DECLARATIONS
        QUOTED_INCLUDES_FIRST
        MAX_LINE_LENGTH 120
        NO_COMMENTS
    )
elseif(MP_UNITS_DEV_CLANG_TIDY)
    include(static_analysis)
    # match the compiler: an older clang-tidy cannot read the flags a newer Clang is given
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        string(REGEX MATCH "^[0-9]+" clang_major "${CMAKE_CXX_COMPILER_VERSION}")
        enable_clang_tidy(PROGRAM clang-tidy-${clang_major} REQUIRED)
    else()
        enable_clang_tidy(REQUIRED)
    endif()
else()
    # set restrictive compilation warnings
    # (some gcc warnings are not recognized by IWYU which is based on clang)
    include(warnings)
    set_warnings()
endif()

# add project code
add_subdirectory(src)

if(NOT MP_UNITS_API_FREESTANDING)
    # add usage example
    add_subdirectory(example)
endif()

# add unit tests
enable_testing()
add_subdirectory(test)
