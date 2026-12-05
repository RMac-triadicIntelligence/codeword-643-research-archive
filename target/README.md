# Real-code blocker exchange

The six searchers met on the actual constant-weight search problem. In one observed trial, member 2 saw a weight-15 word at step 620. The only obstacle to adding it to the 630-word list was one existing word. At step 927 member 3 found a different word with precisely the same obstacle. Those two replacements are exactly 12 bits apart. By removing the blocker once the member could admit both and reach 631. Only member 2 had seen the earlier candidate by that step.

| Published starting construction | Private reaches a larger code | Shares with one peer | Central pooled search | Largest single-exchange code |
|---|---:|---:|---:|---:|
| 630 | 0/16 | 3/16 | 6/16 | 631 |
| 633 | 0/16 | 0/16 | 0/16 | 633 |
| 640 | 0/16 | 0/16 | 0/16 | 640 |

All nine successful searches found the same known exchange. The three peer successes had complementary words seen by distinct members. The 630 search consumed the seed and mathematical constraints alone. The two additions and the removed word later matched part of the independent published 630-to-633 patch. The experiment measured access to specific information under a fixed sharing rule. The pooled control had the highest success count here. Random trials within starting constructions show the effect of changing the observation order and proposal choices. They do not represent 48 independent coding problems.

## Scope and work

The original 630 and patched 633 constructions span the same number of points, 1,048,576. Each span contains 285,139 weight-15 words. Allen's 640 has affine rank 22, or 4,194,304 points with 1,115,121 weight-15 words. We exhausted these spans only for the initial test of compatibility against a fixed seed. No single extra word fits any of these incumbent constructions within its respective affine span. Each search trial samples a curated subset of candidates with up to three blockers and attempts bounded exchanges.

The common preprocessing cost, once per starting seed, was respectively 179,240,670, 180,092,298 and 713,267,840 nonmember-to-seed distances, plus validation of each starting list. All three comparison arms had the same 3,072 observations, 184,320 subset lookups and 1,105,920 measured real-or-padded pair-distance operations per arm and trial. The runner queries five peer summaries and maintains the same local and global indexes in every arm. Bucket occupancy affects useful reads and elapsed time. Each trial preserves the largest single exchange with its first receipt; accepted changes are not chained. The strongest private result is the best attained by any of its six streams.

The protocol was written and locally hashed after inspecting the input neighborhood sizes and before running the comparisons. It has no independent timestamp. The subsequent witness audit reconstructs who could originally have seen each contributing word. These search and retention rules are programmed. This demonstration tests the consequences of the sharing rule on externally checkable math.

## File guide

- `PROTOCOL.md` defines the comparison and limits.
- `enumerate.cpp` reconstructs the complete affine span, checks each weight-15 outsider against the starting list, and builds a temporary CSV of near misses. `benchmark.cpp` runs the three paired arms without a dependency on other project solvers or published patches.
- `results/trials*.jsonl` give all removals, additions, work counters, and trial identifiers. A first-gain value of zero means there was no gain in that trial.
- `results/peer_trace630.json` lists the privately observed words that later crossed members. It records the exact Hamming distances involved. `trace.py` rebuilds the arrival stream independently to verify these histories.
- `verify.py` materializes every claimed final code and checks all lengths, weights, distinctness, and pairwise distances. `results/summary.json` gives the outcome by arm, and `results/best_from_*.hex` contains the maximum code from each starting point. For a tie the first recorded maximum is kept.
- `replay.sh` builds the C++20 programs, reconstructs all outputs in a temporary folder, then byte-compares them with the stored results. Run `bash target/replay.sh` from the package root with Python 3.10+, Bash and a C++20 compiler. On this host a complete replay took about 13 seconds. No network access is required.

## After the benchmark

A separate exhaustive diagnostic, `exact_small.py`, checked all changes removing up to three seed words inside the 630 and 633 seeds' affine spans. It independently reconstructed the blocker set of every retained candidate with at most three blockers. The 630 seed allows exactly one choice of single word whose removal permits two replacements. The matched sharing trials found that choice. At 633, there is no improving exchange removing at most three words anywhere in that affine span. This diagnostic was added after the comparison and had no role in its decisions. Its receipts are `results/exact630.json` and `results/exact633.json`; each reported substitution is one size-increasing witness per distinct set of removed words. Larger removal sets can extend an already successful smaller exchange.
