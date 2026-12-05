"""Verify complete witnesses and produce their distance histograms and digests."""
from collections import Counter
from hashlib import sha256
from itertools import combinations
from pathlib import Path
import json
base=Path(__file__).resolve().parent
result={}
for name,n,w in [('screenshot_642.hex',642,15),('screenshot_440.hex',440,13),('aligned_dot_0.hex',642,15),('alternate114_seed.hex',642,15),('reference/structure/alternate_642.hex',642,15),('reference/structure/wide_642.hex',642,15)]:
    raw=(base/name).read_bytes()
    words=[int(x,16) for x in raw.splitlines()]
    assert len(words)==len(set(words))==n and all(0<=x<2**32 and x.bit_count()==w for x in words)
    hist=Counter((a^b).bit_count() for a,b in combinations(words,2))
    assert min(hist)==12
    result[name]=dict(size=n,weight=w,min_distance=min(hist),pairs=sum(hist.values()),distance_histogram=dict(sorted(hist.items())),sha256_file=sha256(raw).hexdigest())
def load(name):
    return {int(w,16) for w in (base/name).read_text().split()}

a=load('reference/structure/alternate_642.hex')
b=load('reference/structure/wide_642.hex')
c=load('aligned_dot_0.hex')
shared=load('common584.hex')
shell=load('raw_common_available.hex')
assert len(shared)==584 and shared==a&b&c
assert len(shell)==268 and all(w.bit_count()==15 and 0<=w<2**32 for w in shell)
assert all((u^v).bit_count()>=12 for u in shared for v in shell)
assert len(a-shared)==58 and (a-shared)==load('partial_a.hex') and (a-shared)<=shell
assert len(c-shared)==58 and (c-shared)==load('partial_dot.hex') and (c-shared)<=shell
print(json.dumps(result,indent=2))
