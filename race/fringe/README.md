# Joint core/fringe neighborhood repairs

The incumbent code supplies an affine core. For each epoch the search keeps most of that core fixed and reopens a subset of its words. Proposals that conflict with few current fringe words give priority to core words they would release. All eligible outside words plus the unfrozen core words make a compatibility graph. Inside that graph the search retains part of the incumbent, sometimes choosing removals by taking the union of blockers of candidate witnesses. A bit-parallel branch-and-bound clique routine tries to replace the released words. Greedy coloring gives a valid bound and each repair is capped at 200 recursive nodes, or 2,400 on every thirteenth step. Early stopping and neighborhood sampling make this a heuristic search. Every reported improvement is checked on the whole completed codebook before it is written.

The global-catalog arm adds all 84,972 words within three blockers of the full alternate 572-word core, including the 572 original core words counted as their own blockers. The archived catalog is in ascending numeric order. Its original construction scanned all 565,722,720 weight-15 words using frontier/full_scan.cpp from the first workbench. Against the fixed 572-word core, the counts for zero, one, two and three blockers respectively are 370, 14,007, 22,590 and 48,005. Some extra candidates are straightforward lifts of one core word into the distinguished coordinate. Additional words are available in the original structural orthogonal complement as well. The largest local graph depends on the current parent, core releases and RNG.

The first three runs use initial_search.cpp. The subsequently developed search.cpp occasionally forces one or two eligible nonmember words into the current book. They survive their own repair epoch. The resulting codebook can temporarily drop up to six below the best. It then regrows across epochs, and restarts from a diverse elite collection at regular intervals. Seeds, iterations and starting books are explicit below. The construction, initial word reader, and all-pairs checker come from structure/dual_search.cpp in the original workbench.

From the project root, with race/, structure/ and frontier/ in their original locations:

```sh
c++ -O3 -march=native -std=c++17 race/fringe/initial_search.cpp -o /tmp/fringe_initial
c++ -O3 -march=native -std=c++17 race/fringe/search.cpp -o /tmp/fringe_kicks
F=race/fringe
S=structure/alternate_642.hex
D=race/records/core_sym_642.hex
C=race/fringe/core_global_le3.hex
/tmp/fringe_initial "$S" structure/wide_642.hex replay/first 160 450 72631
/tmp/fringe_initial "$D" "$S" replay/dot 400 600 72982
/tmp/fringe_initial "$S" "$D" replay/global 600 650 39112 "$S" "$C"
/tmp/fringe_kicks "$S" "$D" replay/kick 850 470 57133 "$S" "$C"
/tmp/fringe_kicks race/records/core114_642.hex race/records/core114_642.hex replay/kick114 600 350 83372
```

Optional replay of the core catalog, using the historical full-range enumerator:

```sh
c++ -std=c++20 -O3 -march=native -fopenmp frontier/full_scan.cpp -o /tmp/fringe_full_scan
OMP_NUM_THREADS=3 /tmp/fringe_full_scan structure/alternate_572.hex 3 /tmp/fringe_core.hex
cmp /tmp/fringe_core.hex race/fringe/core_global_le3.hex
```

Each run writes a terminal word list. A higher first achievement is saved as best_SIZE.hex in its run directory. A progress line every twenty epochs records best size, elite count, and cumulative clique-search nodes. The isomorphism used for the mapped Dot input belongs to the companion bridge arm. A terminal list equal to a starting book is reported as a tie.

## Weight 13 result

Starting from the 440-word screenshot book reconstructed in the orbit-search arm, the same forced-pivot solver reached 441 at epoch 298 (zero-based) after 6,696,514 clique nodes. A clean 299-epoch replay reproduced the exact hexadecimal list. The saved book keeps 431 words from the 440 and exchanges nine for ten. The two sets of changed words are recorded in `w13_trade.json`. Six of the nine removed words belonged to the 400-word affine slice. The final construction contains 389 words from that slice. The explicit all-pairs verification in `w13_verification.json` reports 441 distinct 32-bit weight-13 words, minimum distance 12, and all 97,020 pairs. The longer original run, a follow-up from 441, and a larger candidate pool all finished at 441.

Replay the first achievement from the project root:

```sh
python3 race/fringe/build13.py /tmp/fringe13
W=race/orbits/dot_w13.hex
B=race/records/fringe_w13_441.hex
/tmp/fringe13 "$W" "$W" replay/w13 299 480 331984
cmp replay/w13/best_441.hex "$B"
python3 verify/codebook.py "$B" --weight 13 --expected 441
```

