---
paths:
  - "test/**"
---

# Tests

- **Write must-not-compile tests as a custom concept** that negates the constraint,
  asserted once with `static_assert`, like the `invalid_*` concepts in
  `test/static/quantity_test.cpp`. An inline `static_assert(!requires { ... })` on an
  overloaded name can hard-error inside the `requires` clause instead of yielding `false`.
- **Cover every overload.** Before changing a constraint, diagnostic, or contract, list
  every overload of the name (`grep -n '\bname(' src`) and test each arity. A fix once
  reached only the two-argument `hypot`, because every test case called that one.
- **A known gap is reported, never encoded.** When a result surprises you, ask whether it
  is the design or a gap. Tests that accepted two gaps in the bounds check turned into
  must-not-compile tests once the check was fixed.
- **An oracle written from our own wording proves only that the code matches the
  wording.** Whether a decision is right needs a check against physics, by a reviewer
  blind to the library's verdicts.
- **`test/static/isq_test.cpp`'s main body holds only `verify(...)` lines**, one per
  quantity, so it reads as an ISO 80000 conformance table. Hierarchy and convertibility
  asserts go in the section at the end of the file.
- **An audit over the ISQ includes** the `MP_UNITS_PHOTOMETRIC_QSPEC` definitions and
  `isq_angle.h`; a pass over `QUANTITY_SPEC` lines alone missed 32 cases there.
- **A new file starts with the MIT license block**, copied from an existing test (hook
  `license-header`).
- **Debug a probe outside the repository, then pin what it proved inside it.** Probes
  that settled a design decision belong in the test suite, not in a scratch directory.
