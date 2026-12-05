# The order-five construction

The screenshot reconstructs two codes. For length 32, the weight-15 list has 642 words and minimum distance 12 across 205,761 pairs. The weight-13 list has 440 words and minimum distance 12 across 96,580 pairs. The two hex lists use one unsigned 32-bit word per line. The full transcribed parameters, including the generators and replacements, are in `screenshot.py`. The screenshot attributes the research thread to Dot, Drake Stapleton and William Echols, with earlier contributions by Aleksander Allen. These two lists reproduce the screenshot.

## Structure

The rotation fixes the highest two coordinates and cyclically permutes the five consecutive six-bit blocks beneath them. Its two generator orbits span a binary vector space of dimension ten. Dot's shift `134D34D3` produces 572 weight-15 words. Exactly two are fixed by the rotation. The remaining 570 form 114 orbits of five. Dot replaces one of those orbits with fifteen external orbits, obtaining 642. The twenty possible fixed words of weight 15 are obtained by repeating a six-bit block with three ones five times and setting the upper two bits to zero.

## A certified local maximum

Consider rotation-invariant codes that contain at least 113 of the 116 complete orbits from the 572-word core. The maximum size in this class is exactly **642**. We used two implementations to establish the result for one and two removals, then extended the search to all three-orbit deletions.

1. The direct enumeration in `scan_orbit.cpp` visited all 565,722,720 weight-15 words. It examined all 103,737,500 internally admissible regular orbits. A regular orbit means an orbit with five distinct words. For a representative, its blocker count is the number of original core orbits with any conflicting word.
2. Among external regular orbits, 70 have zero blockers, 2,506 have one and 4,190 have two. These 6,766 representatives are in `alternate/complete572.hex`. A second enumeration by the number of conflicting individual words gave the same 6,766. Both permit comparison against `alternate/scan572.log`.
3. The clique search kept the rest of the core and enumerated compatible additions for each of the 6,787 choices of zero, one or two removed orbits. The color bound is sound because members of one color class cannot both be included. The targeted searches for a strict improvement finished without reaching a node limit. See `alternate/certify572.log`.
4. The only external fixed word with at most two blockers is `0E38E38E`. It conflicts with exactly the core orbits represented by `0334F78C` and `0AA8ADCE`. Fixing that word and keeping the rest of the core gives a 563-word starter with three fixed words. A fresh full-space enumeration and a 94-node search ruled out size 643 with this starter. See `alternate/eligible_singletons.log`, `alternate/single3_0/scan.log` and `alternate/single3_0/certificate.log`.
5. To include three deletions, a new full-space scan collected 8,988 more external five-orbits with exactly three blockers. With all 15,754 eligible regular orbits and all twenty eligible-weight fixed words available, the bitset search in `exact3.cpp` checked all 260,247 deletion sets of size 0 through 3. It considered all compatible subsets of new singleton words. The resulting 260,364 clique decisions used 90,032,133 search nodes with no node limit. The three disjoint partitions are logged in `alternate/exact3_0_85.log`, `alternate/exact3_85_104.log` and `alternate/exact3_104_116.log`. Every code with the stated retained orbits occurs in the search for its exact set of missing original core orbits.
6. Dot’s 642 construction retains all but one of the core orbits and attains the bound. A positive control changed the search target to 642 and supplied the deletion index. The solver independently recovered the identical codebook on its first query. See `alternate/control_642.hex` and `alternate/positive_control.log`.

We also treated the 567 core words that actually occur in Dot’s screenshot as a starter in their own right. Keeping any 112 of those 115 orbits still bounds the code by 642. This covers four original core deletions whenever one is the orbit removed in Dot’s construction. The 253,576 deletion choices gave 253,692 uncapped clique problems and 126,188,948 search nodes. The corresponding catalog and three logs are in `alternate/anchor77/`. The two certificates are summarized in `alternate/certificate_summary.json`.

The class restricts both the rotation and the retained core. Even a single asymmetric change can take a code outside it.

## Alternative cosets

Every rotation-invariant coset of this linear space contains a rotation-fixed representative. Indeed, the bitwise XOR of the five rotations of any representative is fixed by the rotation and lies in its original coset. The full census `alternate/classes.tsv` covers all 256 fixed shifts and all 64 distinct cosets. There are two cosets with 572 weight-15 words, one with 527 and one with 500. All others have 302 or fewer.

