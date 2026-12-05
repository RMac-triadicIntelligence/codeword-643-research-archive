"""Generate length-32 cosets with many weight-15 words across both axis sections."""
from pathlib import Path
from math import comb
import numpy as np
from geometry import rref_basis,enumerate_span,power
out=Path(__file__).resolve().parent/'full';out.mkdir(exist_ok=True)
for d in (3,5):
    pack=lambda f:sum(1<<x for x in range(32) if f(x)&1)
    rows=rref_basis([pack(lambda x,b=b:x>>b) for b in range(5)]+[pack(lambda x,b=b:power(x,d)>>b) for b in range(5)]+[0xffffffff])
    free=[i for i in range(32) if i not in rows];dual=[(1<<i)|sum(1<<j for j,v in rows.items() if v & (1<<i)) for i in free]
    pop=np.array([i.bit_count() for i in range(256)],dtype=np.int64)
    def wt(v):return pop[v.view(np.uint8).reshape(-1,4)].sum(axis=1)
    kraw=np.array([sum((-1)**j*comb(k,j)*comb(32-k,15-j) for j in range(16) if j<=k and 15-j<=32-k) for k in range(33)])
    vals=kraw[wt(enumerate_span(dual))]
    for i in range(len(free)):
        m=vals.reshape(-1,2,1<<i);left=m[:,0].copy();m[:,0]+=m[:,1];m[:,1]=left-m[:,1]
    vals//=len(vals);span=enumerate_span(list(rows.values()))
    for count in (556,550):
        match=np.flatnonzero(vals==count)
        for j in range(2):
            syn=int(match[j*len(match)//2]);shift=sum(1<<b for k,b in enumerate(free) if syn&(1<<k))
            words=span^shift;part=sorted(map(int,words[wt(words)==15])); few=min(sum((w>>i)&1 for w in part) for i in range(32))
            print(d,count,j,'rarest-coordinate occupancy',few,flush=True)
            (out/f'd{d}_n{count}_{j}.hex').write_text(''.join(f'{w:08X}\n' for w in part))
