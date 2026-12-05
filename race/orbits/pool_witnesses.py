"""Test bounded unions of the order-five walk's alternative orbit subsets, in individual words."""
import argparse
import json
import random
import sys
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parents[1]/'multiparent'))
from run import solve
def load(p):return frozenset(int(x,16) for x in p.read_text().split())
def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('directory',type=Path);parser.add_argument('--seconds',type=float,default=2);parser.add_argument('--receipt',type=Path,default=HERE/'union_results.json');args=parser.parse_args()
 start=load(HERE/'dot_w15.hex')
 files=sorted(args.directory.glob('*.hex'));books=[load(f) for f in files]
 rng=random.Random(2976162)
 selections=[list(range(len(books)))]
 for k in [3,6,10,20,35]*3:
  selections.append(sorted(rng.sample(range(len(books)),min(k,len(books)))))
 rows=[];best=start
 for ids in selections:
  result,status,message,eligible=solve([start,*[books[i] for i in ids]],len(best),args.seconds)
  rows.append(dict(parents=[files[i].name for i in ids],pool=eligible,status=status,message=message,found_size=len(result)))
  if len(result)>len(best):
   ws=sorted(result);assert all(w.bit_count()==15 for w in ws)
   assert all((x^y).bit_count()>=12 for i,x in enumerate(ws) for y in ws[:i])
   best=frozenset(ws);(HERE/f'hybrid_{len(ws)}.hex').write_text(''.join(f'{w:08X}\n' for w in ws));print('improvement',len(ws),flush=True)
 args.receipt.write_text(json.dumps(dict(best=len(best),original=642,trials=rows),indent=2)+'\n')
 print('finished',len(best),len(rows),len(files))
if __name__=='__main__':main()
