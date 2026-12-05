# Holdout on the alternate 640-word construction

After the three-start comparison, we ran the same enumerator and search executable on the independently generated `structure/alternate_640.hex`. This is a different incumbent from Allen's 640-word file. Both use the same fixed budget, pseudorandom generator and trial IDs. The new input's order was preserved and no search parameters changed.

All 16 private, 16 peer-sharing, and 16 central runs ended at 640. The alternate code has affine rank 20. Of its 285,139 weight-15 words, 2,044 candidates have one to three blockers, compared with 831 for Allen's rank-22 seed. The holdout therefore supplies another locally different construction on the same mathematical problem. It produced the same null benchmark outcome. A separate exhaustive check covering all one-, two- and three-word deletions inside the alternate seed's affine span also found no improving exchange.

`trials.jsonl` contains all 48 outcomes; `summary.json` gives the input checksum, independent validation totals, and sizes, and `enumeration.json` contains enumeration costs and the blocker distribution. `exact.json` records the exhaustive small-exchange audit. Run `bash target/alternate/replay.sh` from the package root to rebuild and byte-compare all four receipts. This replay uses Bash, Python 3.10+ and a C++20 compiler.
