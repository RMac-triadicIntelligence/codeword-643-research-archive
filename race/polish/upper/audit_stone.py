"""Independent exact audit of the five rows in Blake Stone's December 5 note.

Input constants transcribed from proof.tex. Uses finite differences of the mark
statistic itself, without computing the published pair kernels or linear term.
"""
from fractions import Fraction as F
from functools import cache
from math import comb,gcd,ceil
from collections import defaultdict
from pathlib import Path
import json

marks=[
(4,0,(),94,37,(-156,-440,0,139,0,0,2352),87),
(1,1,(2,2),-20,-8,(6,54,-117,50,-208,221,52),19417),
(0,1,(2,2,2),4,4,(24,192,-400,183,-750,775,150),1429),
(0,0,(2,2,2,2),6,1,(120,176,-352,61,-240,240,48),11813),
(1,0,(2,3),-21,-13,(20,-221,442,221,-884,884,208),2049)]
M=2500

def lattice(mark,row):
    a,b,blocks,alpha,beta,(A,B,C,D,E,J,G),_=mark
    n=32-a-b-sum(blocks);g=gcd(*blocks) if blocks else 1
    check=[];minima=[]
    if row==4:
        assert g==1 and (A,B,C,D,E,J)==(20,-221,442,221,-884,884)
        # z+2, j+n leaves z-2j/n and j modulo n unchanged.
        domain=range(2)
    else:
        # Every h is 0,+1 or -1, so all relevant integer Z lie in [-M,M].
        domain=range(-M-alpha,M+1-alpha)
    for z in domain:
        constant=A+B*z+D*z*z;linear=C+E*z
        if not blocks:
            if constant>=0:continue
            js=[(15-a)*(z+alpha)-n*beta]
        else:
            if 4*J*constant>=linear**2:continue
            center=F(-linear*n,2*J);m=n*g
            # Interval contains a nearest lattice point from every eligible residue.
            js=[j for j in range(int(center)-m-1,int(center)+m+2) if (j+n*beta-(15-a)*(z+alpha))%g==0]
        v=min(constant*n*n+linear*j*n+J*j*j+G*(j%n)*(n-j%n) for j in js)
        assert v>=0
        check.append(z);minima.append(v)
    return {'z':check,'minima_n_squared':minima}

def nonzero_marks(mark,s):
    a,b,blocks,*_=mark
    counts=(s,15-s,15-s,s+2) # both, first only, second only, neither
    states={(counts,1,1):1}; denom=1;t=32
    work=[(1,(0,),False)]*a+[(1,(3,),False)]*b+[(width,range(4),True) for width in blocks]
    for width,allowed,signed in work:
        following=defaultdict(int);denom*=comb(t,width);t-=width
        for (remaining,h,k),count in states.items():
            for c in allowed:
                if remaining[c]<width:continue
                updated=list(remaining);updated[c]-=width
                hs=-1 if signed and width%2==0 and c in (2,3) else 1
                ks=-1 if signed and width%2==0 and c in (1,3) else 1
                following[tuple(updated),h*hs,k*ks]+=count*comb(remaining[c],width)
        states=following
    return states,denom

def statistic(mark,remaining,h,k):
    a,b,blocks,alpha,beta,coef,_=mark
    A,B,C,D,E,J,G=coef;n=sum(remaining)
    values=(h+k,h,k,0)
    mu=F(sum(t*u for t,u in zip(remaining,values)),n)
    variance=F(sum(t*u*u for t,u in zip(remaining,values)),n)-mu**2
    z=h+k-alpha;t=mu-beta
    return A+B*z+C*t+D*z*z+E*z*t+J*t*t+G*variance

def evalrow(mark):
    states,den=nonzero_marks(mark,15)
    value0=statistic(mark,(sum(next(iter(states))[0]),0,0,0),0,0)
    first=sum(count*(statistic(mark,r,h,0)-value0) for (r,h,k),count in states.items())/den
    both=[]
    for s in range(10):
        states,den=nonzero_marks(mark,s)
        # Nonzero second differences require both h and k to be nonzero.
        diff=sum((count*(statistic(mark,r,h,k)-statistic(mark,r,h,0)-statistic(mark,r,0,k)+value0) for (r,h,k),count in states.items()),F(0))/den
        both.append(diff)
    return value0,first,both
def main():
    exact=[]
    checks=[lattice(m,i) for i,m in enumerate(marks)]
    coeff=[evalrow(m) for m in marks]
    for s in range(10):
        exact.append(sum(m[-1]*(v0+M*v1+comb(M,2)*v2[s]) for m,(v0,v1,v2) in zip(marks,coeff)))
    assert max(exact)==F(-91770437,105183) and exact.index(max(exact))==6
    print(json.dumps({'M':M,'lattice':checks,'conditional_bounds':list(map(str,exact)),'ceilings':list(map(ceil,exact)),'maximum_overlap':6,'maximum':str(max(exact))},indent=2))
if __name__=='__main__':main()
