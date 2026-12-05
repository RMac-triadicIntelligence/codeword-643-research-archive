#!/usr/bin/env python3
"""Test every possible improving exchange against the fixed 640-word seed with <=3 removals."""
from collections import Counter, defaultdict
from itertools import combinations
from math import comb
from pathlib import Path
from argparse import ArgumentParser
import hashlib
import json


def read_near(path, original):
    result = {}
    for line in path.read_text().splitlines():
        if not line.strip() or line.startswith("word"):
            continue
        word, *blockers = (int(h, 16) for h in line.split())
        if word in original:
            continue
        if word in result:
            raise ValueError(f"Duplicate near candidate {word:08x}")
        result[word] = tuple(sorted(blockers))
    return result


def canonical_digest(near):
    h = hashlib.sha256()
    for word, blockers in sorted(near.items()):
        h.update((" ".join(f"{item:08X}" for item in (word, *blockers))+"\n").encode("ascii"))
    return h.hexdigest()


def audit(original, near, k):
    """Index each possible new word under EVERY k-subset of old words that makes it available."""
    positions = {w: i for i, w in enumerate(sorted(original))}
    indexes = set(positions.values())
    groups = defaultdict(list)
    for w, blockers in near.items():
        if len(blockers) > k:
            continue
        required = tuple(positions[b] for b in blockers)
        if not required:
            raise ValueError("A zero-removal improvement exists; use it directly.")
        for extra in combinations(sorted(indexes.difference(required)), k - len(required)):
            group = sorted(required + extra)
            key = 0
            for index in group:
                key = (key << 10) + index
            groups[key].append(w)
    wide = 0
    winning = []
    first_large = None
    ordered_original = sorted(original)
    for key, new in groups.items():
        if len(new) <= k:
            continue
        wide += 1
        if first_large is None:
            indices = [(key >> (10 * shift)) & 1023 for shift in reversed(range(k))]
            first_large = {
                "removed": [f"{ordered_original[ix]:08X}" for ix in indices],
                "newly_available": [f"{w:08X}" for w in sorted(new)],
                "incompatible_pairs": [
                    [f"{a:08X}", f"{b:08X}", (a ^ b).bit_count()]
                    for a, b in combinations(sorted(new), 2) if (a & b).bit_count() >= 10
                ],
            }
        for additions in combinations(new, k+1):
            if all((a & b).bit_count() < 10 for a, b in combinations(additions, 2)):
                winning.append({"removed_indices_packed": key, "added": [f"{w:08X}" for w in additions]})
                break  # One witness suffices for this removal set.
    return {"removed": k, "possible_removal_sets": comb(len(original), k),
            "sets_enabling_any_new_word": len(groups),
            "sets_enabling_at_least_k_plus_one_words_before_pair_check": wide,
            "first_removal_set_before_pair_check": first_large,
            "winning_sets": len(winning), "first_witness": next(iter(winning), None)}


def main():
    parser = ArgumentParser()
    parser.add_argument("seed", type=Path)
    parser.add_argument("independent_near", type=Path)
    parser.add_argument("--other-near", type=Path)
    args = parser.parse_args()
    original = {int(x, 16) for x in args.seed.read_text().split()}
    near = read_near(args.independent_near, original)
    digest = canonical_digest(near)
    if args.other_near and near != read_near(args.other_near, original):
        raise SystemExit("Mismatch in new word identities or blocker sets.")
    report = {"seed_words": len(original), "canonical_near_sha256": digest,
              "counts_by_blocker_number": dict(sorted(Counter(map(len, near.values())).items())),
              "zero_removal_winners": sum(not blk for blk in near.values()),
              "matched_independent_other_file": bool(args.other_near),
              "trade_audit": [audit(original, near, k) for k in (1, 2, 3)]}
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
