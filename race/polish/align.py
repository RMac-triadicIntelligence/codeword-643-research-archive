"""Identify coordinate isometries carrying the complete screenshot core to archived core 102."""
import itertools, json, hashlib
from pathlib import Path
from read_screenshot import D
BASE=Path(__file__).resolve().parent
ROOT=BASE/'reference'
def read(p):return frozenset(int(x,16) for x in p.read_text().split())
def coords(a):
    masks=[sum(1<<j for j,x in enumerate(a) if x>>i&1) for i in range(32)]
    return [[(m & n).bit_count() for m in masks] for n in masks]
def permute(x,perm):return sum(((x>>i)&1)<<per for i,per in enumerate(perm))
def maps(old,new):
    M,N=coords(old),coords(new)
    opts={i:[j for j in range(32) if sorted(N[j])==sorted(M[i])] for i in range(32)}
    def recur(choices,perm):
        if not choices:
            p=tuple(perm[i] for i in range(32))
            if {permute(w,p) for w in old}==new:yield p
            return
        i=min(choices,key=lambda i:len(choices[i]))
        for j in choices[i]:
            filtered={k:[v for v in choices[k] if v!=j and M[i][k]==N[j][v]] for k in choices if k!=i}
            if all(filtered.values()):
                yield from recur(filtered,{**perm,i:j})
    yield from recur(opts,{})
if __name__=='__main__':
    dot={x^0x134d34d3 for x in D if (x^0x134d34d3).bit_count()==15}
    target=read(ROOT/'structure/alternate_572.hex')
    code=read(BASE/'screenshot_642.hex')
    out={}; perms=[]
    for p in maps(dot,target):
        book=frozenset(permute(x,p) for x in code);perms.append(p)
        if book not in out:
            name=f'aligned_dot_{len(out)}.hex';out[book]=name;(BASE/name).write_text(''.join(f'{y:08X}\n' for y in sorted(book)))
            print('verified map',p,name,flush=True)
    (BASE/'alignment.json').write_text(json.dumps(dict(mappings=perms,distinct_aligned_dot=list(out.values())),indent=2)+'\n')
