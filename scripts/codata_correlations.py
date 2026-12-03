#!/usr/bin/env python3
# The MIT License (MIT)
#
# Copyright (c) 2018 Mateusz Pusz
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

"""Import and check the CODATA correlation coefficients under `scripts/codata/`.

`scripts/codata/README.md` says where the data comes from. Neither command runs as part
of the build: `scripts/codata_constants.py` reads only the CSV files.

Usage:
    python3 scripts/codata_correlations.py import 2022   # rewrite the CSV of an adjustment
    python3 scripts/codata_correlations.py check         # compare 20 random pairs with NIST
    python3 scripts/codata_correlations.py check --pairs 50 --seed 7

`import` needs the `rdata` package (`pip install rdata`). `check` uses only the standard
library, and it checks CODATA 2022 only, because the NIST form serves the current
adjustment.
"""

from __future__ import annotations

import argparse
import csv
import html
import io
import random
import re
import sys
import time
import urllib.request
from pathlib import Path

DATA_DIR = Path(__file__).resolve().parent / "codata"

# the tags of https://github.com/r-quantities/constants that hold each adjustment
R_PACKAGE_TAGS = {"2018": "v1.0.1", "2022": "v2022.0"}
R_PACKAGE_URL = (
    "https://raw.githubusercontent.com/r-quantities/constants/{tag}/data/{name}"
)

NIST_FORM_URL = "https://physics.nist.gov/cgi-bin/cuu/CCValue?{first}|ShowSecond=Browse&First={second}"
CURRENT_ADJUSTMENT = "2022"


def fetch(url: str) -> bytes:
    request = urllib.request.Request(
        url, headers={"User-Agent": "mp-units-codata-check"}
    )
    with urllib.request.urlopen(request, timeout=60) as response:
        return response.read()


def import_adjustment(adjustment: str) -> None:
    import rdata  # only this command needs it

    tag = R_PACKAGE_TAGS[adjustment]
    frames = {}
    for name in ("codata.rda", "codata.cor.rda"):
        raw = fetch(R_PACKAGE_URL.format(tag=tag, name=name))
        parsed = rdata.parser.parse_file(io.BytesIO(raw))
        frames[name] = rdata.conversion.convert(parsed)
    constants = frames["codata.rda"]["codata"]
    matrix = frames["codata.cor.rda"]["codata.cor"]
    symbols = [str(symbol) for symbol in matrix.coords[matrix.dims[0]].values]
    if symbols != [str(symbol) for symbol in constants["symbol"]]:
        sys.exit("the constants and the correlation matrix list different symbols")

    with open(DATA_DIR / f"codata_{adjustment}_constants.csv", "w", newline="") as file:
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow(["symbol", "quantity", "value", "uncertainty", "unit"])
        for row in zip(
            constants["symbol"],
            constants["quantity"],
            constants["value"],
            constants["uncertainty"],
            constants["unit"],
        ):
            symbol, quantity, value, uncertainty, unit = row
            writer.writerow(
                [
                    symbol,
                    quantity,
                    f"{float(value):.15g}",
                    f"{float(uncertainty):.15g}",
                    unit,
                ]
            )

    values = matrix.values
    pairs = 0
    with open(
        DATA_DIR / f"codata_{adjustment}_correlations.csv", "w", newline=""
    ) as file:
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow(["symbol_1", "symbol_2", "correlation"])
        for i, first in enumerate(symbols):
            for j in range(i + 1, len(symbols)):
                coefficient = float(values[i][j])
                if abs(round(coefficient, 5) - coefficient) > 1e-12:
                    sys.exit(
                        f"{first}, {symbols[j]}: {coefficient} has more than five decimals"
                    )
                if coefficient != 0:
                    text = f"{coefficient:.5f}".rstrip("0").rstrip(".")
                    writer.writerow([first, symbols[j], text])
                    pairs += 1
    print(f"CODATA {adjustment}: {len(symbols)} constants, {pairs} correlated pairs")


def nist_coefficient(first: str, second: str) -> tuple[float, str]:
    """The coefficient the NIST form prints for a pair, and the adjustment it names."""
    page = html.unescape(
        fetch(NIST_FORM_URL.format(first=first, second=second)).decode("latin-1")
    )
    text = re.sub(r"\s+", " ", re.sub(r"<[^>]*>", " ", page))
    coefficient = re.search(r"\br = (-?\d+(?:\.\d+)?)", text)
    source = re.search(r"Source: (\d{4}) CODATA", text)
    if coefficient is None or source is None:
        raise ValueError(f"no coefficient in the NIST page for {first}, {second}")
    return float(coefficient.group(1)), source.group(1)


def check(pairs: int, seed: int) -> int:
    with open(
        DATA_DIR / f"codata_{CURRENT_ADJUSTMENT}_constants.csv", newline=""
    ) as file:
        measured = [
            c["symbol"] for c in csv.DictReader(file) if float(c["uncertainty"]) > 0
        ]
    stored: dict[tuple[str, str], float] = {}
    with open(
        DATA_DIR / f"codata_{CURRENT_ADJUSTMENT}_correlations.csv", newline=""
    ) as file:
        for row in csv.DictReader(file):
            stored[(row["symbol_1"], row["symbol_2"])] = float(row["correlation"])
            stored[(row["symbol_2"], row["symbol_1"])] = float(row["correlation"])

    rng = random.Random(seed)
    # half of the sample from the correlated pairs, which would otherwise be a minority
    correlated = sorted({tuple(sorted(pair)) for pair in stored})
    sample = rng.sample(correlated, pairs // 2)
    while len(sample) < pairs:
        pair = tuple(sorted(rng.sample(measured, 2)))
        if pair not in sample:
            sample.append(pair)

    mismatches = 0
    for first, second in sample:
        expected = stored.get((first, second), 0.0)
        published, adjustment = nist_coefficient(first, second)
        ok = adjustment == CURRENT_ADJUSTMENT and published == expected
        mismatches += not ok
        print(
            f"{'ok ' if ok else 'BAD'} {first:>12} {second:>12}  NIST {published:+.5f}"
            f" ({adjustment})  CSV {expected:+.5f}"
        )
        time.sleep(1)  # one request a second is enough for a spot check
    print(f"{len(sample) - mismatches} of {len(sample)} pairs agree")
    return 1 if mismatches else 0


def main() -> int:
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    commands = parser.add_subparsers(dest="command", required=True)
    importing = commands.add_parser(
        "import", help="rewrite the CSV files of an adjustment"
    )
    importing.add_argument("adjustment", choices=sorted(R_PACKAGE_TAGS))
    checking = commands.add_parser(
        "check", help="compare random pairs with the NIST form"
    )
    checking.add_argument("--pairs", type=int, default=20)
    checking.add_argument("--seed", type=int, default=None)
    args = parser.parse_args()

    if args.command == "import":
        import_adjustment(args.adjustment)
        return 0
    return check(
        args.pairs, args.seed if args.seed is not None else random.randrange(1 << 30)
    )


if __name__ == "__main__":
    sys.exit(main())
