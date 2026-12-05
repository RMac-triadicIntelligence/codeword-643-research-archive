"""Sample lower affine-core slices with every weight-15 word in the zero-axis section."""
import argparse
from pathlib import Path
import numpy as np
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'structure'))
from core_cosets import rref_basis,enumerate_span
import random
p=argparse.ArgumentParser();p.add_argument('original');p.add_argument('outdir');p.add_argument('--per-size',type=int,default=48);a=p.parse_args()
s=[int(x,16) for x in Path(a.original).read_text().split()];axis=1<<min(range(32),key=lambda i:sum((w>>i)&1 for w in s))
core=[w for w in s if not w&axis];rows=rref_basis(w^core[0] for w in core);span=enumerate_span(list(rows.values()))
# Every core difference has weight divisible by four. Orthogonal translates preserve its residue class.
dual_basis=[(1<<i)|sum(1<<j for j,v in rows.items() if v&(1<<i)) for i in range(32) if i not in rows]
shifts=enumerate_span(dual_basis);bw=np.array([i.bit_count() for i in range(256)],dtype='u1')
def weights(ws):return bw[ws.view(np.uint8).reshape(-1,4)].sum(axis=1)
dest=Path(a.outdir);dest.mkdir(parents=True,exist_ok=True);seen=set()
shifts=shifts[(shifts&axis)==0];shifts=shifts[weights(shifts)%4==3]
random.Random(771).shuffle(ind:=list(map(int,shifts)))
counts={}
for shift in ind:
 for i in sorted(rows, reverse=True):
  if (shift>>i)&1:shift^=rows[i]
 if shift in seen:continue
 seen.add(shift)
 words=span^shift; selected=words[weights(words)==15]
 n=len(selected); counts[n]=counts.get(n,0)+1
 if n not in (556,550,548,540,532,527) or counts[n]>a.per_size:continue
 (dest/f'core_{n}_{counts[n]:03d}.hex').write_text(''.join(f'{int(w):08X}\n' for w in sorted(selected)))
print('distinct residue-preserving cosets:',counts)
