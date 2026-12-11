---
date: 2026-12-10
authors:
 - mpusz
categories:
 - Best Practices
 - Why Great C++ Libraries Fail
comments: true
---

# Releases and recognition are how a project grows up

A library you depend on ships a new version. You go looking for what changed and find a
git tag, `v2.0`, and a changelog that is a list of commit subjects. Did anything break?
What is worth upgrading for? Do you need to touch your own code? You can't tell, so you
either pin the old version forever or spend an afternoon reading diffs.

<!-- more -->

!!! info "Part of a series: Why Great C++ Libraries Fail"

    This post is part of a
    [series](../category/why-great-c-libraries-fail.md) based on my using std::cpp 2026
    talk on why technically excellent C++ libraries fail to get adopted. It covers the
    **Community** stage of the six-stage library journey: does it sustain itself? New here?
    Start with [the overview](nobody-uses-your-great-library.md).

Two things turn a project from one person's repository into something that outlives them:
releases that actually communicate, and recognition that makes people want to stay.
Neither of them is about code. Both are about the people on the other side of it.

## A release is a marketing event, not a git tag

The default C++ release is a tag and silence. It is a wasted opportunity, because a release
is the one moment your existing users are paying attention and new ones might arrive. So write
a real release post, and make it answer three questions:

- **Why.** What motivated this version? A performance problem, a batch of user requests, a
  standards alignment. Give it a reason to exist.
- **The highlights.** Lead with the handful of changes most users actually care about, even
  when the changelog underneath is long.
- **The breaking changes.** Tell users exactly how to migrate, with before and after code.

That last one is where C++ is unusually treacherous, because "breaking" is often invisible
until a user's build fails. A refined concept, an added template parameter, or a renamed
entity doesn't look dramatic in a diff, and any of them can stop downstream code from
compiling. So communicate breakage in two places. In the code, `[[deprecated]]` carries
the migration path straight into the compiler warning:

```cpp
[[deprecated("2.3.0: Use `mag<pi>` instead")]]
inline constexpr UnitMagnitude auto mag_pi = mag<detail::pi_c>;
```

The version in the message tells the user how long the name has been on notice, the
message itself tells them the fix, and they see both without opening any docs. Back that
with a simple, stated rule for *when* deprecated names actually disappear, tied to your
versioning. The cleanest one is to remove them only at the next major release, so no minor
upgrade can ever break a build and a user always has a whole major cycle to migrate. In
the release post, then mark every breaking change clearly and show the before and after
side by side. mp-units' release posts do this, so a user can scan one in two minutes and
know precisely which changes touch them. Then distribute it, on LinkedIn, on r/cpp,
wherever your users actually are.

## Recognition

Nobody contributing to your project is paid. In practice the people who show up are your
own users, someone who hit a rough edge and fixed it, or people who care about the domain
itself, about getting units and quantities right in C++. A few are also there for the
resume line or the chance to learn bleeding-edge C++ on a real codebase. Whatever brings
them, there are never many, so your job is to make contributing rewarding enough that the
ones who do arrive want to stay.

Start with a `CONTRIBUTORS.md` that lists everyone with a link to their profile. It is
fine for this to be generated, mp-units builds the list automatically from contribution
history, so nobody is forgotten and it never goes stale. Then put the specific, personal
credit where it carries the most weight: in the release post, name the people whose work
shipped in that version, where their whole professional network will see it. You credit
someone, they share it, their network discovers the project, and some of those people
become users and contributors in turn. It is free reach.

Some kinds of recognition take more of your time. Help a contributor write up their work.
Invite them to co-present. Write them a reference letter when they job-hunt. "I
contributed to mp-units, a C++ standardization candidate" is a line that wins interviews,
and the person who got that from you will talk about your project for years.

## Where mp-units actually is

The release side is a genuine strength. The
[release posts](https://mpusz.github.io/mp-units/latest/blog/category/releases/) are prose,
not changelogs: they explain the why, walk through breaking changes with migration guidance,
and mark each one clearly. Deprecations carry their replacement in the message. And getting
a release in front of people, on r/cpp and LinkedIn, is the part I never struggle with.

Two gaps remain. First, the releases have grown large. A large release is a long post to
read, but that is the smaller problem. It is harder to manage and harder to ship. Without
a fixed cadence there is never an obvious moment to release because something is always
still in progress. Many features are already stable and could ship, but the one still
being worked on holds all of them back. And the worst part is that by the time it is done,
another one is in progress, and the release slips again. This is where 2.6.0, the last
before the 3.0 rework, is today: still not out, and still gathering features. A large
release is also harder to adopt. Users who want the new features have to work on `master`
and live at head, which is not an option for everyone, so they stay on the last release,
and a release from a year ago is really outdated compared to what is on `master`. A fixed
release cadence could help, a bit like the three-year ISO train, only much faster, for
example every three months.

Second, the recognition ideas beyond the release post, contributor spotlights,
co-presenting invitations, reference letters, are offers I am ready to make, and they
probably fit more advanced contributors. Nobody has asked me for a reference letter yet.
Small contributions arrive regularly now. In the three months before this post, sixteen
people got a pull request merged, many of them through good first issues, and nine made
their first commit in the first ten days of December. What mp-units still lacks are stable
contributors who stay long enough to become maintainers and work on the design, not only
on well-scoped tasks. Growing such a contributor is hard, and keeping one isn't fully in a
maintainer's hands. People burn out, change jobs, or lose interest in the topic. mp-units
has had co-maintainers before, and the final post takes that problem up.

These tips come from my conference talk on why technically excellent C++ libraries fail to
get adopted, and how to fix it. You can
[watch the recording](https://www.youtube.com/watch?v=DWXlyOd_z88), which won best talk at
using std::cpp 2026, and read
[the slides](https://github.com/train-it-eu/conf-slides/tree/master/2026.03%20-%20using%20std_cpp).
I am giving an updated version of it at CppCon 2026, and the full, extended two-hour keynote
at Meeting C++ 2026.
