"""Subtract a frozen code from a particular parent and verify each frozen word."""
import sys
from pathlib import Path
from orient import load,emit
p=Path(__file__).resolve().parent
f=load(p/'common.hex');initial=load(p/'parents/p0000.hex')
assert f<=initial
emit(p/'seed_part.hex',initial-f)
emit(p/'union_part.hex',load(p/'union.hex')-f)
if len(sys.argv)>1:
    for path in map(Path,sys.argv[1:]):
        words=f|load(path)
        assert all(w.bit_count()==15 for w in words)
        ls=sorted(words);assert all((w^v).bit_count()>=12 for i,w in enumerate(ls) for v in ls[:i])
        emit(p/f'assembled_{len(words)}.hex',words)
