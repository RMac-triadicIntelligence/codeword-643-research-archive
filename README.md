# The race to 645
## Research archive, December 5, 2026

Rusty Williams McMurray proposed extending the previous verified 642-word constructions, with 645 or more as the target. This archive preserves that round, including the earlier workbench and the public evidence supplied during the search.

| Length | Minimum distance | Ones per word | Starting or external reference | Best checked in this round | Unordered pairs |
|---|---|---|---|---|---|
| 32 | 12 | 15 | Two prior 642s, Dot’s 642, then Blake Stone’s published 643 | 643 | 206,403 |
| 32 | 12 | 13 | Dot’s 440 in the supplied screenshot | 441 | 97,020 |

**Result.** We recovered Blake Stone’s word list and proof behind the last screenshot. Stone’s lower and upper bounds establish **643 ≤ A(32,12,15) ≤ 2,499**. We matched 643 in multiple refinements starting with his construction. Our independent searches before receiving his list reached 642. This round produced no verified 644 or 645. On the separate weight-13 problem, our search found and reproduced a nine-for-ten exchange on Dot’s 440. That gives **A(32,12,13) ≥ 441**. The comparison here uses Dot’s exact supplied construction. The archive makes no global priority claim for 441.

### Reproduce the headline results

From this directory, run the following with Python 3.10 or later. The headline check uses only the standard library and runs offline.

```sh
python3 race/receipts/check_round.py
python3 race/fringe/construct_441.py
python3 race/polish/upper/audit_stone.py
```

The first command reconstructs both lists, checks their bytes against the stored files, and measures all pairwise distances using sets of occupied coordinates. It also runs the archived public upper-bound checks. The second command is a standalone construction of the 441 with its verification. Pass `--hex` to print every word. The third independently calculates the upper-bound inequalities. Its audit output is already saved at `race/polish/upper/audit_stone.json`.

| Item | Archive path |
|---|---|
| Our 441-word construction | `race/records/fringe_w13_441.hex` |
| Standalone generator, nine removals and ten additions | `race/fringe/construct_441.py`, `race/fringe/w13_trade.json` |
| Prior independent cubic 642 | `race/records/gold_d3_642.hex` |
| Public 643, generator, original proof and two checkers | `race/stone/upstream/` |
| Original publication, pinned commit, license | `race/stone/PROVENANCE.md`, `race/stone/LICENSE` |
| Independent verification and round inventory | `race/receipts/` |
| Earlier two 642-word witnesses | `structure/alternate_642.hex`, `structure/wide_642.hex` |
| Exact earlier archive, including full lab records | `prior/Codeword_642_Research_Archive_2026-12-05.zip` |
| Screenshots used as starting evidence | `race/supplied/` |
| Every file’s SHA-256 hash | `SHA256SUMS` |

### What the screenshots changed

The first 642/440 screenshot contains enough information to reconstruct both word lists. We transcribed it in `race/orbits/screenshot.py` and independently checked it. On weight 13 the search retained 431 of Dot’s 440 words and inserted ten replacements for nine removals. The result replays with RNG seed 331984 and first appears at epoch 298, counting from zero. Six of the nine removals were from the original 400-word affine core. The all-pairs histogram contains 31,944 pairs at distance 12. The standalone script emits exactly the same 441 words as the full search. Further searches tied 441. Exhaustive local tests ruled out any gain obtained by removing up to five words from this specific book.

The 643 screenshot identified a public result by Blake Stone. His repository contains 643 actual words and a separate mathematical proof ruling out any 2,500. The pair count alone would not establish either result. The downloaded list has 57,364 pairs exactly at the minimum distance. The upper-bound proof derives five nonnegative quantities from random choices of coordinates. Its positive weighted sum would have to be negative at each of the ten possible pair overlaps if a 2,500-word code existed. Our independent audit reproduced the ten exact signs and their least-negative value, −91,770,437/105,183. Any larger book would have a 2,500-word subset. The gap between 643 and 2,499 remains open.

### What we learned while chasing 645

Before retrieving Stone’s list, we built a 642 from a cubic function over the 32-element field. Five explicit coordinate relabelings take its 572-word core to Stone’s core. His construction removes ten of those core words and adds 81 others. After alignment, a pair of the independently searched cubic 642 and public 643 variants share as many as 598 actual words. Selecting the best compatible subset from each of the 28 possible unions of eight such inputs yielded at most 643. Each answer here is exact within its specified union. The maps, overlap counts and search programs are in `race/geometry/stone/`.

From the 643 seed we tested symmetry-breaking exchanges, coordinate switches, mixed-parent repairs, broader candidate catalogs and whole affine slices. The eight searches in `race/fringe643/` alone visited 207,983,541 branch nodes. A full scan of the weight-15 universe excluded every improving exchange removing at most five words of Stone’s published list. Larger exchanges remain possible. A separate all-space filter on his particular 562 retained core words found exactly 626 potential exterior words. Stone can use 81 together. The one-million-node run for 82 reached its budget, leaving that question open.

The fivefold symmetry in the earlier 642 screenshot helped explain why some one-at-a-time searches stalled. For each of two earlier 572-word cores, a full three-orbit search checked 240,464 neighborhoods. In those prescribed symmetries, retaining the other 111 regular five-word groups limits the completed book to 642. The same conclusion need not hold after breaking the symmetry. For Dot’s 642 itself, an unrestricted exchange search also excluded every gain that removes up to nine words. The radius-ten catalog was generated, but its final decision search did not finish.

### Search records and scope

The following branches preserve their own seeds, sources, logs, outputs and limits.

- `race/core/`, `race/orbits/`, `race/polish/` and `race/geometry/` contain symmetry and finite-field searches, exhaustive neighborhood tests and restricted bounds.
- `race/guided/`, `race/guided_next/`, `race/fringe/`, `race/bridge/`, `race/neighbor_layers/`, `race/quadratic/` and `race/core_design/` contain searches and controlled transformations explored before recovering the 643.
- `race/core643/`, `race/fringe643/`, `race/orbits643/`, `race/guided643/` and `race/geometry/stone/` contain the attempts using Stone’s actual witness.
- `race/upper_shell/` and `race/tighter/` contain other mathematical upper-bound calculations, including exploratory fits that failed an exact check. No stronger global upper bound is claimed.
- The previous six-member experiment and its controls are in the original archive under `prior/`. This round’s 441 came from the documented structural search. These runs do not establish a causal advantage for the six-member protocol.

The stored word files are portable certificates. Replaying all searches requires more computation and may need C++17/20, NumPy, SciPy and OpenMP, as specified by each branch. Some bounded searches reached a node or time limit. An exact result over an explicitly restricted candidate set is marked separately from a heuristic best score. Native binaries and interpreter caches are omitted. Scripts and build commands are supplied instead.

### Sources and credit

Research direction and experimental framing by Rusty Williams McMurray. The 441 construction was found in this workbench using the 440 attributed to Dot in the supplied screenshot. Earlier publicly credited constructions in this line include Drake Stapleton’s 630, William Echols’s Dot’s 633 and Aleksander Allen’s 640. The published 643 and the 2,499 proof are credited to Blake Stone’s published work with Codex. The earlier fixed-weight and minimum-distance constraints apply separately to each row.

[Stone’s original post](https://x.com/BlakeStone/status/2129322779610677451) · [Pinned 643 repository, proof and code](https://github.com/blakestone-x/math/tree/fdf07938b49d8987e38ea516760123ed0800b602/constant-weight-32-12-15) · [Brouwer’s table](https://aeb.win.tue.nl/codes/Andw.html) · [William Echols’s account](https://echo.ls/dots-cwc/)
