"""Recover the full rare-coordinate affine weight-13 slice and its global catalog."""
import argparse
from pathlib import Path
import subprocess
import tempfile

def affine_weight_slice(book, weight):
    axis = 1 << min(range(32), key=lambda bit: sum((w >> bit) & 1 for w in book))
    observed = [w for w in book if not w & axis]
    origin = observed[0]
    vectors = {}
    for word in observed:
        vector = word ^ origin
        while vector:
            top = vector.bit_length() - 1
            if top not in vectors:
                vectors[top] = vector
                break
            vector ^= vectors[top]
    affine = [origin]
    for basis in vectors.values():
        affine += [x ^ basis for x in affine]
    return sorted(x for x in affine if x.bit_count() == weight)

p = argparse.ArgumentParser()
p.add_argument("seed", type=Path)
p.add_argument("core", type=Path)
p.add_argument("catalog", type=Path)
p.add_argument("--weight", type=int, default=13)
p.add_argument("--max-blockers", type=int, default=3)
p.add_argument("--whole-seed", action="store_true", help="use the exact supplied book instead of extending its rare-coordinate affine section")
a = p.parse_args()
words = [int(x, 16) for x in a.seed.read_text().split()]
core = sorted(words) if a.whole_seed else affine_weight_slice(words, a.weight)
a.core.write_text("".join(f"{word:08X}\n" for word in core))
root = Path(__file__).resolve().parents[2]
source = (root / "frontier/full_scan.cpp").read_text()
assert source.count("int remain=15-") == 1
source = source.replace("int remain=15-", f"int remain={a.weight}-")
assert 0 <= a.weight <= 16
with tempfile.TemporaryDirectory() as name:
    tmp = Path(name)
    (tmp / "scan.cpp").write_text(source)
    subprocess.run(["c++", "-O3", "-march=native", "-fopenmp", "-std=c++20", str(tmp / "scan.cpp"), "-o", str(tmp / "scan")], check=True)
    subprocess.run([str(tmp / "scan"), str(a.core), str(a.max_blockers), str(a.catalog)], check=True)
