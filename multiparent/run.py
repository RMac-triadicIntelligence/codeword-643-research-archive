"""Bounded multi-parent hybrid search. Requires SciPy with HiGHS and NumPy."""
import argparse
import itertools
import json
import random
import sys
from pathlib import Path
import numpy as np
from scipy.optimize import Bounds, LinearConstraint, milp
from scipy.sparse import coo_matrix
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'crossover'))
sys.path.insert(0,str(ROOT/'verify'))
from crossover import unpack
from codebook import read_words, check

def solve(books, cutoff, max_seconds):
    pool = sorted(frozenset.union(*books))
    complement = sorted(set(pool) - frozenset.intersection(*books))
    frozen = set(pool) - set(complement)
    conflicts = [{j for j,y in enumerate(complement) if i != j and (x^y).bit_count()<12}
                 for i,x in enumerate(complement)]
    frozen.update(w for w,adj in zip(complement,conflicts) if not adj)
    active = [i for i,c in enumerate(conflicts) if c]
    index = {x:i for i,x in enumerate(active)}
    # Each row is a set of pairwise conflicting candidates. Cover every edge.
    remaining = {(i,j) for i in active for j in conflicts[i] if j>i}
    cliques = []
    while remaining:
        first,second = min(remaining)
        clique = [first,second]
        neighbors = conflicts[first] & conflicts[second]
        while neighbors:
            n = max(neighbors,key=lambda x:(len(neighbors & conflicts[x]),-x))
            clique.append(n)
            neighbors = neighbors & conflicts[n]
        cliques.append([index[i] for i in clique])
        remaining.difference_update(tuple(sorted(pair)) for pair in itertools.combinations(clique,2))
    if not active:
        return frozen, 0, 'all compatible', len(pool)
    row = [i for i,c in enumerate(cliques) for _ in c]
    col = [j for c in cliques for j in c]
    mat=coo_matrix((np.ones(len(row)),(row,col)),shape=(len(cliques),len(active))).tocsc()
    # Feasibility for a strict improvement; a complete infeasible result rules
    # it out ONLY on this specified candidate union. A timeout gives no verdict.
    count_row=coo_matrix(np.ones((1,len(active)))).tocsc()
    res=milp(np.zeros(len(active)),integrality=np.ones(len(active)),bounds=Bounds(0,1),
             constraints=[LinearConstraint(mat,-np.inf,1), LinearConstraint(count_row,cutoff+1-len(frozen),np.inf)],
             options={'time_limit':max_seconds,'mip_rel_gap':0.0})
    found = set() if res.x is None else frozen | {complement[i] for i,j in index.items() if res.x[j]>.5}
    return found, int(res.status), str(res.message), len(pool)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--out',type=Path,required=True)
    a=p.parse_args(); a.out.mkdir(parents=True,exist_ok=True)
    parents = [(str(name),b) for name,b in unpack(ROOT/'crossover/parents.json')]
    for name in ['alternate_642','wide_642','alternate_641','guided_best','alternate_640']:
        path=ROOT/'structure'/f'{name}.hex'
        if path.exists():
            parents.append((name,frozenset(read_words(path,32))))
    best = max((b for _,b in parents),key=len)
    nearby=[]; included=set()
    for name,book in parents:
        if len(book & best) >= 550 and book not in included:
            nearby.append((name,book));included.add(book)
    rng=random.Random(5310205)
    # One large union plus 16 matched-size random subsets of the same neighborhood.
    focus=next(i for i,(_,b) in enumerate(nearby) if b==best)
    rest=[i for i in range(len(nearby)) if i!=focus]
    trials=[list(range(len(nearby)))]
    for k in [4,8,16,32]*4:
        trials.append([focus]+sorted(rng.sample(rest,min(k-1,len(rest)))))
    outcomes=[]
    for indices in trials:
        sample=[nearby[i][1] for i in indices]
        found,status,message,poolsize=solve(sample,len(best),3)
        if found:
            check(sorted(found),32,12,15)
            if len(found)>len(best):best=frozenset(found)
        outcomes.append(dict(parents=len(indices),indices=indices,eligible_words=poolsize,
                             solver_status=status,message=message,certified_size=len(found) or None))
    (a.out/'best.hex').write_text(''.join(f'{w:08X}\n' for w in sorted(best)))
    (a.out/'results.json').write_text(json.dumps(dict(initial_max=max(len(b) for _,b in parents),best=len(best),
                    neighborhood=[name for name,_ in nearby],trials=outcomes),indent=2)+'\n')
    print('pooled families:',len(nearby),'best:',len(best),flush=True)
if __name__=='__main__':main()
