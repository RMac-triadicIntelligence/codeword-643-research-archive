# Historical chooser on the published 32-bit constructions

The original two-action decision mechanism from the December 3 experiment interacts directly with real codewords. On each arrival it chooses a local exchange or publishes the clue and consults past evidence before trying to reopen a larger part of the construction. It receives the result of its own move. See `PROTOCOL.md` for the pre-run design and `../lineage` for the historical parity replay.

Each matched run contains 1,440 arrivals and exactly 86,400 reserved candidate-distance evaluations after the common affine scan. There are 12 matched runs per arm and starting construction. The 180 run receipts include the earliest success, both action counts, positive events split by action, exposure of clues and all distinct successful exchanges. The elapsed files report actual search-loop seconds summed over 12 trials per arm, excluding CSV parsing, common cue construction and the independent set-intersection audits. Pool consultations and publication take ordinary indexing work beyond the matched number of candidate checks.

| Starting size | Arm | Improved runs | Best single exchange | Mean proposals to the first gain, capped at 1,440 |
|---:|---|---:|---:|---:|
| 630 | Six private | 12/12 | 631 | 456.58 |
| 630 | Six sharing | 12/12 | 631 | 392.83 |
| 630 | Shuffled peer contexts | 12/12 | 631 | 392.83 |
| 630 | Fixed alternation | 12/12 | 631 | 407.67 |
| 630 | Central reader | 12/12 | 631 | 302.58 |
| 633 | Each of all five arms | 0/12 | 633 | 1,440 |
| 640 | Each of all five arms | 0/12 | 640 | 1,440 |

Across the 630 trials, the sharing group found its first improvement earlier than the six private members in two paired runs and at the same proposal in ten. It tied shuffled peers for first gain in all twelve. The central reader reached its first gain earlier than sharing seven times, with five ties. Comparing the preregistered **best size** yields twelve ties with each control at each starting code. These results establish transfer of the decision mechanism and recovery of valid exchanges. They leave the specific value of intact contextual learning unresolved.

Eight distinct exchanges were certified across all arms, including three recovered by the sharing group. An example removes `C98F1CB0` and adds `CB86A4B4` and `EA8F1198`. The checker rebuilt each resulting 631-word list and examined all 198,765 pairs using sets of occupied coordinates. These two additions and the removal also appear in the previously published 633 patch. Only incumbent words and mechanically enumerated near misses are inputs to this experiment.

## Post hoc compatibility check

A further calculation asked whether the successful exchanges already found in a single run could fit together. `combine.py` exhaustively inspects combinations **within** each arm and run and verifies the resulting full codebooks. Six of twelve sharing runs, and six of twelve private runs under the same postprocessor, supplied compatible patches for size 632. Four shuffled runs, five fixed runs and six central runs also supplied them. `results/posthoc_shared_632.hex` is one such codebook. This calculation followed the registered trials and did not feed decisions back into the learner.

## Replay

Run `bash transfer/replay.sh` from the package root with Python 3.10+ and a C++20 compiler. It regenerates the affine candidates from each public seed, repeats all 180 runs, rechecks every positive patch, and byte-compares the deterministic receipts, including the post hoc combinations. Wall times vary by machine. This bounded experiment supplied uniformly stratified near misses and operated in each seed’s affine span; other search neighborhoods remain open.
