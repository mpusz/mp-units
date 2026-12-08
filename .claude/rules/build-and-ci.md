---
paths:
  - "**/CMakeLists.txt"
  - "cmake/**"
  - "conanfile.py"
  - "test_package/**"
  - ".github/**"
  - ".devcontainer/**"
  - ".pre-commit-config.yaml"
  - "scripts/**"
---

# Build, CI, and tooling

- **Compiler support comes from
  [C++ compiler support](../../docs/getting_started/cpp_compiler_support.md)**, never
  from memory or from what is installed. Check the table before writing a version into
  docs or a Conan check: "supported from Clang 19" was wrong because 19 is excluded, and
  "CI has no Clang 21" was wrong too. Clang 22 fails on mp-units: a failure there is a
  compiler bug, not a regression.
- **Our own variables carry the `MP_UNITS_` prefix.** Never depend on a CMake variable
  that CMake is removing; add a prefixed one of ours instead.
- **A workaround in the build gets a why comment next to it**, naming the tool version
  and the bug, so it can be removed when the tool is fixed, and an `UPSTREAM(...)` line in
  the format given at the top of `src/core/include/mp-units/bits/hacks.h`.
- **A new pre-commit hook must work where CI runs it.** `ci-formatting.yml` runs
  `pre-commit run --all-files` on a stock Ubuntu runner; a hook needing GCC 15 failed
  there (#883). Replay the workflow's invocation before pushing. A hook that checks only
  added lines (`scripts/check_conventions.py`) reads the staged diff, so it has nothing
  to check under `--all-files`.
- **Compile-time baselines change only after review.** Never make a gate re-record its
  own reference: a silent update hides a regression.
- **Don't raise Codespaces or CI limits that spend contributors' quota.**
- **Compiler Explorer links in the docs come from `scripts/examples_godbolt.py`**, never
  pasted by hand. Use a concrete, newest compiler release, never `trunk`: trunk is slower
  there, and some examples already time out. The reasons are in that script.
- **Use the tool's extension points before a custom script.** Read the tool's
  documentation pages first; a custom script around MrDocs was once written while its
  own generator options did the job.
- **Run pre-commit and commit only in a checkout no other session is editing.** pre-commit
  stashes the unstaged changes and restores them when its hooks finish, which with
  `doc-snippets` can take ten minutes, and the restore overwrites every edit made in the
  meantime. Use a worktree when the checkout is shared.
