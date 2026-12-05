#!/usr/bin/env python3
"""Enumerate exchanges involving up to three incumbent removals, over the ENTIRE word universe.

For k<=3, any improving set contains either a word with k blockers (fixing the
whole removal set), two smaller blocker sets with union k, or only mutually
disjoint singletons. Enumerating unions of up to k known blocker sets covers
each possibility, including a smaller realized union than the permitted k.
"""
import argparse
import itertools
import json
from collections import Counter, defaultdict
from pathlib import Path

def parse(seed, near):
    base = {int(s, 16) for s in seed.read_text().split()}
    groups = defaultdict(list)
    seen = set()
    with near.open() as f:
        next(f)
        for line in f:
            candidate, *blockers = [int(x, 16) for x in line.split()]
            if candidate in base or len(blockers) > 3:
                continue
            if candidate in seen or any(b not in base for b in blockers):
                raise ValueError("invalid scan")
            seen.add(candidate)
            literal = frozenset(x for x in base if (x ^ candidate).bit_count() < 12)
            if literal != frozenset(blockers):
                raise ValueError("scan blocker list disagrees")
            groups[literal].append(candidate)
    return base, groups


def changes(groups, budget):
    supports = {frozenset()}
    for size in range(1, budget + 1):
        for support in (g for g in groups if len(g) == size):
            supports.update(previous | support for previous in list(supports) if len(previous | support) <= budget)
    return supports


def compatible_subset(words, required):
    for selected in itertools.combinations(words, required):
        if all((x ^ y).bit_count() >= 12 for x, y in itertools.combinations(selected, 2)):
            return selected
    return ()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("seed", type=Path)
    p.add_argument("near", type=Path)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args()
    base, groups = parse(args.seed, args.near)
    supports = sorted(changes(groups, 3), key=lambda s:(len(s), sorted(s)))
    counts = Counter()
    improvements = []
    for removed in supports:
        counts[len(removed)] += 1
        candidates = [x for k in range(len(removed) + 1)
                      for subset in itertools.combinations(removed, k)
                      for x in groups.get(frozenset(subset), [])]
        add = compatible_subset(candidates, len(removed) + 1)
        if add:
            hx = lambda w: f"{w:08X}"
            improvements.append(dict(removed=[hx(w) for w in sorted(removed)], added=[hx(w) for w in add]))
    report = dict(seed_size=len(base),max_removed=3,
                  realized_blocker_unions_checked=dict(sorted(counts.items())),
                  improving_removal_sets=len(improvements), improvements=improvements)
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({k:v for k,v in report.items() if k!="improvements"}))

if __name__ == "__main__":
    main()
