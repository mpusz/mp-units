---
paths:
  - "src/**"
  - "test/**"
  - "example/**"
  - "docs/**"
---

# Contracts

- **A contract goes on the declaration.** `MP_UNITS_PRE(...)` / `MP_UNITS_POST(r: ...)`
  on the signature is the primary spelling; the body carries `MP_UNITS_EXPECTS` /
  `MP_UNITS_POST_COMPAT` with the same predicate, which check only on backends without
  declaration contracts. Exactly one of the two evaluates on every backend. The hook
  `contract-pairs` checks that each `MP_UNITS_PRE` predicate and its `MP_UNITS_EXPECTS`
  copy are token-identical; the `MP_UNITS_POST_COMPAT` copy names the result differently,
  so keep that pair in step by hand.
- **A check in the middle of a body is an assertion, not a precondition.** If you cannot
  write it on the signature in C++26, it is a `contract_assert`, and the precondition
  belongs on the public operation that receives the value.
- **A compiler that cannot compile a `pre` in some position is not a reason to move it
  into the body.** Use `MP_UNITS_PRE_DEFERRED` / `MP_UNITS_PRE_DEFERRED_COMPAT`: the
  contract stays on the declaration, disabled there, and the body assert is the stated
  workaround. A predicate that lives only in a body starts reaching for locals or members
  before their initializers ran, and then it can never move. Each use names which of the
  GCC 16 positions listed above the macro in `compat_macros.h` applies. Folding an
  `if constexpr` branch into the predicate, as `check_in_range` does, usually makes it
  expressible.
- `MP_UNITS_PRECONDITION` / `MP_UNITS_POSTCONDITION` are for a predicate well-formed for
  only some representations, since a declaration contract cannot sit in `if constexpr`.
  No plain precondition needs them today.
- **A contract on a `consteval` function checks nothing today.** GCC 16 skips it inside a
  `static_assert`:

  ```cpp
  consteval int f(int x) pre(x > 0) { return x; }
  static_assert(f(-1) == -1);   // compiles; the precondition was never evaluated
  ```

  The static suite is almost all `static_assert`, so the contracts on `fixed_string`,
  `symbol_text`, `prime.h`, and `constexpr_math.h` are inert there. Keep writing them, but
  a green static suite is no evidence that any of them holds.
- **A `_DEBUG` contract stays in the body, and is only for a check too costly for
  release.** C++26 picks the evaluation semantic per translation unit, so a debug-only
  check on a signature would be paid in release. A rule users rely on is not debug-only:
  the sign checks were once compiled out under `NDEBUG` by mistake.
- **`noexcept` never goes on a function with a precondition** (hook `noexcept-pre`). A
  violation handler may throw, and `noexcept` turns that into `std::terminate`. A
  `consteval` function is exempt: it has no run time to throw at.

## Negate the forbidden condition

Write `!(v < 0)`, never `v >= 0`. Every comparison with a NaN is false, so the positive
form calls a NaN negative; on a `quantity`, `>=` rewrites to `(lhs <=> rhs) >= 0` and
`partial_ordering::unordered >= 0` is false too. `abs` of a NaN is a NaN and has to pass.
Not hypothetical: `uncertain`'s constructor checked `err >= 0`, and multiplying two valid
values aborted inside `operator*`.

- A predicate not well-formed for every accepted representation is made **total** first,
  as `detail::value_is_non_negative` is: `abs` and `sqrt` accept a complex `quantity`,
  which has no ordering.
- **Every such contract gets a NaN-propagation test tagged `[nan]`**, which fails when the
  predicate is flipped. Nothing else stops the next person "simplifying" it.
- **Each copy of a predicate is live on only some backends.** Flipping the `MP_UNITS_PRE`
  copy is invisible on a GSL backend, flipping the `MP_UNITS_EXPECTS` copy is invisible
  on the native one. Run the contract tests under every configured backend.
- The deliberate exception is a **validation** policy such as `check_in_range`, which
  rejects a value in no range at all; its NaN test pins the opposite direction and says
  why.
