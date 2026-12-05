"""Derive the order-five stabilizer of a constant-weight translated BCH core."""
import argparse, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'structure'))
from orbit_classes import permute, reduced, multiply
from core_cosets import rref_basis
def generator(words):
    axis=min(range(32),key=lambda i: sum((w>>i)&1 for w in words))
    core={w for w in words if not (w>>axis&1)}
    maps=set()
    for modulus in range(33,64,2):
        for scale in range(1,32):
            vals=[multiply(i^axis,scale,modulus) for i in range(32)]
            for p in range(5):
                maps.add(tuple(x^axis for x in vals))
                vals=[multiply(x,x,modulus) for x in vals]
    for m in sorted(maps):
        if len(set(m))<32 or m==tuple(range(32)):continue
        if all(permute(x,m) in core for x in core):
            x=tuple(range(32))
            for _ in range(5): x=tuple(m[i] for i in x)
            if x==tuple(range(32)):return m
    raise ValueError('no stabilizer')
if __name__=='__main__':
    words=[int(x,16) for x in Path(sys.argv[1]).read_text().split()]
    print(*generator(words))
