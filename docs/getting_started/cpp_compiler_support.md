# C++ compiler support (API/ABI) { #cpp-compiler-support }

!!! info

    **mp-units** library tries to provide the best user experience possible with the C++ language.
    To achieve that, it extensively uses the latest C++ language features.

    Even though the library benefits from the latest C++ versions (if available), C++20 is enough
    to compile and use all of the library's functionality. Newer features can be hidden behind
    some [preprocessor macros](../how_to_guides/integration/wide_compatibility.md#using-compatibility-macros)
    providing a backward-compatible way to use them.

The table below provides the minimum compiler version required to compile the code using
a specific C++ feature:

| C++ Feature                   | C++ version | gcc  |       clang       |  apple-clang   | MSVC  |
|-------------------------------|:-----------:|:----:|:-----------------:|:--------------:|:-----:|
| **Minimum support**           |     20      | 12+  | 16+ && !19 && !22 |  15+ && !17.0  | 19.5+ |
| **`std::format`**             |     20      | 13+  |        17+        |      16+       | 19.5+ |
| **C++ modules**               |     20      | None |        17+        |      None      | None  |
| **`import std;`**             |     23      | 15+  |        20+        |      None      | 19.5+ |
| **Explicit `this` parameter** |     23      | 14+  |        18+        |      17+       | 19.5+ |
| **Contracts**                 |     26      | 16+  |       None        |      None      | None  |
| **Reflection**                |     26      | 16+  |       None        |      None      | None  |

??? note "Clang-19 unfixable bug"

    Unfortunately, Clang-19 does not build **mp-units** because of an
    [unfixable bug in the compiler](https://github.com/llvm/llvm-project/pull/118288).

??? note "Clang-22 bug"

    Unfortunately, Clang-22 does not build **mp-units** because of a
    [bug in the compiler](https://github.com/llvm/llvm-project/issues/175831). The fix shipped
    in Clang-23, and Clang-22.1.8 was the last Clang-22 release.

??? note "Apple Clang-17.0 unfixable bug"

    Unfortunately, Apple Clang-17.0 (Xcode 16.3 to 26.3) does not build **mp-units** because it
    has the same [unfixable bug as Clang-19](https://github.com/llvm/llvm-project/pull/118288).

??? note "Apple Clang-15 is not tested"

    GitHub no longer provides a macOS runner with Xcode 15, so the CI does not build
    **mp-units** with Apple Clang-15 anymore. It is still supported, but untested.

!!! important

    Enabling/disabling features listed above may influence the API of the library and the ABI of
    the customers' projects.


## `std::format`

- Provides
  [powerful text formatting capabilities](../users_guide/framework_basics/text_output.md#text-formatting)
  for C++.
- An alternative [fmtlib](https://github.com/fmtlib/fmt) library can be used instead if
    - the C++ language feature is not supported,
    - the customer's project did not switch to `std::format` yet (even when the compiler
      supports it).
- To write code with wide compatibility a
  [dedicated macro may be used](../how_to_guides/integration/wide_compatibility.md#mp_units_std_fmt).
- Tested with `__cpp_lib_format` [feature test macro](https://en.cppreference.com/w/cpp/feature_test).
- Related build options:
    - Conan: [std_format](installation_and_usage.md#std_format)
    - CMake: [MP_UNITS_API_STD_FORMAT](installation_and_usage.md#MP_UNITS_API_STD_FORMAT)


## C++ modules

- Provide new way to share declarations and definitions across translation units.
- If used, the library will distribute both "old-style" headers and module interface units
    - associated with the same CMake targets.
- Even with full compiler support, a user may still decide to not pay for C++ modules
  compilation if they are not needed by the customer's project.
- Feature test macro is not used for testing here because even if the compiler does not
  support the entire C++ feature (e.g. header units), it is enough to build modules for this
  library.
- Related build options:
    - Conan: [cxx_modules](installation_and_usage.md#cxx_modules)
    - CMake: [MP_UNITS_BUILD_CXX_MODULES](installation_and_usage.md#MP_UNITS_BUILD_CXX_MODULES)

!!! note

    More requirements for C++ modules support can be found in the
    [CMake's documentation](https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html).


## `import std;`

- If enabled, the library will obtain all the definitions from the `std` namespace via
  `import std;` instead of the "old-style" header includes.
- Related build options:
    - Conan: [import_std](installation_and_usage.md#import_std)
    - CMake: [MP_UNITS_BUILD_IMPORT_STD](installation_and_usage.md#MP_UNITS_BUILD_IMPORT_STD)
- CMake supports `import std;` only with Clang 19 and later, and mp-units doesn't support
  Clang 19.


## Explicit `this` parameter

- This feature removes the need for the usage of the CRTP idiom in the
  [`quantity_spec` definitions](../users_guide/framework_basics/systems_of_quantities.md#defining-quantities).
- To write code with wide compatibility
  a [dedicated macro may be used](../how_to_guides/integration/wide_compatibility.md#QUANTITY_SPEC).
- Tested with `__cpp_explicit_this_parameter` [feature test macro](https://en.cppreference.com/w/cpp/feature_test).
    - Note that some compiler versions do not implement this macro even though they do
    support the
      feature well enough. In such cases, compilation with explicit `this` is enforced.
- Related build options:
    - Conan: [no_crtp](installation_and_usage.md#no_crtp)
    - CMake: [MP_UNITS_API_NO_CRTP](installation_and_usage.md#MP_UNITS_API_NO_CRTP)


## Contracts

- If enabled, the library's preconditions and assertions are checked with C++26 contract
  assertions instead of a GSL library.
- A violation during constant evaluation is reported as a compilation error, and a runtime
  violation is reported through the compiler's contract-violation handler.
- Tested with `__cpp_contracts` [feature test macro](https://en.cppreference.com/w/cpp/feature_test).
- The build system adds the required compiler-specific flags (e.g. `-fcontracts` and linking
  `stdc++exp` for gcc).
- May be combined with `import_std` (contracts are a language feature, so no third-party
  headers conflict with importing the standard library) and with `freestanding` (the default
  contract-violation handler needs a hosted implementation, so a freestanding application
  has to provide its own handler or compile with an evaluation semantic that does not call
  one, e.g. gcc's `-fcontract-evaluation-semantic=quick_enforce`).
- Related build options:
    - Conan: [contracts](installation_and_usage.md#contracts)
    - CMake: [MP_UNITS_API_CONTRACTS](installation_and_usage.md#MP_UNITS_API_CONTRACTS)

## Reflection

- Enables `utility::opposites_consistent` and gives measured constants an identity that is
  the same with every compiler supporting it, so don't mix translation units built with and
  without it.
- Tested with the `__cpp_impl_reflection`
  [feature test macro](https://en.cppreference.com/w/cpp/feature_test).
- gcc 16 enables it with `-freflection`
- There is no build option for now.

*[CRTP]: Curiously Recurring Template Parameter
