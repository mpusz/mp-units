# Conventions

## Naming conventions

Here are the main rules for naming things in this repo:

- types, functions, variables use `standard_case`,
- template parameters use `PascalCase`,
- C++ concepts: `PascalCase` ([subject to change](https://github.com/mpusz/mp-units/issues/93))

A variable or parameter must not be one lowercase letter or the name of a unit symbol.
The library defines very short unit symbols (`m`, `s`, `ch`, `in`, ...), so such a name
collides with one of them, and MSVC then reports a shadowing warning that no other
compiler produces. A pre-commit hook checks new code. Prefer descriptive names, and
`lhs`/`rhs` for the two sides of a binary operator. Short uppercase template parameter
names are fine.

## Code style

Formatting is handled for you by `pre-commit`, but a few conventions are worth knowing before
you write **mp-units** code:

- **Prefer CTAD to `auto`** for the library's own types — `quantity q = 42 * m;` rather than
  `auto q = 42 * m;`. The type name carries semantic weight, and hiding it costs the reader
  more than the typing saves. A constrained `QuantityOf<isq::length> auto` is a reasonable
  middle ground when the type is genuinely not evident from the right-hand side. Plain `auto`
  remains fine for standard library types such as iterators.
- **Prefer copy initialization** (`T var = expr;`) to direct initialization (`T var{expr};`).
  Copy initialization considers only implicit conversions, so the syntax itself records
  whether a conversion was meant to be implicit; braces quietly accept explicit ones too.
- **Comments explain _why_, not _what_.** A comment narrating what the following block does
  usually means that block wants to be a named function, or that a condition wants to be a
  named concept; extract it and drop the comment. Keep the comments no name can carry —
  compiler-bug workarounds, standard-mandated subtleties, invariants, and references to a
  specification.
- **Prefer the callable form for a typed quantity**:
  `quantity bolt_torque = isq::torque(40 * N * m);` rather than
  `quantity<isq::torque[N * m]> bolt_torque = 40 * N * m;`. Use a typed quantity where it
  buys safety (a generic interface), and plain values at call sites.
- **Prefer `q.in(unit, policy)` in ordinary code**; keep `value_cast` for templates, where
  `q` is a dependent name and the member call needs the `template` keyword.
- **Extract a helper only when it is generic.** A helper bound to one subsystem's details
  stays next to its only user.

## Unified code formatting

A formatting standard is enforced with the `pre-commit` script. Before committing your changes,
please do the following:

```bash
pip install -U pre-commit
pre-commit run --all-files
```

This will run:

- `clang-format` for code formatting with the `.clang-format` file provided in the repo,
- `gersemi` to format the CMake files,
- `markdownlint-cli2` for the Markdown documentation (`MD013` caps the line length, so prose
  has to be wrapped),
- `shellcheck` for the shell scripts and `actionlint` for the GitHub Actions workflows,
- `black`, `isort`, and `flake8` for the Python scripts,
- the
  [check of the documentation samples](documentation.md#code-samples-in-the-documentation),
  which needs GCC 15 (`SKIP=doc-snippets pre-commit run --all-files` leaves it out),
- some other checks (e.g., trailing whitespace, YAML and JSON validity, etc.).

The script will run on all the files in the repo and will apply the changes in place when
needed. After it finishes review and stage all modified files.

## clang-tidy on a change

CI runs clang-tidy over the whole build, which takes too long to repeat before every
commit. `scripts/clang_tidy_changed.py` analyzes each changed source file and, for each
changed header, one unit that includes it, taken from the dependency log of an existing
build. It needs a Clang build directory under
`build/` that has been built once, and a `clang-tidy` on `PATH` (CI uses clang-tidy 23):

```bash
python3 scripts/clang_tidy_changed.py                 # the changes against origin/master
pre-commit run clang-tidy-changed --hook-stage manual  # the staged files
```

## Header placement

Everything the library exports lives in the public directories. A header under a `bits/`
subdirectory holds implementation details only and **must not export anything**: no
`MP_UNITS_EXPORT`, no `MP_UNITS_EXPORT_BEGIN`. If an entity has to be visible to users, or
has to be named by an exported declaration, its header belongs in a public directory such
as _framework/_ instead.

Note that this is about the *directory*, not the namespace. An entity may perfectly well stay
in `mp_units::detail` while living in a public header, because being reachable to the module's
importers and being part of the supported API are two different things.

Relatedly, never place an `#include` in the middle or at the end of a header. When
splitting a large header up, decompose it into self-contained components in a linear
dependency chain plus a thin aggregator whose includes all sit at the top, keeping the
public aggregator path stable so that existing include sites are unaffected.

## Backward compatibility

Before submission, please remember to check if the code compiles fine on the supported compilers.
The CI will check it anyway, but it is good to check at least some of the configurations before
pushing changes.
Especially older compilers can be tricky as those do not have full C++20 conformance.
The official list of supported compilers can always be found in the
[C++ compiler support (API/ABI)](https://mpusz.github.io/mp-units/latest/getting_started/cpp_compiler_support)
chapter of our documentation.

## Commit messages

Commit messages follow [Conventional Commits](https://www.conventionalcommits.org). The
subject line has the form `type(scope): summary`, and the Conventional Commits extension in
the dev container helps to compose it.

The `type` says what kind of change it is:

- `feat` adds a feature,
- `fix` fixes a bug,
- `perf` makes the library faster, or cheaper to compile,
- `refactor` restructures code without changing its behavior,
- `docs` changes only the documentation,
- `test` changes only the tests,
- `build` changes the build, the packaging, or the development environment,
- `ci` changes the CI workflows,
- `style` reformats, or changes the formatting tools,
- `chore` is any other maintenance.

The `scope` is optional and names the part of the repository that changed, for example
`core`, `systems`, `utility`, `example`, `docs`, or `devcontainer`. The summary starts
with a lowercase letter, unless its first word is a name such as `MSVC`, and has no
trailing period.

A `!` after the scope, as in `feat(core)!: ...`, marks a breaking change, and the body then
explains what breaks and how to migrate. The body also says why the change was needed. If
the commit resolves an issue, put `Resolves #123` in the body, and GitHub closes the issue
when the commit reaches `master`.

A CHANGELOG entry is one line, two at most, in the form
``- feat: `lerp` and `midpoint` for points added``, prefixed with `(!)` for a breaking
change. Rationale and examples go in the commit message or the docs. Mark every removal
or signature change as breaking.


## CI/CD Integration

Each pull request triggers a comprehensive CI pipeline:

<!-- markdownlint-disable-next-line MD013 -->
- **Multi-compiler builds**: GCC 12-16, [Clang 16-18, 20, 21, and 23](https://mpusz.github.io/mp-units/latest/getting_started/cpp_compiler_support),
  Apple Clang, and MSVC, across C++20/23/26 and the library's configuration options
- **Code formatting**: clang-format and pre-commit checks
- **Static analysis**: clang-tidy analysis for code quality
- **Documentation**: Verification that docs build successfully, that their code samples
  compile, and that the example pages show what the programs print
- **Package testing**: Conan package creation and consumption tests
- **Dependency security**: Automated vulnerability and license scanning

!!! note "The compiler matrix is sampled, not exhaustive"

    The full combination of toolchains, C++ versions, and library options is far too large to
    build on every push, so
    [`.github/generate-job-matrix.py`](https://github.com/mpusz/mp-units/blob/master/.github/generate-job-matrix.py)
    selects a random subset for each run (while guaranteeing coverage of the configurations
    that change the API). A green pull request therefore does not prove that *every*
    configuration builds, and a later run may uncover a problem in a combination yours never
    tried. This is expected, and not a sign that something went wrong with your change.
