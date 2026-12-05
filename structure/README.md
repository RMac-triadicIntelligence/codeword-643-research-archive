# Structural search for 642 words

Starting from the archived 641-word checkpoint, a second guided search reached 642 words at epoch 37 (counting from zero). `alternate_642.hex` has 642 distinct 32-bit words of weight 15. All 205,761 pairs were checked. Their smallest distance is 12. This improves by two words on the 640-word public construction listed in Brouwer’s table on December 5, 2026 and by one on the supplied screenshot’s reported 641.

`wide_642.hex` is a second 642-word construction from the same 641-word start and a separate search seed. It shares 639 words with `alternate_642.hex`, but their respective counts of pairs at distance 12 are 57,330 and 57,424. Hamming-space isometries preserve those counts. The two constructions are therefore inequivalent. They retain 565 and 566 words of the alternate 572-word core respectively. Neither list has any word in common with the downloaded Allen 640 in the supplied coordinates.

The guided search added one word to an alternate 640-word starting book. It crossed 641 at epoch 26 (counting from zero). The final `guided_best.hex` has 641 distinct words of weight 15 and minimum distance 12 across all 205,120 pairs. Another checkpoint, `alternate_641.hex`, differs in its pair-distance distribution: 57,438 pairs at distance 12, compared with 57,441 in the final witness. The two are inequivalent under Hamming isometries. The circulating screenshot reports the same size. The posted screenshot alone does not enable an equivalence check against that construction.

All-pairs verification of `alternate_640.hex` gives 640 distinct 32-bit words of weight 15 and minimum distance 12. Of its 204,480 pairs, 57,373 are at distance 12. Allen’s public 640 has 56,389 such pairs. These two constructions are inequivalent under Hamming-space isometries, which preserve every distance. This comparison establishes inequivalence to Allen’s specific list. Other unexamined 640-word constructions could be equivalent to this one.

Starting from Allen’s list, we extracted its rank-ten affine core and added the all-ones direction to its space of differences. We counted weight-15 words across all 2,097,152 translates of this rank-eleven linear code using an integer Walsh transform. The maximum core size was 572, attained by 16,864 translates. We enumerated the 527 maximal cores whose words all have zero in Allen’s distinguished coordinate (bit 18, numbering from zero at the least significant bit). The 155 verified coordinate permutations used here partition those 527 into five orbits. The other distinguished coordinates and maximal cores outside this subset were not searched individually.

For the opposite coordinate slice, we enumerated weight-15 words orthogonal to the core differences with odd overlap against an affine representative. This supplies 129,600 candidates. We also kept the 572 allowable words of the affine core and any exceptions already present in the starting book. Each iteration held most core words fixed and reopened part of the book. A bounded clique search tried compatible combinations among the remaining candidates. The 640-word result retains 569 of its 572-word starting core and includes 71 words outside that core. It shares zero displayed words with Allen’s public list. This structural exploration ran separately from the controlled six-member experiment.

## Replay the winning chain

Run these commands from the project root on a machine with C++17 and a GCC-compatible compiler that supports its popcount intrinsics. To regenerate the core scan, install NumPy in advance. The search and witness replay operate offline.

```sh
mkdir -p replay_structure
g++ -std=c++17 -O3 structure/dual_search.cpp -o replay_structure/dual_search
replay_structure/dual_search structure/alternate_572.hex replay_structure/rebuilt.hex 36 700 7702
cmp structure/alternate_640.hex replay_structure/rebuilt.hex
replay_structure/dual_search replay_structure/rebuilt.hex replay_structure/rebuilt_641.hex 100 650 9001 guided
cmp structure/guided_best.hex replay_structure/rebuilt_641.hex
replay_structure/dual_search replay_structure/rebuilt.hex replay_structure/checkpoint_641.hex 86 650 9001 guided
cmp structure/alternate_641.hex replay_structure/checkpoint_641.hex
replay_structure/dual_search replay_structure/checkpoint_641.hex replay_structure/rebuilt_642.hex 53 700 9003 guided
cmp structure/alternate_642.hex replay_structure/rebuilt_642.hex
replay_structure/dual_search replay_structure/checkpoint_641.hex replay_structure/second_642.hex 95 550 9004 wide
cmp structure/wide_642.hex replay_structure/second_642.hex
```

## Reproduce the core spectrum and five-orbit experiment

```sh
python structure/core_cosets.py data/seed640.hex replay_structure/cores --sample 527 --seed 87 > replay_structure/core_cosets.json
python structure/orbit_classes.py data/seed640.hex replay_structure/cores > replay_structure/orbits.txt
cmp structure/core_cosets.json replay_structure/core_cosets.json
cmp structure/orbits.txt replay_structure/orbits.txt
cmp structure/alternate_572.hex replay_structure/cores/core_102.hex
```

For each entry in `orbit_search.json`, call `dual_search` with that representative’s HEX file as the input, a fresh output filename, and its recorded epoch, rounds and RNG seed. These five searches reached 634, 635, 635, 640 and 639. The first exploratory sweep used cores numbered 00–23 from the same `--seed 87` ordering, eight epochs and 380 rounds each, with seed `7300+i`. `coset_search.log` records each score. A longer pass from the sweep's best (`core_17`, 639) used 240 epochs, 900 rounds and seed 7501. `poly_seed_screen.tsv` records 40 independent runs on each of `core_102` and `core_114` with one epoch, 1,500 rounds, and seed `8000+100*i+r`. Its whitespace-separated columns are the core index, zero-based trial number, and verified final size.

A direct search starting from Allen’s incumbent used 180 epochs, 800 rounds and seed 7202 following a 12-epoch pilot at 300 rounds and seed 7201. It retained size 640. The optional `guided` argument instead chooses core words that obstruct near-compatible proposals and occasionally releases three opposite-coordinate words. `guided_run.log` uses the alternate 640, 100 epochs, 650 rounds and seed 9001. All outputs are feasible lower bounds. The cap of 320 clique-search nodes per opened neighborhood limits this heuristic; it does not certify maximality.

## Search accounting

`search_budget.json` gives each exploratory run, its seed rule, and its local round budget. The exact 572 → 640 → archived 641 → archived 642 sequence used 36 × 700, 86 × 650, and 53 × 700 refinement rounds, respectively, totaling 118,200. That sum covers only the successful replay chain. It excludes the pattern screening, other search seeds, independent verification, and SHA checks. One refinement round opens a subproblem of variable size and searches up to 320 clique nodes.

All 1,313,310 budgeted exploratory repair rounds finished. Among five additional runs started from the same archived 641, seeds 9003, 9004 and 9005 reached 642. Seeds 9002 and 9006 finished at 641. The two further continuations from distinct 642-word witnesses finished at 642. Their terminal list hashes and logs are recorded in `followups.json`; two inequivalent 642-word certificates are included in full.
