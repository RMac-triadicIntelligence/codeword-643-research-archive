"""Reconstruct the large affine component of Allen's code from its infrequent coordinate."""
import argparse
from pathlib import Path

def write_hex(path, values):
    path.write_text(''.join(f'{x:08X}\n' for x in sorted(values)))

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('seed', type=Path)
    parser.add_argument('original_core', type=Path)
    parser.add_argument('completed_core', type=Path)
    args = parser.parse_args()
    code = [int(line, 16) for line in args.seed.read_text().splitlines()]
    column_counts = [sum((x >> j) & 1 for x in code) for j in range(32)]
    low = column_counts.index(min(column_counts))
    original = [x for x in code if not (x >> low) & 1]
    basis = {}
    for word in original:
        difference = word ^ original[0]
        while difference:
            pivot = difference.bit_length() - 1
            if pivot not in basis:
                basis[pivot] = difference
                break
            difference ^= basis[pivot]
    span = [original[0]]
    for difference in basis.values():
        span += [x ^ difference for x in span]
    completed = [x for x in span if x.bit_count() == 15]
    if min((x ^ y).bit_count() for i,x in enumerate(completed) for y in completed[:i]) < 12:
        raise ValueError('affine slice is incompatible on this input')
    write_hex(args.original_core, original)
    write_hex(args.completed_core, completed)
    print(f'coordinate={low} retained={len(original)} affine_rank={len(basis)} completed={len(completed)}')

if __name__ == '__main__':
    main()
