"""Check every saved tied patch separately, including all its pair distances."""
import hashlib,json
from itertools import combinations
from pathlib import Path
p=Path(__file__).resolve().parent
def read(path):return tuple(int(x,16) for x in path.read_text().split())
common=frozenset(read(p/'common.hex'))
seeded={frozenset(read(f))for f in (p/'parents').glob('*.hex')}
seen=set(); rows=[]
for f in sorted((p/'alternatives').glob('*.hex')):
    ws=read(f);book=frozenset(ws)
    assert len(ws)==len(book)==643 and common<=book and all(w<2**32 and w.bit_count()==15 for w in ws)
    assert book not in seen;seen.add(book)
    minimum=min((a^b).bit_count()for a,b in combinations(ws,2));assert minimum==12
    rows.append(dict(file=f.name,sha256=hashlib.sha256(f.read_bytes()).hexdigest(),minimum=minimum,pairs=206403,present_in_initial_parent_set=book in seeded))
assert len(rows)==51
(p/'alternative_audit.json').write_text(json.dumps(dict(count=len(rows),distinct_beyond_initial=len(seen-seeded),pairs_checked=206403*len(rows),witnesses=rows),indent=2)+'\n')
print('saved',len(rows),'distinct beyond input',len(seen-seeded),'pairs tested',206403*len(rows))
