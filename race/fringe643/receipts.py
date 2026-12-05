"""Collect search termination and independently verify each distinct saved book."""
from collections import Counter
from hashlib import sha256
from itertools import combinations
from pathlib import Path
import json
import re

here = Path(__file__).resolve().parent
outcomes = {}
cache = {}
for name in ("seed1","seed2","global","near","mixed","anchors","anchors2","direct"):
    end = (here / (name+".log")).read_text().splitlines()[-1]
    result = re.fullmatch(r"complete (?:best )?(\d+)(?: elite \d+)? nodes (\d+)",end)
    if not result:
        raise ValueError(end)
    sizes = Counter()
    hashes = {}
    for f in sorted((here/name).glob("*.hex")):
        data = f.read_bytes()
        key = sha256(data).hexdigest()
        if key not in cache:
            words = [int(w,16) for w in data.decode("ascii").split()]
            if len(set(words)) != len(words) or not all(0 <= w < 1<<32 and w.bit_count()==15 for w in words):
                raise ValueError(f)
            minimum=min((x^y).bit_count() for x,y in combinations(words,2))
            if minimum < 12:
                raise ValueError(f)
            cache[key]={"words":len(words), "pairs":len(words)*(len(words)-1)//2, "minimum":minimum}
        sizes[cache[key]["words"]]+=1
        hashes[f.name]=key
    if max(sizes)!=int(result[1]):
        raise ValueError(name)
    outcomes[name]={"best":int(result[1]),"search_nodes":int(result[2]),"counts_by_size":dict(sizes),"files":hashes}
stats = {"runs":outcomes,"total_search_nodes":sum(r["search_nodes"] for r in outcomes.values()),"distinct_verified":len(cache),
         "unique_counts_by_size":dict(Counter(v["words"] for v in cache.values())), "verified_by_sha256":cache,
         "exact_removal_limit":5,"connected_five_blocker_sets":80753}
print(json.dumps(stats,indent=2))
