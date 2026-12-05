"""Screen Frobenius-invariant weight-15 slices, including submaximal sizes."""
import sys, itertools, json
from pathlib import Path
from collections import Counter
import numpy as np
from geometry import power, permute, reduced, rref_basis, enumerate_span, multiply
def main():
 weight=int(sys.argv[2]) if len(sys.argv)>2 else 15
 minimum=int(sys.argv[3]) if len(sys.argv)>3 else 500
 out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
 square=tuple(multiply(x,x,37) for x in range(32))
 orbits=[]; seen=set()
 for j in range(32):
  if j in seen:continue
  orbit=[j];n=square[j]
  while n!=j:
   orbit.append(n);n=square[n]
  seen.update(orbit);orbits.append(orbit)
 totals={}
 for d in [3,5]:
  pack=lambda fn:sum(1<<x for x in range(32) if fn(x)&1)
  rows=rref_basis([pack(lambda x,b=b:x>>b) for b in range(5)]+[pack(lambda x,b=b:power(x,d)>>b) for b in range(5)])
  span=[int(x) for x in enumerate_span(list(rows.values()))]; found=set();entries=[]
  for takes in itertools.product([0,1],repeat=8):
   shift=sum(1<<x for orb,t in zip(orbits,takes) if t for x in orb)
   if shift&1:continue
   rep=reduced(shift,rows)
   if rep in found:continue
   found.add(rep);words=sorted(shift^l for l in span if (shift^l).bit_count()==weight)
   if len(words)<minimum:continue
   stem=f'd{d}_{len(words)}_{len(entries):02d}';(out/(stem+'.hex')).write_text(''.join(f'{x:08X}\n' for x in words))
   entries.append((len(words),stem))
  totals[d]=entries
 (out/'map.txt').write_text(' '.join(str(i) for i in square)+'\n')
 (out/'slices.json').write_text(json.dumps(totals,indent=2)+'\n')
 print([(d,Counter(n for n,_ in es)) for d,es in totals.items()])
if __name__=='__main__':main()
