"""Transfer each compatible 81-word external patch to every sister-core representative."""
from pathlib import Path
from collections import Counter
import itertools,json,sys
import numpy as np
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import maximum_bipartite_matching
out=Path(__file__).resolve().parent;root=out.parents[2]
sys.path.insert(0,str(out.parent));from geometry import multiply,permute
def rd(p):return set(int(s,16) for s in p.read_text().split())
def wr(p,w):p.write_text(''.join(f'{x:08X}\n' for x in sorted(w)))
base=rd(out/'stone_map0.hex');patch={w for w in base if w&1};assert len(patch)==81
maps=[]
for scale in range(1,32):
    m=tuple(multiply(x,scale,37) for x in range(32))
    for _ in range(5):
        maps.append(m);m=tuple(multiply(x,x,37) for x in m)
patches=sorted({tuple(sorted(permute(w,m) for w in patch)) for m in maps})
catalog=set.union(*map(set,patches));wr(out/'sister_candidates.hex',catalog)
print('images',len(patches),'distinct patch words',len(catalog),flush=True)
pop=np.array([i.bit_count() for i in range(256)],dtype=np.uint8)
for target in sorted((out.parent/'families/d3').glob('core*.hex')):
    core=sorted(rd(target));cs=np.array(core,dtype=np.uint32);best=0;hist=Counter()
    for k,fringe in enumerate(patches):
        fs=np.array(fringe,dtype=np.uint32);diff=fs[:,None]^cs[None,:]
        graph=csr_matrix(pop[diff.view(np.uint8).reshape(len(fs),len(cs),4)].sum(axis=2)<12)
        match=maximum_bipartite_matching(graph,perm_type='column');mcount=sum(match>=0)
        score=len(fs)+len(cs)-mcount;hist[int(score)]+=1
        if score<=best:continue
        ytox={b:a for a,b in enumerate(match) if b>=0};la={a for a,b in enumerate(match) if b<0};rb=set();stack=list(la)
        while stack:
            a=stack.pop()
            for b in graph.indices[graph.indptr[a]:graph.indptr[a+1]]:
                if b==match[a] or b in rb:continue
                rb.add(b)
                if b in ytox and ytox[b] not in la:la.add(ytox[b]);stack.append(ytox[b])
        witness={fringe[i] for i in la}|{w for i,w in enumerate(core) if i not in rb};assert len(witness)==score
        best=score;wr(out/f'sister_{target.stem}.hex',witness)
    print(target.stem,'best legal transplant',best,'histogram',sorted(hist.items()),flush=True)
