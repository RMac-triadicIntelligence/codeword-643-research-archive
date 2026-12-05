"""Build and check a rational branching proof that no 59 compatible extensions exist."""
from itertools import combinations
from pathlib import Path
import json
import sys
from cover import adj,words,BASE,cliques

N=len(words)
def check(node,remaining,goal):
    if isinstance(node[0],list):
        cover=remaining.copy()
        counts={i:0 for i in cover}
        total=0
        for numerator,group in node:
            assert isinstance(numerator,int) and numerator>0
            assert len(group)==len(set(group)) and set(group)<=cover
            assert all(j in adj[i] for i,j in combinations(group,2))
            for i in group: counts[i]+=numerator
            total+=numerator
        assert min(counts.values(),default=10**6)>=10**6 and total<10**6*goal
        return 1
    pivot,exclude,include=node
    assert pivot in remaining
    return 1+check(exclude,remaining-{pivot},goal)+check(include,remaining-{pivot}-adj[pivot],goal-1)

def build():
    import math
    import numpy as np
    from scipy.optimize import linprog
    from scipy.sparse import coo_matrix
    cs=list(cliques(set(),set(range(N)),set()))
    rows,cols=zip(*[(i,j) for j,c in enumerate(cs) for i in c])
    mat=coo_matrix((-np.ones(len(rows)),(rows,cols)),shape=(N,len(cs))).tocsr()
    visits=0
    def recur(rem,goal):
        nonlocal visits
        visits+=1
        if visits%100==0:print('LP nodes',visits,flush=True)
        vs=sorted(rem)
        m=mat[vs,:]
        res=linprog(np.ones(len(cs)),A_ub=m,b_ub=-np.ones(len(vs)))
        assert res.success
        if res.fun<goal-1e-6:
            proof=[[int(math.ceil(z*10**6-1e-8)),sorted(set(cs[i])&rem)] for i,z in enumerate(res.x) if z>1e-9]
            counts={v:0 for v in vs}
            for n,c in proof:
                for i in c: counts[i]+=n
            proof.extend([10**6-n,[v]] for v,n in counts.items() if n<10**6)
            check(proof,rem,goal)
            return proof
        fr=[(i,-v) for i,v in zip(vs,res.ineqlin.marginals) if .01 < -v < .99]
        pivot=max(fr,key=lambda ip:ip[1]*(1-ip[1])*(5+len(rem&adj[ip[0]])))[0]
        return [pivot,recur(rem-{pivot},goal),recur(rem-{pivot}-adj[pivot],goal-1)]
    return recur(set(range(N)),59)

path=BASE/'cover_tree.json.gz'
if __name__=='__main__':
    import gzip
    if '--build' in sys.argv:
        with gzip.open(path,'wt') as f:json.dump(build(),f,separators=(',',':'))
    with gzip.open(path,'rt') as f:
        count=check(json.load(f),set(range(N)),59)
    print(f'{N} extension candidates; proof verified in {count} nodes; maximum <=58.')
