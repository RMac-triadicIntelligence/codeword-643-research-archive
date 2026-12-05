"""Screen all rank-one quadratic perturbations x^d + c Q(x) for c=1."""
from pathlib import Path
import itertools,json,sys
import numpy as np
from geometry import power,rref_basis,enumerate_span
base=Path(__file__).resolve().parent
axes=[sum(1<<i for i in range(32) if i & (1<<j)) for j in range(5)]
monomials=[a&b for a,b in itertools.combinations(axes,2)]
qforms=enumerate_span(monomials)
linear=enumerate_span(axes)
bytes_pop=np.array([i.bit_count() for i in range(256)],dtype=np.int16)
def wt(v):return bytes_pop[v.view(np.uint8).reshape(-1,4)].sum(axis=1)
out=base/'switches';out.mkdir(exist_ok=True)
for d in (3,5):
    graph=[sum(1<<i for i in range(32) if power(i,d)&(1<<j)) for j in range(5)]
    others=enumerate_span(axes+graph[1:])
    rows=[]
    for index,q in enumerate(qforms):
        switched=others^graph[0]^q
        hits=wt(switched)
        if np.min(hits)<12 or np.max(hits)>20:continue
        n_odd=np.count_nonzero(hits&1);n_nonfour=np.count_nonzero(hits%4)
        rows.append(dict(index=index,q=f'{q:08X}',nonfour=n_nonfour.item() if hasattr(n_nonfour,'item') else int(n_nonfour),observed=sorted(set(map(int,hits)))))
    (out/f'd{d}.json').write_text(json.dumps(rows,indent=1)+'\n')
    print(d,len(rows),[r['index'] for r in rows],flush=True)
