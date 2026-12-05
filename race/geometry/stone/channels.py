"""Exact bipartite crossover with every complete eligible affine fringe channel."""
from pathlib import Path
from collections import Counter
import sys,json
import numpy as np
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import maximum_bipartite_matching
out=Path(__file__).resolve().parent;root=out.parents[2]
sys.path.insert(0,str(out.parent));from geometry import rref_basis,enumerate_span
def read(path):return sorted(int(z,16) for z in path.read_text().split())
def save(path,w):path.write_text(''.join(f'{v:08X}\n' for v in sorted(w)))
core=read(out.parent/'families/d3/core_00.hex');r=rref_basis(w^core[0] for w in core)
db=[(1<<i)|sum(1<<j for j,v in r.items() if v&(1<<i)) for i in range(32) if i not in r]
v=enumerate_span(db);pop=np.array([i.bit_count() for i in range(256)],dtype='u1')
def wt(v):return pop[v.view(np.uint8).reshape(v.shape+(4,))].sum(axis=-1,dtype=np.uint8)
v=v[(v&1!=0)&(wt(v)==15)&(wt(v&core[0])%2==1)]
sy=v.copy()
for b in sorted(r,reverse=True):sy^=((sy>>b)&1)*r[b]
keys=np.unique(sy); groups=[np.flatnonzero(sy==k) for k in keys];print('pool',len(v),'channels',len(groups),'sizes',Counter(map(len,groups)),flush=True)
parents=[out/'stone_map0.hex',out.parent/'probes/d3_follow.hex',root/'race/records/gold_d3_642.hex',out.parent/'probes/d3_wide.hex']
for parent in parents:
    incumbent=read(parent);a=np.array(incumbent,dtype=np.uint32);st=set(incumbent)
    rows=[];cols=[]
    for i in range(0,len(v),256):
        diff=v[i:i+256,None]^a
        vv,cc=np.nonzero(wt(diff)<12);rows.extend(i+vv);cols.extend(cc)
    conflicts=csr_matrix((np.ones(len(rows),dtype=np.int8),(rows,cols)),shape=(len(v),len(a))); scores=Counter();threshold=len(a)
    # Shared words cannot conflict with any member of the two parents, and do not enter their symmetric difference.
    for group in groups:
        ex=np.array([i for i in group if int(v[i]) not in st],dtype=int)
        graph=conflicts[ex];match=maximum_bipartite_matching(graph,perm_type='column');n=len(incumbent)+len(ex)-sum(match>=0);scores[int(n)]+=1
        if n<=threshold:continue
        ytox={b:k for k,b in enumerate(match) if b>=0};la={k for k,b in enumerate(match) if b<0};rb=set();stack=list(la)
        while stack:
            x=stack.pop()
            for y in graph.indices[graph.indptr[x]:graph.indptr[x+1]]:
                if y==match[x] or y in rb:continue
                rb.add(y)
                if y in ytox and ytox[y] not in la:la.add(ytox[y]);stack.append(ytox[y])
        w={int(v[ex[i]]) for i in la}|{w for j,w in enumerate(incumbent) if j not in rb};assert len(w)==n
        threshold=n;save(out/f'channel_best_{n}.hex',w);print('new',n,'parent',parent.name,flush=True)
    print(parent.name,'all optimum pair sizes',sorted(scores.items()),flush=True)
