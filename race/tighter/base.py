"""Exact certificate building blocks. A row is a nonnegative expected statistic."""
from fractions import Fraction as F
from functools import lru_cache
from itertools import product
from math import comb, prod
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'stone'/'upstream'))
import verify as source
@lru_cache(None)
def conditional(a,b,blocks):
    n=32-a-b-sum(blocks)
    u=v=F()
    for p,left in source.assignments((15,17),a,b,blocks,(1,-1)):
        u+=p;v+=p*F(left[0],n)
    kernels=[]
    for s in [*range(10),15]:
        row=[F(0)]*4
        for p,left in source.assignments((s,15-s,15-s,s+2),a,b,blocks,(1,-1,-1,1)):
            xy,xx,yy,_=left
            x,y=F(xy+xx,n),F(xy+yy,n)
            for i,val in enumerate((1,y,x*y,F(xy,n)-x*y)):row[i]+=p*val
        kernels.append(row)
    return u,v,kernels
def row_for(m,params):
    a,b,blocks,alpha,beta,c=params
    A,B,C,D,E,K,G=c;u,v,kernels=conditional(a,b,tuple(blocks));u*=m;v*=m
    c0=A+B*(u-alpha)+C*(v-beta)+D*(alpha**2-2*alpha*u)+E*(alpha*beta-alpha*v-beta*u)+K*(beta**2-2*beta*v)
    def r(h):return sum(x*y for x,y in zip(h,(D,E,K,G)))
    return [c0+m*r(kernels[-1])+m*(m-1)*r(h) for h in kernels[:-1]]
def ph(j,i):
    def C(n,k):return comb(n,k) if 0<=k<=n else 0
    return F(sum((-1)**(i-t)*C(15-t,i-t)*C(15-j,t)*C(17+t-j,t) for t in range(i+1)),C(15,i)*C(17,i))
def johnson(m,j):
    return [m+m*(m-1)*ph(j,15-s) for s in range(10)]
