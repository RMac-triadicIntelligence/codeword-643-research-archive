"""Find a positive exchange with at most K removals using connected blocker sets.

Two candidate blocks are neighbors when they exclude a common incumbent. Any
compatible collection with positive gain has a connected component of positive
gain. Thus testing connected unions suffices even when the whole move need not
be connected. For a fixed union test compatibility among ALL eligible additions.
"""
import argparse
import itertools
import json
from collections import Counter, defaultdict
from pathlib import Path

def compatible(words, target):
    if len(words) < target:
        return None
    if target == 0:
        return []
    for index, word in enumerate(words[:len(words) - target + 1]):
        rest = [other for other in words[index+1:] if (word ^ other).bit_count() >= 12]
        ans = compatible(rest, target-1)
        if ans is not None:
            return [word, *ans]
    return None


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("seed", type=Path)
    p.add_argument("near", type=Path)
    p.add_argument("limit", type=int, choices=range(1, 8))
    p.add_argument("output", type=Path)
    a = p.parse_args()
    base = {int(x, 16) for x in a.seed.read_text().split()}
    groups = defaultdict(list)
    with a.near.open() as source:
        next(source)
        for line in source:
            word, *blocked = (int(s, 16) for s in line.split())
            if word not in base and len(blocked) <= a.limit:
                groups[tuple(sorted(blocked))].append(word)
    # Index intersections needed for adding any group that strictly grows the union.
    # Disjoint sets never have to be merged because positive components can be tested alone.
    index = defaultdict(list)
    for support in groups:
        for keep in range(1, len(support)):
            for subset in itertools.combinations(support, keep):
                index[len(support), subset].append(support)
    by_size = [set() for _ in range(a.limit + 1)]
    by_size[0].add(())
    for support in groups:
        by_size[len(support)].add(support)
    examined, possible, gains = Counter(), Counter(), []
    for k, layer in enumerate(by_size):
        for union in layer:
            examined[k] += 1
            candidates = [word for count in range(k + 1) for sub in itertools.combinations(union, count)
                          for word in groups.get(sub, ())]
            if len(candidates) > k:
                possible[k] += 1
                added = compatible(candidates, k + 1)
                if added:
                    gains.append(dict(remove=[f"{word:08X}" for word in union],
                                      add=[f"{word:08X}" for word in added]))
            if k == a.limit:
                continue
            for size in range(2, a.limit + 1):
                min_overlap = max(1, k + size - a.limit)
                if min_overlap >= size or min_overlap > k:
                    continue
                for subset in itertools.combinations(union, min_overlap):
                    for other in index.get((size, subset), ()):
                        joined = tuple(sorted(set(union).union(other)))
                        if len(joined) > k:
                            by_size[len(joined)].add(joined)
    gains.sort(key=lambda gain:(len(gain['remove']), gain['remove']))
    report = dict(seed_size=len(base),max_removed=a.limit,
                  connected_unions_checked=dict(sorted(examined.items())),
                  unions_with_more_candidates_than_blockers=dict(sorted(possible.items())),
                  improving_connected_removal_sets=len(gains), example_per_positive_set=gains)
    a.output.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({k:v for k,v in report.items() if k != "example_per_positive_set"}))

if __name__ == "__main__":
    main()
