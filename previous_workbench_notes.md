# Six-member codeword workbench

**Research direction and original Memory to Contemplation work: Rusty Williams McMurray.**  
Built and run December 5, 2026. An offline research workbench for the binary constant-weight code problem A(32,12,15).

## The mathematical result

**The strongest construction contains 642 codewords.** The complete list, two-method Python verifier, pair-distance histogram and digest are in `certificate/`. All 205,761 pairs pass the minimum distance requirement of 12. Each distinct 32-bit word has exactly fifteen ones. This proves **A(32,12,15) ≥ 642**. The construction exceeds the screenshot’s 641 and the 640 listed in Brouwer’s table at retrieval. Priority and optimality remain open.

The successful search used the structure in Aleksander Allen’s starting book. It extracted a family of compatible words, shifted that family to a different position, then selectively removed words that blocked promising additions. One shift supplied a 572-word starting core. The structural solver built it into an alternate 640, then reached 641 and 642. Two independent search branches produced inequivalent 642-word books. They share 639 words. One has 57,424 pairs at distance 12 and the other has 57,330, which proves no distance-preserving transformation can turn one into the other. Three of five follow-up searches from the archived 641 reached 642. The exact replay of the first witness took 118,200 local refinement rounds after identifying the alternate core. The wider structural exploration used 1,313,310 refinement rounds. The two 641-word witnesses also have different distance histograms. `structure/README.md` gives the winning parameters and complete reconstruction steps. The six-member trials below measure how much information-sharing helped on their own terms. The strongest construction came from this separate search.

Fingerprint of the released 642: `3a1bbb3c021acc9d922ee1edbf05006fec6dc074a0025284b89d48657266a576`.

## What happened

Six searchers successfully combined two individually failed candidates to improve a real codebook. The fixed-routing community rediscovered that exchange in three of sixteen trials; the six independent searchers missed it in all sixteen. When every retained clue was visible to one pooled reader, the reader found the same improvement more often. The historical learner also produced verifiable improvements on the real 630-word starting code. The controls show how much of the result can be explained by access to other members’ observations.

In one trial, member 2 saw EA8F1198 at observation 620. At observation 927, member 3 saw CB86A4B4. Each was eight positions away from C98F1CB0, four positions too close; each fit every other word. The two new words were exactly twelve positions apart. Drop their common blocker and both fit. No other member had previously seen the earlier clue when the exchange occurred. The resulting book has 631 words. The known public 633 patch contains both additions; its contents were excluded from the 630 search inputs. This is a reproducible rediscovery.

## What was learned and what was supplied

The six members run Rusty’s December 3 two-action decision rule in the direct transfer and smaller-room experiments. Each action retrieves five nearby past observations and uses their success record. The original implementation and receipts were used to validate this port on 4,608 historical training choices and 5,184 held-out choices. This port supplies experience-based decisions. We supplied the mathematical moves, Hamming checker, possible communication paths, state features, and access to a candidate generator. On the full target the generator precomputes promising failed candidates from the starting construction’s affine span. Its work is reported separately. Six processes need no language model, network, or API key to reproduce these results; the programs simulate their decisions offline.

The fixed-routing experiment tests the information mechanism independently of the learner. Its rule retrieves records by the word that blocked a candidate, and keeps the seed fixed across each trial. In the direct transfer the historical chooser decides between a local trial and consulting the offered notebook, with publication/contemplation behavior specified in transfer/PROTOCOL.md. Search attempts and distance-check budgets match within each comparison. Clue access, indexing, controller cost and elapsed CPU time can differ. Trials reuse three public constructions on one problem; the 633 starting book is itself a patch of 630. Counts of successful runs are descriptive.

## Results on the public 32-bit problem

The number in each cell is runs finding a valid gain. A run compares the best result from all six members with the best from the corresponding control. An improved book earns its score after an independent all-pairs check. Results in different rows use different frozen protocols and different observation streams.

| Starting book and protocol | Six private | Six communicating | Pooled reader |
|---|---:|---:|---:|
| 630, fixed routing and uniform draws from indexed near misses | 0/16 | 3/16 | 6/16 |
| 633, same protocol | 0/16 | 0/16 | 0/16 |
| 640, same protocol | 0/16 | 0/16 | 0/16 |
| 630, historical chooser, sampling each blocker count equally | 12/12 | 12/12 | 12/12 |
| 633, same historical chooser protocol | 0/12 | 0/12 | 0/12 |
| 640, same historical chooser protocol | 0/12 | 0/12 | 0/12 |

On 630, all five direct-transfer arms topped out at 631. The intact community reached its first gain after a mean 392.83 proposals, compared with 456.58 for six private learners, 302.58 for the pooled reader, 392.83 for scrambled peer context, and 407.67 for fixed alternation. The primary outcome, best verified size, tied across all twelve runs. The setup deliberately samples sparse blocker classes more frequently than their natural occurrence. The different success counts between the two full-target protocols cannot be attributed to adding the historical chooser alone.

