# AGENTS.md

Orientation for AI coding agents working on **mp-units**, and a quick map for humans. This
file is deliberately short: it says how an agent should behave here, then points to the real
documentation instead of copying it. The full contributor guide is
[`CONTRIBUTING.md`](CONTRIBUTING.md); the design docs live in [`docs/`](docs/) and at
<https://mpusz.github.io/mp-units>.

## If you are an AI agent, read this first

mp-units is a bleeding-edge C++20/23/26 library, and the bar for a contribution does not drop
because a machine wrote the code. Follow the
[AI-generated contributions policy](CONTRIBUTING.md#ai-generated-contributions) in full. The
essentials:

- **You are the author.** Understand and be able to defend every line, however much a model
  wrote. A change nobody can explain is not ready.
- **Build and test it yourself first**, in the provided dev container, rather than leaving
  that to CI or to the reviewer. Any tests you add must encode the *intended* behavior, not
  lock in whatever the code currently does.
- **Keep the diff minimal.** No unrequested reformatting, renaming, or file-wide rewrites.
- **Watch for confident-but-wrong code**, especially around the newest language features and
  template metaprogramming, where models are weakest.
- **Propose before you build.** For anything touching concept models, type-system semantics,
  or the shape of the public API, lay out the options and their consequences and get
  agreement first. Do not implement one interpretation at a time and let the reviewer correct
  each one.

## Build, test, and conventions

All of this is documented in [`CONTRIBUTING.md`](CONTRIBUTING.md); do not reinvent it:

- Dev environment (Codespaces, dev container, Docker image):
  [Preconfigured Development Environment](CONTRIBUTING.md#preconfigured-development-environment).
- Build and test commands, including `.devcontainer/check_all.sh build` for a representative
  multi-compiler pass: [Helpful commands](CONTRIBUTING.md#helpful-commands).
- Conan and CMake options:
  [Configuration Options](docs/getting_started/contributing/building.md#configuration-options-for-developers-and-contributors).
- Naming, formatting, and backward compatibility:
  [Conventions](docs/getting_started/contributing/conventions.md).

Tests live in two places, and a change usually belongs in one of them:

- `test/static/` — compile-time tests built as the `unit_tests_static` library (plus
  `unit_tests_static_truncating` for the value-truncating cases). Nothing runs; a successful
  compile *is* the pass. This is where most of the library is tested.
- `test/runtime/` — [Catch2](https://github.com/catchorg/Catch2) tests in the
  `unit_tests_runtime` executable, for behavior that only shows up when the code executes.

Compiler Explorer links in the docs are built by `scripts/examples_godbolt.py`, not pasted
by hand. Use a concrete, newest compiler release there and never `trunk`: a trunk compiler
is slower on Compiler Explorer, which already times out on some examples. The reasons are
in that script.

Whenever you touch a public header, verify it is still self-contained:

```bash
cmake --build --preset <preset> --target all_verify_interface_header_sets
```

The pre-commit git hook runs the checks on the files a commit changes (the dev container
installs it). Don't skip it with `git commit --no-verify`. Claude Code refuses that here,
through a hook in `.claude/settings.json`. When a hook fails, fix what it reports and
commit again. To run the checks before that, name the files you changed rather than
sweeping the repository:

```bash
pre-commit run --files <the files you changed>
# pre-commit run --all-files      # only when you really need a full sweep
```

Before the first commit in a clone, check that the git hook is installed. Without it
nothing stops a commit that fails the hooks, and CI is the first to notice:

```bash
test -x "$(git rev-parse --git-path hooks/pre-commit)" || echo "hook missing"
```

If it is missing, say so and ask before running `pre-commit install`, which writes a hook
into the clone.

One of the hooks compiles the C++ samples in the documentation pages and doc comments you
changed. A sample you add or edit has to compile, or carry a marker saying why not. The
rules are in
[Code samples in the documentation](docs/getting_started/contributing/documentation.md#code-samples-in-the-documentation),
and these are the ones easy to get wrong:

- Fix a failing sample. Opt out only for one of the five categories listed there, with the
  reason on the marker line.
- Never weaken a sample to make it compile, and never change the prose around it without
  saying so in the change.
- A sample shows the using-directives and declarations a reader needs. Context from
  another sample comes only through `snippet-continues` or `snippet-after`. A hidden
  `snippet-setup` line is only for a declaration the page leaves to the reader, such as a
  stand-in for their own API.
- Code that must not compile is commented out with a short trailing `// ❌ why`,
  and the check verifies that it fails on that line. `❌` means only that in a sample.

## Understanding the design

Read these before changing core behavior:

- [Design overview](docs/users_guide/framework_basics/design_overview.md) — the type system
  and the core model.
- [Systems of quantities and units](docs/users_guide/framework_basics/concepts.md) — the
  fundamental concepts.
- [The character of a quantity](docs/users_guide/framework_basics/character_of_a_quantity.md)
  — scalar, vector, and tensor quantity kinds.
- [Project structure](docs/getting_started/project_structure.md) — how the repository is laid
  out.
- [C++ compiler support](docs/getting_started/cpp_compiler_support.md) — the supported matrix.

The rest of [`docs/users_guide/framework_basics/`](docs/users_guide/framework_basics/)
explains each core abstraction in depth.

## Architecture at a glance

Layered `core → systems → utility`, plus an opt-in `integrations` tier. Each layer is
consumable either as headers or as a C++20 module:

- **`mp-units::core`** (`src/core/include/mp-units/`) — the framework and math: quantities,
  quantity specs, units, dimensions, references, quantity points. The slice targeted for
  standardization, kept minimal.
- **`mp-units::systems`** (`src/systems/include/mp-units/systems/`) — concrete unit systems
  (ISQ, SI, CGS, IEC, imperial, international, USC, yard-pound, typographic, natural, HEP,
  IAU, astronomical, angular) and the CODATA constants.
- **`mp-units::utility`** (`src/utility/include/mp-units/utility/`) — non-standardizable
  add-ons: the `cartesian_vector`, `cartesian_tensor`, `polar_vector`, and `spherical_vector`
  representation types, `uncertain`, and the `random` generators.
- **`mp-units::integrations`** (`src/integrations/include/mp-units/integrations/`) — opt-in
  glue for third-party linear algebra libraries (`eigen.h`, `glm.h`, `blaze.h`), each also
  exposed as its own `mp-units::integrations-<name>` target.

The library is header-only in the sense that consuming it needs no compiled artifact, but
every layer *also* ships a module interface unit (`src/mp-units.cpp` and the per-layer
`src/*/mp-units-*.cpp`), selected by the `cxx_modules` and `import_std` Conan options. A
change that compiles in header mode can still break the module build, so do not treat the
headers as the only interface.

Public namespaces: `mp_units` (stable, standardization-targeted), `mp_units::utility` (public
extension tier), `mp_units::detail` (private; do not depend on it). Non-public helpers live
under `src/core/include/mp-units/bits/`. See
[Project structure](docs/getting_started/project_structure.md) for the full map.


## Conventions that are easy to get wrong

These are the repository's own rules, and none of them can be guessed from the surrounding
code:

- **Qualification runs in both directions.** In user-facing code — examples, documentation,
  tests — call the framework's functions *unqualified* (`round<m>(q)`, not
  `mp_units::round<m>(q)`): ADL finds the right overload, whereas a `std::` alternative fails
  SFINAE on an mp-units argument. In the framework implementation do the opposite and fully
  qualify every call, which speeds up lookup and cuts compile times. The exception
  either way is a hidden friend: only ADL can find one, so those are always called
  unqualified.
- **No local or parameter may be named after a unit symbol, and none may be one lowercase
  letter.** The `unit_symbols` namespaces declare over 900 names, among them single
  letters such as `m`, `s`, `t`, and `l`, and many short names such as `ch`, `in`, `ms`,
  and `st`. A test or a user brings them into scope with `using namespace`, and a local or
  parameter of the same name in a header then shadows one. MSVC reports that as
  C4456–C4459, which never reproduces under GCC or Clang. One-letter names are banned
  outright because they also collide with the one-letter globals that tests declare. Check
  every new local, parameter, and lambda capture against the full list, which this prints:

  ```bash
  awk '/namespace ([a-z_]+::)*unit_symbols/ {in_ns=1} in_ns && /^}/ {in_ns=0}
       in_ns && match($0, /inline constexpr (auto|struct [A-Za-z_0-9]+) [A-Za-z_][A-Za-z_0-9]*( =|;)/) {
         decl=substr($0, RSTART, RLENGTH); sub(/( =|;)$/, "", decl)
         n=split(decl, w, " "); print w[n] }' \
    $(grep -rlE 'namespace ([a-z_]+::)*unit_symbols' src/systems/include) | sort -u
  ```

  Pipe it into `grep -xE 'name1|name2'` with your names, and any output is a collision. Use
  descriptive names, and `lhs`/`rhs` for the two sides of a binary operator. Single-uppercase
  template parameters (`T`, `Rep`, `To`) are idiomatic and fine.
- **Never initialize a `constexpr` local from a function parameter, even an empty one.**
  Quantity specifications, units, and references are passed by value as empty objects, so
  `constexpr auto plain = strip_sign(q);` looks natural in this library. GCC and Clang
  accept it, while MSVC rejects it with C2131 ("expression did not evaluate to a
  constant"), so it builds locally and fails first in CI. Name the value through its type
  instead: `strip_sign(Q{})`.
- **A contract goes on the declaration.** `MP_UNITS_PRE(...)` / `MP_UNITS_POST(r: ...)` on
  the signature is the primary spelling, and the body then carries
  `MP_UNITS_PRE_COMPAT` / `MP_UNITS_POST_COMPAT` with the same predicate, which check only
  on the backends that have no declaration contract. The predicate is written twice; that
  is the price of supporting a GSL backend whose only vocabulary is in-body. Exactly one
  of the two evaluates, on every backend, in both directions of the `post` compiler guard.
    - **A compiler that cannot compile a `pre` in some position is not a reason to move the
      contract into the body.** Use `MP_UNITS_PRE_DEFERRED` / `MP_UNITS_PRE_DEFERRED_COMPAT`:
      the contract stays on the declaration and is disabled there, and the body assert is
      the stated workaround. This is not tidiness. A predicate that only ever appears in a
      body stops being held to what a declaration requires - it starts reaching for locals,
      or for a member before the member initializers have run - and then it can never move.
      Each use names which of the four known GCC 16 positions applies; they are listed above
      the macro. Folding an `if constexpr` branch into the predicate, as `check_in_range`
      does, is usually what makes a stubborn one expressible.
    - `MP_UNITS_PRECONDITION` / `MP_UNITS_POSTCONDITION` are for a contract that cannot be
      expressed on a declaration *at all*: a predicate that is well-formed for only some of
      the accepted representations, since a declaration contract cannot be wrapped in
      `if constexpr`. No plain precondition in the library needs them today.
    - **A contract on a `consteval` function checks nothing today.** GCC 16 does not
      evaluate a contract inside a `static_assert` at all - the assertion simply
      passes - while the same call initializing a `constexpr` variable is diagnosed,
      and a runtime call is enforced normally. Three lines show it:

      ```cpp
      consteval int f(int x) pre(x > 0) { return x; }
      static_assert(f(-1) == -1);   // compiles; the precondition was never evaluated
      ```

      This library's static test suite is built almost entirely out of `static_assert`,
      so the contracts on `fixed_string`, `symbol_text`, `prime.h` and
      `constexpr_math.h` are inert in exactly the context those functions live in.
      Keep writing them - they are correct, they cost nothing, and they start working
      the day the compiler does - but do not mistake a green static suite for evidence
      that any of them holds.
    - **A `_DEBUG` contract stays in the body, always.** C++26 chooses a contract's
      evaluation semantic per translation unit, not per contract, so there is no way to say
      "check this one only in a debug build" on a declaration. Moving a `_DEBUG` check
      to a signature would silently start paying for it in release.
- **Negate the forbidden condition; never assert the required one.** Write `!(v < 0)`, not
  `v >= 0`. Every comparison with a NaN is false, so the positive form reports a NaN as
  negative, and on a `quantity` it is worse than it looks: `>=` rewrites to
  `(lhs <=> rhs) >= 0`, and `partial_ordering::unordered >= 0` is false too. `abs` of a NaN
  is a NaN and has to pass. Not hypothetical: `uncertain`'s constructor was written
  `err >= 0`, and because the propagation operators build their results through that
  constructor, multiplying two legally constructed values aborted inside `operator*`.
    - A predicate that is not well-formed for every accepted representation is made
      **total** first, as `detail::value_is_non_negative` is, because a declaration
      contract cannot be wrapped in `if constexpr`. `abs` and `sqrt` both accept a
      complex `quantity`, which has no ordering, and an unguarded predicate makes
      those a hard compile error.
    - **Every such contract gets a NaN-propagation test, tagged `[nan]`.** The
      predicate reads equally well either way round, so nothing but a test stops the
      next person from "simplifying" `!(v < 0)` back into `v >= 0`. The test asserts
      the NaN comes back out, and fails when the predicate is flipped.
    - **A predicate written twice can drift, and each copy is live on only some
      backends.** Flipping the `MP_UNITS_PRE` copy is invisible on a GSL backend,
      where it expands to nothing, and flipping the `MP_UNITS_EXPECTS` copy is
      invisible on the native one. A run against a single backend exercises half of
      what you wrote, so the contract tests have to run under every configured
      backend to mean anything.
    - The deliberate exception is a **validation** policy such as `check_in_range`, whose
      job is to reject a value that is in no range at all. Its NaN test pins the opposite
      direction, and says why.
- **A function that returns a quantity or a numerical value by value isn't `noexcept`.**
  The representation type is the user's, so copying, converting, or computing it can
  throw, as `safe_int` does with a throwing policy, and `noexcept` turns that exception into
  `std::terminate`. Accessors that return a reference stay `noexcept`, as do
  `std::numeric_limits` specializations, where the standard requires it. A conditional
  `noexcept(...)` that states what the type really guarantees is fine.
- **Express preconditions as constraints, never as a hard `static_assert`.** A `static_assert`
  inside an instantiation hard-errors, so it cannot be SFINAE-probed and the misuse it guards
  becomes untestable. To keep a good diagnostic on a constraint, use
  `detail::unsatisfied<"message {}">(args...)` from `bits/unsatisfied.h`: it evaluates to
  `false` normally and throws the formatted message when `MP_UNITS_API_THROWING_CONSTRAINTS`
  is enabled. `ImplicitScaling` in `framework/quantity.h` is the canonical example.
- **Write must-not-compile tests as a custom concept**, negating that constraint and
  asserted once with `static_assert` — the `invalid_*` concepts in
  `test/static/quantity_test.cpp`. An inline `static_assert(!requires { ... })` on an
  overloaded name can hard-error inside the
  `requires` clause instead of yielding `false`.
- **A forcing cast is a diagnosis, not a fix.** When `value_cast`, `quantity_cast`, or an
  explicit quantity-spec conversion looks necessary, find out *why* the strict version is
  refused — probe the specs with `implicitly_convertible`. The cause is normally wrong physics
  in the calling code, a quantity definition that needs fixing, or a real gap in the framework
  worth reporting. Never widen a specific spec to a generic one just to make an expression
  compile.
- **`bits/` exports nothing.** A header under a `bits/` subdirectory carries
  implementation details only, so no `MP_UNITS_EXPORT` or `MP_UNITS_EXPORT_BEGIN` may
  appear there. Anything users can see, or that an exported declaration has to name,
  belongs in a public directory such as `framework/`. This is about the directory, not
  the namespace: an entity can stay in `mp_units::detail` while living in a public
  header, since being reachable to importers and being supported API are different
  things.
- **Rejected alternatives go in the FAQ, not the User's Guide.** The guide is the Diátaxis
  explanation: each chapter starts from the reader's problem and says why the design is
  what it is. A "why is X missing?" or "why not Y?" answer belongs in
  `docs/getting_started/faq.md`, and the guide links to that entry. See
  [Documentation structure](docs/getting_started/contributing/documentation.md#documentation-structure).
- **Every public entity gets an example, and the example shows why the entity exists.** That
  means every function, class, concept, variable, enumeration, and alias. A sample such as
  `is_integral_scaling(km, m)  // true` restates the definition and tells nobody who needs
  the function. Much of the API is proposed for the C++ standard, and WG21 removes what
  nobody can show a need for. Show the user code that needs it, with the problem the entity
  solves or what goes wrong without it. For a customization helper, that is the user's
  specialization calling it. Look for a real use in `docs/` and `example/` first and adapt
  it, and invent a scenario only when the library has none. A one-line `f(x) == y` sample
  may stay as well, in addition to the motivating one.
- **Never put an `#include` in the middle or at the end of a header.** When splitting a
  large header, decompose it into self-contained components in a linear dependency chain
  plus a thin aggregator whose includes all sit at the top, and keep the public aggregator
  path stable so existing include sites are unaffected. Propose the layout before carrying
  out such a split.
- **A public API spelled the cheaper way carries a one-line comment saying why.** Where a
  public concept, member, or signature deviates from the obvious or the best-practice
  spelling because the obvious one compiles slower (`std::is_base_of_v` where
  `std::derived_from` would be expected, a member read where the public accessor exists, a
  variable template behind a concept so that its traits form one atom), the line next to
  it states the reason in one sentence, with the number when there is one. The API is
  reviewed by people who have not seen the measurements, and they ask exactly that
  question. Add such a comment with every such change and never remove one; private code
  under `detail` or `bits/` needs none.

## Git and GitHub

- **Close issues from the commit message.** Put `Resolves #XXX` (or `Closes`/`Fixes`) in the
  commit body rather than closing the issue by hand, so that GitHub closes it when the change
  actually reaches `master` — not before, and not without it.
- **Markdown that GitHub renders keeps one paragraph per line.** Issue and pull request
  bodies, review comments, and job summaries are GitHub-flavored Markdown with hard line
  breaks enabled, so a newline inside a paragraph arrives as a `<br>` and source-wrapped prose
  renders as a ragged column. Only checked-in `docs/**/*.md` is wrapped, to 90 columns, where
  ProperDocs joins the soft breaks back together.
