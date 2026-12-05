from math import comb,floor
from functools import cache
from scipy.optimize import linprog
import numpy as np
def c(n,k):return comb(n,k) if n>=k>=0 else 0
@cache
def f(n,w):
 if w>n-w:return f(n,n-w)
 if w<6:return 1,('trivial',)
 def e(i,j):return sum((-1)**(i-t)*c(w-t,i-t)*c(w-j,t)*c(n-w+t-j,t) for t in range(i+1))
 vals=list(range(6,w+1))
 A=[[-e(i,j)/e(i,0) for i in vals] for j in range(1,w+1)];B=[1]*w
 for i in vals:
  if 2*(min(i,w-i)+min(i,n-w-i))<12:
   A.append([int(j==i) for j in vals]);B.append(1)
 res=linprog(-np.ones(len(vals)),A_ub=A,b_ub=B)
 LP=1-res.fun
 options=[(floor(LP+1e-6),('lp',LP)),(n*f(n-1,w-1)[0]//w,('one',f(n-1,w-1))),(n*f(n-1,w)[0]//(n-w),('zero',f(n-1,w)))]
 return min(options,key=lambda t:t[0])
for n,w in [(30,13),(30,14),(31,14),(31,15),(32,15)]:print(n,w,str(f(n,w))[:700])
