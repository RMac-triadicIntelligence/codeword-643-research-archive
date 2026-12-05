"""Build five certified coordinate orientations of each archived near-best parent."""
import sys,json,random,itertools
from pathlib import Path
from align import permute,read,BASE,ROOT
from read_screenshot import orbit
sys.path.insert(0,str(ROOT/'crossover'))
from crossover import Universe,unpack,validate,serialize
if __name__=='__main__':
    lut=json.loads((BASE/'alignment.json').read_text())['mappings'][0]
    inv=[lut.index(i) for i in range(32)]
    seeds=unpack(ROOT/'crossover/parents.json')
    orig=read(ROOT/'structure/alternate_642.hex')
    c=read(BASE/'aligned_dot_0.hex')
    seeds += [('dot',c),('wide642',read(ROOT/'structure/wide_642.hex'))]
    allbooks={}
    rotated_table={}
    def five(x):
        if x not in rotated_table:rotated_table[x]=tuple(permute(y,lut) for y in orbit(permute(x,inv)))
        return rotated_table[x]
    for name,book in seeds:
        if len(book)<637 or len(book&orig)<535:continue
        for r in range(5):
            candidate=frozenset(five(x)[r] for x in book)
            if candidate not in allbooks:allbooks[candidate]=(name,r)
    ordered=sorted(allbooks,key=lambda b:(-len(b),tuple(sorted(b))))[:600]
    words=sorted(set.union(*(set(b) for b in ordered)))
    (BASE/'oriented_pool.hex').write_text(serialize(words))
    print('parents',len(ordered),'union',len(words),flush=True)
    uni=Universe([(str(i),b) for i,b in enumerate(ordered)])
    masks=[uni.mask(x) for x in ordered]
    rng=random.Random(424953)
    best=len(orig)
    bins={};records=[]
    for i,a in enumerate(masks):
        for j in range(i):
            if max(a.bit_count(),masks[j].bit_count())<642:continue
            h,k=uni.hybrid(a,masks[j],rng);n=h.bit_count();bins[n]=bins.get(n,0)+1
            if n>best:
                best=n;book=uni.decode(h);validate(book);path=BASE/f'cross_{n}.hex';path.write_text(serialize(book))
                records.append({'size':n,'a':allbooks[ordered[i]],'b':allbooks[ordered[j]],'matches':k})
                print('best',n,flush=True)
    (BASE/'rotated_crossover.json').write_text(json.dumps(dict(parents=len(ordered),words=len(words),outcomes=bins,hits=records),indent=2)+'\n')
