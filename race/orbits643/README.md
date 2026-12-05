# Recombining the 643-word code

The highest verified cardinality found here is 643, from Stone’s public construction. Five coordinate permutations preserve its 572-word affine core. Applying them to Stone’s code and to compatible cubic-family donor constructions produced 26 distinct parents. The 26 parents contain a total of 942 distinct words and share 512.

Fix those 512 common words. A full enumeration of all 565,722,720 length-32 words of weight 15 found exactly 2,200 outside words individually compatible with the fixed portion. The input and shell are in `common.hex` and `available.hex`. Of the shell words, 1,770 occur in none of these parents. Some shell words conflict with each other. Reaching 644 in this neighborhood requires 132 mutually compatible members of the shell. The Stone seed supplies 131.

| Search | Budget and outcome |
|---|---|
| Rotated parent subsets | 35 integer programs targeting 644. Nine proved infeasibility for their specific donor union. The remaining 26 reached their time limits. Per-trial parent lists, limits and statuses are in `unions.json`. |
| Individual-word tabu on donor union | 240,000 steps and 216 restarts. A proposed 132-word patch had exactly one violating pair on 45,154 steps. No feasible 132-word patch was found. |
| Individual-word tabu on complete shell | 180,000 steps and 162 restarts. There were 77,145 visits to proposals with one violating pair. No feasible 132-word patch was found. |
| Mixed-parent patch search | Targeted deletions of individual words, biased toward differences between chosen parents, followed by branch-and-bound repairs. 600 epochs with seed 554492 generated 51 distinct 643-word patches, 51 beyond the 26 input parents. The output files are preserved in `alternatives/`. The final score was 643. |

The shell enumeration and parent verifications are exhaustive. The 643 score remains a lower bound for the full shell optimization. The raw 643-word input is in `../stone/stone_643.hex`. The original dual-search code, integer solver, common-shell scanner and tabu implementation are in the accompanying workbench.

## Reproduce the checks and search

From the archive root, use the following commands. The alignment step depends on the accompanying files under `race/geometry`, `race/polish` and `race/stone`. The archived parent lists, candidate union and shell are sufficient to repeat the individual optimization runs.

```bash
python race/orbits643/audit.py
python race/orbits643/audit_alternatives.py
python race/orbits643/shell_scan_source.py /tmp/stone-shell.cpp
c++ -std=c++17 -O3 -fopenmp -march=native /tmp/stone-shell.cpp -o /tmp/stone-shell
OMP_NUM_THREADS=2 /tmp/stone-shell race/orbits643/common.hex /tmp/stone-shell.tsv
tail -n +2 /tmp/stone-shell.tsv | cut -f1 > /tmp/stone-available.hex
cmp /tmp/stone-available.hex race/orbits643/available.hex
c++ -O3 -std=c++17 -march=native race/polish/fixed_cardinality.cpp -o /tmp/stone-tabu
/tmp/stone-tabu race/orbits643/union_part.hex race/orbits643/seed_part.hex /tmp/stone-union 194037 240000
/tmp/stone-tabu race/orbits643/available.hex race/orbits643/seed_part.hex /tmp/stone-shell-hit 125143 180000
c++ -O3 -std=c++17 -march=native race/orbits643/pool_search.cpp -o /tmp/stone-mix
/tmp/stone-mix race/orbits643/parents race/orbits643/common.hex race/orbits643/available.hex 600 /tmp
```

Rebuilding the alignments and restricted donor-union tests uses `orient.py` and `unions.py` respectively. The latter requires SciPy and NumPy. Integer solver timeout trajectories can depend on the machine.