## Two tests on fresh smaller problems

On 48 random greedy-maximal codebooks, all five arms improved the same 5/48, at precisely the same first-success rounds. In a separate exploratory test, we split genuine singly blocked candidates across the members and had members consider a common blocker. Candidates were selected without consulting whether they fit each other. On 48 fresh rooms the sharing arm improved 48, private learners 44, and the pooled reader 48. Mean proposal slots to first gain were 35.125, 72.25 and 29.25 respectively; fixed sharing used 34.625 and shuffled-context sharing 35.125. The conditions were designed to make useful clues available to different members. The original open search and this deliberate opportunity test answer different questions.

Both small experiments used the same search budgets across conditions; the complete raw dataset contains 138,240 proposed exchanges. The separate verifier rechecked every one, plus the final books and dated peer receipts. The most direct support is for retaining complementary evidence about the same blockage. A distinctive speed advantage from contextual contemplation remains unestablished.

## Recombining whole codebooks

An exploratory exact crossover took two valid parent books at a time and solved for the largest valid subset of their union. Across 11,026 pairings of inputs and descendants, two 638-word parents yielded a certified 639-word child. The highest size remained 642, already present in the initial parent pool. A further centralized integer optimization on 17 unions, including one with 117 parents, also ended at 642. Eight bounded optimization runs timed out and carry no infeasibility verdict. Code, populations, assumptions, and results are in crossover/ and multiparent/.

## Why directly adding a word to Allen’s book failed

Two independent programs examined all 565,722,720 possible weight-15 words and agreed on the identities of all 78,405 external candidates with at most seven blockers. A word is blocked when it comes within 11 positions of one of the originals (in this constant-weight problem distances are even). None of the 565 million could simply be appended. Two different exchange algorithms ruled out every positive trade that removes up to seven of Allen’s words. A further complete single-solver check ruled out eight. Therefore every larger codebook must omit at least nine of the words in Allen’s particular list. Whether nine removals suffice is open in this package. These counts apply to the fixed Allen seed in its given coordinates.

This is an exact result about one neighborhood. A search can still move sideways or temporarily lose words, or it can change the starting structure entirely. The separate structural solver took the latter route.

## Start here

Unzip the archive and run these commands from its root. The certificate and quick check use Python 3.10+ and its standard library. The run was tested with Linux, Python 3.12.16 and GCC 14.2. Replaying the structural core spectrum uses NumPy. C++ replays require a compiler, and shell replays use Bash. The archived data and verification run offline.

| Goal | Command or location |
|---|---|
| Certify the strongest construction independently | `python3 certificate/verify.py` |
| Check the archive, historical choices, smaller-room traces and full constructions | `python3 workbench.py verify` |
| Rebuild the small primary and separate calibration runs | `python3 workbench.py small` |
| Rebuild the 144 fixed-routing real-code trials | `python3 workbench.py target` |
| Rerun the 180 historical-chooser trials on the real problem | `bash transfer/replay.sh` |
| Replay the held-out alternate 640 in the fixed-routing study | `bash target/alternate/replay.sh` |
| Regenerate both full-space inventories and the seven-removal decision | `python3 workbench.py landscape --workers 3` (OpenMP), or omit the option for a single worker |
| Independently reproduce the eight-removal result | `audit/README.md`, extended check |
| Regenerate the structural search and the largest construction | `structure/README.md` |
| Inspect the two-candidate peer handoff | `target/results/peer_trace630.json`, trial 4 |
| Try an independently discovered local-search path from the public 630 seed to 634 | `frontier/README.md` |
| Read the post hoc check joining compatible gains from a single historical-chooser trial | `transfer/README.md` |

The affine-span and structural searches are more narrowly scoped than the complete 565-million-word scan. The full scan evaluated individual conflicts against a fixed book and the bounded exchanges specified in the proofs. It did not enumerate every possible codebook. SHA256SUMS records the complete release. The frozen local protocols are included for inspection; their checksums have no external timestamp authority.

## Sources and credits

Research program and direction: Rusty Williams McMurray. Computational workbench and construction search built with ChatGPT. Public seeds are credited to Drake Stapleton, William Echols and his Dot, and Aleksander Allen. The 641 in the screenshot is a reported size; its underlying list was unavailable to us. The archive contains no assertion of equivalence to that code or first-in-the-world priority. [Brouwer’s public table](https://aeb.win.tue.nl/codes/Andw.html#d12) · [Echols’s account and patch](https://echo.ls/dots-cwc/) · [December 3 research archive](https://chatgpt.com/library?file_id=libfile_fde3_f-67f92f97730c8191ae6b159bdc83917c_ed3bfbf840cc8191949962c41ea8a863&account_id=personal)
