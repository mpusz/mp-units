---
date: 2026-12-24
authors:
 - mpusz
categories:
 - Best Practices
 - Why Great C++ Libraries Fail
comments: true
---

# Meet the world on purpose

A pull request lands overnight. It is well formatted, the description reads fluently, the
diff is large, and something is off. A function nobody asked to touch was rewritten, a
subtle precondition was quietly dropped, and the rationale in the description is confident
prose that doesn't survive a second read. It took a language model ninety seconds to
produce, and it will take you an hour to review. Now picture ten of them by morning. This
is the new maintainer reality, and pretending it isn't happening isn't a plan.

<!-- more -->

!!! info "Part of a series: Why Great C++ Libraries Fail"

    This post is part of a
    [series](../category/why-great-c-libraries-fail.md) based on my using std::cpp 2026
    talk on why technically excellent C++ libraries fail to get adopted. It closes the
    **Community** stage of the six-stage library journey: does it sustain itself? New here?
    Start with [the overview](nobody-uses-your-great-library.md).

Two forces define this last stage of the journey. One is defensive: the flood of AI-generated
contributions that can either raise your throughput or drown your design. The other is
offensive: nobody discovers, evaluates, or joins a project that stays silent. Both come down
to the same decision, choosing on purpose how your project meets the outside world instead
of letting the world set the terms.

## An AI policy is not an anti-AI policy

Language models are genuinely useful to a maintainer and to a contributor. They draft prose,
they generate the tedious half of a test suite, they are a decent rubber duck for a design
question. The most underused case is documentation for code that already has none: hand
the model your headers and design notes and a blank page becomes a draft you correct in ten
minutes instead of writing over two hours. Banning them is both futile and wasteful. But
left unmanaged they produce the pull request above: plausible, voluminous, and subtly
wrong, optimized to look like a good contribution rather than to be one. The whole
review cost lands on you, and at scale it can bury the maintainer who is the one thing
keeping the library coherent.

The pull request in the opening is made up, but it is based on a real one. In late 2025 a
contributor took on a large task, to rework the library's vector type and add a tensor next
to it. They were new to C++ and turned to a model when they got stuck. The pull request
rewrote the vector header in a different style and with different semantics. The type
gained a default constructor that zeroed the coordinates, some of the existing tests were
gone, and a later revision took the operators out of hidden friends. The review ran for
three months, through five rounds of requested changes and about fifty comments. In the
end I proposed to drop the tensor and finish the vector first. The tensor came out, and
then the work stopped. Half a year later I closed the pull request.

Looking back, I could have set it up better. I gave a newcomer a large, loosely described
task and expected them to design the solution. A learner can't do that yet, and a model
fakes it convincingly. I wrote the first version of our AI policy in the middle of that
review.

