"""Construct two even-weight neighboring codes in the screenshot coordinates."""
from pathlib import Path
from itertools import combinations
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'orbits'))
from screenshot import D
top=1<<31; low=top-1; all32=(1<<32)-1
s13=0x08208208;s15=0x134d34d3
half=[x^s13 for x in D]; c14={x|top for x in half if x.bit_count()==13}|{low^x for x in half if x.bit_count()==17}
c16={x|top for y in D if (x:=s15^y).bit_count()==15};c16|={x^all32 for x in c16}
for n,w,code in ((900,14,c14),(1144,16,c16)):
    hist=min((x^y).bit_count() for x,y in combinations(code,2))
    print(n,w,len(code),hist)
    assert len(code)==n and hist==12 and all(x.bit_count()==w for x in code)
    Path(__file__).with_name(f'w{w}.hex').write_text(''.join(f'{x:08X}\n' for x in sorted(code)))
