"""Dot's reported constructions, transcribed from Rusty's attached screenshot."""
from itertools import combinations
from pathlib import Path

def orbit(x):
    for _ in range(5):
        yield x
        hi,lo=divmod(x,1<<30)
        x=(hi<<30)|((lo&0xffffff)<<6)|(lo>>24)

D={0}
for seed in (0x0088e96e,0x400c31b7):
    for g in orbit(seed):
        D |= {x^g for x in D}

def build(w,shift,drop,extra):
    C={x^shift for x in D if (x^shift).bit_count()==w}
    C.difference_update(orbit(drop))
    for h in extra.split(): C.update(orbit(int(h,16)))
    return C

extra15="""82afa362 82cdd929 83eb160b 897609d5 8a63f614
94873a74 97c6a8a8 c04dec95 c0b17b98 c3e4621e
c51b4476 c5a09be1 c6365354 cba114d6 d5624ea4"""
extra13="""80170775 805d921b 8293514b 834922d5 8820df0b
8890a3d3 90de0c2a c0183f32 c652442d"""
C15=build(15,0x134d34d3,0x43a73296,extra15)
C13=build(13,0x08208208,0x046cb549,extra13)

if __name__=='__main__':
    for w,book,size in ((15,C15,642),(13,C13,440)):
        n=len(book);ds=[(x^y).bit_count() for x,y in combinations(book,2)]
        print(w,n,len(ds),min(ds),[f"{x:08x}" for x in book if x.bit_count()!=w])
        if min(ds)==12 and n==size and all(x.bit_count()==w for x in book):
            (Path(__file__).parent/f'dot_w{w}.hex').write_text(''.join(f'{x:08X}\n' for x in sorted(book)))
        else:
            print([(f'{x:08x}',f'{y:08x}',(x^y).bit_count()) for x,y in combinations(sorted(book),2) if (x^y).bit_count()<12][:20])
