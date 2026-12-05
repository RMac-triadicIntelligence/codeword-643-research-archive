"""Align each native core with the 643 core and retain distinct near-best individual codebooks."""
from pathlib import Path
from collections import Counter
import json,sys
HERE=Path(__file__).resolve().parent
RACE=HERE.parent
ROOT=RACE.parent
sys.path.insert(0,str(RACE/'polish'));sys.path.insert(0,str(RACE/'stone/upstream'))
from align import maps,permute
from generate_643 import ADDITIONS,REMOVALS,generate
def load(p):return frozenset(int(w,16)for w in p.read_text().split())
def emit(p,ws):p.write_text(''.join(f'{w:08X}\n' for w in sorted(ws)))
def main():
 stone=frozenset(generate());target=(stone-ADDITIONS)|REMOVALS
 emit(HERE/'native_core.hex',target)
 out=HERE/'parents';out.mkdir(exist_ok=True)
 emitted={}
 def add(ws,label):
  if ws in emitted:return
  path=out/f'p{len(emitted):04d}.hex';emit(path,ws);emitted[ws]=(path.name,label)
 add(stone,'Stone raw')
 groups=[(target,[('native',stone)]),(load(RACE/'orbits/dot_core572.hex'),[])]
 for key in (102,114):
  ref=load(RACE/f'core/core_{key}.hex')
  groups.append((ref,[]))
 groups.append((load(RACE/'geometry/families/d3/core_00.hex'),[]))
 files=list((RACE/'geometry/probes').glob('*.hex'))+list((RACE/'orbits/coset2').glob('equal_*.hex'))+[RACE/'orbits/dot_w15.hex']+list((RACE/'records').glob('*.hex'))+list((ROOT/'structure').glob('*.hex'))+list((RACE/'core').glob('*.hex'))+list((RACE/'polish').glob('*.hex'))
 for f in files:
  ws=load(f)
  if len(ws) <628 or len(ws)>645 or not all(w.bit_count()==15 for w in ws):continue
  choices=[(len(ws&core),i) for i,(core,_) in enumerate(groups)];over,i=max(choices)
  if over>=490:groups[i][1].append((str(f.relative_to(ROOT)),ws))
 metadata=[]
 for core,parents in groups:
  fp=sorted(core)
  perms=list(maps(core,target));print('core',fp[0],'maps',len(perms),'parents',len(parents),flush=True)
  metadata.append(dict(core=fp[0],size=len(core),maps=perms,parents=[n for n,ws in parents]))
  for i,p in enumerate(perms):
   for n,ws in parents:add(frozenset(permute(w,p)for w in ws),f'{n} map {i}')
 (HERE/'manifest.json').write_text(json.dumps(dict(groups=metadata,parents={n:l for n,l in emitted.values()}),indent=2)+'\n')
 print('unique books',len(emitted),'best shared overlaps',Counter(len(stone&x)for x in emitted).most_common(12),flush=True)
if __name__=='__main__':main()
