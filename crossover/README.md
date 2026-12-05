# Exact two-parent recombination

The search evaluated 11,026 parent pairs beginning with 119 distinct, verified input books. Their sizes ranged from 633 to 642, with three distinct parents already at 642. The best final size was 642. One recombinant improved upon both parents. Two 638-word pools shared 605 words; among their 671 distinct words, a matching of 32 conflicts bounds any compatible subset by 639. The solver produced all 639 words. This was pair 646 (zero-based trial labels `r102_006` and `r102_028`). The improvement is specific to that pair of inputs.

An input pair has no within-parent conflicts. Set aside words appearing in both parents, which are compatible with the entire union. Draw an edge between exclusive words on opposite sides whenever their Hamming distance is below 12. Each edge in a matching needs its own omitted endpoint, so a matching with M edges permits at most |union|−M retained words. Hopcroft–Karp finds a maximum matching. Alternating-path reachability produces a compatible selection meeting its upper bound. The checks in the code verify that the matching edges exist and share no endpoints, that the selection is feasible, and that its size attains the stated bound for every evaluated pair. A 144-case synthetic test also compared this algorithm with direct exhaustive subset enumeration.

Early pairs covered every distinct pair of the 119 frozen inputs. After each round, up to 24 new high-scoring, distinct hybrids entered a further round. The deterministic pseudorandom seed breaks retention ties and chooses left/right orientation. Three rounds evaluated 7,021, 3,132 and 873 pairs. Perfectly balanced components can have more than one optimal cover. This procedure retained selected maximizing hybrids and therefore does not exhaust every possible descendant. The best input remains the fallback even if recombination yields no gain.

The parent population includes the published constructions, structurally generated offspring, 40 single-epoch search samples on alternate core 102, and checkpoints from two guided or wide local searches starting from the 641-word alternate. The latter used seeds 9211 (85 epochs, 530 rounds) and 9212 (75 epochs, 400 rounds). Snapshots were collected at even epochs within one word of the running best. The compact deltas and canonical SHA-256 in `parents.json` are sufficient to reconstruct every exact input independently of its generating run. Shared codebooks at different input paths were deduplicated. The structural experiments are separate from the matched sharing trials.

Run these from the package root with Python 3.10+:

```sh
python3 crossover/crossover.py selftest
python3 crossover/crossover.py run crossover/parents.json replay_crossover
cmp replay_crossover/results.json crossover/results.json
cmp replay_crossover/strict_witness.hex crossover/strict_witness.hex
cmp replay_crossover/best.hex crossover/best.hex
```

The replay fully validates every input. It stores the first strict improvement, the best overall codebook, maximum-matching and union counts, source hashes, score distributions, and fallback provenance. The experiment used no solver dependencies beyond the standard library.
