"""Build the highest-overlap triples and quadruples of weight-15 words fixed by rotation."""
from itertools import combinations
from pathlib import Path
import argparse
from screenshot import C15,D,orbit
def emit(p,ws):p.write_text(''.join(f'{w:08X}\n' for w in sorted(ws)))
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path);args=p.parse_args()
 ss=[a*0x01041041 for a in range(64) if a.bit_count()==3]
 regular={w for w in C15 if len(set(orbit(w)))==5}
 core={x^0x134d34d3 for x in D if (x^0x134d34d3).bit_count()==15 and len(set(orbit(x^0x134d34d3)))==5}
 for k in (3,4):
  plans=[]
  for q in combinations(ss,k):
   if any((x^y).bit_count()<12 for x,y in combinations(q,2)):continue
   allowed=lambda x:all((x^y).bit_count()>=12 for y in q)
   book=set(filter(allowed,regular))|set(q)
   base=set(filter(allowed,core))|set(q)
   plans.append((len(book),q,book,base))
  for i,(n,q,book,base) in enumerate(sorted(plans,reverse=True)[:3 if k==3 else 1]):
   out=args.output/f'single{k}_{i}';out.mkdir(exist_ok=True,parents=True)
   emit(out/'seed.hex',book);emit(out/'core.hex',base);emit(out/'fixed.hex',q)
   print(k,i,n,len(base),' '.join(f'{x:08X}' for x in q))
if __name__=='__main__':main()
