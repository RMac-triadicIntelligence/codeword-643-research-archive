"""Screen every translate of the linear core for the size of its weight-15 slice.

Write a reproducible sample with the same distinguished zero coordinate as the
Allen core, for separate local search. Requires NumPy. No network is used.
"""
import argparse
import json
from math import comb
from pathlib import Path
import random

import numpy as np


def rref_basis(words):
    rows = {}
    for v in words:
        while v:
            i = v.bit_length() - 1
            if i not in rows:
                rows[i] = v
                break
            v ^= rows[i]
    for i in sorted(rows):
        for j in rows:
            if j > i and rows[j] & (1 << i):
                rows[j] ^= rows[i]
    return rows


def enumerate_span(generators):
    span = np.zeros(1 << len(generators), dtype=np.uint32)
    for i, generator in enumerate(generators):
        n = 1 << i
        span[n:2*n] = span[:n] ^ generator
    return span


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input', type=Path)
    parser.add_argument('destination', type=Path)
    parser.add_argument('--sample', type=int, default=12)
    parser.add_argument('--seed', type=int, default=87)
    args = parser.parse_args()
    args.destination.mkdir(parents=True, exist_ok=True)
    words = [int(x, 16) for x in args.input.read_text().split()]
    bit = min(range(32), key=lambda i: sum((w >> i) & 1 for w in words))
    core = [w for w in words if not w & (1 << bit)]
    rows = rref_basis([w ^ core[0] for w in core] + [0xffffffff])
    free_bits = [i for i in range(32) if i not in rows]
    assert len(rows) == 11 and len(free_bits) == 21
    dual_basis = [(1 << i) | sum(1 << j for j, v in rows.items() if v & (1 << i)) for i in free_bits]
    dual_words = enumerate_span(dual_basis)
    byte_weights = np.array([i.bit_count() for i in range(256)], dtype=np.int64)
    weights = byte_weights[dual_words.view(np.uint8).reshape(-1, 4)].sum(axis=1)
    # The Fourier transform of the weight-15 shell is the degree-15 Krawtchouk polynomial.
    krawtchouk = np.array([sum((-1)**j * comb(k, j) * comb(32-k, 15-j)
                              for j in range(16) if j <= k and 15-j <= 32-k) for k in range(33)])
    values = krawtchouk[weights]
    for i in range(len(free_bits)):
        block = values.reshape(-1, 2, 1 << i)
        left = block[:, 0].copy()
        block[:, 0] += block[:, 1]
        block[:, 1] = left - block[:, 1]
    assert np.all(values % len(values) == 0)
    values //= len(values)
    assert int(values.sum()) == comb(32, 15)
    sizes, totals = np.unique(values, return_counts=True)
    print(json.dumps({'dimension': 11, 'cosets': len(values), 'max_size': int(sizes[-1]),
                      'maximum_attained': int(totals[-1]),
                      'histogram': {str(k): int(v) for k, v in zip(sizes, totals)}}, indent=2))
    section = enumerate_span(list(rows.values()))
    max_syndromes = np.flatnonzero(values == sizes[-1]).tolist()
    random.Random(args.seed).shuffle(max_syndromes)
    count = 0
    for syndrome in max_syndromes:
        shift = sum(1 << b for j, b in enumerate(free_bits) if syndrome & (1 << j))
        coset = section ^ shift
        weights = byte_weights[coset.view(np.uint8).reshape(-1, 4)].sum(axis=1)
        selected = coset[weights == 15]
        assert len(selected) == sizes[-1]
        if np.any(selected & (1 << bit)):
            continue
        filename = args.destination / f'core_{count:02d}.hex'
        filename.write_text(''.join(f'{word:08X}\n' for word in np.sort(selected)))
        count += 1
        if count == args.sample:
            break
    if count != args.sample:
        raise ValueError('Fewer distinct core patterns than requested')


if __name__ == '__main__':
    main()
