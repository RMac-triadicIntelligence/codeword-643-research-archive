"""Compare the external 643 affine span with the two Gold span families."""
from pathlib import Path
import sys,json,subprocess
from math import comb
from collections import Counter
import numpy as np
folder=Path(__file__).resolve().parent;root=folder.parents[2]
sys.path.insert(0,str(root/'race/geometry')); from geometry import rref_basis,enumerate_span
sys.path.insert(0,str(root/'race/stone/upstream'));import generate_643 as stone
rows=rref_basis([*stone.GENERATORS,0xffffffff]);free=[i for i in range(32) if i not in rows];db=[(1<<i)|sum(1<<j for j,v in rows.items() if v&(1<<i)) for i in free]
pop=np.array([i.bit_count() for i in range(256)])
def wt(v):return pop[v.view(np.uint8).reshape(-1,4)].sum(axis=1)
kraw=np.array([sum((-1)**j*comb(k,j)*comb(32-k,15-j) for j in range(16) if j<=k and 15-j<=32-k) for k in range(33)])
vals=kraw[wt(enumerate_span(db))];del db
for i in range(len(free)):
    a=vals.reshape(-1,2,1<<i);l=a[:,0].copy();a[:,0]+=a[:,1];a[:,1]=l-a[:,1]
vals//=len(vals);print('external coset spectrum',sorted(Counter(map(int,vals)).items()),flush=True)
for tag,files in [('cubic',sorted((root/'race/geometry/families/d3').glob('core*.hex'))),('allen',sorted((root/'race/geometry/families/d7').glob('core*.hex')))]:
 for f in files:
    out=folder/f'{tag}_{f.stem}.json'
    result=subprocess.run([sys.executable,'-B',str(root/'race/bridge/align.py'),str(root/'race/stone/stone_643.hex'),str(f),str(out)],capture_output=True,text=True,check=True)
    print(tag,f.name,result.stdout,flush=True)
