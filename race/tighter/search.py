import json
import sys
from fractions import Fraction as F
from pathlib import Path
import numpy as np
from scipy.optimize import linprog
from base import conditional,row_for,johnson,source
def candidates(m,expanded):
    rows=[];params=[]
    def add(name,vs):
        params.append(name);rows.append(vs)
    for j in range(1,16):add(['johnson',j],johnson(m,j))
    for a,b,bs,alpha,beta,c,_ in source.MARKS:
        add(['mark',a,b,bs,alpha,beta,c],row_for(m,(a,b,bs,alpha,beta,c)))
    if expanded:
        # Other block partitions yield the same markwise inequality when the lattice is identical.
        for a,b,bs,alpha,beta,c,_ in source.MARKS:
            if not bs:continue
            n=32-a-b-sum(bs);g=__import__('math').gcd(*bs)
            def parts(s,minimum=2):
                if s==0:yield ()
                for i in range(minimum,s+1):
                    for rest in parts(s-i,i):yield (i,)+rest
            for aa in range(32-n):
                for bb in range(32-n-aa):
                    for z in parts(32-n-aa-bb):
                        if not z or __import__('math').gcd(*z)%g or (aa-a)%g:continue
                        u,v,_=conditional(aa,bb,z)
                        # Choose centers making the residue condition on centered variables identical.
                        for k in range(int(m*u)-1,int(m*u)+2):
                            for l in range(int(m*v)-1,int(m*v)+2):
                                if ((15-aa)*k-n*l-(15-a)*alpha+n*beta)%g:continue
                                p=(aa,bb,z,k,l,c);add(['mark',*p],row_for(m,p))
    # Normalize to comparable magnitudes. The LP maximizes the worst separation.
    fac=[max(abs(z) for z in r) or F(1) for r in rows]
    h=np.asarray([[float(z/f) for z in r] for f,r in zip(fac,rows)])
    A=np.c_[h.T,np.ones(10)]; objective=np.zeros(len(rows)+1);objective[-1]=-1
    result=linprog(objective,A_ub=A,b_ub=np.zeros(10),A_eq=[np.r_[np.ones(len(rows)),0]],b_eq=[1],bounds=[(0,None)]*len(rows)+[(None,None)],method='highs')
    margin=result.x[-1]
    print(m,len(rows),'margin',margin,flush=True)
    if margin<=0:return
    weights=[F(float(x)).limit_denominator(10**10)/f for x,f in zip(result.x[:-1],fac)]
    out=[sum(w*r[j] for w,r in zip(weights,rows) if w) for j in range(10)]
    if max(out)>=0:return
    dest=Path(__file__).with_name(f'forbid_{m}.json')
    dest.write_text(json.dumps({'M':m,'rows':[[p,str(w)] for p,w in zip(params,weights) if w],'overlaps':[str(r) for r in out]},indent=2)+'\n')
    print('strict exact sign confirmed',m,'nonzero rows',sum(bool(w) for w in weights),flush=True)
if __name__=='__main__':
    for m in map(int,sys.argv[2:]):candidates(m,sys.argv[1]=='expanded')
