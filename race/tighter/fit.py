"""Fit quadratic nonnegative statistics to rule out an assumed code cardinality."""
import argparse,json,math
from fractions import Fraction as F
from pathlib import Path
import numpy as np
from scipy.optimize import linprog
from scipy.sparse import block_diag,csr_matrix,vstack,hstack
from base import conditional,row_for
def marks(m,mode):
    base=[(4,0,()),(1,1,(2,2)),(0,1,(2,2,2)),(0,0,(2,2,2,2)),(1,0,(2,3))]
    if mode>0:
        base+= [(a,degree-2*p-a,(2,)*p) for degree in [3,4,5,6] for p in range(degree//2+1) for a in range(degree-2*p+1)]
        base+= [(a,rest-a,z) for z in [(3,),(2,3),(3,3),(2,2,3),(4,)] for rest in range(3) for a in range(rest+1)]
    if mode>1:
        base+=[(a,d-a,(2,)*p) for p in [1,2,3,4] for d in [1,2,3] for a in range(d+1)]
    result=[]
    for a,b,z in dict.fromkeys(base):
        u,v,_=conditional(a,b,z);result.append((a,b,z,math.floor(m*u),math.floor(m*v)))
    return result
def constraints(p,rad):
    a,b,z,alpha,beta=p
    n=32-a-b-sum(z);g=math.gcd(*z) if z else 0
    cols=[]
    for x in range(-rad,rad+1):
        if not z:js=[(15-a)*(x+alpha)-n*beta]
        else:
            # Restrict the fit only; the resulting rational inequality is checked over its full domain.
            js=range(-n*rad,n*rad+1)
        for j in js:
            if z and (j+n*beta-(15-a)*(x+alpha))%g:continue
            t=j/n;r=j%n
            cols.append([1,x,t,x*x,x*t,t*t,r*(n-r)/n**2])
    if z:
        for x in (-2400,-120,-20,20,120,2400):
            for slot in range(-12,13):
                j0=round(n*x*slot/8)
                j=j0+((15-a)*(x+alpha)-n*beta-j0)%g
                t=j/n;r=j%n
                cols.append([1,x,t,x*x,x*t,t*t,r*(n-r)/n**2])
    mat=np.array(cols);return -mat/np.maximum(1,np.max(np.abs(mat),axis=1)[:,None])
def adjust(p,coeff,m):
    a,b,z,alpha,beta=p;n=32-a-b-sum(z);A,B,C,D,E,Q,G=coeff
    if G<0:return None
    minimum=F(0);arg=None
    if not z:
        for Z in range(m+1):
            x=Z-alpha;j=(15-a)*Z-n*beta;t=F(j,n);r=j%n
            h=A+B*x+C*t+D*x*x+E*x*t+Q*t*t+G*F(r*(n-r),n*n)
            if h<minimum:minimum,arg=h,(x,j)
    else:
        if Q<=0:
            if Q<0 or C or E:return None
            # Q=C=E=0. The variance has minimum zero or greater.
            for x in range(-m-alpha,m-alpha+1):
                h=A+B*x+D*x*x
                if h<minimum:minimum,arg=h,(x,0)
        else:
            mod=math.gcd(*z);period=n*mod
            # Integer numerator arithmetic, exhaust all x. For each residue take the nearest integer.
            den=math.lcm(*(v.denominator for v in coeff));Ai,Bi,Ci,Di,Ei,Qi,Gi=[int(v*den) for v in coeff]
            best=0
            for x in range(-m-alpha,m-alpha+1):
                base=Ai+Bi*x+Di*x*x;slope=Ci+Ei*x
                if 4*Qi*base>=slope*slope:continue
                for j0 in range(((15-a)*(x+alpha)-n*beta)%mod,period,mod):
                    divisor=2*Qi*period;num=-slope*n-2*Qi*j0
                    k=(2*num+divisor)//(2*divisor);j=j0+period*k;r=j%n
                    h=base*n*n+slope*n*j+Qi*j*j+Gi*r*(n-r)
                    if h<best:best,arg=h,(x,j)
            minimum=F(best,den*n*n)
    c=list(coeff);c[0]-=minimum
    return c,minimum,arg
def solve(m,mode,rad):
    ps=marks(m,mode);k=len(ps);columns=[]
    for p in ps:
        columns.extend([row_for(m,(*p,[int(i==j) for i in range(7)])) for j in range(7)])
    H=np.array(columns,float).T
    blocks=block_diag([csr_matrix(constraints(p,rad)) for p in ps],format='csr')
    A=vstack((hstack((blocks,csr_matrix((blocks.shape[0],1)))),csr_matrix(np.c_[H,-np.ones(10)])))
    obj=np.zeros(7*k+1);obj[-1]=1;norm=np.tile([0,0,0,1,0,1,1],k)
    bounds=[bound for p in ps for bound in [(None,None),(None,None),(None,None),(0,None),(None,None),(0,None),(0,None)]]+[(None,None)]
    extra=[]
    for iteration in range(18):
        extraA=vstack([A,csr_matrix(extra)]) if extra else A
        r=linprog(obj,A_ub=extraA,b_ub=np.zeros(extraA.shape[0]),A_eq=np.r_[norm,0][None,:],b_eq=[1],bounds=bounds,method='highs')
        if not r.success: print(m,r.message,flush=True);return
        print(m,'marks',k,'fit radius',rad,'predicted',r.fun,flush=True)
        rows=[];values=[F() for _ in range(10)]
        anycuts=False
        for bi,(p,c) in enumerate(zip(ps,r.x[:-1].reshape(-1,7))):
            if np.linalg.norm(c)<1e-10:continue
            coeff=[F(float(x)).limit_denominator(10**8) for x in c]
            correction=adjust(p,coeff,m)
            if correction is None:
                coeff[5]=max(coeff[5],F(1,10**12))
                correction=adjust(p,coeff,m)
            good,amt,arg=correction;print(' row',p,'correction',float(amt),'at',arg,flush=True)
            if amt < F(-1,10**8) and arg is not None:
                x,j=arg;a,b,z,al,be=p;n=32-a-b-sum(z);t=j/n;r0=j%n
                vec=np.array([1,x,t,x*x,x*t,t*t,r0*(n-r0)/n**2])
                cut=np.zeros(7*k+1);cut[7*bi:7*bi+7]=-vec/max(1,np.max(np.abs(vec)))
                extra.append(cut);anycuts=True
            rows.append([*p,list(map(str,good))])
            for i,v in enumerate(row_for(m,(*p,good))):values[i]+=v
        print('actual maximum',float(max(values)),flush=True)
        if max(values)<0:
            dest=Path(__file__).with_name(f'fit_forbid_{m}.json')
            dest.write_text(json.dumps(dict(M=m,rows=rows,conditional=list(map(str,values))),indent=2)+'\n')
            return
        if not anycuts or r.fun>=-1e-8:return
if __name__=='__main__':
    import sys
    solve(*map(int,sys.argv[1:]))
