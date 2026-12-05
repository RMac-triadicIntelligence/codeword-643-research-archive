from collections import Counter,defaultdict
from itertools import count
def space(n):
 a=[int(x,16) for x in open(n)]
 rare=min(range(32),key=lambda j:sum((x>>j)&1 for x in a))
 c=[x for x in a if (x>>rare)&1==0]
 b={}
 for x in c:
  y=x^c[0]
  while y:
   i=y.bit_length()-1
   if i not in b:b[i]=y;break
   y^=b[i]
 v=[c[0]]
 for x in b.values():v.extend([y^x for y in v])
 low=[x for x in v if x.bit_count() in (7,23)]
 edges=[set() for _ in range(32+len(low))]
 color=[0]*32+[x.bit_count() for x in low]
 for i,x in enumerate(low):
  for j in range(32):
   if (x>>j)&1:edges[j].add(32+i);edges[32+i].add(j)
 return a,rare,v,edges,color
import sys, json
a,ra,va,ga,ca=space(sys.argv[1]);b,rb,vb,gb,cb=space(sys.argv[2]); got=0;test=0; maps=[]
def equiv(source, target):
 def refine(c,d):
  while 1:
   cd={}
   def make(cols,edges):
    res=[]
    for i,n in enumerate(edges):
     lab=(cols[i],tuple(sorted(cols[j] for j in n)))
     if lab not in cd:cd[lab]=len(cd)
     res.append(cd[lab])
    return res
   c2=make(c,ga);d2=make(d,gb)
   if Counter(c2)!=Counter(d2):return None
   if len(set(c2))==len(set(c)):return c2,d2
   c,d=c2,d2
 def subtree(c,d):
  global got,test
  cd=refine(c,d)
  if cd is None:return
  c,d=cd;cnt=Counter(c[:32]);bins=[(num,k)for k,num in cnt.items()if num>1]
  if not bins:
   test+=1;m=[d.index(k) for k in c[:32]]
   cv=lambda x:sum(((x>>i)&1)<<p for i,p in enumerate(m))
   if set(map(cv,va))!=set(vb):return
   maps.append(m)
   got+=1
   for x in a:
    if x>>ra&1:pool.add(cv(x))
   if got==1:print(m,flush=True)
  else:
   _,k=min(bins);p=c.index(k);nc=max(c)+1
   for j in range(32):
    if d[j]!=k:continue
    cc,dd=c.copy(),d.copy();cc[p]=nc;dd[j]=nc
    subtree(cc,dd)
 subtree(source,target)
pool=set(b)
equiv(ca,cb)
print('iso',got,'tested',test,'pool',len(pool),flush=True)
with open(sys.argv[3],'w') as out:json.dump(maps,out)
