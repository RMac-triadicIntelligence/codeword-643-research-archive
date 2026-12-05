"""Compute the complete 31-coordinate affine-shell census for surviving switches."""
import sys,json
from pathlib import Path
import numpy as np
from math import comb
from collections import Counter
from geometry import rref_basis,enumerate_span,power
dest=Path(__file__).resolve().parent/'switches'
axes=[sum(1<<i for i in range(32) if i & (1<<j)) for j in range(5)]
pop=np.array([i.bit_count() for i in range(256)],dtype=np.int64)
def wt(ws):return pop[ws.view(np.uint8).reshape(-1,4)].sum(axis=1)
def all_slices(rows):
    free=[i for i in range(1,32) if i not in rows]
    dual=[(1<<i)|sum(1<<j for j,v in rows.items() if v&(1<<i)) for i in free]
    kraw=np.array([sum((-1)**j*comb(k,j)*comb(31-k,15-j) for j in range(16) if j<=k and 15-j<=31-k) for k in range(32)],dtype=np.int64)
    vals=kraw[wt(enumerate_span(dual))]
    for i in range(len(free)):
        m=vals.reshape(-1,2,1<<i); left=m[:,0].copy();m[:,0]+=m[:,1];m[:,1]=left-m[:,1]
    vals//=len(vals)
    return free,vals
for d in (3,5):
    graph=[sum(1<<i for i in range(32) if power(i,d)&(1<<j)) for j in range(5)]
    seen=set()
    for entry in json.loads((dest/f'd{d}.json').read_text()):
        q=int(entry['q'],16)
        rows=rref_basis(axes+[q^graph[0]]+graph[1:])
        sig=tuple(sorted(rows.items()))
        if sig in seen:continue
        seen.add(sig)
        free,num=all_slices(rows)
        tag=f"d{d}_q{entry['index']}";folder=dest/tag;folder.mkdir(exist_ok=True)
        uniq,cnt=np.unique(num,return_counts=True)
        hist=dict(zip(map(int,uniq),map(int,cnt)))
        (folder/'counts.json').write_text(json.dumps(hist,indent=1)+'\n')
        values=sorted(set(num),reverse=True)
        print(tag,'largest',[(int(s),hist[int(s)]) for s in values[:8]],flush=True)
        span=enumerate_span(list(rows.values()))
        for s in values[:5]:
            nxt=np.flatnonzero(num==s)
            for k in range(min(4,len(nxt))):
                sy=int(nxt[k*len(nxt)//min(4,len(nxt))]);sh=sum(1<<i for j,i in enumerate(free) if sy&(1<<j))
                coset=span^sh;words=coset[wt(coset)==15]
                (folder/f's{s}_{k}.hex').write_text(''.join(f'{int(w):08X}\n' for w in sorted(words)))
