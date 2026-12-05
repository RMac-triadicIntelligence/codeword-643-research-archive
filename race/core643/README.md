# Searches from Blake Stone's external 643-word construction

The upstream witness and its reconstruction rules are in the neighboring `stone` directory. The 572-word core in the witness has five coordinate automorphisms. The four nonidentity maps carry the 643-word book to different valid 643-word books, sharing 578, 569, 578, and 569 words with the supplied file. Two rotated images share two of the seed's ten omitted core words. The other two share none. The union of all five rotated hole sets has 40 members, leaving 532 core words common to every orientation.

A coordinate-incidence backtrack found no permutation of 32 coordinates sending that full core to either archived core 102 or 114. The full self-isomorphism search recovered all five maps. The accompanying geometry branch identifies it with one of the cubic Gold core slices. Rotation counts concern this specific 572-word subfamily.

For the general search, `common_le3.hex` contains all 107,602 length-32 weight-15 words having at most three conflicts with the 532 common words, counting equality as a conflict. The exhaustive scan visited 565,722,720 words. The custom solver releases at most three of those 532 plus varying numbers of boundary core and extension words from pairs of rotated 643 parents. Each neighborhood includes its complete eligible candidate set. The clique search inside each neighborhood is budgeted. Positive results require an explicit checked codebook.

The other runs search a structured pool and combine all four rotated donors, use adaptive forced replacements from the donors, and search whole five-word orbits in the original core. `rotation0.hex` is the original construction. Additional 643 outputs can be equivalent to it.

## Reproduction

Run from the combined project's root. The five rotation files and their ten-hole lists use eight-digit uppercase hexadecimal, one word per line. The search programs require GCC and C++17 or C++20 as indicated. They write into paths passed on the command line.

```sh
python race/core643/geometry.py
g++ -O3 -std=c++20 -march=native race/core/expand.cpp -o /tmp/cwc_expand
g++ -O3 -std=c++17 -march=native race/core643/holes.cpp -o /tmp/cwc_holes
g++ -O3 -std=c++17 -march=native race/core/orbit_search.cpp -o /tmp/cwc_orbit
g++ -O3 -std=c++17 -march=native race/guided/elite.cpp -o /tmp/cwc_elite
g++ -O3 -std=c++17 -march=native race/guided/relink.cpp -o /tmp/cwc_relink

d=race/core643
/tmp/cwc_expand "$d/common_core.hex" "$d/identity.txt" 3 /tmp/cwc_common_le3.hex
/tmp/cwc_holes "$d" /tmp/cwc_common_le3.hex 1100 150 298120 /tmp/cwc_holes_best.hex
/tmp/cwc_orbit "$d/core572.hex" "$d/rotation_map.txt" /tmp/cwc_invariant_best.hex 4000 18000 20419
/tmp/cwc_elite "$d/rotation0.hex" /tmp/cwc_elite_holes 650 22439 - "$d"/rotation{1,2,3,4}.hex
/tmp/cwc_relink "$d/rotation0.hex" /tmp/cwc_forced_holes 310 14500 83511 "$d"/rotation{1,2,3,4}.hex
python verify/codebook.py /tmp/cwc_holes_best.hex
```

The shell examples that use brace expansion assume Bash. Each run's terminal log identifies its size, budget, and any reported search counts.

## Results

The 1,100 catalog neighborhoods completed with 3,605,748 bounded search nodes and a best score of 643. The 650 donor crossover attempts used 1,368,596 nodes and also reached 643. The 310-epoch force-and-repair walk maintained a best of 643. The time-limited invariant run emitted a 637-word certificate and was stopped at the archive cut-off.

For the original ten-hole pattern, exactly 626 weight-15 words are compatible with all 562 retained core words. The seed uses 81 of the 626. The verifier in `fixed.cpp` builds the complete compatibility graph and attempts to select 82 vertices from it. The one-million-node search budget was exhausted at 81. The candidate catalog is complete, and the maximum possible extension size is unresolved.

```sh
g++ -O3 -std=c++17 -march=native race/core643/fixed.cpp -o /tmp/cwc_fixed
/tmp/cwc_fixed race/core643/core572.hex race/core643/rotation0.hex race/core643/common_le3.hex 1000000 /tmp/cwc_fixed_best.hex /tmp/cwc_free626.hex
python race/core643/certify.py
```

All the word-list outputs in the results section are checked again by the standard-library verifier in `certificates.json`. The JSON includes each list's overlap with the external original.
