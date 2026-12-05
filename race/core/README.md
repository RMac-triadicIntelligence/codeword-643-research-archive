# Order-five searches on translated BCH cores

The two inputs `core_102.hex` and `core_114.hex` each have 572 words of length 32 and weight 15. The coordinate actions in the corresponding map files preserve those sets. The maps list the image of each zero-based bit position, least significant bit first. Each core has 114 five-word orbits and two fixed words. Hamming distance is invariant under this action, so testing one representative against all words of another orbit establishes compatibility for the entire pair of orbits.

## Verified incumbents

| Core | Codebook | Size | Minimum distance | Number of pairs at distance 12 |
|---|---|---:|---:|---:|
| 102 | best102.hex | 642 | 12 | 57,450 |
| 114 | best114.hex | 642 | 12 | 57,135 |

The differing distance distributions certify that these two constructions are inequivalent under coordinate permutations. A separate coordinate mapping matches the first construction to the screenshot construction. Each verification checks all 205,761 word pairs. The complete histograms and sorted-file hashes are in `certificates.json`.

## Replay

Run commands from the project root. The C++ programs include the existing pool generator from `structure/dual_search.cpp`. The source builds with GCC and a C++20 standard library. The optional coordinate-switch experiment requires Python, NumPy and SciPy. The word verifier uses Python's standard library.

```sh
g++ -std=c++17 -O3 -march=native race/core/orbit_search.cpp -o /tmp/cwc_orbit
g++ -std=c++17 -O3 -march=native race/core/shell_search.cpp -o /tmp/cwc_shell
g++ -std=c++20 -O3 -march=native race/core/expand.cpp -o /tmp/cwc_expand
g++ -std=c++17 -O3 -march=native race/core/pair_sweep.cpp -o /tmp/cwc_sweep

for id in 102 114
do
    python race/core/stabilizers.py race/core/core_${id}.hex > /tmp/cwc_map_${id}.txt
    diff /tmp/cwc_map_${id}.txt race/core/map_${id}.txt
done

/tmp/cwc_orbit race/core/core_102.hex race/core/map_102.txt /tmp/cwc_best102.hex 1200 50000 421
/tmp/cwc_orbit race/core/core_114.hex race/core/map_114.txt /tmp/cwc_best114.hex 1200 50000 422
python verify/codebook.py /tmp/cwc_best102.hex --expected 642
python verify/codebook.py /tmp/cwc_best114.hex --expected 642
```

The first search builds a graph of compatible orbits in the BCH dual pool. It removes subsets of core orbits and performs bounded weighted-clique searches on the freed candidates. Logs `search102.log` and `search114.log` record the improvements. The second program opens overlapping neighborhoods of an incumbent. Its optional `singletons` argument permits singleton-core changes. The optional final file supplies additional representatives from the full weight-15 shell.

```sh
for id in 102 114
do
    /tmp/cwc_expand race/core/core_${id}.hex race/core/map_${id}.txt 4 /tmp/cwc_expanded${id}.hex
    /tmp/cwc_expand race/core/core_${id}.hex race/core/map_${id}.txt 3 /tmp/cwc_units${id}.hex units
    /tmp/cwc_sweep race/core/core_${id}.hex race/core/map_${id}.txt /tmp/cwc_units${id}.hex /tmp/cwc_improvement2_${id}.hex 2 500000
done
/tmp/cwc_sweep race/core/core_102.hex race/core/map_102.txt /tmp/cwc_units102.hex /tmp/cwc_improvement3_102.hex 3 5000
/tmp/cwc_sweep race/core/core_114.hex race/core/map_114.txt /tmp/cwc_units114.hex /tmp/cwc_improvement3_114.hex 3 10000

/tmp/cwc_shell race/core/core_102.hex race/core/map_102.txt race/core/best102.hex /tmp/cwc_shell102.hex 12000 6000 593
/tmp/cwc_shell race/core/core_114.hex race/core/map_114.txt race/core/best114.hex /tmp/cwc_shell114.hex 2300 4800 973 singletons
/tmp/cwc_shell race/core/core_114.hex race/core/map_114.txt race/core/best114.hex /tmp/cwc_generic114.hex 5500 3800 555 singletons /tmp/cwc_expanded114.hex
python race/core/switch_components.py race/core/best102.hex /tmp/cwc_switch102.json
python race/core/switch_components.py race/core/best114.hex /tmp/cwc_switch114.json
```

