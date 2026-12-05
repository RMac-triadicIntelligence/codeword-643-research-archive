"""Construct 32 compatible subbooks by deleting one marked bit from weight-16 parents."""
import itertools
from collections import Counter
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'orbits'))
from screenshot import D
s=0x134d34d3
c={d^s for d in D if (d^s).bit_count()==15}
axis=next(i for i in range(32) if all(x&(1<<i)==0 for x in c))
parents={x | (1<<axis) for x in c}
parents.update(0xffffffff^x for x in list(parents))
assert len(parents)==1144 and min((x^y).bit_count() for x,y in itertools.combinations(parents,2))>=12
books=[{x^(1<<j) for x in parents if x&(1<<j)} for j in range(32)]
all_words=set.union(*books)
print('axis',axis,'parents',len(parents),'sizes',Counter(map(len,books)))
for label,base in [('core',c),('Dot',set(int(x,16) for x in (Path(__file__).resolve().parents[1]/'orbits/dot_w15.hex').read_text().split()))]:
 print(label,Counter(sum((x^y).bit_count()<12 for y in base) for x in all_words-base))
p=Path(__file__).with_name('lifted_candidates.hex')
p.write_text(''.join(f'{x:08X}\n' for x in sorted(all_words)))
