#!/usr/bin/env python3
"""Verify the accompanying constant-weight binary code using standard Python only."""
import argparse
import hashlib
import itertools
import re
import sys
from collections import Counter
from pathlib import Path

SIZE = 642
EXPECTED_HASHES = {"3a1bbb3c021acc9d922ee1edbf05006fec6dc074a0025284b89d48657266a576", "b6700402253fd389c7b2cc93babfb547a40f53a532aa48b2ac623a8ac06b35ad"}
DEFAULT_FILE = Path(__file__).with_name("codewords.hex")

def verify(path):
    lines = path.read_text(encoding="ascii").splitlines()
    if len(lines) != SIZE or any(re.fullmatch(r"[0-9A-Fa-f]{8}", w) is None for w in lines):
        sys.exit(f"FAIL: expected {SIZE} lines, each with exactly eight hex digits")
    words = [int(w, 16) for w in lines]
    if len(set(words)) != SIZE or any(w.bit_count() != 15 for w in words):
        sys.exit("FAIL: duplicate word or incorrect weight")
    # Verify once via XOR and again via intersection of sets of coordinates.
    positions = [frozenset(i for i in range(32) if w & (1 << i)) for w in words]
    distances = Counter()
    for i, j in itertools.combinations(range(SIZE), 2):
        distance = (words[i] ^ words[j]).bit_count()
        overlap_distance = 30 - 2 * len(positions[i] & positions[j])
        if distance != overlap_distance or distance < 12:
            sys.exit(f"FAIL: incompatible pair or checker disagreement at lines {i+1} and {j+1}")
        distances[distance] += 1
    canonical = "".join(f"{w:08X}\n" for w in sorted(words)).encode("ascii")
    fingerprint = hashlib.sha256(canonical).hexdigest()
    if fingerprint not in EXPECTED_HASHES:
        sys.exit(f"The list is mathematically valid, but differs from the packaged witness: {fingerprint}")
    print(f"{path.name} — PASS: {SIZE} distinct 32-bit words, each with exactly 15 ones.")
    print(f"All {sum(distances.values()):,} pairs checked twice. Minimum Hamming distance {min(distances)}.")
    print("Pair counts by distance:", dict(sorted(distances.items())))
    print("Canonical SHA-256:", fingerprint)
    print(f"Verified lower bound: A(32,12,15) >= {SIZE}.")

    return (fingerprint, distances)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("word_list", nargs="?", type=Path)
    args = parser.parse_args()
    if args.word_list:
        verify(args.word_list)
        return
    a, b = verify(DEFAULT_FILE), verify(DEFAULT_FILE.with_name("second_codewords.hex"))
    if {a[0], b[0]} != EXPECTED_HASHES or a[1] == b[1]:
        sys.exit("FAIL: expected two inequivalent released witnesses")
    print("The pair-distance histograms differ. The two constructions are inequivalent under any Hamming isometry.")

if __name__ == "__main__":
    main()