## Exact two-orbit result

For each permutation, `expand.cpp` visits all 565,722,720 binary words of length 32 with weight 15. It keeps the smallest member of each orbit that is internally compatible. Each run found 103,737,520 internally compatible orbits. In `units` mode the scan accepts every orbit conflicting with at most three of the 114 regular core orbits, temporarily ignoring the two fixed core words. The resulting catalogs have 15,929 representatives for core 102 and 15,750 for core 114.

For every pair of regular core orbits, the solver fixes the other 112, reopens the two core singletons, and permits every orbit in its catalog compatible with the fixed words. This covers all invariant extensions for this choice of 560 fixed words. The residual problem is weighted clique, with weights one or five. The solver uses a greedy coloring bound and records each neighborhood that exhausts its branch budget. Both complete two-orbit runs finished all 6,441 neighborhoods with zero caps and no solution above 642. The winners retain 567 words from core 102 or 562 from core 114 and add 75 or 80 complementary words, respectively. This restricted upper bound is specific to the displayed permutation and retained core words. Three-orbit runs use the same universe and smaller per-neighborhood budgets. Their logs identify any capped neighborhoods.

## Additional experiments

The individual-word catalogs `expanded*.hex` use a threshold of four conflicting core words per representative. The `pair102.log` and `pair114.log` preliminary sweeps used these catalogs alongside the BCH pool. The `complete*.log` sweeps use the certified regular-orbit catalogs `units*.hex`.

`invariant_cores.py` enumerates fixed-mask translations of the same dimension-10 binary span. `invariant_inputs` stores each translated constant-weight slice having at least 527 words. In the 527-word trial the standard dual pool had no extension word. A second 2,000-neighborhood pass searched beyond that pool using an independent full-shell catalog with 7,603 representatives. It reproduced the starting size.

```sh
python race/core/invariant_cores.py
a=race/core/invariant_inputs/core_527_28232827.hex
m=race/core/map_102.txt
/tmp/cwc_orbit "$a" "$m" /tmp/cwc_b527.hex 500 7000 352
/tmp/cwc_expand "$a" "$m" 4 /tmp/cwc_e527.hex
/tmp/cwc_shell "$a" "$m" "$a" /tmp/cwc_s527.hex 2000 4000 2121 singletons /tmp/cwc_e527.hex
```

`switch_components.py` checks all 496 coordinate transpositions. The eligible-word graph is connected for every pair in the core-114 winner. The core-102 winner has six pairs whose eligible words split into a large component and a single isolated word. All sizes are recorded in the JSON outputs.

The three-orbit sweep on core 114 resolved all 240,464 neighborhoods within budget, with 20,521,705 branch nodes and no larger code. The four-orbit follow-up examines all release sets containing every normal five-word core orbit omitted by that core's archived 642 seed. That fixes one required hole on core 102 and two on core 114. The two families have 234,136 and 6,216 neighborhoods, respectively. See the final log for the number actually processed and the number capped. The catalogs for this step use a threshold of four regular orbit blockers.

```sh
for id in 102 114
do
    /tmp/cwc_expand race/core/core_${id}.hex race/core/map_${id}.txt 4 /tmp/cwc_unit4_${id}.hex units
done
/tmp/cwc_sweep race/core/core_102.hex race/core/map_102.txt /tmp/cwc_unit4_102.hex /tmp/cwc_improvement4_102.hex 4 7000 race/core/best102.hex
/tmp/cwc_sweep race/core/core_114.hex race/core/map_114.txt /tmp/cwc_unit4_114.hex /tmp/cwc_improvement4_114.hex 4 500000 race/core/best114.hex
```

