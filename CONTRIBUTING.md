# Contributing

Thank you for your interest in contributing to **mp-units**! 👍🎉

Before contributing, we strongly recommend familiarizing yourself with the
[official documentation](https://mpusz.github.io/mp-units).

??? info "This file is a part of ProperDocs documentation"

    This file is part of the documentation and uses some ProperDocs‑specific formatting that may
    look unusual in a plain Markdown renderer. For the fully rendered version, visit the
    [Contributing](https://mpusz.github.io/mp-units/latest/getting_started/contributing)
    chapter.

    It is symlinked into the documentation as _docs/getting_started/contributing.md_, so links
    to other repository files have to be written as absolute `https://github.com/mpusz/mp-units`
    URLs. A repository-relative link would resolve against the documentation tree and break on
    the website.


## Where to Start

- See [good first issues](https://github.com/mpusz/mp-units/labels/good%20first%20issue)
  for beginner-friendly tasks. Before you start working on one, comment `/take` on it.
  This assigns the issue to you, unless someone else already has it. Work only on an
  issue assigned to you. We don't accept a pull request for an issue assigned to someone
  else or to nobody, so that two people don't do the same work.
- You can hold one good first issue at a time. These issues are meant for new
  contributors, so `/take` on a second one doesn't assign it while your first is still
  open. If you want to do more, the issues labeled help wanted have no such limit.
- [help wanted](https://github.com/mpusz/mp-units/labels/help%20wanted) and
  [high priority](https://github.com/mpusz/mp-units/labels/high%20priority)
  labels highlight other important work.


## Preconfigured Development Environment

The easiest way to start coding is to use our containerized development environment in
[GitHub Codespaces](https://docs.github.com/en/codespaces). You can either click the
button below

[![Open in GitHub Codespaces](https://github.com/codespaces/badge.svg)](https://codespaces.new/mpusz/mp-units)

or navigate to the main page of the repository and click "Code" button -> "Codespaces"
tab -> "Create codespace on master".

You can also use the pre-configured devcontainer and Docker image manually
within your IDE.

### Setting Up Your Codespace

1. **Fork the repository** on GitHub (if you haven't already)
2. **Create a CodeSpace** from your fork
    - Navigate to your forked repository
    - Click "Code" → "Codespaces" → "Create codespace on master"
    - Choose a 4-core machine or larger for better performance

3. **Wait for initialization** (~3–5 minutes)
    - Container will download and start automatically
    - Conan will be configured for your environment
    - All VS Code extensions will be installed

### Helpful commands

```bash
# Test with a single compiler configuration
conan build . -pr gcc15 -c user.mp-units.build:all=True -b missing

# Build and test with all supported compilers (run it with -h for the options)
.devcontainer/check_all.sh build

# ... or build them as Conan packages instead
.devcontainer/check_all.sh create

# Generate the API reference
python scripts/mrdocs/run.py

# Preview documentation locally
properdocs serve

# Run pre-commit checks
pre-commit run --all-files
```

For more, see the [official documentation](https://mpusz.github.io/mp-units) and
[`.devcontainer/README.md`](https://github.com/mpusz/mp-units/blob/master/.devcontainer/README.md).


## Before You Push

CI checks all of this too, but a round trip through it takes long, so check it yourself
first:

1. `pre-commit run --all-files` passes. It formats the code and, with GCC 15, compiles the
   [code samples in the documentation](https://mpusz.github.io/mp-units/latest/getting_started/contributing/documentation/#code-samples-in-the-documentation).
   Outside the dev container, install it with `pip install -U pre-commit`.
2. The change builds and its tests pass with at least the oldest and the newest compiler you
   have. `.devcontainer/check_all.sh build` builds with every supported compiler. A
   `conan build` with `user.mp-units.build:all=True` also checks that each public header
   compiles on its own. In other builds, the `all_verify_interface_header_sets` target does
   that.
3. A change to what an example prints updates its page under _docs/examples/_, as
   [Program output on the example pages](https://mpusz.github.io/mp-units/latest/getting_started/contributing/documentation/#program-output-on-the-example-pages)
   explains.
4. The commit message follows
   [Conventional Commits](https://mpusz.github.io/mp-units/latest/getting_started/contributing/conventions/#commit-messages),
   and its body says `Resolves #123` when the commit closes an issue.


## Conventions

Types, functions, and variables are `standard_case`, and template parameters and concepts
are `PascalCase`. Don't name a variable or parameter with one lowercase letter or a unit
symbol: the library has unit symbols such as `m`, `s`, and `ch`, MSVC warns when a name
shadows one, and a pre-commit hook rejects such names in new code. Prefer CTAD to `auto`
and copy initialization to braces. A comment says why the code is there. A
header under `bits/` exports nothing. The [Conventions] page explains these
and lists the rest.


## AI-Generated Contributions

We welcome AI assistants and coding agents (LLMs) to help you write prose, generate tests,
explore a design, or draft a change. They are useful tools. But **mp-units** is a bleeding-edge
C++20/23/26 library, and the bar we hold code to does not drop because a machine wrote it.
Whatever tool you use, **you are the author**: you are accountable for every line, and we
review it as your work.

1. **Understand and defend every line:** Never open a "blind" pull request. If you cannot
  explain why a change is correct and why it is designed the way it is, it is not ready,
  however confident the model sounded.
2. **Build and test it yourself first:** Run the change in the provided `.devcontainer` (or
  GitHub Codespaces) and make the tests pass locally, rather than leaving that to CI or to
  the reviewer. AI-written tests are especially suspect: a test must encode the *intended*
  behavior, not lock in whatever the code currently happens to do.
3. **Keep the diff minimal:** No unrequested reformatting, renaming, or file-wide rewrites.
  Large, monolithic diffs for a small change will be rejected.
4. **Watch for confident-but-wrong design:** In our experience, models now handle the
  newest C++ features and template metaprogramming much better than they used to. They are
  weakest at high-level design and at modeling a domain in code, which take experience and
  a detailed knowledge of the whole library, beyond the part you change. Check that your
  change fits the existing design, and that new quantities and their relations follow
  [Model Your Domain](https://mpusz.github.io/mp-units/latest/how_to_guides/advanced_usage/model_your_domain/).
5. **Be transparent:** If a coding agent or an LLM did a significant part of the work,
  say so in the pull request, so reviewers know where to look hardest.
6. **Claim the issue before your agent starts:** Comment `/take` on it yourself, as
  described above. An agent that picks open issues and opens a pull request for each one
  collides with other contributors, and we don't accept its pull requests.
7. **Answer the review yourself:** Review comments are addressed to you, not to your agent.
  Read them and reply in your own words. If an agent makes the requested changes, check
  them before you push. Never post an agent's log as a reply, because it tells the reviewer
  that nobody read the review.

Low-effort, untested, or high-volume agent-generated pull requests, submitted faster than
a human could have reviewed them, will be closed without a long back-and-forth. A contribution
is a request for our time; please make sure it is worth more of ours than it cost you.

If you drive your contribution with an AI coding agent, point it at
[`AGENTS.md`](https://github.com/mpusz/mp-units/blob/master/AGENTS.md), which gives the agent
the build, test, and design pointers it needs to follow these rules.


## The Rest of the Guide

| Page                           | Covers                                                                      |
|--------------------------------|-----------------------------------------------------------------------------|
| [Building and Testing Locally] | Conan, vcpkg, and plain CMake builds, packaging, and the developer options  |
| [Documentation]                | building the site and the API reference, structure, style, and code samples |
| [Conventions]                  | naming, code style, formatting, header placement, commit messages, and CI   |
| [For Maintainers]              | writing a good first issue                                                  |

[Building and Testing Locally]: https://mpusz.github.io/mp-units/latest/getting_started/contributing/building/
[Documentation]: https://mpusz.github.io/mp-units/latest/getting_started/contributing/documentation/
[Conventions]: https://mpusz.github.io/mp-units/latest/getting_started/contributing/conventions/
[For Maintainers]: https://mpusz.github.io/mp-units/latest/getting_started/contributing/maintainers/