The full original run used 1,100 epochs. The follow-up used seed 533719, 1,200 epochs and 480 repairs per epoch. A full scan across all 347,373,600 weight-13 words yielded 50,010 words having at most three conflicts with the 400-word affine core. These add a larger candidate pool around the construction.

```sh
/tmp/fringe13 "$W" "$W" replay/w13_original 1100 480 331984
/tmp/fringe13 "$B" "$W" replay/w13_follow 1200 480 533719
OMP_NUM_THREADS=2 python3 race/fringe/catalog13.py "$W" replay/w13_core.hex replay/w13_catalog.hex
/tmp/fringe13 "$B" "$W" replay/w13_global 900 440 58188 "$W" replay/w13_catalog.hex
```

## Additional weight-15 searches

The multi-parent version shares promising books between up to 100 accumulated incumbents. For each pair it holds a randomized subset of the shared core and fringe fixed, then opens the full candidate catalog. The Gold cubic search used the separate 642-word starting construction from the geometry arm.

```sh
c++ -O3 -march=native -std=c++17 race/fringe/mix.cpp -o /tmp/fringe_mix
/tmp/fringe_mix "$S" "$C" replay/mix 1000 800 7255 "$S" structure/wide_642.hex "$D"
/tmp/fringe_kicks race/records/gold_d3_642.hex race/records/gold_d3_642.hex replay/gold 880 490 53917
```

`lower_cosets.py` enumerated every distinct residue-preserving translate with zero distinguished coordinate from the archived rank-ten span. There were 527 cosets with a 572-word slice and one with a 527-word slice. The latter had no directly addable weight-15 word when checked over all 565,722,720 words. This test uses the fixed 527-word core.

```sh
python3 race/fringe/lower_cosets.py "$S" replay/lower_core
OMP_NUM_THREADS=2 /tmp/fringe_full_scan replay/lower_core/core_527_001.hex 0 replay/compatible527.hex
c++ -O3 -march=native -std=c++17 structure/dual_search.cpp -o /tmp/fringe_dual
/tmp/fringe_dual replay/lower_core/core_527_001.hex replay/trial527.hex 2 300 18651
```

The cross-weight experiment XOR-translates the opposite-weight book and selects the words with the target weight. Its two parents define a bipartite conflict graph, whose exact largest compatible union follows from a maximum matching. Per direction, all 496 two-coordinate flips and all 1,024 affine-core-aligning translations were tested. The best union preserved the incumbent size in both directions.

```sh
c++ -O3 -march=native -std=c++17 race/fringe/cross_weight.cpp -o /tmp/fringe_cross_weight
/tmp/fringe_cross_weight race/orbits/dot_w15.hex "$B" replay/layer15
/tmp/fringe_cross_weight "$B" race/orbits/dot_w15.hex replay/layer13
```

## Exhaustive exchange limits for specific books

`exact_trades.cpp` pairs a full fixed-weight catalog scan with connected blocker enumeration. For a proposed new word its blockers are all old words at distance below 12. A trade removing up to K words can only use new words having at most K blockers. Form the bipartite graph between the proposed additions and the deleted words, joining exactly conflicting pairs. If a trade adds more words than it removes, one connected component also has positive gain. Restoring the other old words leaves a valid improvement. Thus it suffices to generate connected unions of blocker sets. Starting from every individual set, the search repeatedly adjoins any intersecting set whose union stays within K. For every union it checks exhaustively whether the released candidates have a compatible subset larger than the union. This gives a local result about the specified starting book over the entire constant-weight space.

For example, replay the weight-13 test and the tests on two weight-15 starts:

```sh
c++ -std=c++20 -O3 -march=native race/fringe/exact_trades.cpp -o /tmp/fringe_exact
OMP_NUM_THREADS=2 python3 race/fringe/catalog13.py "$B" replay/441_copy.hex replay/441_le5.hex --whole-seed --max-blockers 5
/tmp/fringe_exact "$B" replay/441_le5.hex 5 replay/improved13.hex
OMP_NUM_THREADS=2 /tmp/fringe_full_scan "$S" 6 replay/642_le6.hex
/tmp/fringe_exact "$S" replay/642_le6.hex 6 replay/improved15.hex
for NAME in dot gold; do
    if [ "$NAME" = dot ]; then SEED=race/orbits/dot_w15.hex; else SEED=race/records/gold_d3_642.hex; fi
    OMP_NUM_THREADS=2 /tmp/fringe_full_scan "$SEED" 5 "replay/${NAME}_le5.hex"
    /tmp/fringe_exact "$SEED" "replay/${NAME}_le5.hex" 5 "replay/${NAME}_improved.hex"
done
```

