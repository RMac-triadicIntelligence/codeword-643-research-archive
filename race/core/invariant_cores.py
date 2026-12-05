"""Generate every translate of the rank-10 BCH slice fixed by a fivefold permutation."""
from pathlib import Path
import sys,itertools,collections
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'structure'))
from core_cosets import rref_basis
p=Path(__file__).resolve().parent
base=[int(x,16) for x in (p/'core_102.hex').read_text().split()]
axis=next(i for i in range(32) if all(not (w>>i&1) for w in base))
pmap=list(map(int,(p/'map_102.txt').read_text().split()));seen=set();cycle=[]
for i in range(32):
 if i in seen:continue
 u=i;m=0
 while u not in seen:m|=1<<u;seen.add(u);u=pmap[u]
 if not m>>axis&1:cycle.append(m)
span=[0];basis=list(rref_basis([x^base[0] for x in base]).values())
assert len(basis)==10
for row in basis:span += [x^row for x in span]
shifts=[0]
for c in cycle:shifts += [s^c for s in shifts]
seen=set();hist=collections.Counter();i=0
dest=p/'invariant_inputs';dest.mkdir(exist_ok=True)
for s in shifts:
 if s in seen: continue
 words={s^x for x in span};seen.update(words);core=sorted(x for x in words if x.bit_count()==15)
 hist[len(core)] += 1
 if len(core)>=527:
  (dest/f'core_{len(core)}_{s:08x}.hex').write_text(''.join(f'{x:08X}\n' for x in core))
print(dict(sorted(hist.items())))
