# For Maintainers: Creating Good First Issues

!!! note "Guidance for Repository Maintainers"

    This section provides guidance for maintainers creating curated onboarding tasks.

A "good-first-issue" label alone is insufficient. Well-crafted good first issues remove
decision paralysis and provide explicit mentorship commitment. They are **invitations**, not
just labels.

When creating a good first issue, use the **[MAINTAINERS ONLY] Good First Issue Template**
in the issue picker. This structured template ensures you include:

- **What:** Specific deliverables with file paths and clear scope
- **Why:** Rationale for the work and its impact on the project
- **Mentorship:** Explicit commitment to guide the contributor through the PR
- **Skills Learned:** Concrete concepts, APIs, or techniques they'll learn
- **Estimated Time:** Realistic time investment (1-8 hours)
- **Getting Started:** Optional step-by-step guidance
- **Acceptance Criteria:** Optional completion checklist

## Example

```markdown
## Good First Issue: Add Celsius to Fahrenheit example

**What:** Create a new example in `example/temperature_conversion.cpp` that demonstrates:
- Converting between Celsius and Fahrenheit using affine space
- Using `quantity_point` for absolute temperatures
- Using `quantity` for temperature differences

**Why:** Temperature conversion is a common use case that confuses new users.
This example will clarify the distinction between absolute and relative temperatures.

**Mentorship:** @mpusz will help you through the PR process

**Skills Learned:**
- C++20 concepts and constraints
- mp-units API design patterns
- Affine space modeling
- Writing clear example code

**Estimated Time:** 2 hours
```

## Philosophy

Lower the barrier to entry with clear guidance. A well-written good-first-issue provides:

1. **Zero ambiguity** — contributor knows exactly what to do and where
2. **Context** — understands why the work matters
3. **Safety net** — explicit promise that someone will guide them
4. **Growth** — clear learning objectives make it worthwhile

This is not just labeling issues. This is **curated mentorship at scale**.

## What makes a good first issue here

Most of the open work in this repository is unsuitable for a newcomer, and proposing it
anyway wastes their time and ours. **A good first issue must not require any of the
following:**

- **ISQ or quantity-spec modeling judgment.** Deciding a quantity's parent, character, or
  kind is the hardest design work in the library, not an on-ramp.
- **A paywalled standard.** ISO 80000 parts are not something a contributor can be
  assumed to have, and they are not written with an implementer in mind.
- **Domain expertise the issue cannot supply.** Examples under _example/_ model real
  domain calculations, so a good one needs knowledge the task itself cannot hand over.
  Those arrive from contributors who already have the domain (see the audio examples in
  #644); they are contributions to accept, not tasks to assign.

What is left, and where the well-formed ones have come from: **text output**, **tooling
and CI**, and **documentation where the answer already exists** somewhere (an answered
discussion, a thread, an existing page). See #831, #832 and #833 for the shape.

Check one more thing before labeling: **an issue blocked on an unmade decision is not a
first issue.** Several here turn on a design call only the maintainer can make (#652, the
scaled-unit output format) or on a committee one (#557, #541). Make the decision first and
the issue becomes fine; label it before, and the newcomer walks into an argument. Use
`gated` for those.

Write the issue for the AI assistant that will most likely do the work. It follows the
issue literally, and a step left implicit is the step it skips. End the issue with
acceptance criteria whose results go into the pull request: the build with
`user.mp-units.build:all=True`, the tests, and a commit made through the pre-commit hooks.
Name every generated file that has to be regenerated and committed, and say which checks CI
doesn't run. Quote the values from the source rather than paraphrase them, and warn where
the source rounds.
