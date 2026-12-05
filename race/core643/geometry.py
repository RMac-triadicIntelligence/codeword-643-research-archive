"""Compare Stone's actual 572-word core and orbit the unsymmetrical 643 incumbent."""
import sys,json,itertools,collections
from pathlib import Path
D=Path(__file__).resolve().parent;R=D.parents[1]
sys.path.insert(0,str(R/'race/stone/upstream'))
from generate_643 import TRANSLATE,GENERATORS,REMOVALS,ADDITIONS
sys.path.insert(0,str(R/'race/polish'))
from align import maps,permute
def read(p):return {int(t,16) for t in p.read_text().split()}
def save(p,w):p.write_text(''.join(f'{v:08X}\n' for v in sorted(w)))
span=[TRANSLATE]
for g in GENERATORS:span+= [x^g for x in span]
core={w for w in span if w.bit_count()==15}
book=read(R/'race/stone/stone_643.hex');assert core-REMOVALS|ADDITIONS==book
save(D/'core572.hex',core)
geoms={}
for label,p in [('core102',R/'race/core/core_102.hex'),('core114',R/'race/core/core_114.hex'),('self',D/'core572.hex')]:
 target=read(p);perms=list(maps(core,target));geoms[label]=perms
 print(label,'conversions',len(perms),flush=True)
 if label=='self':
  for i,m in enumerate(perms):
   b={permute(x,m) for x in book};c={permute(x,m) for x in REMOVALS}
   save(D/f'rotation{i}.hex',b);save(D/f'holes{i}.hex',c)
   print(i,'overlap book',len(b&book),'shared holes',len(c&REMOVALS),'map',m,flush=True)
(D/'geometry.json').write_text(json.dumps(geoms,indent=2)+'\n')
common=core-set().union(*(read(D/f'holes{i}.hex') for i in range(5)))
save(D/'common_core.hex',common)
(D/'identity.txt').write_text(' '.join(map(str,range(32)))+'\n')
(D/'rotation_map.txt').write_text(' '.join(map(str,geoms['self'][1]))+'\n')
