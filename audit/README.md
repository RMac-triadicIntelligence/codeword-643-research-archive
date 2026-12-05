# Independent audit of Allen's 640-word seed

The C++ enumerator traverses all 565,722,720 weight-15 words in increasing-combination order under 256 fixed high-byte prefixes. The weight-15 identity gives distance at least 12 exactly when the bit intersection is at most nine. The program tests each candidate directly against the seed. It stops processing a candidate after the eighth conflict when the threshold is seven. Every surviving candidate is checked again scalar-by-scalar. The optional SIMD and OpenMP paths change speed only.

The generated file excludes the 640 seed words. It agrees on every external word and the identities of all its blockers with the independent half-word counting implementation in `exhaustive/scan.cpp`. The resulting digest and combinatorial audit are in `trades.json`.

For the trade audit, an external word is individually eligible after removing a set of old words exactly when every blocker belongs to that set. The Python program assigns each external word with at most three blockers to every removal set of size one, two or three that frees it. Within each removal set, it checks whether at least one group of one more candidate than removed words has all pairwise distances at least twelve. This covers all exchanges with up to three removals, including ones in which the removed set contains words that never block an addition. A size-neutral or initially losing sequence of moves can reach a different book.

From the project root, after generating `/tmp/near640.tsv` with `exhaustive/scan.cpp`, run:

```sh
c++ -O3 -std=c++17 -march=native -fopenmp audit/independent_scan.cpp -o /tmp/independent_scan
OMP_NUM_THREADS=3 /tmp/independent_scan data/seed640.hex 7 /tmp/independent_near.tsv
python3 audit/check_trades.py data/seed640.hex /tmp/independent_near.tsv --other-near /tmp/near640.tsv
```

On a compiler without OpenMP, omit `-fopenmp`. Without AVX-512 vector popcount, the standard scalar intersection loop runs. The Python script also runs independently if the optional `--other-near` argument is omitted.

## Independent search for exchanges through seven removals

`minimal_trades.cpp` reasons from the proposed additions and uses no connected-union generation from the primary implementation. If an improving exchange exists, select one minimizing the number of original words removed and then the additions required. Only blockers of these additions need removal. Every removed word must block two or more chosen additions: if it blocked just one, restoring it and discarding that one addition would preserve the positive net gain using fewer removals. The chosen additions must also form a connected component under shared blockers, since gains add across disjoint blocker components. A separate zero-blocker addition already gives an immediate win.

The first phase repeatedly drops any candidate when at least one of its blockers lacks another currently retained compatible candidate that could fit under the removal budget together with the first. Every candidate of a minimal gain survives every round by the two-witness property above. The second phase selects compatible additions, starting at the least-indexed member of a possible witness. When a blocker has only one selected witness, search branches on every remaining compatible candidate that could supply the second witness. Otherwise, it branches on every compatible candidate touching any currently used blocker. Connectivity guarantees a next step of the witness whenever the current set has no gain. Every branch enforces the total blocker budget. The search accepts upon finding more selected additions than distinct blockers. The two-witness property is only a pruning condition; it is never used alone to accept a gain.

At limit seven, 9,037 candidates survived pruning and all 65,871 recursive states completed without a gain. The included synthetic tests also compare the independent solver with direct brute force on 48 small blocker tables at each limit from one through seven. The tests check the abstract exchange decision logic, separate from the geometric completeness of the scanner.

```sh
c++ -O3 -std=c++17 -march=native audit/minimal_trades.cpp -o /tmp/minimal_trades
/tmp/minimal_trades /tmp/independent_near.tsv 7
python3 audit/test_minimal_trades.py /tmp/minimal_trades
```

The blocker limit requested from the solver must not exceed the scan limit used to create its input.

## Extended check

The direct scanner also ran at a blocker limit of nine. At eight removals the independent exchange solver exhausted 333,363 states without a gain. `extended_scan.log` and `extended_trades.log` record the completed levels. To reproduce the extension, generate its complete input first, then check the levels listed in the receipt.

```sh
OMP_NUM_THREADS=3 /tmp/independent_scan data/seed640.hex 9 /tmp/independent_9.tsv
/tmp/minimal_trades /tmp/independent_9.tsv 8 8
```

The candidate enumeration completed through nine blockers. The bounded run of the nine-removal decision search ended before a verdict. The highest completed single-implementation decision is eight. The separate independent implementations both completed through seven. Re-running the final solver source at seven and eight reproduced their decision receipts byte for byte.
