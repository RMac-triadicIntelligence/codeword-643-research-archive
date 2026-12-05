from probe import choose,row
from scipy.optimize import linprog
import numpy as np
M=2500
A=[[-v for v in row(j)] for j in range(1,16)];B=[1]*15
for t in range(1,16):
  for p in range(t+1):
    # Uniform color-pattern incidences for p specified ones and (t-p) zeros.
    # Ground patterns count C(n,t)C(t,p); a word hits C(w,p)C(n-w,t-p).
    count=choose(32,t)*choose(t,p);hits=choose(15,p)*choose(17,t-p)
    q,r=divmod(M*hits,count)
    needed=(count*q*q+r*(2*q+1))/M
    A.append([-choose(15-i,p)*choose(17-i,t-p) for i in range(6,16)])
    B.append(hits-needed)
  res=linprog(-np.ones(10),A_ub=A,b_ub=B,A_eq=[list(np.ones(10))],b_eq=[M-1],bounds=(0,None), options={'presolve':True})
  if not res.success:print(t,res.message);break
  print('moment',t,'upper',1-res.fun)
