"""Enumerate compatible added dimensions of a nine-dimensional graph subcode."""
from pathlib import Path
from collections import Counter
import sys,json
import numpy as np
from geometry import power,rref_basis,enumerate_span,reduced
base=Path(__file__).resolve().parent;dest=base/'extensions';dest.mkdir(exist_ok=True)
for d in (3,5):
    axes=[sum(1<<i for i in range(32) if i & (1<<j)) for j in range(5)]
    graph=[sum(1<<i for i in range(32) if power(i,d)&(1<<j)) for j in range(5)]
    rows=rref_basis(axes+graph[1:]);free=[i for i in range(1,32) if i not in rows]
    def syndrome(word):
        w=reduced(word,rows);return sum(1<<k for k,b in enumerate(free) if w&(1<<b))
    def rep(s):return sum(1<<b for k,b in enumerate(free) if s&(1<<k))
    # All shortest paths need each coordinate at most once: 31 vectorized updates.
    indexes=np.arange(1<<len(free),dtype=np.uint32);ds=np.full(indexes.size,64,dtype=np.uint8);ds[0]=0
    for i in range(1,32):
        off=syndrome(1<<i);ds=np.minimum(ds,np.uint8(1)+ds[indexes^off])
    comp=syndrome(0xfffffffe);hits=np.flatnonzero((ds>=12)&(ds[indexes^comp]>=11))
    ext=[rep(int(s)) for s in hits]
    print('d',d,'quotient',len(ds),'extensions',len(ext),'distance profiles',Counter((int(ds[s]),int(ds[s^comp])) for s in hits),flush=True)
    bw=np.array([x.bit_count() for x in range(256)],dtype=np.uint16)
    def wt(words):return bw[words.view(np.uint8).reshape(-1,4)].sum(axis=1)
    linear=enumerate_span(list(rows.values()))
    sets=Counter()
    for w in ext:sets[tuple(sorted(set(map(int,wt(linear^w)))))]+=1
    (dest/f'd{d}_representatives.txt').write_text(''.join(f'{w:08X}\n' for w in ext))
    (dest/f'd{d}_distributions.json').write_text(json.dumps({str(k):v for k,v in sets.items()},indent=2)+'\n')
    print('profiles of valid words',sets,flush=True)
