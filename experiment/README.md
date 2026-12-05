# Six searchers on smaller constant-weight codes

These runs test whether shared experience helps a community find a mathematically verified one-out/two-in exchange. Each trial begins with a maximal codebook. An attempt removes one word and adds two which both fit every other member and each other. The anchor stays fixed for the entire trial, so different successes are alternative improvements to the same book.

## Results

| Search group | Open search, rooms improved / 48 | Open search, mean capped slots | Opportunity calibration, rooms improved / 48 | Calibration, mean capped slots | Calibration, distinct patches across rooms |
|---|---:|---:|---:|---:|---:|
| Six communicating learners | 5 | 270.50 | 48 | 35.125 | 401 |
| Six private learners, first success among all six | 5 | 270.50 | 44 | 72.250 | 173 |
| One pooled learner with all retained clues | 5 | 270.50 | 48 | 29.250 | 498 |
| Scrambled peer outcome contexts | 5 | 270.50 | 48 | 35.125 | 430 |
| Fixed alternating policy with clue sharing | 5 | 270.50 | 48 | 34.625 | 397 |

One slot checks one proposed exchange. Members act simultaneously, so discoveries are measured at six-slot round boundaries. An unsuccessful run counts as 288 slots in the capped mean. Both experiments have 12 independent maximal codebooks for each of four real parameter families. Conditions use paired cues, equal search distance evaluations and identical attempt counts. Private means the result of the whole group of six independent lanes. Search time, memory use and controller bookkeeping can differ. Timing receipts record aggregate wall time for each arm on the original host.

In the primary experiment, all arms reached the same five books on the same rounds. Three gains occurred at (12,4,5), two at (14,4,6) and zero at either distance-six setting. Each arm used 13,824 exchange attempts and 2,214,144 distance calculations. Only 227 of the community's initial proposals had a single blocker. Members consulted 39 saved notes including 21 from peers. None of their five successful exchanges used one. The 48 paired endpoint ties yield a two-sided sign-test p-value of 1.

In the exploratory calibration, the compiler enumerated genuinely singly blocked words, divided them randomly among seats and focused each group on a common blocker. It used 15,813,424 common distance calculations before the arms began. Each arm used another 2,230,272 while searching. Pair compatibility was hidden during assignment and search. All 48 rooms contained a valid pair in one of the focused pools. In 40 rooms at least one valid focused pair was initially assigned to a single owner. Random fallback proposals could still expose another word to a private seat.

Communicating learners finished earlier than private learners in 24 rooms, later in two, and at the same endpoint in 22. The pooled reader was faster on average. The scrambled and fixed-sharing controls matched or slightly improved on the community's mean time. The improvement over isolation demonstrates access to complementary clues under this distribution. These runs provide no positive evidence for an extra speed benefit from the learned choice rule. Of the communicating arm's 1,556 successful slots, 998 used a clue traceable to another seat. Repeated hits on the same pair are included in that count. There were 401 distinct patches for this arm.

## A failed attempt that later helped

In calibration room 410025 (14 bits, minimum distance 6, weight 7), the starting codebook held 26 words. In round 34 seat 2 recorded word 2521 after its attempted exchange failed. Its companion was only four positions away. In round 36 seat 6 retrieved that word for a different candidate, 11090. Both conflicted only with 2515 in the starting book. The two replacements differed in six places, giving a valid 27-word book. The cold checker validated all 351 pairs. The private group finished its 288 attempts in this room with zero improvements. Seat numbers here start at one; the trace stores them starting at zero.

## Replay

From the root of the unpacked research archive, with Python 3.10 or newer:

```sh
python3 experiment/run.py --out replay_primary
python3 experiment/verify.py --out replay_primary
python3 experiment/calibrate.py --out replay_calibration
python3 experiment/verify.py --out replay_calibration
```

The main generator uses the historical two-action chooser implemented in ../lineage/controller.py. Its actions here are trying a fresh companion or revisiting a familiar blockage and retaining the new clue. Blocking, pairing, note routing and Hamming verification are the new domain adapter. The arms share a cap on Hamming work. In the calibration, the input compiler gifts every arm prior search work. A conventional program with direct access to the full compiled table could enumerate all pairs. The pooled adaptive reader receives the notes actually retained in its own trial.

PROTOCOL.md and calibration/PROTOCOL.md contain the separate frozen designs. The first experiment was completed before the calibration was designed. The SHA-256 files preserve the contents; they are local hashes without an external time authority. In each results directory, rooms.json contains full seed books. patches.json stores each distinct successful replacement as [removed word, first added word, second added word, first round, zero-based seat]. attempts.csv.gz records every attempt and the earlier seat and round of any reused clue. summary.json gives all outcomes and per-family summaries. verification.json records the separate check of every attempted outcome, clue provenance and complete resulting book. Replayed deterministic data are byte-comparable with the original outputs; wall times depend on the host.
