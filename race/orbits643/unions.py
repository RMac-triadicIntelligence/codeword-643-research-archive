"""Test native Stone and surgically chosen subsets of rotated cubic-family donors."""
import itertools,json,random,sys
from pathlib import Path
from collections import Counter
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[1]
sys.path.insert(0,str(ROOT/'multiparent'))
from run import solve
from crossover import validate,serialize
def load(p):return frozenset(int(w,16) for w in p.read_text().split())
def main():
 fs=sorted((HERE/'parents').glob('*.hex'))
 parents=[load(p)for p in fs];stones=[i for i,w in enumerate(parents)if len(w)==643]
 top=max(parents,key=len)
 pool=frozenset.union(*parents)
 (HERE/'union.hex').write_text(serialize(pool));common=frozenset.intersection(*parents)
 (HERE/'common.hex').write_text(serialize(common))
 print('parents',len(parents),'union',len(pool),'common',len(common),flush=True)
 rng=random.Random(620026);branches=[];base=stones[0]
 other=[i for i in range(len(parents))if i!=base]
 closest=sorted(other,key=lambda i:len(top&parents[i]),reverse=True)
 trials=[(stones,10),(stones[:3],5),([base,*closest[:4]],4),([base,*closest[:10]],4),(list(range(len(fs))),8)]
 trials += [([base,*rng.sample(other,k)],2) for k in [2,3,4,5,7,10]*5]
 for i,(ii,se)in enumerate(trials):
  bb=[parents[j] for j in ii]
  out,status,msg,n=solve(bb,len(top),se)
  if len(out)>len(top):
   validate(out);top=frozenset(out);(HERE/f'union_{len(top)}.hex').write_text(serialize(top))
   print('new',len(top),flush=True)
  branches.append(dict(indices=ii,timeout=se,status=status,message=msg,pool=n,found=len(out)))
  (HERE/'unions.json').write_text(json.dumps(dict(maximum_found=len(top),rows=branches),indent=2)+'\n')
  print(i,status,n,len(out),flush=True)
if __name__=='__main__':main()
