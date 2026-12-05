"""Check every archived Stone search result and compare it to the original book."""
import json, sys
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parents[1]/'verify'))
from codebook import check,read_words
names=[f'rotation{i}' for i in range(5)]+['elite_holes','forced_holes','holes_best','fixed_best','invariant_best']
start=set(read_words(here/'rotation0.hex',32))
records={}
for name in names:
    book=read_words(here/(name+'.hex'),32)
    records[name]=check(book,32,12,15)
    records[name]['intersection_with_external_643']=len(set(book)&start)
(here/'certificates.json').write_text(json.dumps(records,indent=2)+'\n')
print([(n,r['size'],r['intersection_with_external_643']) for n,r in records.items()])
