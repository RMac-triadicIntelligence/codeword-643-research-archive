"""Construct and check 441 length-32, weight-13 words with distance at least 12.

The 440-word starting construction is credited to Dot in the supplied
screenshot. The final exchange removes nine words and adds ten.
Run with Python 3.10+; use --hex to print the sorted book.
"""
import argparse
from hashlib import sha256
from itertools import combinations

def orbit(word):
    """Rotate the five low six-bit blocks; keep the upper two bits fixed."""
    for _ in range(5):
        yield word
        upper = word & 0xC0000000
        word = upper | ((word & 0x00FFFFFF) << 6) | ((word & 0x3FFFFFFF) >> 24)

def hexwords(line):
    return {int(token, 16) for token in line.split()}

def construct():
    span = {0}
    for seed in (0x0088E96E, 0x400C31B7):
        for generator in orbit(seed):
            span |= {w ^ generator for w in span}
    affine = (w ^ 0x08208208 for w in span)
    code = {w for w in affine if w.bit_count() == 13}
    code.difference_update(orbit(0x046CB549))
    for representative in hexwords("""
        80170775 805D921B 8293514B 834922D5 8820DF0B
        8890A3D3 90DE0C2A C0183F32 C652442D
    """):
        code.update(orbit(representative))
    removed = hexwords("""
        215C54A9 224B151D 230E6AA4 2A9230E6 5486B30C
        70E43096 A0C2A437 AA437830 E442D194
    """)
    inserted = hexwords("""
        87467A04 949E3301 A0CAA0E6 A8107467 A94459A1
        AA0E6832 AE431584 C4C4B116 E00B11B9 F2A40817
    """)
    if len(code) != 440 or not removed <= code or inserted & code:
        raise ValueError("starting book or exchange differs")
    return sorted(code.difference(removed).union(inserted))

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--hex", action="store_true")
    a = p.parse_args()
    words = construct()
    if len(words) != 441 or len(words) != len(set(words)):
        raise ValueError("size or uniqueness check failed")
    if any(w >= (1 << 32) or w < 0 or w.bit_count() != 13 for w in words):
        raise ValueError("length or weight check failed")
    histogram = {}
    for x, y in combinations(words, 2):
        d = (x ^ y).bit_count()
        histogram[d] = histogram.get(d, 0) + 1
    if sum(histogram.values()) != 97020 or min(histogram) != 12:
        raise ValueError("distance check failed")
    output = "".join(f"{w:08X}\n" for w in words)
    if a.hex:
        print(output, end="")
    else:
        print("441 distinct words of length 32 and weight 13")
        print("97,020 pairs checked; minimum distance 12")
        print("Distance counts:", sorted(histogram.items()))
        print("SHA-256:", sha256(output.encode("ascii")).hexdigest())
