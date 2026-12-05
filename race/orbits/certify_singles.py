"""List every new singleton that could occur after at most two removed core orbits."""
from screenshot import D,orbit
core={x^0x134d34d3 for x in D if (x^0x134d34d3).bit_count()==15}
survivors=[]
for pattern in range(64):
    if pattern.bit_count()!=3:continue
    word=pattern*0x01041041
    if word in core:continue
    blockers={min(orbit(x)) for x in core if (word^x).bit_count()<12}
    if len(blockers)<=2:
        print(f'{word:08X}',*(f'{x:08X}' for x in sorted(blockers)))
        survivors.append((word,blockers))
assert survivors==[(0x0E38E38E,{0x0334F78C,0x0AA8ADCE})]
