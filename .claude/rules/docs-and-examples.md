---
paths:
  - "docs/**"
  - "example/**"
  - "CHANGELOG.md"
---

# Docs, examples, and doc comments

The rules are on the contributor guide's Documentation page: [Documentation
structure][s], [Documentation style][y], [Code samples in the documentation][c], and
[Program output][o]. Doc comments
in headers follow the same sections. These are the traps agents fall into:

- **Every public entity gets an example that shows why it exists**, with the user code
  that needs it. A sample like `is_integral_scaling(km, m)  // true` restates the
  definition; WG21 removes what nobody can show a need for. A customization point's
  sample shows a customization (how Eigen is adapted), never an invented call. Look in
  `docs/` and `example/` first, and ask for a use case rather than invent one.
- **The User's Guide introduces, the API Reference details.** A chapter gives the
  motivation, the common use, and what the feature does; every corner case, ill-formed
  use, and definition-time check goes into the entity's doc comment, linked from the
  chapter ([Documentation structure][s]). Don't make a chapter airtight: covering every
  case of opposite quantities and of quantity signs grew one page to 1150 lines (#994).
  Check that the doc comment renders: MrDocs drops a comment followed by `#if`.
- **Examples keep the library's abstractions.** Store a `quantity`, not `double` or
  `std::vector<double>`. Drop to a number only where the language or another library
  requires it (`std::atomic`, SIMD, a C API, linear algebra), say why in a comment, and
  convert back at once. The same correction was needed twice, twelve days apart.
- **A power is spelled `pow<N>(x)`, never `x * x`**: `pow<2>(interval) / 2`, not
  `interval * interval / 2`. It reads as the formula, and it carries what a product can't:
  the square of one value is never negative, so `pow<2>(charge)` is `non_negative`, while
  `charge * charge` multiplies two operands the type system can't tell apart from any
  others and stays possibly negative. A representation with uncertainty sees the same:
  `pow<2>(x)` is one measurement squared, while `x * x` counts two independent ones and
  underestimates the uncertainty. The same holds for a `QuantitySpec`:
  `pow<2>(isq::electric_charge)` is `non_negative`, while
  `isq::electric_charge * isq::electric_charge` is not, as the `q₁ q₂` of Coulomb's law
  needs. For a unit, prefer a predefined symbol (`m2`, `m3`, `m4`, `s2`, `s3`) in code
  that uses symbols, then `square(km)` and `cubic(km)`, as the unit is named, and
  `pow<N>(u)` only for other powers; a unit carries no sign, so there it is only
  spelling. A product stays where it is meant: two different values (`rad * rad` for a
  solid angle) or a sample that contrasts the two forms.
- **Advanced examples model a real slice of a project.** Keep the hard parts of the domain
  (how a value is really measured, the method's bias, the design and API friction it causes)
  instead of simplifying them away so that the library looks neat. A simplification the
  example keeps is named on the page.
- **The data in an example has to be plausible, not research-grade.** An example shows how
  to use the library, not an encyclopedia entry: a ship's beam or a hill's height only has
  to be believable and agree with the printed output. Fix a value that is clearly wrong,
  but don't chase primary sources or add citations for the numbers that set the scene.
- **Show the latest interface only.** No workaround spelling for an old compiler and no
  macro: those are not the API. A "how to define" page is the exception and shows each
  variant.
- **An example or a docs sample states a precondition the way the library does**:
  `MP_UNITS_PRE` on the declaration and `MP_UNITS_EXPECTS` in the body, by `contracts.md`,
  the one exception to "no macro", and includes `<mp-units/ext/contracts.h>`, without
  which the module build can't see the GSL backend. Never `assert` or a `throw` for it.
  A precondition is what the caller can check before the call; a failure only the
  function's own computation finds, such as a crosswind too strong to hold the course, is
  an exception.
- **Italicize every quantity name in prose** (_active energy_, _price_, _efficiency_),
  tables and bullets included, and leave the identifier that models it in code font
  (`isq::active_energy`). The rule is in [Documentation style][y]. New pages miss it
  more often than anything else. After each edit of a page, the hook
  `.claude/hooks/quantity_italics.py` lists the quantity names you wrote in plain text:
  judge each one, since a unit, a part of a longer name, a quotation, or ordinary English
  stays plain. Other agents run `scripts/check_conventions.py quantity-italics` on the
  staged pages.
- **An altitude is a point, a height is a delta.** In prose, comments, output, and
  variable names, a vertical position measured from an origin is an altitude, and a climb,
  a loss, or a difference is a height. Don't use the two words interchangeably.
- **Write for a reader who never saw your work.** No history ("no longer compared against
  a bare 0" about a design that never shipped), no FAQ entry that justifies your own
  change, no unshipped or experimental feature advertised. History goes to the CHANGELOG;
  an FAQ entry answers a wall a real user hits.
- **A blog post speaks as its author: "I", not "we".** The experiment, the patches, the
  compilers, and the plans in a post by one author are that person's; "we" is left for a
  reader-inclusive statement ("C++26 gives us").
- **One fact, every copy.** When an algorithm or rule changes, update every page that
  states it in the same change; a design doc once showed a conversion algorithm wrong in
  three places, and docs once kept a rule a paper had already dropped.
- **Never weaken a sample to make it compile.** A failing sample usually means the docs
  fell behind the library, or the library has a bug: fix that. Opt out only for one of
  the five listed categories, with the reason on the marker line. Context from another
  sample comes only through `snippet-continues` or `snippet-after`; `snippet-setup` is
  for what the page leaves to the reader. `❌` marks only code that must not compile.
- **A Compiler Explorer link the docs hook can't make is a button with the hook's layout.**
  `scripts/examples_godbolt.py` builds the example pages' links; a blog post, an
  experimental compiler, or a before/after pair needs a short link made by hand. Show it
  as `[...](...){ .md-button }`, never as a link in the prose, with the editor on the
  left and each compiler above its own wrapped Output pane, side by side. Post the full
  layout to `/api/shortener` as `config`: a `sessions` client state drops the Output panes.
- **Rewrap by hand only the paragraphs you changed**, to 90 columns, never a whole file
  and never by a script: the diff stays reviewable, and markdownlint checks the width.
- **Align trailing comments of a block to one column** (hook `comment-alignment`).
- **A CHANGELOG entry takes one or two lines** (hook `changelog-terse`).
- **Keep the learning-resources post in step.** When a tutorial or workshop is added,
  removed, or renamed, or a time estimate changes, update
  `docs/blog/posts/interactive-learning-tutorials-and-workshops.md` in the same change
  (hook `learning-counts`).

[s]: ../../docs/getting_started/contributing/documentation.md#documentation-structure
[y]: ../../docs/getting_started/contributing/documentation.md#documentation-style
[c]: ../../docs/getting_started/contributing/documentation.md#code-samples-in-the-documentation
[o]: ../../docs/getting_started/contributing/documentation.md#program-output-on-the-example-pages
