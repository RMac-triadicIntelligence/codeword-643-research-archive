"""A constructive rational Delsarte bound, with two-block shell caps."""
import json
from itertools import product
from fractions import Fraction as F
from math import comb,floor
from pathlib import Path
import numpy as np
from scipy.optimize import linprog
def C(n,k):
    return comb(n,k) if 0<=k<=n else 0
def phi(n,k,j,i):
    k=min(k,n-k)
    num=sum((-1)**(i-t)*C(k-t,i-t)*C(k-j,t)*C(n-k+t-j,t) for t in range(i+1))
    return F(num,C(k,i)*C(n-k,i))
def build(blocks,caps=None):
    kmax=[min(k,n-k) for n,k in blocks]; coords=list(product(*(range(k+1) for k in kmax)))
    nz=[p for p in coords if sum(p)>=6]
    if not nz:return 1,{'objective':'1','rows':[]}
    rows=[];names=[]
    for js in coords[1:]:
        cols=[]
        for ds in nz:
            v=F(-1)
            for (n,k),j,i in zip(blocks,js,ds):
                v*=phi(n,k,j,i)
            cols.append(v)
        rows.append(cols);names.append(['phi',list(js)])
    rhs=[1]*len(rows)
    if caps:
        for ds,upper in caps.items():
            row=[int(p==ds) for p in nz];rows.append(row);rhs.append(upper);names.append(['shell',list(ds)])
    a=np.array(rows,float);sol=linprog(-np.ones(len(nz)),A_ub=a,b_ub=rhs,bounds=(0,None),method='highs')
    if not sol.success:raise RuntimeError(sol.message)
    dual=[max(F(0),F(float(-y)).limit_denominator(10**7)) for y in sol.ineqlin.marginals]
    scale=min(sum(row[j]*y for row,y in zip(rows,dual) if y) for j in range(len(nz)))
    assert scale>0
    dual=[y/scale for y in dual];assert all(sum(row[j]*y for row,y in zip(rows,dual) if y)>=1 for j in range(len(nz)))
    obj=1+sum(y*b for y,b in zip(dual,rhs))
    detail={'blocks':blocks,'objective':str(obj),'upper':floor(obj),'rows':[(name,str(y)) for name,y in zip(names,dual) if y]}
    return floor(obj),detail
def main():
    result={};caps={}
    for i in range(6,16):
        bound,result[i]=build([(15,i),(17,i)]);caps[(i,)]=bound
        print(i,bound,flush=True)
    initial,r0=build([(32,15)])
    upper,r1=build([(32,15)],caps)
    print('plain',initial,'shell',upper,flush=True)
    Path(__file__).with_name('certificate.json').write_text(json.dumps({'shells':result,'plain':r0,'strengthened':r1},indent=2)+'\n')
if __name__=='__main__':main()
