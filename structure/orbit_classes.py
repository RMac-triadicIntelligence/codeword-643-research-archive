"""Group maximal core slices by explicitly checked coordinate permutations."""
import argparse
from pathlib import Path

from core_cosets import rref_basis


def reduced(value, rows):
    for j in sorted(rows, reverse=True):
        if (value >> j) & 1:
            value ^= rows[j]
    return value


def multiply(a, b, modulus):
    result = 0
    while b:
        if b & 1:
            result ^= a
        a <<= 1
        if a >= 32:
            a ^= modulus
        b >>= 1
    return result


def permute(word, mapping):
    return sum(1 << image for j, image in enumerate(mapping) if word & (1 << j))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('seed', type=Path)
    parser.add_argument('cores', type=Path)
    args = parser.parse_args()
    words = [int(x, 16) for x in args.seed.read_text().split()]
    axis = min(range(32), key=lambda i: sum((w >> i) & 1 for w in words))
    core = [w for w in words if not w & (1 << axis)]
    rows = rref_basis([w ^ core[0] for w in core] + [0xffffffff])
    candidates = set()
    for modulus in range(33, 64, 2):
        for scale in range(1, 32):
            values = [multiply(i ^ axis, scale, modulus) for i in range(32)]
            for _ in range(5):
                candidates.add(tuple(x ^ axis for x in values))
                values = [multiply(x, x, modulus) for x in values]
    maps = [v for v in candidates if len(set(v)) == 32 and
            all(reduced(permute(row, v), rows) == 0 for row in rows.values())]
    # Closure and bijectivity make these a finite group of coordinate permutations.
    group = set(maps)
    assert len(group) == 155 and all(tuple(v[w[j]] for j in range(32)) in group
                                     for v in maps for w in maps)
    files = sorted(args.cores.glob('core_*.hex'))
    cosets = {reduced(int(p.read_text().splitlines()[0], 16), rows): p for p in files}
    assert len(cosets) == len(files) == 527
    seen = set()
    for shift, filename in cosets.items():
        if shift in seen:
            continue
        orbit = {reduced(permute(shift, v), rows) for v in maps}
        assert not (orbit & seen) and orbit <= cosets.keys()
        seen.update(orbit)
        print(filename.name, len(orbit))
    assert len(seen) == len(cosets)


if __name__ == '__main__':
    main()
