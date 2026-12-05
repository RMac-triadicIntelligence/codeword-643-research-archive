"""Check all coordinate-pair switches. Components of opposite orientation
at distance twelve must be flipped together when positions are interchanged.
"""
import argparse,collections,json
from itertools import combinations
from pathlib import Path
import numpy as np

def components(book):
    X=np.asarray(book,dtype=np.uint32)
    i,j=np.triu_indices(len(book),1)
    equal12=np.asarray([(x^y).bit_count()==12 for x,y in combinations(book,2)],dtype=bool)
    i,j=i[equal12],j[equal12]
    mask=X[i]^X[j];records=[];hist=collections.Counter()
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    for a,b in combinations(range(32),2):
        elig=((X>>a)^(X>>b))&1
        take=(elig[i] & (mask>>a) & (mask>>b))!=0
        g=coo_matrix((np.ones(take.sum(),dtype=np.uint8),(i[take],j[take])),shape=(len(book),len(book)))
        _,labs=connected_components(g,directed=False)
        pieces=collections.Counter(labs[elig.astype(bool)].tolist())
        hist[len(pieces)] += 1
        if len(pieces)>1:
            records.append(dict(positions=[a,b],component_sizes=sorted(pieces.values())))
    return {'component_multiplicities':dict(hist),'nontrivial_switches':records}
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('input',type=Path);p.add_argument('output',type=Path);args=p.parse_args()
    book=[int(x,16) for x in args.input.read_text().split()]
    res=components(book)
    args.output.write_text(json.dumps(res,indent=2)+'\n');print(res['component_multiplicities'])