| Starter size | Regular five-orbits with zero blockers | With one blocker | With two blockers |
|---|---:|---:|---:|
| 572, Dot’s coset | 70 | 2,506 | 4,190 |
| 527 | 0 | 1,462 | 15 |
| 500 | 230 | 3,858 | 8,074 |

These counts come from complete enumerations across all weight-15 words for each starter. The 527-word starter also admits no external fixed word while it remains intact. It gained no words in the 7,179 recorded regular-orbit searches. The 500-word starter grew to 585 in a bounded constructive search. A subsequent 5,051-neighborhood search targeting 643 found no improvement and reached its node limit 4,831 times. The 500, 527 and 572 entries use the same coordinate action.

## Search receipts

| Folder or file | Work recorded |
|---|---|
| `initial/` | Eight maximal fixed shifts. At each shift the search tested every choice of at most two open orbits, then sampled 400 triples and 400 quadruples using the parity-constrained dual catalog. |
| `core572_individual_blockers.tsv.gz` | The complete output of the independent 32-choose-15 scan against the 572-word starter, storing all candidates with at most seven individual conflicting words. The scanner is `exhaustive/scan.cpp` in the accompanying workbench. |
| `unrestricted/` | The enlarged regular-orbit search used 26,326 representatives with up to four distinct core-orbit blockers from the preceding ledger. It tested 12,187 neighborhoods. |
| `broken/` | Ordinary individual words were eligible after selected core orbits were opened, for 250 search epochs and 450 repair rounds per epoch. |
| `walk/`, `walk2/`, `nearby/` | Orbit trades that could release both core and external words. The runs took 3,000, 25,000 and 19,000 steps respectively, accepting 380, 2,948 and 2,257 changes. Best size was 642. |
| `union_results.json` | Sixteen attempts to recombine 70 saved nearby configurations with the screenshot. Fifteen restricted models proved size 643 infeasible. The remaining candidate union was already pairwise compatible and had size 642. |
| `coset/`, `coset2/`, `coset_union_results.json` | Exact maximum independent sets for the union of the current book and one internally compatible coset donor at a time, over 257 donors. Two runs made 7,710 and 11,565 comparisons. Eleven equal-size alternatives from the latter run were preserved. Sixteen subsequent restricted integer models found no size-643 hybrid. |
| `alternate/single3_0/`, `alternate/single4_0/` | Fixed-word triples and quadruples chosen from all 120 admissible triples and 30 admissible quadruples. The best-overlap starts kept 126 and 122 ordinary orbits of Dot’s code. Walks reached 633 and 619 respectively. |
| `witness_audit.json` | SHA-256, word count, weight, pair count and minimum distance for the saved codebooks. Candidate catalogs are search inputs and can contain mutually conflicting words. |

A separate full-space scan for up to four orbit blockers produced 26,327 representatives. Exactly one, `81B1D965`, is absent from the 26,326-representative heuristic catalog. This word conflicts with eight individual core words spread across four regular orbits. The complete four-blocker catalog is `alternate/complete572_to4.hex`.

The 28 MB gzip ledger can be regenerated with the original `exhaustive/scan.cpp` and `dot_core572.hex`. The two searches for an improvement with a prescribed third or fourth fixed word used separately scanned complete catalogs. The source files disclose the node cutoffs and acceptance rules for the heuristic runs.

## Replay

From this directory with a recent C++ compiler, OpenMP and Python 3.10 or later:

```bash
bash replay.sh /tmp/order-five-proof
bash replay.sh /tmp/order-five-triples proof3
bash replay.sh /tmp/order-five-extended extended
```

The first command independently rebuilds the screenshot, verifies the archived witnesses, recreates the complete regular-orbit catalog, and reproduces both parts of the two-deletion proof. The second also tests all triples. The third adds the smaller-coset scans and selected stochastic reruns. `coset_crossover.cpp` and `break_sym.cpp` share the accompanying workbench’s `structure/dual_search.cpp`. `pool_witnesses.py` uses its `multiparent/run.py` and SciPy. Run `python audit_witnesses.py /tmp/orbit-audit.json` for the shorter witness audit.
