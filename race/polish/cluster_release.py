"""Use recurring blocker pairs to select clusters of shared words for release."""
from collections import defaultdict,Counter
from itertools import combinations
from pathlib import Path
import random,sys
base=Path(__file__).resolve().parent
old=set((base/'common584.hex').read_text().split())
candidates=defaultdict(list)
links=Counter()
with open(sys.argv[1]) as src:
    next(src)
    for line in src:
        parts=line.split()
        if len(parts)<2 or len(parts)>8 or parts[0] in old:continue
        blocked=tuple(sorted(parts[1:]))
        candidates[blocked].append(parts[0])
        if len(blocked)==2:links[blocked]+=1
rng=random.Random(5191417)
choices=list(links); freqs=[v**2 for v in links.values()]
groups=set()
for blocks,_ in links.most_common(12):groups.add(blocks)
for _ in range(88):
    seed=rng.choices(choices,weights=freqs,k=1)[0]
    group=set(seed)
    length=rng.choice([2,3,4,5,6])
    while len(group)<length:
        s=sorted(old-group)
        weights=[1+sum(links[tuple(sorted((v,x)))]**2 for v in group) for x in s]
        group.add(rng.choices(s,weights=weights,k=1)[0])
    groups.add(tuple(sorted(group)))
with open(base/'cluster_release.txt','w') as outf:
    for group in sorted(groups,key=lambda t:(len(t),t)):
        extra=[v for k in range(1,len(group)+1) for subset in combinations(group,k) for v in candidates.get(subset,())]
        print(','.join(group),*extra,file=outf)
