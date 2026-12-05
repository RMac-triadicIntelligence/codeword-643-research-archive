from math import comb
from scipy.optimize import linprog
import numpy as np
from fractions import Fraction
n=32;w=15
def choose(n,k):return comb(n,k) if n>=k>=0 else 0
def e(i,j):return sum((-1)**(i-t)*choose(w-t,i-t)*choose(w-j,t)*choose(n-w+t-j,t) for t in range(i+1))
def row(j):return [e(i,j)/e(i,0) for i in range(6,16)]
A=[[-v for v in row(j)] for j in range(1,16)];B=[1]*15
for m in range(5):
 if m==1:A.append([0]*7+[1/4,1,1]);B.append(1)
 if m==2:A.append([0]*8+[1,1]);B.append(1)
 res=linprog(-np.ones(10),A_ub=A,b_ub=B,bounds=(0,None))
 print('max',1-res.fun,'distribution',np.round(res.x,2),'dual',[(k+1,round(-x,2)) for k,x in enumerate(res.ineqlin.marginals) if abs(x)>1e-5])
