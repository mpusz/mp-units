---
paths:
  - "src/**"
---

# Library code

The repository's own conventions for `src/`. None can be guessed from nearby code.

## Lookup and names

- **Qualification runs in both directions.** User-facing code (examples, docs, tests)
  calls the framework's functions unqualified (`round<m>(q)`): ADL finds the right
  overload, while a `std::` alternative fails SFINAE on an mp-units argument. The
  framework fully qualifies every call, which shortens lookup and compile time. A hidden
  friend is the exception both ways: only ADL can find it.
- **Non-member functions of library types are hidden friends by default**, named functions
  as well as operators (`relative_standard_uncertainty`, `correlation`, and `covariance`
  of `utility::uncertain`): they stay out of ordinary lookup, which keeps overload sets
  and error messages small. **The exception is a function that users call from inside
  their own class**, for example from the `operator*(T, UnitMagnitude)` a representation
  type writes. A member of the same name in that class is found first and switches ADL
  off, so a hidden friend can't be called there at all, qualified or not. Make such a
  function an ordinary namespace function and show the qualified call in its docs, as
  `mp_units::relative_standard_uncertainty(factor)` in `framework/measured_constants.h`
  does.
- **No new local, parameter, or capture may be named after a unit symbol or be one
  lowercase letter.** `using namespace` brings over 900 unit symbols into tests and user
  code, and MSVC reports the shadowing (C4456 to C4459) where GCC and Clang never do.
  A renamed loop variable `ch` failed again, since `ch` is the chain. The pre-commit hook
  `unit-symbol-names` checks added lines; existing names stay unless MSVC complains. Use
  descriptive names and `lhs`/`rhs`; single-uppercase template parameters are fine.
- **Never initialize a `constexpr` local from a function parameter, even an empty one.**
  Quantity specs, units, and references are passed by value as empty objects, so
  `constexpr auto plain = strip_sign(q);` looks natural here. GCC and Clang accept it,
  MSVC rejects it with C2131, so it fails first in CI. Name the value through its type:
  `strip_sign(Q{})`.
- **Names carry conventions.** `any_` means a type-erased wrapper, and a name next to a
  standard one (`ReferenceWrapper`) misleads in wording. Check a new public name against
  the standard library's vocabulary.

## What is public

- **Only what is proposed for the standard goes in `mp_units`.** Any other public helper
  goes to `mp_units::utility`, defined there and called as `mp_units::utility::f`. Never
  put a same-named function or a using-declaration in `detail`: every quantity spec
  derives from a `detail` base, so ADL sees it and unqualified user calls turn ambiguous.
  An old public spelling keeps a deprecated alias for a release. A helper of the scaling
  engine is the exception: it stays in `mp_units`, with `// not proposed in P3045: ...`
  on its declaration.
- **A concept is public only if code outside the `quantity` class template names it**
  (text output, math, systems, utilities, integrations); otherwise it is exposition-only
  in `detail`. A new public concept also needs a template head that constrains on it:
  LEWG adds concepts reluctantly, and five character concepts once had to become one.
- **Public `mp_units` signatures deduce:** `const quantity<R, Rep>&`, and a forwarding
  reference to a constrained type where the function forwards. `QuantityOf<QS> auto` is
  the spelling for examples, docs, utilities, and user code.
- **Users never spell `derived_unit`, `derived_dimension`, `derived_quantity_spec`, `per`,
  or `power`.** The framework deduces them from expressions, because a spelling written by
  hand is easy to get wrong, so the module interface doesn't export them. Don't add an
  export for them.
- **Moving a function to `detail` doesn't make its result private.** What it returns
  still shows in arithmetic and `common_type`, so pin it with a test.
- **An overload set is designed as a whole.** Don't hide some overloads of a name, and
  don't make `pow` work for some quantities only. A binary operator and its compound form
  give the same result type. A local strictness must not contradict an invariant the rest
  of the library documents.
- **The framework knows no particular policy.** A check like
  `is_derived_from_specialization_of<Policy, wrap_to_range>` in the framework means a
  user's policy can never do what a built-in one does; put the information in the policy.
- **Deprecate with the attribute, never only in prose:**
  `[[deprecated("2.6.0: use X instead")]]`, and `MP_UNITS_DEPRECATED_CONCEPT(msg)` for a
  concept. Never name an unreleased version as the removal date. A test still using the
  old spelling wraps it in `MP_UNITS_DIAGNOSTIC_PUSH`,
  `MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED`, `MP_UNITS_DIAGNOSTIC_POP`.

## Constraints and types

- **Express preconditions as constraints, never as a hard `static_assert`.** A
  `static_assert` in an instantiation cannot be SFINAE-probed, so the misuse becomes
  untestable. A constraint that a user's mistake can fail gets its explanation in the
  same change: give the condition a concept of its own, annotated with
  `MP_UNITS_EXPLAIN(message_function)` from `bits/diagnostic_annotations.h`
  (`NonTruncatingScaling` in `framework/quantity.h` is the model), and assert the message
  in `test/static/diagnostic_annotations_test.cpp`. A negated concept cannot carry the
  sentence, so name the positive condition (`UnitOriginReachable`, not
  `!UnitOriginUnreachable`).
  Put such a sentence only where a false result is exactly the user's mistake: never on a
  constructor, a conversion operator, or a public `...Of` concept, which library code and
  tests probe. Keep its literal on one line; judge diagnostics on the newest compilers.
- **Name a concept after what it checks, not how.** The compiler prints the chain of
  concepts through which a constraint failed, so `NonTruncatingScaling` tells the user
  what is wrong, and a name that describes the implementation only repeats the check under
  it. When you see a concept that misses this, rename it in the same change, or report it
  if it is public.
