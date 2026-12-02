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
project(mp-units VERSION 2.6.0 LANGUAGES CXX)

set(projectPrefix MP_UNITS_)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

include(AddMPUnitsModule)
include(CheckCacheVarValues)
include(CheckCXXFeatureSupported)
include(GNUInstallDirs)

# check if libc++ is being used
include(CheckLibcxxInUse)
check_libcxx_in_use(MP_UNITS_LIBCXX)

# project build options
option(MP_UNITS_BUILD_CXX_MODULES "Add C++ modules to the list of default targets" OFF)
option(MP_UNITS_BUILD_IMPORT_STD "Use `import std;` instead of the standard library headers" OFF)
option(MP_UNITS_BUILD_INSTALL "Install the library" ON)
option(MP_UNITS_BUILD_INTEGRATION_EIGEN "Build the Eigen integration if Eigen is found" ON)
option(MP_UNITS_BUILD_INTEGRATION_GLM "Build the GLM integration if GLM is found" ON)
option(MP_UNITS_BUILD_INTEGRATION_BLAZE "Build the Blaze integration if Blaze is found" ON)

message(STATUS "MP_UNITS_BUILD_CXX_MODULES: ${MP_UNITS_BUILD_CXX_MODULES}")
message(STATUS "MP_UNITS_BUILD_IMPORT_STD: ${MP_UNITS_BUILD_IMPORT_STD}")
message(STATUS "MP_UNITS_BUILD_INSTALL: ${MP_UNITS_BUILD_INSTALL}")
message(STATUS "MP_UNITS_BUILD_INTEGRATION_EIGEN: ${MP_UNITS_BUILD_INTEGRATION_EIGEN}")
message(STATUS "MP_UNITS_BUILD_INTEGRATION_GLM: ${MP_UNITS_BUILD_INTEGRATION_GLM}")
message(STATUS "MP_UNITS_BUILD_INTEGRATION_BLAZE: ${MP_UNITS_BUILD_INTEGRATION_BLAZE}")

# check for C++ features
CHECK_CXX_FEATURE_SUPPORTED(__cpp_lib_format MP_UNITS_LIB_FORMAT_SUPPORTED)
CHECK_CXX_FEATURE_SUPPORTED(__cpp_explicit_this_parameter MP_UNITS_EXPLICIT_THIS_PARAMETER_SUPPORTED)

# libc++ has a basic supports for std::format but does not set __cpp_lib_format
# https://github.com/llvm/llvm-project/issues/77773
if(NOT MP_UNITS_LIB_FORMAT_SUPPORTED AND MP_UNITS_LIBCXX)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "17")
        message(STATUS "Clang 17+ with libc++ detected, overriding `std::format` support")
        set(MP_UNITS_LIB_FORMAT_SUPPORTED ON)
    endif()
    if(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "16")
        message(STATUS "AppleClang 16+ with libc++ detected, overriding `std::format` support")
        set(MP_UNITS_LIB_FORMAT_SUPPORTED ON)
    endif()
endif()

# clang++-18 supports explicit `this` parameter
# https://github.com/llvm/llvm-project/issues/82780
# AppleClang 17 also supports explicit `this` parameter (feature check macro unimplemented)
# https://developer.apple.com/documentation/xcode-release-notes/xcode-16_3-release-notes
# MSVC 19.32 also supports explicit `this` parameter (feature check macro unimplemented in this version)
# https://learn.microsoft.com/en-us/visualstudio/releases/2022/release-notes-v17.2
if(NOT MP_UNITS_EXPLICIT_THIS_PARAMETER_SUPPORTED AND CMAKE_CXX_STANDARD GREATER_EQUAL 23)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "18")
        message(STATUS "Clang 18+ detected, overriding `no CRTP` support")
        set(MP_UNITS_EXPLICIT_THIS_PARAMETER_SUPPORTED ON)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "17")
        message(STATUS "AppleClang 17+ detected, overriding `no CRTP` support")
        set(MP_UNITS_EXPLICIT_THIS_PARAMETER_SUPPORTED ON)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "19.32")
        message(STATUS "MSVC 19.32+ detected, overriding `no CRTP` support")
        set(MP_UNITS_EXPLICIT_THIS_PARAMETER_SUPPORTED ON)
    endif()
endif()

# project API settings
option(MP_UNITS_API_STD_FORMAT "Enable `std::format` support" ${MP_UNITS_LIB_FORMAT_SUPPORTED})
option(MP_UNITS_API_NO_CRTP "Enable class definitions without CRTP idiom" ${MP_UNITS_EXPLICIT_THIS_PARAMETER_SUPPORTED})
option(MP_UNITS_API_THROWING_CONSTRAINTS "Enable throwing constraints" OFF)
option(MP_UNITS_API_FREESTANDING "Builds only freestanding part of the library" OFF)
set(MP_UNITS_API_CONTRACTS GSL-LITE CACHE STRING "Enable contract checking")
check_cache_var_values(MP_UNITS_API_CONTRACTS NONE STD GSL-LITE MS-GSL)

