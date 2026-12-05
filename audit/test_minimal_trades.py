#!/usr/bin/env python3
"""Compare the C++ minimal-gain solver to a brute-force search on small synthetic blocker tables."""
from itertools import combinations
from pathlib import Path
import random
import re
import subprocess
import sys
import tempfile


def brute(entries, limit):
    # Every valid set of k+1 additions contains a valid choice of exactly k+1.
    for added_count in range(1, limit + 2):
        for picked in combinations(entries, added_count):
            blocked = set().union(*(b for _, b in picked))
            if len(blocked) >= len(picked) or len(blocked) > limit:
                continue
            if all((a[0]^b[0]).bit_count() >= 12 for a,b in combinations(picked,2)):
                return True
    return False


def main():
    binary = Path(sys.argv[1]).resolve()
    root = Path(__file__).resolve().parent.parent
    base = [int(s,16) for s in (root/"data"/"seed640.hex").read_text().split()]
    rng = random.Random(20261205)
    fixtures = []
    # Exactly k removals are required for gain: all k+1 words need the same k blockers.
    for k in range(1,8):
        fixtures.append([(base[i],set(range(k))) for i in range(k+1)])
    # A free addition; no other word or blocker is necessary.
    fixtures.append([(base[0],set())])
    # Random blocker incidence, mixing mutually compatible and incompatible candidate pairs.
    for _ in range(40):
        candidates = rng.sample(base, 7)
        candidates += [candidates[i] ^ (1 << rng.randrange(32)) for i in range(3)]
        fixtures.append([(w,set(rng.sample(range(7),rng.randint(1,4)))) for w in candidates])
    n_positive = n_negative = 0
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)/"graph.tsv"
        for fixture in fixtures:
            path.write_text(''.join(" ".join([f"{w:08X}", *[f"{b:08X}" for b in sorted(block)]])+"\n"
                                    for w,block in fixture))
            raw = subprocess.check_output([binary,path,"7"],text=True)
            actual = {int(k): ans=="YES" for k, ans in re.findall(r"limit (\d+).*?gain (YES|NO)",raw)}
            for k in range(1,8):
                expected = brute(fixture,k)
                if actual.get(k) != expected:
                    raise RuntimeError(f"divergence on {fixture=} {k=} {expected=} {actual=}")
                n_positive += expected
                n_negative += not expected
    print(f"{len(fixtures)} synthetic blocker tables, {n_positive+n_negative} exact comparisons: "
          f"{n_positive} positive and {n_negative} negative cases matched brute force.")


if __name__ == "__main__":
    main()
