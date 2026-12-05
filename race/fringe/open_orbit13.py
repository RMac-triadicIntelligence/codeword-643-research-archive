"""Open the common core of several rotated 441s to all compatible catalog words."""
import argparse
import json
import random
from pathlib import Path
from itertools import combinations
import numpy as np
from scipy.optimize import milp, Bounds, LinearConstraint
from scipy.sparse import csr_matrix

here=Path(__file__).resolve().parent
root=here.parents[1]
p=argparse.ArgumentParser()
p.add_argument("label")
p.add_argument("--fixed",choices=("all","core95","core","plus"),default="all")
p.add_argument("--catalog",type=Path,default=here/"w13_catalog.hex")
p.add_argument("--extra",type=Path,action="append",default=[])
p.add_argument("--time",type=int,default=30)
p.add_argument("--drop-fringe",type=int,default=0)
p.add_argument("--drop-core",type=int,default=0)
p.add_argument("--seed",type=int,default=0)
args=p.parse_args()
def load(f):return {int(w,16) for w in f.read_text().split()}
def rot(w):return (w&0xc0000000)|((w&0xffffff)<<6)|((w&0x3fffffff)>>24)
def write(path,s):path.write_text("".join(f"{w:08X}\n" for w in sorted(s)))
books=[load(root/"race/orbits/dot_w13.hex")]
for source in [root/"race/records/fringe_w13_441.hex",*args.extra]:
    s=load(source)
    for _ in range(5):
        books.append(s)
        s={rot(w) for w in s}
old=set.union(*books)
common=set.intersection(*books)
core=load(here/"w13_core.hex")
if args.fixed=="core":
    common &= core
elif args.fixed=="core95":
    common &= core | {w for w in common if (w>>3)%7==0}
elif args.fixed=="plus":
    common={w for w in common if w%7!=0 or w in core}
rng=random.Random(args.seed)
common -= set(rng.sample(sorted(common-core),args.drop_fringe))
common -= set(rng.sample(sorted(common&core),args.drop_core))
write(here/f"{args.label}_fixed.hex",common)
eligible=load(args.catalog)|load(here/"w13_441_le5.hex")|old
free=sorted(w for w in eligible-common if all((w^f).bit_count()>=12 for f in common))
n=len(free)
edges=[(i,j) for i,j in combinations(range(n),2) if (free[i]^free[j]).bit_count()<12]
print("fixed",len(common),"eligible",n,"conflicts",len(edges),flush=True)
# Generate maximal cliques of conflicts greedily, covering every edge.
conflicts=[set() for w in free]
for i,j in edges:conflicts[i].add(j);conflicts[j].add(i)
constraints=[]
uncovered=set(edges)
while uncovered:
    i,j=min(uncovered)
    group=[i,j];allowed=conflicts[i]&conflicts[j]
    while allowed:
        v=max(allowed,key=lambda x:(len(conflicts[x]&allowed),-x))
        group.append(v);allowed &= conflicts[v]
    for i,j in combinations(sorted(group),2):uncovered.discard((i,j))
    constraints.append(group)
rows=[];cols=[]
for i,group in enumerate(constraints):rows.extend([i]*len(group));cols.extend(group)
mat=csr_matrix((np.ones(len(cols)),(rows,cols)),shape=(len(constraints),n))
res=milp(-np.ones(n),integrality=np.ones(n),bounds=Bounds(0,1),constraints=LinearConstraint(mat,-np.inf,1),
        options={"mip_rel_gap":0.0,"time_limit":args.time})
best=max(books,key=len)
if res.x is not None:
    book=common|{w for w,x in zip(free,res.x) if x>.5}
    assert all(w.bit_count()==13 and w.bit_length()<=32 for w in book)
    assert min((x^y).bit_count() for x,y in combinations(book,2))==12
    if len(book)>=len(best):best=book
write(here/f"{args.label}_{len(best)}.hex",best)
print(json.dumps(dict(fixed=len(common),options=n,edges=len(edges),cliques=len(constraints),start=441,
  best=len(best),milp_incumbent=None if res.fun is None else len(common)-res.fun,dual_upper=None if res.mip_dual_bound is None else len(common)-res.mip_dual_bound,status=res.message)))
