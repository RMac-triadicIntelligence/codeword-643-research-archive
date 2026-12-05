"""Verify each saved orbit-search witness by checking its distinct words and all pair distances."""
import argparse
import hashlib
import json
from collections import Counter
from itertools import combinations
from pathlib import Path
from screenshot import C13,C15,D,orbit
HERE=Path(__file__).resolve().parent

def run(path, weight):
    raw=path.read_bytes()
    words=[int(token,16) for token in raw.split()]
    if len(words)!=len(set(words)) or any(not 0<=x<2**32 or x.bit_count()!=weight for x in words):
        raise ValueError(f'{path} has invalid words')
    # Verify every pair without relying on the search's SIMD facilities, orbit assumptions or clique graph.
    distances=Counter((a^b).bit_count() for a,b in combinations(words,2))
    if distances and min(distances)<12:raise ValueError(f'{path} has a conflicting pair')
    return dict(file=str(path.relative_to(HERE)),words=len(words),weight=weight,pairs=sum(distances.values()),minimum=min(distances),sha256=hashlib.sha256(raw).hexdigest())

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path)
    path=p.parse_args().output
    witnesses={HERE/'dot_w15.hex',HERE/'dot_w13.hex',HERE/'dot_core572.hex'}
    for folder in ('coset','coset2','walk','walk2','nearby','broken','unrestricted','alternate'):
        for item in (HERE/folder).rglob('*.hex'):
            if item.name in ('core.hex','seed.hex') or item.name.startswith(('control_','orbit_','walk_','equal_','plateau_','near_','core_','exact_','broken_')):
                witnesses.add(item)
    rows=[run(f,13 if f.name=='dot_w13.hex' else 15) for f in sorted(witnesses)]
    assert {int(w,16) for w in (HERE/'dot_w15.hex').read_text().split()}==C15
    assert {int(w,16) for w in (HERE/'dot_w13.hex').read_text().split()}==C13
    assert {int(w,16) for w in (HERE/'dot_core572.hex').read_text().split()}=={x^0x134d34d3 for x in D if (x^0x134d34d3).bit_count()==15}
    path.write_text(json.dumps(rows,indent=2)+'\n')
    print('witnesses',len(rows),'pair tests',sum(r['pairs'] for r in rows),'best weight15',max(r['words'] for r in rows if r['weight']==15))
if __name__=='__main__': main()