So instead of a ban, we need a written policy in `CONTRIBUTING.md`, where a contributor
reads it before opening a pull request. It doesn't need to be long. It needs to name the
failure modes and set the expectation that the human, not the model, is accountable for the
change. mp-units spells this out in a few rules
([contributing guidelines](https://github.com/mpusz/mp-units/blob/master/CONTRIBUTING.md)):

- **You are the author.** However much a model or an agent wrote, you must understand and
  be able to defend every line. A blind refactor nobody can explain isn't ready, however
  confident the tool sounded. A library's coherence is a human responsibility.
- **Build and test it yourself first.** Run the change in the provided container and make
  the tests pass locally, rather than leaving that to CI or to the reviewer. AI-written tests
  are especially suspect: a test must encode the *intended* behavior, not lock in whatever
  the code already happens to do.
- **Keep the diff minimal, and watch for confident-but-wrong design.** In my recent
  experience, models handle the newest C++ features and template metaprogramming much
  better than they used to. They are weakest at high-level design and at modeling a domain
  in code. Both take experience and a detailed knowledge of the whole library, beyond the
  piece being changed. That is why a large rewrite full of plausible-looking changes is the
  dangerous case. It makes design decisions nobody asked for.
- **Be transparent.** If an agent did significant work, say so, and expect that low-effort,
  untested, or high-volume generated pull requests get closed without much back-and-forth.
- **Claim the issue, and answer the review yourself.** Comment `/take` on an issue before
  your agent starts on it, so that two people don't do the same work.
  Review comments are addressed to you, so read them and reply in your own words. An
  agent's log posted as a reply tells the reviewer that nobody read the review.

These rules don't forbid AI tools. They ask the person who opens a pull request to check it
first, so that the reviewer doesn't have to do it for them. They also protect the
library's consistent design. A model can't provide it, and it is what makes the library
worth using.

A contributor reads the policy, but more and more of the typing is done by a tool that
may never open `CONTRIBUTING.md`. The same guidance has to live where the tool will see
it, in a brief at the root of the repository. mp-units added an `AGENTS.md` in September
2026. It started with the build and test commands, a sketch of
the architecture, the conventions that are easy to get wrong, and a few rules of conduct.
A short core now holds the judgment calls. Decide from physics and the documented design,
not from what happens to compile today. Prefer the smallest design that solves the stated
problem. Never report work as done while a known check fails. The rules for each area,
the library headers, the tests, the documentation, and the build, sit in files of their
own, and an agent is pointed to them before it touches that area.

One edge-case fix grew to about 900 lines before a minimal one replaced it, so the brief
now tells the agent to stop and ask whether a growing fix still pays. A quick syntax check
passed locally and then failed CI on a Clang warning, so the brief now says to build with
the project's flags. The brief doesn't replace the policy or the review, but it steers a
well-intentioned tool toward a good contribution instead of a confident guess.

## What a year changed

In three weeks of December, 23 pull requests from 15 outside contributors were merged,
most of them answers to good first issues, and many written with an agent's help. Most
were approved at the first review. Where a review asked for changes, it was mostly
about substance, such as whether a quantity matches its ISO 80000 definition.

Three things changed at once. The models are better than they were a year ago. `AGENTS.md`
now tells them much of what I used to write in review comments. And the tasks are
different. A good first issue in mp-units now says what to add, where it goes, and how to
test it. For a quantity, it also names the ISO 80000 item that defines it. The design is
done before anybody starts typing. For a small change, such an issue is easy to write, and
it is what made these contributions easy to land.

For a larger change, an issue fails either way. If we leave the issue open-ended, as the
vector and tensor one was, the model doesn't know what to do, and it comes up with a design
we don't like. If we specify the design in detail, we do most of the work for the contributor.
Worse, designing a larger feature on paper, without writing its code or its documentation
and without seeing how it works in practice, is very hard, and it is easy to get wrong.
The contributor then implements what we asked for. They think the work is done
and correct because it matches the issue, and our mistake ships with it.

It happens with small issues too, although review caught this one. One of our issues made
_sound pressure_ a kind of its own, and the pull request followed it. ISO 80000-8 defines
_sound pressure_ as the _instantaneous total pressure_ minus the _static pressure_, so
adding the _static pressure_ and the _sound pressure_ has to compile without a conversion,
and a kind of its own makes it need one.

I often find that a design doesn't make sense, or needs fixing, only when I write its
documentation. So I now prefer to write the documentation first: a blog post, an example,
or a how-to. It shows me how a user will use the feature, and only then do I design and
implement it. I call it documentation-driven design, DocDD for short (because DDD was
already taken by domain-driven design 😉). It came up several times in my
[Meeting C++ keynote](https://www.youtube.com/watch?v=BgAnBrGb5Lw) and again on the
closing panel. The
[documentation post](documentation-is-prose-not-a-doxygen-dump.md) of this series shows how
writing the docs changed the design of mp-units. A detailed design written into an issue
skips that step.

Most of the December pull requests had no problem in the code itself. The trouble was
around it. Two contributors wanted the same issue. A branch
carried copies of `master`'s commits, so GitHub reported a conflict. Several pull
requests edited the same header and had to be merged in order and rebased in turn. In one
thread, the replies to the review were the log of the contributor's agent, explaining that
its run wasn't allowed to push. The contested issue and the agent's log are where the two
new rules came from.

Work on any mp-units issue now starts with a claim. A contributor comments `/take` to get
the issue assigned, and holds one good first issue at a time. For good first issues, a
GitHub workflow enforces both. That keeps access fair. Nobody can reserve a batch of them
before doing any, and the rest stay open for the next newcomer. So far it has worked well
for us.

## Do not wait to be discovered

Even a perfect library, with clean CI, real documentation, and a five-minute path to
contribute, doesn't spread on its own. Discovery, back in the
[first stage](if-they-cant-find-you.md), gets you found by people already searching. Growth
means reaching the ones who are not looking yet. That is evangelism. For a library author
it isn't marketing, just doing the work in public, where your future users already are.

The channels are ordinary and they compound. Conference talks. Writing, including a blog like
this one. Answering questions on LinkedIn, on r/cpp, and in forums. And for a library with
ambitions like mp-units, taking the work into standardization, where the people deciding
the language are the people who will one day depend on it. Each of those is a door
back to the project.
A talk that helps someone becomes a reason to try the library. A post that solves a real
problem becomes a search result that keeps finding new users for years.

For a niche library there is a multiplier on top: education. Most C++ developers don't think
about dimensional analysis on an ordinary day, so the writing that lands isn't "here is the
API" but "here is why mixing up units is dangerous, and here is how the type system makes
that mistake impossible." Teach the domain first, and the library follows it in.

mp-units still has a lot of teaching to do here. Most of its potential users don't know yet
that it is the strongly typed numeric wrapper we have always wanted in C++. It isn't only
for physical units and the physical domain. It applies to anything you can count, add, or
subtract: every kind of counter, indices and the offsets between them, and any other
arithmetic on numbers that must not be mixed up. The User's Guide shows how to
[use it for strongly typed numeric types](../../users_guide/framework_basics/dimensionless_quantities.md#using-dimensionless-quantities-as-strongly-typed-numeric-types),
the [Strongly-Typed Counts](../../workshops/advanced/strongly_typed_counts.md) workshop
applies it to counts, and a how-to guide applies it to
[indices and offsets](../../how_to_guides/advanced_usage/typed_indices.md).

But evangelism has a limit, and it is the note this whole series has been building
toward. Evangelism brings users. It doesn't, on its own, bring maintainers.

## Sustain the maintainer, not just the project

All of it, the policy, the outreach, the releases, the reviews, lands on one person, and the
failure at the end of the journey is rarely a bad release. It is a burned-out maintainer who
quietly stops. So the last part of keeping a project alive is protecting the person keeping
it alive, and two habits do most of the work. Automate the boring. Let CI run the tests,
let the formatter end style arguments before they start, and let a script or a model draft
the changelog, so your scarce hours go to the work only you can do. In mp-units, a GitHub
workflow assigns the good first issues claimed with `/take`, so I rarely have to sort out
who works on what. And empower others: give triage rights to the contributors who keep
showing up, and write down how you make decisions so someone else can make them too.

## Where mp-units actually is, and the honest gap

The AI policy is real, and it keeps changing. `CONTRIBUTING.md` has had an AI-Generated
Contributions section since January 2026, and I added two rules to it in December.
`AGENTS.md` now gains new ones almost every week. But a policy on paper is only as strong
as the reviewer time behind it, and that is the same solo-bandwidth limit the Contribution
post already owned up to.

Evangelism is a genuine strength. This series exists because of a talk. There is a keynote,
steady standardization work, a regular blog, and a presence on LinkedIn and r/cpp. mp-units
isn't a quiet project, and its reach is real.

And yet the gap that closes the series is the one that has shadowed every stage. The
day-to-day load has concentrated back onto one person. It was not always this way, and it
isn't for lack of good people. mp-units has had real co-maintainers, Johel Ernesto
Guerrero Peña and [Chip Hogg](https://github.com/chiphogg), who shaped the library as much
as I did, not only in code but in reviewing designs, answering issues, and helping users.
Chip still weighs in on the domain side, bringing hard-won metrology experience from the
[Au library](https://aurora-opensource.github.io/au) he leads. However, over the years the
load drifted back to a single pair of hands. Evangelism has done its job on the demand
side, and it now brings small contributions, but not yet maintainers. Good first issues
bring people in, but solving a precisely specified issue is practice in following a
specification. A maintainer is someone who can take a task like the vector and tensor one
and own its design. No issue template covers the step between the two, and I haven't found
how to help people take it. Even when a maintainer shows up, keeping them is a second
problem underneath the first. Turning visibility into a community that can outlive its
founder, and survive people stepping back, is the real unfinished work. It is the hardest
item in the entire talk precisely because you can't automate it or gate it in CI, and it
is the part I have least figured out.

That closes the series. It started with
[Your library is great and nobody uses it](nobody-uses-your-great-library.md), which laid
out the six stages a user goes through. The posts after it took those stages in order, so
if you missed one, here is where to find it:

- **Discovery:**
  [If they can't find you, the code doesn't matter](if-they-cant-find-you.md) covers a
  name people can search for, a README that passes the five-second test, a pitch, and the
  `LICENSE` and `SECURITY.md` that enterprise users look for.
- **Evaluation:** [A green master is a promise to your users](green-master-is-a-promise.md)
  covers CI that stays green across the build matrix, being the strictest user of your own
  library, and proving performance claims.
- **Understanding:**
  [Documentation is prose, not a Doxygen dump](documentation-is-prose-not-a-doxygen-dump.md)
  covers the four kinds of documentation and examples a reader can run.
- **Integration:** [Let them try it before they install anything](try-it-before-you-install.md)
  shows how Compiler Explorer lets people try the library and see the generated assembly,
  and [Don't be asocial: respect the user's build system](dont-be-asocial.md) covers modern
  CMake targets, package managers, several ways to consume the library, and few
  dependencies.
- **Contribution:**
  [Make it a five-minute yes to contribute](five-minute-yes-to-contribute.md) covers how
  you answer users and write their first issues, and a development environment that works
  out of the box.
- **Community:**
  [Releases and recognition are how a project grows up](releases-and-recognition.md) covers
  releases that explain themselves, including how to migrate across breaking changes, and
  credit for the people who contribute. This post adds an AI policy and what a year of
  coding agents changed, reaching new users, and protecting the maintainer.

However good a library's code is, it is only the start. Much of what decides whether a
library gets used is the work around the code, and it needs as much care as the code
itself.

You can help with that work in mp-units. Use it in a real project and tell us how it went
in a
[usage experience report](https://github.com/mpusz/mp-units/issues/new?template=usage_experience.yml).
Take a good first issue, and when you are ready, a harder one that needs a design. And if
your company depends on mp-units, consider
[GitHub Sponsors](https://github.com/sponsors/mpusz) or
[get in touch](https://train-it.eu/contact) to discuss a sponsorship. I teach C++ for a
living and don't use the library in my daily job, so every hour I spend on mp-units is an
hour taken from paid work.

Most of the tips in this series come from my conference talk on why technically excellent
C++ libraries fail to get adopted, and how to fix it. You can
[watch the recording](https://www.youtube.com/watch?v=DWXlyOd_z88), which won best talk at
using std::cpp 2026, and read
[the slides](https://github.com/train-it-eu/conf-slides/tree/master/2026.03%20-%20using%20std_cpp).
I gave an updated version of it at CppCon 2026, and the full, extended two-hour keynote at
Meeting C++ 2026. You can
[watch that recording](https://www.youtube.com/watch?v=BgAnBrGb5Lw) too, and read its
[slides](https://github.com/train-it-eu/conf-slides/tree/master/2026.11%20-%20Meeting%20C%2B%2B).
