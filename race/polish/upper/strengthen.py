"""Search nonnegative mixtures of Stone mark rows and Johnson harmonic-square inequalities."""
from audit_stone import marks,evalrow,F
from functools import cache
from math import comb
from scipy.optimize import linprog
import numpy as np
import json
from pathlib import Path
dir=Path(__file__).resolve().parent
@cache
def harm(p,a):
    if p==0:return F(1)
    return (comb(a,p) if p<=a else 0)-sum(F(comb(15-j,p-j)**2,comb(32-2*j,p-j))*harm(j,a) for j in range(p))
def table(M,coeff):
    rows=[[v0+M*v1+comb(M,2)*v2[s] for s in range(10)] for v0,v1,v2 in coeff]
    rows.extend([[1+(M-1)*harm(p,s)/harm(p,15) for s in range(10)] for p in range(1,16)])
    return rows
def solve(M,coeff,labels):
    H=table(M,coeff)
    scale=np.array([max(map(abs,map(float,r))) for r in H])
    mat=np.array(H,dtype=float)/scale[:,None]
    res=linprog(np.zeros(len(mat)),A_ub=mat.T,b_ub=-np.ones(10),bounds=(0,None))
    if not res.success:return
    terms=[(l,F(float(x/s)).limit_denominator(10**11)) for l,x,s in zip(labels,res.x,scale) if x>0]
    coeffs={l:v for l,v in terms}
    bounds=[sum(coeffs.get(l,0)*r[s] for l,r in zip(labels,H)) for s in range(10)]
    if max(bounds)<0:
        print('EXACT contradiction M',M,'terms',len(terms),'max',float(max(bounds)),flush=True)
        return {'M':M,'terms':[[l,str(x)] for l,x in terms],'bounds':list(map(str,bounds))}
if __name__=='__main__':
    coeff=[evalrow(m) for m in marks]
    labels=[f'mark{i+1}' for i in range(5)]+[f'degree{p}' for p in range(1,16)]
    wins=[]
    for m in range(2500,2460,-1):
        res=solve(m,coeff,labels)
        if not res:print('not excluded',m,flush=True);break
        wins.append(res)
    (dir/'strengthened.json').write_text(json.dumps(wins,indent=2)+'\n')
