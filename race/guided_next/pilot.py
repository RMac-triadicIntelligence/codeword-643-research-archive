from pathlib import Path
from collections import defaultdict,Counter
from itertools import combinations
import random
w=[int(x,16) for x in Path('race/guided/inputs/first642.hex').read_text().split()]
axis=min(range(32),key=lambda i:sum(x>>i&1 for x in w))
edges={i:{j for j,y in enumerate(w) if (w[i]^y).bit_count()==12} for i in range(len(w))}
rng=random.Random(412)
top=[]
for j in range(32):
 if j==axis:continue
 a=[i for i,x in enumerate(w) if x>>j&1 and not x>>axis&1];b={i for i,x in enumerate(w) if x>>axis&1 and not x>>j&1}
 neigh={i:edges[i]&b for i in a};maxsw=0;best=None
 for i in a:
  if len(neigh[i])>7:continue
  for m in range(12):
   r=neigh[i].copy()
   while len(r)<7:
    with_aff=[(len(v-r)+rng.random()*4,len(v),k) for k,v in neigh.items() if v-r and len(v|r)<=7]
    if not with_aff:break
    r |= neigh[min(with_aff)[2]]
   sw=[k for k in a if neigh[k]<=r]
   if len(sw)>maxsw:maxsw=len(sw);best=(j,len(r),len(sw),Counter(map(len,neigh.values())).most_common(3))
 if best:top.append(best)
print(axis, sorted(top,key=lambda x:-x[2])[:12])