Logs with names ending in `_trade3.log`, `_trade5.log` or `_trade6.log` list the number of connected unions visited by removal size and how many had enough released candidates to require a compatibility search. The scanner histograms count each original word as conflicting with itself. The exact exchange program excludes the original words when considering additions. A zero-blocker candidate would be directly appendable.

For a self-contained independent check of the positive result, `python3 race/fringe/construct_441.py` reconstructs it, checks every pair, and prints its digest. Supplying `--hex` prints the full sorted book.

`pool_histogram.cpp` reproduces the earlier diagnostic for the structural opposite-coordinate pool versus the complete 572-word affine core. Its six lines count words with 0 through 5 blockers, before adding unrestricted global candidates. The log includes the geometry constructor parameters.

The 441-word weight-13 book permits no increasing exchange removing at most five words. The older weight-15 construction `structure/alternate_642.hex` permits no increasing exchange removing at most six words. Its six-word layer contained 1,927,258 connected blocker unions, of which 12,173 had enough candidates to require a compatibility search. Dot's screenshot 642 and the cubic Gold 642 each passed the analogous five-removal check. These results refer to the specified books.

## Final weight-13 follow-ups

Three new seeded runs started at 441. Their different starting pools use the core's full three-blocker catalog, its original orthogonal-complement family, and the 441 book's own full five-blocker catalog, respectively.

```sh
/tmp/fringe13 "$B" "$W" replay/w13_seed_a 750 520 918803 "$W" race/fringe/w13_catalog.hex
/tmp/fringe13 "$B" "$W" replay/w13_seed_b 700 620 443109
/tmp/fringe13 "$B" "$W" replay/w13_seed_c 850 360 79831 "$W" race/fringe/w13_441_le5.hex
```

`orbit_merge13.py` uses SciPy HiGHS to optimize over the union of the five rotations of our 441 and the 440 starting book. They share 405 words. Among 75 remaining vertices and 120 conflict edges, the best compatible selection gives exactly 441 in total. `open_orbit13.py` relaxes the parent restriction, allowing the known global catalogs, and supports opening further fixed words. A 394-fixed-word neighborhood and a 389-fixed-word neighborhood both had optimum 441 inside the tested catalog. The 376-fixed-word model had 533 candidates. At the 25-second limit it retained 441 and returned a dual upper bound of 447 within that model. Timed runs can differ across machines.

```sh
python3 race/fringe/orbit_merge13.py
python3 race/fringe/open_orbit13.py w13_open_all --time 30
python3 race/fringe/open_orbit13.py w13_open_plus --fixed plus --time 25
python3 race/fringe/open_orbit13.py w13_open_core95 --fixed core95 --time 25
python3 race/fringe/open_orbit13.py w13_open_8 --drop-fringe 8 --drop-core 3 --seed 65491 --time 12
python3 race/fringe/open_orbit13.py w13_open_14 --drop-fringe 14 --drop-core 2 --seed 11319 --time 18
OMP_NUM_THREADS=1 python3 race/fringe/catalog13.py race/fringe/w13_open_all_fixed.hex replay/405_copy.hex race/fringe/w13_405_free.hex --max-blockers 0 --whole-seed
python3 race/fringe/open_orbit13.py w13_open_complete --catalog race/fringe/w13_405_free.hex --time 30
```

The final command admits every weight-13 word compatible with all 405 shared words, from a full-space scan. The output log explicitly records the returned bound. In these intersection models the stored output is the better of the input incumbent and the solver's feasible solution. An optimality claim requires convergence and coincident primal and dual values. The plus trial happened to reopen zero words under its deterministic membership criterion and duplicated the 405-word base.

The exhaustive scan of the 405 shared words found exactly 95 compatible words in the entire constant-weight space. Among these, the largest compatible subset has size 36. A separate standard-library-only recurrence reproduces the value in 8,443 memoized subproblems, independently of the MILP solver. Therefore every weight-13 code containing all these particular 405 words has at most 441 words. Any route to 442 must replace at least one member of this shared set. Run `python3 race/fringe/certify_405.py` to check the integer optimum.