message(STATUS "MP_UNITS_API_STD_FORMAT: ${MP_UNITS_API_STD_FORMAT}")
message(STATUS "MP_UNITS_API_NO_CRTP: ${MP_UNITS_API_NO_CRTP}")
message(STATUS "MP_UNITS_API_THROWING_CONSTRAINTS: ${MP_UNITS_API_THROWING_CONSTRAINTS}")
message(STATUS "MP_UNITS_API_FREESTANDING: ${MP_UNITS_API_FREESTANDING}")
message(STATUS "MP_UNITS_API_CONTRACTS: ${MP_UNITS_API_CONTRACTS}")

# validate options
# third-party contract libraries require a hosted implementation; C++26 contracts are
# a language feature (the application has to provide a contract-violation handler or
# compile with an evaluation semantic that does not need one, e.g. `quick_enforce`)
if(MP_UNITS_API_FREESTANDING AND NOT MP_UNITS_API_CONTRACTS MATCHES "^(NONE|STD)$")
    message(FATAL_ERROR "'MP_UNITS_API_CONTRACTS' should be set to 'NONE' or 'STD' for a freestanding build")
endif()

if(NOT MP_UNITS_API_FREESTANDING AND MP_UNITS_API_STD_FORMAT AND NOT MP_UNITS_LIB_FORMAT_SUPPORTED)
    message(FATAL_ERROR "`std::format` enabled but not supported")
endif()

# throwing constraints format their message at compile time, which the library does only through {fmt}
if(MP_UNITS_API_THROWING_CONSTRAINTS AND (MP_UNITS_API_FREESTANDING OR MP_UNITS_API_STD_FORMAT))
    message(
        FATAL_ERROR
        "'MP_UNITS_API_THROWING_CONSTRAINTS' needs a hosted build with {fmt} "
        "('MP_UNITS_API_STD_FORMAT' set to OFF)"
    )
endif()

if(MP_UNITS_API_NO_CRTP AND NOT MP_UNITS_EXPLICIT_THIS_PARAMETER_SUPPORTED)
    message(FATAL_ERROR "`NO_CRTP` mode enabled but explicit `this` parameter is not supported")
endif()

if(MP_UNITS_BUILD_CXX_MODULES)
    if(CMAKE_VERSION VERSION_LESS "3.29")
        message(FATAL_ERROR "CMake versions before 3.29 do not support C++ modules properly")
    endif()
    set(MP_UNITS_TARGET_SCOPE "PUBLIC")
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        # Workaround for CMake 4.3 + Clang 20/21 incompatibility:
        # CMake 4.3 generates both `--precompile` and `-c` for @synth targets (CMake bug);
        # Clang 20/21 reports this as -Wunused-command-line-argument (now a default-on warning)
        add_compile_options(-Wno-error=unused-command-line-argument)
    endif()
else()
    set(MP_UNITS_TARGET_SCOPE "INTERFACE")
endif()

if(MP_UNITS_BUILD_IMPORT_STD)
    if(CMAKE_VERSION VERSION_LESS "3.30")
        message(FATAL_ERROR "CMake versions before 3.30 do not support `import std;` properly")
    endif()
    if(NOT CMAKE_CXX_STANDARD OR CMAKE_CXX_STANDARD LESS 23)
        message(FATAL_ERROR "`import std;` requires at least C++23")
    endif()
    # CMake supports `import std;` only with Clang 19 and later (cmake/cmake#28352), and mp-units
    # doesn't support Clang 19
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS "20")
        message(FATAL_ERROR "`import std;` requires at least Clang 20")
    endif()
    include(import-std-setup)
endif()

# components/modules
include(MPUnitsContracts)
add_subdirectory(core)
add_subdirectory(systems)
add_subdirectory(utility)
add_subdirectory(integrations)

# project-wide wrapper
add_mp_units_module(
    mp-units
    mp-units
    DEPENDENCIES mp-units::core mp-units::systems mp-units::utility
    MODULE_INTERFACE_UNIT mp-units.cpp
)

if(MP_UNITS_BUILD_INSTALL)
    # local build
    export(EXPORT mp-unitsTargets NAMESPACE mp-units::)
    configure_file(mp-unitsConfig.cmake.in mp-unitsConfig.cmake @ONLY)
    include(CMakePackageConfigHelpers)
    write_basic_package_version_file(mp-unitsConfigVersion.cmake COMPATIBILITY SameMajorVersion)
    configure_file(cmake/import-std-setup.cmake import-std-setup.cmake COPYONLY)

    # installation
    install(EXPORT mp-unitsTargets DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mp-units NAMESPACE mp-units::)

    install(
        FILES
            ${CMAKE_CURRENT_BINARY_DIR}/mp-unitsConfig.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/mp-unitsConfigVersion.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/import-std-setup.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mp-units
    )
endif()
