#!/usr/bin/env python3
"""Check an explicit constant-weight binary code with only the Python standard library."""
import argparse
import hashlib
import json
import re
from collections import Counter
from itertools import combinations
from pathlib import Path


def read_words(path, length):
    words = []
    for line_number, raw in enumerate(Path(path).read_text(encoding="ascii").splitlines(), 1):
        token = raw.strip()
        if not token or token.startswith("#") or token == "$BASE=16":
            continue
        if not re.fullmatch(r"[0-9a-fA-F]+", token) or len(token) > (length + 3) // 4:
            raise ValueError(f"{path}:{line_number}: expected one hexadecimal word")
        words.append(int(token, 16))
    return words


def check(words, length, distance, weight, expected=None):
    if length < 1 or not 0 <= weight <= length or not 0 <= distance <= length:
        raise ValueError("invalid code parameters")
    if not words or (expected is not None and len(words) != expected):
        raise ValueError(f"unexpected codebook size {len(words)}")
    if len(set(words)) != len(words):
        raise ValueError("duplicate word")
    for word in words:
        if word < 0 or word.bit_length() > length or word.bit_count() != weight:
            raise ValueError(f"incorrect width or weight at word {word:x}")
    distances = Counter()
    for left, right in combinations(words, 2):
        observed = (left ^ right).bit_count()
        if observed < distance:
            raise ValueError(f"incompatible words {left:x}, {right:x}: distance {observed}")
        distances[observed] += 1
    canonical = "".join(f"{w:0{(length + 3) // 4}X}\n" for w in sorted(words))
    return dict(length=length, weight=weight, required_distance=distance, size=len(words),
                checked_pairs=sum(distances.values()), minimum_distance=min(distances, default=None),
                distance_histogram=dict(sorted(distances.items())),
                canonical_sorted_hex_sha256=hashlib.sha256(canonical.encode("ascii")).hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path", type=Path)
    parser.add_argument("--length", type=int, default=32)
    parser.add_argument("--distance", type=int, default=12)
    parser.add_argument("--weight", type=int, default=15)
    parser.add_argument("--expected", type=int)
    args = parser.parse_args()
    try:
        report = check(read_words(args.path, args.length), args.length, args.distance,
                       args.weight, args.expected)
    except (ValueError, OSError) as exc:
        parser.exit(1, f"FAIL: {exc}\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
