#!/usr/bin/env python3
"""Check every frozen-run witness against the alternate, ordered 640-word input."""
import collections
import hashlib
import itertools
import json
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from verify import validated_words


def audit(seedpath,trialsfile):
    raw = seedpath.read_bytes()
    seed = validated_words(raw.decode().split())
    assert len(seed)==640
    rows = [json.loads(s) for s in trialsfile.read_text().splitlines()]
    keys = [(row['trial'],row['arm']) for row in rows]
    arms = ['private','sharing','central']
    assert len(rows)==48 and set(keys)==set(itertools.product(range(1,17),arms))
    hist = {a:collections.Counter() for a in arms}
    pairs = 0
    for row in rows:
        assert row['seed_size']==640 and row['observations']==3072 and row['popcounts']==1105920
        removed, added = validated_words(row['removed']),validated_words(row['added'])
        assert removed <= seed and seed.isdisjoint(added)
        words=sorted((seed-removed)|added)
        assert len(words)==640+row['gain']
        assert min((a^b).bit_count() for a,b in itertools.combinations(words,2))>=12
        hist[row['arm']][len(words)] += 1
        pairs += len(words)*(len(words)-1)//2
    return {'ordered_seed_sha256':hashlib.sha256(raw).hexdigest(),'trials_across_arms':len(rows),
            'sizes_by_arm':hist,'verified_pairs_across_trials':pairs}


if __name__=='__main__':
    if not __debug__:
        raise RuntimeError('run without python -O')
    print(json.dumps(audit(*map(Path,sys.argv[1:])),indent=2,sort_keys=True))
