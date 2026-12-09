---
date: 2026-12-09
authors:
  - mpusz
categories:
  - Community
comments: true
---

# Issue #1000

On 9 December 2026, the **mp-units** repository reached number 1000 among its issues,
pull requests, and discussions. I used
[#1000](https://github.com/mpusz/mp-units/issues/1000) to thank everyone who helped the
project get here.

<!-- more -->

## How it started

The first commit, "Initial version", is from 22 August 2018. Ten weeks later, Vicente J.
Botet Escribá opened [issue #1](https://github.com/mpusz/mp-units/issues/1) and asked:
"Have you considered to add a dimension-point in the design?" Johel Ernesto Guerrero Peña,
one of the main contributors to the project, answered it in 2020 with `quantity_point`
([#118](https://github.com/mpusz/mp-units/pull/118)). Quantity points are now one of the
main abstractions of the library and part of what we propose for the C++ standard.

The first release, 0.1.0, followed in May 2019. Version 2.0.0 came in September 2023, and
it was such a big change that we skipped 1.0 entirely. The latest release is 2.5.0 from
December 2025, and 2.6 is next.

## On the way to the C++ standard

In October 2019, I wrote [P1935R0](https://wg21.link/p1935r0) "A C++ Approach to Physical
Units", the first paper about this library for the ISO C++ Committee. In 2023, the work
continued with [P2980](https://wg21.link/p2980) (motivation, scope, and plan) and
[P3045](https://wg21.link/p3045) "Quantities and units library", which still needs its
design review in LEWG and its wording review in LWG.

Three co-authors of P3045 wrote units libraries of their own: Dominik Berner wrote
[SI](https://github.com/bernedom/SI), Chip Hogg wrote
[Au](https://github.com/aurora-opensource/au), and Nicolas Holthaus wrote
[units](https://github.com/nholthaus/units). They joined this effort to get one units
library into the C++ standard.

P3045 isn't the last paper. This year, SG6 discussed papers on absolute quantities
([P4185](https://wg21.link/p4185)), non-negative quantity specifications
([P4411](https://wg21.link/p4411)), and conversions between integer representation types
([P4408](https://wg21.link/p4408)). Two more are in the mailing: the minimal set of SI
definitions ([P4213](https://wg21.link/p4213)) and range-validated quantity points
([P4412](https://wg21.link/p4412)). Eight more are drafted. The
[Búzios 2026 report](búzios-2026-report.md) lists them all.

## The numbers

As of today, the repository has:

- 17 releases,
- 479 issues, 429 pull requests, and 81 discussions,
- more than 50 people with commits,
- more than 1,500 stars on GitHub.

[![mp-units contributors](https://contrib.rocks/image?repo=mpusz/mp-units)](https://github.com/mpusz/mp-units/graphs/contributors)

## Thank you

The image above shows the contributors whose commits GitHub links to an account. A few,
Johel among them, are missing from it. Many more people reported bugs, asked questions
that exposed design flaws, reviewed pull requests, or used the library in their projects
and told us about their problems. Much of the design came from that feedback. The ISO C++
Committee members who discussed our papers in SG6, LEWG, and other groups shaped it too.

Thank you all.

## How you can help

Finishing version 3 and the papers will take a lot more work. If you want to help:

- pick one of the
  [good first issues](https://github.com/mpusz/mp-units/issues?q=is%3Aissue+is%3Aopen+label%3A%22good+first+issue%22),
- share your
  [usage experience](https://github.com/mpusz/mp-units/issues?q=is%3Aissue%20state%3Aopen%20label%3A%22usage%20experience%22)
  with the library,
- support the work through [GitHub Sponsors](https://github.com/sponsors/mpusz) or, if
  your company depends on **mp-units**, [get in touch](https://train-it.eu/contact) to
  discuss a sponsorship.
