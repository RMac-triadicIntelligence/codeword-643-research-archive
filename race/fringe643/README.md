# Searches from Blake Stone's 643-word construction

All eight searches finished at 643. The starting code comes from `race/stone/stone_643.hex`. It has 562 surviving words in the rank-10, 572-word affine core, with bit 25 as the distinguished zero coordinate. Two unrestricted candidate scans each covered all 565,722,720 weight-15 words. Against the complete core, 85,562 words have at most three blockers. Against the published 643, 19,114 words have at most five blockers, counting each member as conflicting with itself.

The exhaustive small-exchange test found that increasing this particular code requires removing at least six of its words. The test considered all connected blocker unions on at most five old words. There were 80,753 five-blocker unions, including 620 with enough candidate words to require an exact compatibility search. See `exact.log` and the proof of the connected-union reduction in `race/fringe/README.md`.

The first two runs use the earlier single- and double-pivot search on the native structural pool. The next two include their respective unrestricted catalogs. The multi-parent run mixes five rotations of 643 and two other 643 variants from the guided solver. The new anchored method scans for compatible external proposals before freezing any core words. It pins up to four proposed words, frees their union of blockers, locks a random subset of the incumbent, and repairs the resulting graph. It retains a population of 64 books. Its direct variant additionally solves a whole residual clique problem with a 22,000-node cap after each repair pass. The lists named `elite_*.hex` preserve the qualifying parents at the end of each anchored run.

Run from the original workbench root. The five rotations and guided alternate seeds are supplied under `race/core643` and `race/guided643/mapped`.

```sh
S=race/stone/stone_643.hex
F=race/fringe643
R=replay/stone_fringe
mkdir -p "$R"
c++ -O3 -std=c++17 -march=native race/fringe/search.cpp -o /tmp/stone_kicks
c++ -O3 -std=c++17 -march=native race/fringe/mix.cpp -o /tmp/stone_mix
c++ -O3 -std=c++17 -march=native "$F/anchored.cpp" -o /tmp/stone_anchored
c++ -O3 -std=c++20 -march=native -fopenmp frontier/full_scan.cpp -o /tmp/stone_scan
c++ -O3 -std=c++20 -march=native race/fringe/exact_trades.cpp -o /tmp/stone_exact
OMP_NUM_THREADS=2 python3 race/fringe/catalog13.py "$S" "$R/core.hex" "$R/near_core.hex" --weight 15 --max-blockers 3
OMP_NUM_THREADS=2 /tmp/stone_scan "$S" 5 "$R/near_seed.hex"
/tmp/stone_exact "$S" "$R/near_seed.hex" 5 "$R/exact_improvement.hex"
/tmp/stone_kicks "$S" "$S" "$R/seed1" 900 500 714833
/tmp/stone_kicks "$S" "$S" "$R/seed2" 850 650 487193
/tmp/stone_kicks "$S" "$S" "$R/global" 900 440 78916 "$S" "$R/near_core.hex"
/tmp/stone_kicks "$S" "$S" "$R/near" 700 490 396514 "$S" "$R/near_seed.hex"
/tmp/stone_mix "$S" "$R/near_core.hex" "$R/mixed" 900 610 961497 race/core643/rotation{0,1,2,3,4}.hex race/guided643/mapped/adaptive_0.hex race/guided643/mapped/augment_2.hex
/tmp/stone_anchored "$S" "$R/near_core.hex" "$R/anchors" 1250 450 916471
/tmp/stone_anchored race/guided643/mapped/adaptive_0.hex "$R/near_seed.hex" "$R/anchors2" 800 420 314159
/tmp/stone_anchored "$S" "$R/near_core.hex" "$R/direct" 650 300 457032 direct
python3 race/fringe643/receipts.py
```

The fixed-seed C++ paths use the same standard-library implementation and compiler mode as the previous workbench. The receipt records the terminal size and total branch nodes for every run, then independently checks the weight, length, uniqueness and every unordered Hamming distance of every distinct saved book.