The core-114 four-orbit run resolved all 6,216 neighborhoods with 1,367,230 nodes and no higher score. A further search opens the same two holes and three additional orbits. Any improving solution in this family must block every one of those three extra orbits. Otherwise an unblocked orbit can be reinstated, contradicting the verified four-orbit result. The optional build flag below uses that fact to branch on a replacement for the released orbit with fewest candidate replacements. For depth three on core 102 it uses the complete two-orbit result. Logs whose names start with `covered` or `fast` use this flag. The latter caches the Hamming conflicts for orbits with zero or one regular core blocker.

```sh
g++ -std=c++17 -O3 -march=native -DREQUIRE_BLOCKERS race/core/pair_sweep.cpp -o /tmp/cwc_covered
/tmp/cwc_covered race/core/core_102.hex race/core/map_102.txt race/core/units102.hex /tmp/cwc_covered3_102.hex 3 500000
/tmp/cwc_expand race/core/core_114.hex race/core/map_114.txt 5 /tmp/cwc_unit5_114.hex units
/tmp/cwc_covered race/core/core_114.hex race/core/map_114.txt /tmp/cwc_unit5_114.hex /tmp/cwc_anchor5_114.hex 5 30000 race/core/best114.hex
```

The order-five coordinate permutation has six cycles of length five and two fixed positions. Each invariant word of weight 15 is the union of three of the six cycles. Two such words are compatible if their triples share no more than one cycle. Consequently at most four can coexist (five triples would use all 15 pairs of six cycles, requiring each cycle to occur 2.5 times). Thus an invariant code of exactly 643 requires three fixed words. For core 114, an additional fixed word 24D04DBD conflicts with only five core words in one regular orbit. For core 102, 2823D7D8 conflicts with ten core words in two regular orbits. The forced-three searches preserve each seed's original two singletons and require its third fixed word. They start at 628 and 633 after removing all conflicts.

```sh
/tmp/cwc_shell race/core/core_102.hex race/core/map_102.txt race/core/best102.hex /tmp/cwc_threefixed102.hex 5500 2000 443 singletons race/core/unit4_102.hex race/core/fixed3_102.hex
/tmp/cwc_shell race/core/core_114.hex race/core/map_114.txt race/core/best114.hex /tmp/cwc_threefixed114.hex 6000 2500 8011 singletons race/core/unit4_114.hex race/core/fixed3_114.hex
```

The main three-orbit sweep on core 102 also resolved all 240,464 neighborhoods with zero caps. It visited 209,781,119 search nodes. Taken together with the core-114 run, any larger code preserving the corresponding coordinate permutation must omit at least four regular core orbits from its original fixed core. The duplicate core-102 triple runs in covered3_102.log and fast3_102.log were stopped. They are unnecessary for this bound. The fixed-three heuristics reached 633 on core 102 and 638 on core 114, in 5,500 and 6,000 neighborhoods respectively.

The asymmetric donor experiment combines the 642-word core-114 winner with the 638-word three-singleton winner in the shared guided solver. It permits individual word replacements across the two seeds and admits further replacements from the structured pool and the supplied representative catalog.

```sh
g++ -std=c++17 -O3 -march=native race/guided/elite.cpp -o /tmp/cwc_elite
/tmp/cwc_elite race/core/best114.hex /tmp/cwc_mix114 500 62439 race/core/unit4_114.hex race/core/threefixed114.hex
```

For core 114, the five-orbit follow-up resolved every one of its 227,920 anchored neighborhoods, with 70,449,628 search nodes and zero caps. This anchored family keeps 109 regular core orbits, releases the two orbits omitted by best114 plus any other three, and also releases both singleton words. It contains no invariant completion above 642. The core-102 anchored four-orbit extension was stopped at the archive cut-off and gives no bound. The 500-epoch asymmetric donor run reached 642, with 39 neighborhoods solved, 131 capped and 330 skipped.
