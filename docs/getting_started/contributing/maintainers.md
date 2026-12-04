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
