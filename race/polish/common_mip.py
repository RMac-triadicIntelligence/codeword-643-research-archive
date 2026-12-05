"""Feasibility of >642 with the three certificates' common words fixed."""
from pathlib import Path
from itertools import combinations
import json,random
import numpy as np
from scipy.optimize import milp,Bounds,LinearConstraint
from scipy.sparse import coo_matrix
from align import BASE,read

def main():
    fixed=read(BASE/'common584.hex');words=sorted(read(BASE/'raw_common_available.hex'))
    adj=[{j for j,w in enumerate(words) if i!=j and (w^v).bit_count()<12} for i,v in enumerate(words)]
    edges={(i,j) for i,a in enumerate(adj) for j in a if j>i}
    all_edges=len(edges);cliques=[]
    rng=random.Random(19420)
    for passnum in range(2):
        remaining=edges.copy()
        while remaining:
            u,v=min(remaining)
            c=[u,v];opts=adj[u]&adj[v]
            while opts:
                w=max(sorted(opts),key=lambda j:len(opts&adj[j])+rng.random()*.99)
                c.append(w);opts=opts&adj[w]
            cliques.append(c)
            remaining.difference_update(tuple(sorted(x)) for x in combinations(c,2))
    rows=[i for i,c in enumerate(cliques) for _ in c];cols=[j for c in cliques for j in c]
    mat=coo_matrix((np.ones(len(rows)),(rows,cols)),shape=(len(cliques),len(words))).tocsc()
    res=milp(np.zeros(len(words)),integrality=np.ones(len(words)),bounds=Bounds(0,1),
             constraints=[LinearConstraint(mat,-np.inf,1),LinearConstraint(np.ones((1,len(words))),643-len(fixed),np.inf)],
             options={'time_limit':50,'mip_rel_gap':0.0})
    rec=dict(fixed=len(fixed),candidates=len(words),conflict_edges=all_edges,clique_constraints=len(cliques),status=int(res.status),message=res.message)
    if res.x is not None:
        book=fixed|{w for w,a in zip(words,res.x) if a>.5};assert len(book)>=643 and min((x^y).bit_count() for x,y in combinations(book,2))>=12
        (BASE/'common_mip_winner.hex').write_text(''.join(f'{w:08X}\n' for w in sorted(book)))
        rec['size']=len(book)
    (BASE/'common_mip.json').write_text(json.dumps(rec,indent=2)+'\n')
if __name__=='__main__':main()
