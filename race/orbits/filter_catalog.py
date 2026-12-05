"""Convert the exhaustive workbench TSV file to symmetry representatives by blocker budget."""
import argparse
from pathlib import Path
from screenshot import orbit
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('core',type=Path);p.add_argument('catalog',type=Path)
p.add_argument('representatives',type=Path);p.add_argument('--limit',type=int,default=5)
a=p.parse_args()
core={int(x,16) for x in a.core.read_text().split()}
counts={}
with a.catalog.open() as src,a.representatives.open('w') as out:
 next(src)
 for line in src:
  fields=line.split()
  x=int(fields[0],16)
  if x in core or x!=min(orbit(x)):continue
  circle=set(orbit(x))
  if len(circle)!=5 or any((x^y).bit_count()<12 for y in circle-{x}):continue
  blockers={min(orbit(int(s,16))) for s in fields[1:]}
  if len(blockers)>a.limit:continue
  counts[len(blockers)]=counts.get(len(blockers),0)+1
  out.write(f'{x:08X}\n')
print(counts)