- **Constrain precisely.** `Reference` and `PointOrigin`, not a rough `SymbolicArg`. A
  type-category concept strips cv only, never references, as `std::integral<int&>` is
  false. Strip from a type only what can be there: `MP_UNITS_NONCONST_TYPE(x)` for a
  `constexpr` object, `std::remove_cvref_t` only for a forwarding reference. A concept's
  own non-type parameter `V` is the exception: write `MP_UNITS_NTTP_HACK(decltype(V))`,
  because Clang 23 and 24 give `const T&` there, which only a C++20 build shows (#1017).
- **A checked type has no unchecked state.** A bounded `quantity_point` that could be
  default-initialized held an indeterminate value its policy never saw.
- **A forcing cast is a diagnosis, not a fix.** When `value_cast`, `quantity_cast`, or an
  explicit spec conversion looks necessary, find out why the strict one is refused
  (probe with `implicitly_convertible`): usually wrong physics in the caller, a quantity
  definition to fix, or a framework gap to report. Never widen a spec just to make code
  compile.
- **`noexcept` only where nothing can throw.** A function that returns a quantity or a
  numerical value by value isn't `noexcept`: the representation is the user's, and
  copying or computing it can throw (`safe_int` with a throwing policy), which `noexcept`
  turns into `std::terminate`. Accessors returning a reference stay `noexcept`, as do the
  `std::numeric_limits` specializations; a conditional `noexcept(...)` stating what the
  type guarantees is fine. A function with a precondition is never `noexcept` (the Lakos
  rule; see `contracts.md`).
- **`numerical_value_is_an_implementation_detail_` is not read in new code.** Only the
  framework code that constructs and casts quantities reads it, to move the value out of
  an rvalue; everything else uses `numerical_value_ref_in` or `numerical_value_in`. The
  hook `storage-member` lists those files and checks added lines. Static metadata members
  (`_dimension_`, `_quantity_spec_`, `_character_`) may be read inside the framework,
  with the comment below.

## Headers, macros, and comments

- **`bits/` exports nothing**: no `MP_UNITS_EXPORT` there; an entity users see belongs in
  a public directory such as `framework/`, even if it stays in `detail` (hook
  `bits-no-export`).
- **Includes sit at the top of a header** (hook `include-at-top`). Split a large header
  into self-contained parts in a linear chain plus a thin aggregator at the old path;
  propose the layout first.
- **A compiler-bug macro wraps the real code** (`MP_UNITS_NTTP_HACK(decltype(QS))`), is
  named `..._HACK` in `bits/hacks.h`, branches on the buggy versions, and names the bug
  report. The branch has no upper bound while no release fixes the bug, so a new release
  keeps the hack until a build shows it isn't needed, and ends below the fixing release
  once one exists (hook `hack-version-branch`). It carries an `UPSTREAM(...)` line per
  report and affected compiler, `none` when no report is filed, and an `#ifndef` around
  its condition: defining the macro that `#ifndef` tests to 0 switches the hack off. The
  top of `hacks.h` describes both. A
  spelling difference with both branches correct goes in `compat_macros.h`. No other
  header defines macros, and no macro is ever documented as API.
- **No bare `throw` in core**: use `MP_UNITS_THROW`, which aborts in freestanding builds.
  Check that every standard facility you add is freestanding-friendly.
- **A header that uses reflection starts with `// clang-format Language: Cpp`** below the
  license. clang-format 21 reads `^^` in a `.h` file as an Objective-C block and formats
  the file in another style, silently. It also mangles a braced list after `^^name,`, so
  name the reflection in a local first (`opposites_consistent.h`).
- **Comments explain why.** Never delete a comment you don't understand, and never write
  a performance claim you haven't measured.
- **A public API spelled the cheaper way carries a one-line comment saying why**, with the
  number when there is one (`std::is_base_of_v` where `std::derived_from` is expected, a
  static metadata member read where an accessor exists). Reviewers who haven't seen the
  measurements ask exactly that. Never remove one; `detail` and `bits/` need none.
- **Find the page for a `docs:` link in the docs index**, which isn't committed: run
  `python3 scripts/docs_index.py`, then ``grep '^- `quantity_point`' docs/.index.md``.

## Compile time

A concept, trait, or operator in the core is paid for in every user translation unit.

- Measure a change to one with instantiation and declaration counts
  (`clang -fsyntax-only -Xclang -print-stats`), not timings, in C++20 (CRTP) and C++26
  mode. State any constraint loosened for speed in the pull request.
- A definition-time check must depend on the argument types alone; one taking the parent
  is instantiated for every ISQ definition (about 460).
- Keep a definition's requires-clause cheap: a concept or trait on its arguments, never a
  conversion check or an expression simplification. The clause runs once per definition in
  every translation unit that includes the header, whether the TU uses the entity or not.
  `explicitly_convertible(Eq, QS)` on `quantity_spec` costs about 1 s in each TU that
  includes `isq.h` (3.55 → 2.30 s on Clang 23, 2.77 → 1.95 s on GCC 16 without it); it
  stays until a cheaper engine replaces it and is no precedent.
- Order conjunctions cheapest-first. Parentheses don't make one atom; a `constexpr bool`
  variable template behind the concept does.
- Hidden friends live in a non-template base (`quantity_point_iface`), so each is declared
  once instead of once per instantiation. This is the default for new operators; a pull
  request that moves an existing operator set there carries the measurement, since one
  such move once cost 939 more constraint checks (#901).
