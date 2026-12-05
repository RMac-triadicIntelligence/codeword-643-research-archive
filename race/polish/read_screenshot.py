"""Transcribe the public code in the December 5 screenshot and verify its result."""
from itertools import combinations
from pathlib import Path

def orbit(x):
    for _ in range(5):
        yield x
        hi, lo = divmod(x, 1 << 30)
        x = (hi << 30) | ((lo & 0xffffff) << 6) | (lo >> 24)

D = {0}
for seed in (0x0088e96e, 0x400c31b7):
    for g in orbit(seed):
        D |= {x ^ g for x in D}

def make(w,n,shift,drop,extra):
    book = {x^shift for x in D if (x^shift).bit_count()==w}
    book.difference_update(orbit(drop))
    for s in extra.split():
        book.update(orbit(int(s,16)))
    badweights=[hex(x) for x in book if x.bit_count()!=w]
    badpairs=[(hex(x),hex(y)) for x,y in combinations(book,2) if (x^y).bit_count()<12]
    print(w,len(book),len(badweights),len(badpairs),badweights[:12],badpairs[:5])
    assert n==len(book) and not badweights and not badpairs
    return book

def save(name,x):
    Path(__file__).with_name(name).write_text(''.join(f'{y:08X}\n' for y in sorted(x)))

if __name__=='__main__':
    c15=make(15,642,0x134d34d3,0x43a73296, """
    82afa362 82cdd929 83eb160b 897609d5 8a63f614
    94873a74 97c6a8a8 c04dec95 c0b17b98 c3e4621e
    c51b4476 c5a09be1 c6365354 cba114d6 d5624ea4""")
    save('screenshot_642.hex',c15)
    c13=make(13,440,0x08208208,0x046cb549,"""
    80170775 805d921b 8293514b 834922d5 8820df0b
    8890a3d3 90de0c2a c0183f32 c652442d""")
    save('screenshot_440.hex',c13)
