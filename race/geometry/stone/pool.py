"""Align external patches, measure overlap, and form exact bipartite crossovers."""
from pathlib import Path
import itertools,sys,json,collections
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import maximum_bipartite_matching
out=Path(__file__).resolve().parent;root=out.parents[2]
def rd(p):return set(int(s,16) for s in p.read_text().split())
def wr(p,s):p.write_text(''.join(f'{x:08X}\n' for x in sorted(s)))
def perm(w,mp):return sum(1<<mp[j] for j in range(32) if (w>>j)&1)
def cross(a,b):
    common=a&b;left=sorted(a-common);right=sorted(b-common)
    if not left or not right:return a|b
    nb=[[j for j,y in enumerate(right) if (x^y).bit_count()<12] for x in left]
    mat=csr_matrix(([1 for z in nb for _ in z],[j for z in nb for j in z],[0,*itertools.accumulate(map(len,nb))]),shape=(len(left),len(right)))
    matching=maximum_bipartite_matching(mat,perm_type='column')
    inverse={y:x for x,y in enumerate(matching) if y>=0}
    visL={i for i,j in enumerate(matching) if j<0};visR=set();stack=list(visL)
    while stack:
        i=stack.pop()
        for j in nb[i]:
            if j==matching[i] or j in visR:continue
            visR.add(j)
            if j in inverse:
                ii=inverse[j]
                if ii not in visL:visL.add(ii);stack.append(ii)
    return common|{left[i] for i in visL}|{right[j] for j in range(len(right)) if j not in visR}
maps=json.loads((out/'cubic_core_00.json').read_text());external=rd(root/'race/stone/stone_643.hex');sets={}
for k,m in enumerate(maps):
    x={perm(w,m) for w in external};wr(out/f'stone_map{k}.hex',x);sets[f'stone{k}']=x
for t,f in [('gold',root/'race/records/gold_d3_642.hex'),('wide',out.parent/'probes/d3_wide.hex'),('follow',out.parent/'probes/d3_follow.hex')]:
    v=rd(f);sets[t]=v
core=rd(out.parent/'families/d3/core_00.hex');uni=set.union(*sets.values());wr(out/'union.hex',uni)
counts=collections.Counter();best=0;data=[]
for (a,x),(b,y) in itertools.combinations(sets.items(),2):
    z=cross(x,y);n=len(z);counts[n]+=1
    data.append((a,b,len(x&y),n));assert n>=max(map(len,(x,y)))
    if n>best:best=n;wr(out/'cross_best.hex',z)
    if n>643:print('improvement',n,a,b,flush=True);wr(out/f'best_{n}.hex',z)
print('crossovers',counts,'highest',best,'union',len(uni),'common',len(set.intersection(*sets.values())),'overlaps',data,flush=True)
(out/'joins.json').write_text(json.dumps(data,indent=1)+'\n')
