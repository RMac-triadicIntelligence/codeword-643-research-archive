"""Classify maximal eight-coset unions and their possible weight-15 sections."""
from pathlib import Path
from collections import Counter
import json,sys
import numpy as np
from geometry import power,rref_basis,enumerate_span
base=Path(__file__).resolve().parent;d=int(sys.argv[1]);mask=int(sys.argv[2])
tag=f'd{d}_m{mask}';parts=json.loads((base/'packs'/f'{tag}_cliques.json').read_text())
axes=[sum(1<<i for i in range(32) if i & (1<<j)) for j in range(5)]
graph=[sum(1<<i for i in range(32) if power(i,d)&(1<<j)) for j in range(5)]
rows=rref_basis(axes+[graph[i] for i in range(5) if mask&(1<<i)]);sp=enumerate_span(list(rows.values()))
out=base/'packs'/tag;out.mkdir(exist_ok=True)
cats=Counter();types=Counter(); largest=max(map(len,parts))
for j,part in enumerate(parts):
    if len(part)!=largest:continue
    v={int(t,16) for t in part};closed=all((a^b) in v for a in v for b in v)
    cats[closed]+=1
    hist=Counter(int(x).bit_count() for s in v for x in (sp^s));wt=tuple(sorted(hist.items()));types[wt]+=1
    if types[wt]==1:
        (out/f'type_{len(types)}.hex').write_text(''.join(f'{int(x):08X}\n' for s in v for x in (sp^s)))
print('maximum coset count',largest,'closed under addition',cats,'weight distributions',types)
