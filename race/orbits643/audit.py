"""Verify all oriented parents and the fixed intersection and candidate shell."""
import hashlib
import json
from itertools import combinations
from pathlib import Path
from collections import Counter
p=Path(__file__).resolve().parent
def load(path):return frozenset(int(x,16)for x in path.read_text().split())
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
files=sorted((p/'parents').glob('*.hex'));parents=[load(f) for f in files]
shell=load(p/'available.hex');common=load(p/'common.hex');union=load(p/'union.hex')
assert common==frozenset.intersection(*parents)
assert union==frozenset.union(*parents)
assert common.isdisjoint(shell) and union-common<=shell
assert all(w.bit_count()==15 and w<2**32 for w in shell|common)
assert all((x^y).bit_count()>=12 for x in shell for y in common)
results=[]
for f,b in zip(files,parents):
    assert len(f.read_text().split())==len(b)
    d=Counter((x^y).bit_count() for x,y in combinations(b,2))
    assert min(d)==12
    results.append(dict(parent=f.name,sha256=digest(f),words=len(b),pairs=sum(d.values()),minimum=min(d)))
m=json.loads((p/'unions.json').read_text())
out=dict(parents=results,all_parent_pairs=sum(r['pairs'] for r in results),union=len(union),common=len(common),shell_size=len(shell),exclusive_to_shell=len(shell-(union-common)),shell_to_common_comparisons=len(shell)*len(common),shell_digest=digest(p/'available.hex'),maximum_found=m['maximum_found'],statuses=dict(Counter(t['status'] for t in m['rows'])))
(p/'audit.json').write_text(json.dumps(out,indent=2)+'\n')
print('parents',len(parents),'parent pairs',out['all_parent_pairs'],'common',len(common),'shell',len(shell),'beyond union',out['exclusive_to_shell'],'model statuses',out['statuses'])
