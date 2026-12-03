# CODATA source data

`scripts/codata_constants.py` generates the CODATA headers of the library from these
files.

## `allascii_YYYY.txt`

The values and standard uncertainties of the 2014, 2018 and 2022 adjustments, as NIST
publishes them in its fixed-width "allascii" tables, unchanged.

## `codata_YYYY_constants.csv` and `codata_YYYY_correlations.csv`

The correlation coefficients between the constants of the 2018 and 2022 adjustments. NIST
offers no download of them. Its form at
`https://physics.nist.gov/cgi-bin/cuu/CCValue?<symbol>|ShowSecond=Browse&First=<symbol>`
prints the coefficient of one pair at a time, rounded to five decimal places.

The R package [constants](https://github.com/r-quantities/constants) (Iñaki Ucar, MIT
license) collected every pair through that form into `data/codata.cor.rda`. These files
are converted from that package: tag `v1.0.1` for CODATA 2018 and tag `v2022.0` for
CODATA 2022.

- `codata_YYYY_constants.csv` lists every constant of the package's `data/codata.rda`:
  the symbol the NIST form uses, the name, the value, the standard uncertainty and the
  unit. The names spell out "magnetic", "moment" and "gyromagnetic", which the allascii
  tables abbreviate. The generator matches the two by name and checks that the values
  and the uncertainties agree.
- `codata_YYYY_correlations.csv` lists every pair with a nonzero coefficient, each pair
  once. A pair that isn't listed has the coefficient 0, and so does every pair with a
  constant that is exact.

The library has no correlation data for the 2014 adjustment. The package has no matrix
for it, and the NIST form serves only the current adjustment.

`scripts/codata_correlations.py import YYYY` downloads the package files of an adjustment
and writes both CSV files again. `scripts/codata_correlations.py check` compares random
pairs of CODATA 2022 with the NIST form. Neither runs as part of the build.
