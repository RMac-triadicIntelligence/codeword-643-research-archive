"""Build and exactly verify a fractional clique-cover bound for the shared core."""
import json
import math
from fractions import Fraction
from itertools import combinations
from pathlib import Path

BASE=Path(__file__).resolve().parent
words=sorted(int(s,16) for s in (BASE/'raw_common_available.hex').read_text().split())
adj=[{j for j,w in enumerate(words) if i!=j and (w^v).bit_count()<12} for i,v in enumerate(words)]

def cliques(R,P,X):
    if not P and not X:
        yield tuple(sorted(R))
        return
    pivot=max(P|X,key=lambda i:len(P&adj[i]))
    for u in sorted(P-adj[pivot]):
        yield from cliques(R|{u},P&adj[u],X&adj[u])
        P.remove(u)
        X.add(u)

def build():
    import numpy as np
    from scipy.optimize import linprog
    from scipy.sparse import coo_matrix
    cs=list(cliques(set(),set(range(len(words))),set()))
    idx=[(i,j) for j,c in enumerate(cs) for i in c]
    rows,cols=zip(*idx)
    mat=coo_matrix((-np.ones(len(rows)),(rows,cols)),shape=(len(words),len(cs))).tocsc()
    res=linprog(np.ones(len(cs)),A_ub=mat,b_ub=-np.ones(len(words)))
    assert res.success
    print(len(cs),'maximal cliques; LP bound',res.fun,flush=True)
    # Round every positive covering weight upward; certify the bound with integer sums.
    for denominator in [1,2,3,4,6,12,60,6000,1000000]:
        weights=[max(0,math.ceil(float(x)*denominator-1e-9)) for x in res.x]
        for i in range(len(words)):
            if sum(w for w,c in zip(weights,cs) if i in c)<denominator:
                j=max((j for j,c in enumerate(cs) if i in c),key=lambda j:len(cs[j]))
                weights[j]+=denominator-sum(w for w,c in zip(weights,cs) if i in c)
        if sum(weights)<59*denominator:
            return dict(denominator=denominator,weights=[[w,[f'{words[i]:08X}' for i in c]] for w,c in zip(weights,cs) if w])
    return None

def verify(cert):
    d=cert['denominator']
    assert isinstance(d,int) and d>0
    counts={w:0 for w in words}
    total=0
    for weight,clique in cert['weights']:
        c=[int(s,16) for s in clique]
        assert isinstance(weight,int) and weight>0 and len(c)==len(set(c))
        assert all((u^v).bit_count()<12 for u,v in combinations(c,2))
        for u in c:
            counts[u]+=weight
        total+=weight
    assert min(counts.values())>=d
    print(f'Total fractional cover weight {Fraction(total,d)}, maximum independent set <= {total//d}.')
    assert total<59*d

if __name__=='__main__':
    import sys
    path=BASE/'cover.json'
    if '--build' in sys.argv:
        cert=build()
        if cert:path.write_text(json.dumps(cert,separators=(',',':'))+'\n')
    if path.exists():verify(json.loads(path.read_text()))
