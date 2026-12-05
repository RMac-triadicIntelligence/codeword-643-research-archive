"""Enumerate odd truth tables modulo quadratic functions and affine variable changes."""
from collections import deque
from pathlib import Path
def mask(test):
    return sum(1<<x for x in range(32) if test(x))
basis={}
def reduce(v):
    for k in sorted(basis, reverse=True):
        if v>>k&1:
            v ^= basis[k]
    return v
for a in [2**32-1]+[mask(lambda x,i=i: x>>i&1) for i in range(5)]+[mask(lambda x,i=i,j=j: (x>>i)&(x>>j)&1) for i in range(5) for j in range(i)]:
    v=reduce(a)
    basis[v.bit_length()-1]=v
free=[k for k in range(32) if k not in basis]
def perm(x,i):
    if i==0:return ((x<<1)&31)|(x>>4)
    if i==1:return x^((x&1)<<1)
    return x^1
# Cyclic permutation, an elementary transvection and translation generate AGL(5,2).
gens=[[reduce(1<<perm(k,i)) for k in free] for i in range(3)]
keys=[0];images=[[0] for _ in gens]
for j,k in enumerate(free):
    keys+= [b^(1<<k) for b in keys]
    for im,gen in zip(images,gens):
        im+= [b^gen[j] for b in im]
move={x:ys for x,*ys in zip(keys,*images)}
remaining={x for x in keys if x.bit_count()%2}
classes=[]
while remaining:
    x=min(remaining,key=lambda x:(x.bit_count(),x));queue=deque([x]);remaining.remove(x);size=0
    while queue:
        z=queue.popleft();size+=1
        for y in move[z]:
            if y in remaining:
                remaining.remove(y);queue.append(y)
    classes.append((x,size))
assert sum(s for _,s in classes)==32768
Path(__file__).with_name('shifts.tsv').write_text(''.join(f'{v:08x}\t{n}\n' for v,n in classes))
print(classes)
