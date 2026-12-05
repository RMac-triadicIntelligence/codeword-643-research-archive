"""Search unions of whole translates of a smaller punctured code."""
from pathlib import Path
from collections import Counter
from math import comb
import itertools,sys,json
import numpy as np
from geometry import power,rref_basis,enumerate_span,reduced
base=Path(__file__).resolve().parent;dest=base/'packs';dest.mkdir(exist_ok=True)
d=int(sys.argv[1]);mask=int(sys.argv[2])
axes=[sum(1<<i for i in range(32) if i & (1<<j)) for j in range(5)]
graph=[sum(1<<i for i in range(32) if power(i,d)&(1<<j)) for j in range(5)]
rows=rref_basis(axes+[graph[i] for i in range(5) if mask&(1<<i)]);free=[i for i in range(1,32) if i not in rows]
def syndrome(word):
    w=reduced(word,rows);return sum(1<<k for k,b in enumerate(free) if w&(1<<b))
def rep(s):return sum(1<<b for k,b in enumerate(free) if s&(1<<k))
indices=np.arange(1<<len(free),dtype=np.uint32);ds=np.full(indices.size,64,dtype=np.uint8);ds[0]=0
for i in range(1,32):ds=np.minimum(ds,np.uint8(1)+ds[indices^syndrome(1<<i)])
comp=syndrome(0xfffffffe);hits=np.flatnonzero(ds>=12)
print('d',d,'mask',mask,'rank',len(rows),'quotient',len(ds),'cosets at relative distance >=12',len(hits),'distance profile',Counter(map(int,ds[hits])),flush=True)
# By translation, every union of cosets has a translate containing the zero syndrome.
hita=set(map(int,hits))
edges={}
for a in hita:edges[a]=set(int(b) for b in hits[ds[hits^a]>=12])
print('compatibility graph on deep cosets has',sum(map(len,edges.values()))//2,'edges',flush=True)
maximal=[]
def expand(chosen,p,x):
    if not p and not x:
        maximal.append(tuple(sorted(chosen)));return
    pivot=max(p|x,key=lambda v:len(p&edges[v]))
    for v in list(p-edges[pivot]):
        expand(chosen+[v],p&edges[v],x&edges[v]);p.remove(v);x.add(v)
expand([0],set(edges),set())
print('maximal clique-size distribution',Counter(map(len,maximal)),flush=True)
tag=f'd{d}_m{mask}'
(dest/(tag+'_cliques.json')).write_text(json.dumps([[f'{rep(s):08X}' for s in clique] for clique in sorted(maximal)])+'\n')
