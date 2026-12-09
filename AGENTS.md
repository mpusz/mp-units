# AGENTS.md

Instructions for AI coding agents working on **mp-units**. This file holds only what an
agent cannot learn from the code or from [`CONTRIBUTING.md`](CONTRIBUTING.md), the full
contributor guide, which binds agents too. The design is explained in [`docs/`](docs/)
and at <https://mpusz.github.io/mp-units>.

## Before you edit

Each area has rules of its own. Read the file before your first edit there; Claude Code
loads them by path, other agents should open them.

| You edit                                          | Read first                                                         |
|---------------------------------------------------|--------------------------------------------------------------------|
| `src/**`                                          | `.claude/rules/library-code.md`, `.claude/rules/contracts.md`      |
| `test/**`                                         | `.claude/rules/tests.md`, `.claude/rules/contracts.md`             |
| `docs/**`, `example/**`                           | `.claude/rules/docs-and-examples.md`, `.claude/rules/contracts.md` |
| `CHANGELOG.md`                                    | `.claude/rules/docs-and-examples.md`                               |
| CMake, Conan, `.github/`, `.devcontainer/`, hooks | `.claude/rules/build-and-ci.md`                                    |

## The bar

mp-units is a C++20/23/26 library whose core is proposed for the C++ standard. The bar
does not drop because a model wrote the code; follow the
[AI-generated contributions policy](CONTRIBUTING.md#ai-generated-contributions).

- **You are the author.** Be able to explain and defend every line. Say in the pull
  request when an agent did a significant part of the work.
- **Keep the diff minimal.** No unrequested reformatting, renaming, or rewrites. Keep a
  restructuring and a behavior change in separate commits, so that each can be reviewed
  on its own.
- **Act on GitHub only when asked.** Pushing, opening a pull request or an issue, and
  posting a comment are the human's decisions. Agreeing to a plan is not agreeing to
  publish it. A request to do something is not a request to file an issue for it: do the
  work, and when the work closes an issue, put `Resolves #N` in the commit.

## Design: ground it, propose it, keep it small

- **Propose before you build.** For anything touching concept models, type-system
  semantics, quantity modeling, or the public API, lay out the options and their
  consequences and get agreement first. Do not implement one interpretation at a time and
  let the reviewer correct each one.
- **Decide physics questions yourself, with the reason.** Which quantity a value is, its
  parent, or its character follows from ISO 80000 and the SI Brochure: decide it and cite
  the clause, rather than asking. The ISQ trees are the library's model, not ISO's, so
  refactor one where the physics needs it and mark it `(!)` in the CHANGELOG. API shape
  and type-system semantics are proposed first, as above, and a new quantity outside the
  ISQ always needs the maintainer's approval.
- **Read [Model Your Domain](docs/how_to_guides/advanced_usage/model_your_domain.md)
  before you model.** It applies to every example, test, or system that defines
  quantities, picks their relations, or adds a cast.
- **When a request is ambiguous, ask or state your assumptions.** If you cannot find a
  real use for something, ask for one instead of inventing it: an invented motivation is
  exactly what a committee reviewer takes apart.
- **Decide from the principle, not from what compiles today.** The authorities are
  physics, ISO 80000 and the SI Brochure, then the documented design. The current
  implementation, its tests, and earlier drafts are not: a rule built around the cases the
  engine happens to accept locks in its bugs. When the code disagrees with the principle,
  report the code as the bug.
- **Prefer the smallest design that solves the stated problem.** The core is later
  specified in standard wording, so every extra node, helper, overload, or customization
  point is paid for twice. When a fix grows with each review round, stop and ask whether
  it still pays: one edge-case fix reached about 900 lines before a minimal one replaced
  it (#900).
- **Hold a position you can support, and drop one you cannot.** When challenged, re-check
  the evidence; keep the position if it holds and show why. When you were wrong, also in
  an earlier answer, say so and say what changes. Agreeing and then inventing a new rule
  in the same reply is not understanding.

## Verify

The commands are in [Helpful commands](CONTRIBUTING.md#helpful-commands). The ones you
need most:

```bash
conan build . -pr <profile> -s compiler.cppstd=23 -c user.mp-units.build:all=True -b missing
cmake --build --preset <preset> --target unit_tests_static   # compile-time tests
cmake --build --preset <preset> --target all_verify_interface_header_sets
.devcontainer/check_all.sh build                               # every supported compiler
pre-commit run --files <the files you changed>
```

Run one runtime test by passing a Catch2 tag to the `unit_tests_runtime` executable,
for example `"[nan]"`.

- **Match the verification to what the change can break.** Comments and prose:
  `pre-commit` on the touched files, nothing more. A test or an example: build and run
  that target. A library header: the oldest and the newest supported GCC and Clang from
  [C++ compiler support](docs/getting_started/cpp_compiler_support.md), the header-set
  target, and the module build. Freestanding only when core headers or their include
  lists change.
- **Build with the project's flags.** `user.mp-units.build:all=True` turns warnings into
  errors. A `-fsyntax-only` check without them passed locally while CI failed on Clang
  `-Wshadow`.
- **The headers are not the only interface.** Every layer also ships a module interface
  (the `cxx_modules` and `import_std` options), and a header build proves nothing about
  it. MSVC warns and errs where GCC and Clang don't, so some mistakes show up only in CI.
- **Never skip the git hooks** (`--no-verify`; Claude Code refuses it here). Before the
  first commit in a clone check that the hook is installed, and if it is missing, say so
  and ask before running `pre-commit install`:
  `test -x "$(git rev-parse --git-path hooks/pre-commit)" || echo "hook missing"`.
  Before a push, also run pre-commit the way CI does (`ci-formatting.yml` uses
  `--all-files`).

## Report

- **Say what you ran and what you didn't.** Give the commands and their results, and name
  the configurations you skipped: compilers, the module build, contract backends, MSVC.
- **"Done" means nothing known is left.** Never report work as ready while you know of a
  failing check, a bug you found, an item your own scan listed and you left, or
  uncommitted work. Put those first. A summary once reported 40 real library defects as
  "same 40 pre-existing failures"; name such failures with two or three cases and where
  they are tracked.
- **Scope every claim to what you checked.** "Measured", "verified", and "nothing covers
  this" mean only what you looked at, so say what that was, and search fully before a
  negative claim. A benchmark once backed a compile-time claim while built with contracts
  disabled, so it measured nothing. Read a page before you link it.

## Tests

The details are in `.claude/rules/tests.md`; these three hold everywhere.

- **Tests encode the intended behavior, not what the code does today.** Never assert a
  value you know is wrong, and never weaken, disable, or delete a test or `static_assert`
  to get green. A regression test must fail without the fix.
- **A check missing elsewhere is a gap, not a precedent.** Dropping a duplicate-argument
  check "for consistency" with a type that never checked copied that type's bug. Fix both.
- **Passing tests don't prove code dead or a design right.** Twice a rule was removed as
  dead because `test/static` still passed, and both had to be restored. Prove it with an
  oracle over the whole system of quantities, and keep "does the code match the design"
  apart from "is the design right".

## Facts the code doesn't tell you

- `test/static/` holds the compile-time tests (`unit_tests_static`, and
  `unit_tests_static_truncating` for the value-truncating cases): a successful compile is
  the pass, and most of the library is tested here. `test/runtime/` holds the Catch2 tests
  (`unit_tests_runtime`) for behavior that only shows when code runs.
- Namespaces: `mp_units` is what is proposed for the standard and stays stable;
  `mp_units::utility` is the public extension tier; `mp_units::detail` is private. The
  layers are `core`, `systems`, `utility`, and the opt-in `integrations`; see
  [Project structure](docs/getting_started/project_structure.md).
- Read [Design overview](docs/users_guide/framework_basics/design_overview.md) before
  changing core behavior.
- A common quantity spec, common unit, common reference, or `std::common_type` of two
  quantities is the type that both convert to, like the result of `cond ? a : b`: it is for
  storing either value or returning one. It is not the result of `a + b` or `a - b`, which
  can differ (the sum of two `std::int8_t` quantities holds an `int`, and in V3 an operation
  guide can direct an addition to another quantity), so never describe, test, or reason
  about arithmetic results through it.

## Git and GitHub

- Commit messages follow
  [Conventional Commits](docs/getting_started/contributing/conventions.md#commit-messages).
  Close an issue with `Resolves #123` in the commit body, so that GitHub closes it when
  the change reaches `master`, and never by hand.
- Issue and pull request bodies, review comments, and job summaries keep one paragraph per
  line: GitHub renders a newline inside a paragraph as a line break. Only checked-in
  `docs/**/*.md` is wrapped, to 90 columns.
