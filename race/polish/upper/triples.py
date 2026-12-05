"""Three-point constant-weight feasibility with conditional moment matrices."""
from itertools import combinations_with_replacement
from math import comb
from pathlib import Path
from functools import cache
from fractions import Fraction
import json
import numpy as np
from scipy.optimize import linprog
from scipy.sparse import csr_matrix,vstack
base=Path(__file__).resolve().parent
M=2500; w=15;n=32
def c(n,k):return comb(n,k) if n>=k>=0 else 0
@cache
def harmonic(n,a,b,s,p):
    if p==0:return Fraction(1)
    if p>min(a,b,n-a,n-b):return Fraction(0)
    return c(s,p)-sum(Fraction(c(a-j,p-j)*c(b-j,p-j),c(n-2*j,p-j))*harmonic(n,a,b,s,j) for j in range(p))
def ratio(n,a,i,p):
    return harmonic(n,a,a,a-i,p)/harmonic(n,a,a,a,p)
rs=list(range(6,16))
tri=[]
for ds in combinations_with_replacement(rs,3):
    i,j,k=ds
    for t in range(w+1):
        if min(t,w-i-t,w-j-t,w-k-t,i+j-w+t,i+k-w+t,j+k-w+t,n-i-j-k-t)>=0:tri.append((ds,t))
cols=10+len(tri)
print('variables',cols,flush=True)
def new():return np.zeros(cols)
def parts():
    eq=[];bs=[];le=[];ub=[]
    R=new();R[:10]=1;eq.append(R);bs.append(M-1)
    for l,i in enumerate(rs):
        R=new();R[l]=-(M-2)/2
        for k,(ds,t) in enumerate(tri): R[10+k]=ds.count(i)
        eq.append(R);bs.append(0)
    for p in range(1,16):
        R=new();R[:10]=[float(-ratio(32,15,i,p)) for i in rs]
        le.append(R);ub.append(1.)
    return eq,bs,le,ub
def matrices():
    blocks={}
    for p,q in [(p,q) for p in range(8) for q in range(9) if p+q<=8]:
        allowed=[i for i in rs if p<=min(15-i,i) and q<=min(i,17-i)]
        h=len(allowed); ix={i:v for v,i in enumerate(allowed)}
        vals=np.zeros((h,h,cols));scale={}
        for l,i in enumerate(allowed):
            norm=harmonic(15,15-i,15-i,15-i,p)*harmonic(17,i,i,i,q)
            scale[i]=max(1,round(np.sqrt(float(norm))))
            vals[l,l,i-6]=float(norm)/scale[i]**2
        for k,(ds,t) in enumerate(tri):
            for role in range(3):
                i,j,opp=ds[role-1],ds[role],ds[(role+1)%3]
                if i not in ix or j not in ix:continue
                val=float(harmonic(15,15-i,15-j,t,p)*harmonic(17,i,j,w-opp-t,q))/(scale[i]*scale[j])
                a,b=ix[i],ix[j]
                vals[a,b,10+k]+=val
                vals[b,a,10+k]+=val
        if (p,q)==(0,0):
            joint=np.zeros((h+1,h+1,cols))
            joint[1:,1:]=vals
            joint[0,0,:10]=1/(M-1)
            for i in allowed:
                joint[0,ix[i]+1,i-6]=joint[ix[i]+1,0,i-6]=1
            allowed=[0]+allowed
            vals=joint
        blocks[p,q]=(allowed,vals)
    return blocks

def main():
    eq,bs,le,ub=parts();bl=matrices()
    for (p,q),(ix,A) in bl.items():
        for i in range(len(ix)):
            le.append(-A[i,i]);ub.append(0.)
    cuts=[]
    for it in range(80):
        r=linprog(np.zeros(cols),A_ub=csr_matrix(np.array(le)),b_ub=np.array(ub),A_eq=csr_matrix(np.array(eq)),b_eq=np.array(bs),method='highs')
        print(it,len(le),r.status,r.message[:45],flush=True)
        if not r.success:
            if r.status==2:(base/'triple_cuts2.json').write_text(json.dumps(cuts,separators=(',',':')))
            break
        nadd=0
        for (p,q),(ix,A) in bl.items():
            g=np.tensordot(A,r.x,axes=(2,0));ev,V=np.linalg.eigh(g)
            for k in range(len(ev)):
                if ev[k]>-.05:break
                v=np.round(V[:,k]*1000).astype(int)
                row=np.einsum('i,ijc,j->c',v/1000,A,v/1000)
                le.append(-row);ub.append(0.)
                cuts.append([p,q,list(map(int,v))]);nadd+=1
        print('cuts',nadd,flush=True)
        if not nadd:break
if __name__=='__main__':main()
