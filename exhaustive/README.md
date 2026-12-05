# How many of Allen’s 640 words must change?

For the explicit Allen seed in data/seed640.hex, a single exchange that finishes with more than 640 words must drop at least eight of the original 640. Equivalently, a 641-word book that retains 633 or more of those particular words is impossible. This is a computational certificate about one starting construction. A search can make neutral or temporarily shrinking moves while it travels to a different construction. The minimum number of words needed for a successful exchange may exceed eight.

## Complete coverage

There are exactly C(32,15) = 565,722,720 possible words. A candidate's blockers are all original words at distance less than 12. Both words have weight 15, so the distances are even and a conflict is equivalent to intersection size at least ten. A new word can appear in a result only if every one of its blockers is removed.

scan.cpp groups halves by weight and computes Hamming-ball membership for 64 candidate low halves at a time. With the high half fixed, a seed word at high-half distance h blocks low halves within distance 10−h. A bit-sliced counter tracks all candidates with fewer than eight conflicts. The full seed words appear in the raw near640.tsv.gz and each counts itself as a blocker; both trade solvers exclude them from potential additions. audit/independent_scan.cpp enumerates combinations directly, counts intersections, and omits old words. The complete external word and blocker inventories agree, entry by entry, across implementations.

| Number of blockers | New words in the entire universe |
|---:|---:|
| 0 | 0 |
| 1 | 4 |
| 2 | 151 |
| 3 | 804 |
| 4 | 3,644 |
| 5 | 10,569 |
| 6 | 22,351 |
| 7 | 40,882 |

## Why the seven-removal check suffices

Consider any proposed improvement, and let each proposed new word point at its blockers. Every introduced word must be compatible with every other introduced word. Discard any unnecessary removals. A positive net gain now means that the bipartite graph has more new words than distinct blockers. In at least one connected component this remains true. Its new words alone give a positive exchange.

connected_trades.py constructs all connected unions of at most seven blockers by joining intersecting blocker sets. It also tests the empty union and every individual blocker set. For each union R it retrieves all words whose blocker sets lie in R. It then searches for |R|+1 mutually compatible words. The search visited 3,440,689 connected unions with exactly seven blockers. Of those, 549 had enough individual candidates before compatibility checks. None had a compatible set large enough. The smaller values of |R| also gave zero; see seven_removals.json. The separate solver in audit/minimal_trades.cpp searches compatible collections of additions from the opposite direction. Its result agrees through seven removals.

## Replay

From the root of the package run `python3 workbench.py landscape`. Use `--workers 3` with an OpenMP-capable compiler to parallelize both full-space scans. This option regenerates the first scan, compares its complete raw file, independently enumerates the universe, and rechecks exchanges. The complete blocker list is also bundled so that the exchange proofs can be explored without repeating a scan. See audit/README.md for the alternate proof and its positive-control tests.
