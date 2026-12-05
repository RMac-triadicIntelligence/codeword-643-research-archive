"""Compare alternative GF(32) graph-derived binary codes by all their weight-15 cosets."""
import itertools,json,sys
from pathlib import Path
from collections import Counter
import numpy as np
from math import comb
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'structure'))
from core_cosets import rref_basis, enumerate_span
from orbit_classes import multiply, permute, reduced

def power(x,d,mod=37):
    y=1
    for _ in range(d):y=multiply(y,x,mod)
    return y

def spectrum(rows,dest,axis=0):
    free = [i for i in range(32) if i not in rows]
    db = [(1<<i)|sum(1<<j for j,v in rows.items() if v & 1<<i) for i in free]
    bw = np.array([i.bit_count() for i in range(256)], dtype=np.int64)
    def weights(words):return bw[words.view(np.uint8).reshape(-1,4)].sum(axis=1)
    vals=enumerate_span(db)
    kraw=np.array([sum((-1)**j*comb(k,j)*comb(32-k,15-j) for j in range(16) if j<=k and 15-j<=32-k) for k in range(33)])
    vals=kraw[weights(vals)]
    for i in range(len(free)):
        m=vals.reshape(-1,2,1<<i); left=m[:,0].copy();m[:,0]+=m[:,1];m[:,1]=left-m[:,1]
    vals//=len(vals)
    span=enumerate_span(list(rows.values()))
    print('family',dest,'weights',dict(sorted(Counter(weights(span).tolist()).items())),'cosets',dict(sorted(Counter(vals.tolist()).items())),flush=True)
    highest=vals.max()
    cores={}
    for syndrome in np.flatnonzero(vals==highest):
        shift=sum(1<<b for j,b in enumerate(free) if int(syndrome)&1<<j)
        coset=span^shift; selected=coset[weights(coset)==15]
        if np.all(selected & (1<<axis)==0):
            cores[reduced(int(selected[0]),rows)] = selected
    print('focused',len(cores),flush=True)
    maps=[]
    for scale in range(1,32):
        image=[multiply(x,scale,37) for x in range(32)]
        for _ in range(5):
            if all(reduced(permute(v,image),rows)==0 for v in rows.values()):maps.append(tuple(image))
            image=[multiply(x,x,37) for x in image]
    seen=set(); reps=[]
    for shift,words in cores.items():
        if shift in seen:continue
        orbit={reduced(permute(shift,m),rows) for m in maps}
        if not orbit.issubset(cores): raise ValueError("orbit lost")
        seen.update(orbit)
        name=f'core_{len(reps):02d}.hex'
        (dest/name).write_text(''.join(f'{int(x):08X}\n' for x in sorted(words)))
        reps.append({'file':name,'orbit_size':len(orbit)})
    (dest/'geometry.json').write_text(json.dumps(dict(maximum=int(highest),orbits=reps,stabilizer=len(maps)),indent=2)+'\n')
    print(reps, flush=True)

def main():
    out=Path(sys.argv[1]);out.mkdir(exist_ok=True,parents=True)
    seed=[int(x,16) for x in (ROOT/'data/seed640.hex').read_text().split()]
    axis=18; samp=[w for w in seed if not w&1<<axis];original=rref_basis([w^samp[0] for w in samp]+[0xffffffff])
    def norm(r):return tuple(v for k,v in sorted(r.items()))
    seen=set()
    for d in range(3,31,2):
        def packed(f):return sum((f(x)&1)<<x for x in range(32))
        rows=rref_basis([packed(lambda x,b=b:x>>b) for b in range(5)]+[packed(lambda x,b=b:power(x,d)>>b) for b in range(5)]+[0xffffffff])
        if len(rows)!=11 or norm(rows) in seen:continue
        seen.add(norm(rows))
        min_dist=min(int(v).bit_count() for v in enumerate_span(list(rows.values())) if v)
        a=[(x^axis) for x in range(32)]
        orig=all(reduced(permute(v,a),original)==0 for v in rows.values())
        print('exponent',d,'minimum',min_dist,'same_as_Allen',orig,flush=True)
        if min_dist<12 or orig:continue
        fam=out/f'd{d}';fam.mkdir(exist_ok=True)
        spectrum(rows,fam)
if __name__=='__main__':main()
