"""Release each coordinate orbit of the shared core and regenerate every exterior candidate."""
from collections import defaultdict
from itertools import combinations
from pathlib import Path
import json,sys
from align import BASE,permute
from read_screenshot import orbit
perm=json.loads((BASE/'alignment.json').read_text())['mappings'][0]
inv=[perm.index(j) for j in range(32)]
old=set((BASE/'common584.hex').read_text().split())
groups=set()
for w in sorted(old):
    cy={f'{permute(x,perm):08X}' for x in orbit(permute(int(w,16),inv))}
    groups.add(tuple(sorted(cy&old)))
needed={tuple(k) for g in groups for n in range(1,len(g)+1) for k in combinations(g,n)}
eligible=defaultdict(list)
with open(sys.argv[1]) as f:
    next(f)
    for line in f:
        p=line.split()
        if len(p)<2 or len(p)>6 or p[0] in old:continue
        key=tuple(sorted(p[1:]))
        if key in needed:eligible[key].append(p[0])
with open(BASE/'orbit_release.txt','w') as f:
    for g in sorted(groups):
        extra=[w for n in range(1,len(g)+1) for k in combinations(g,n) for w in eligible[k]]
        print(','.join(g),*extra,file=f)
