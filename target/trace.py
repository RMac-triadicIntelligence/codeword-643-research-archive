#!/usr/bin/env python3
"""Rebuild observation histories without using the search runner; audit peer provenance."""
import csv
import json
import sys
from pathlib import Path

MASK = (1 << 64) - 1
class Draws:
    def __init__(self, seed):
        self.state = seed

    def next(self):
        self.state = (self.state + 0x9e3779b97f4a7c15) & MASK
        z = self.state
        z = ((z ^ (z >> 30))*0xbf58476d1ce4e5b9) & MASK
        z = ((z ^ (z >> 27))*0x94d049bb133111eb) & MASK
        return z ^ (z >> 31)

    def shuffle(self, candidates):
        words = candidates.copy()
        for i in range(len(words)-1,0,-1):
            j = self.next() % (i+1)
            words[i],words[j] = words[j],words[i]
        return words[:512]


def history(row, candidates):
    rng = Draws(row['seed_size']*1000000+row['trial'])
    members = [rng.shuffle(candidates) for _ in range(6)]
    stream = [(member,word) for turn in zip(*members) for member,word in enumerate(turn)]
    at = row['best_at']
    m = row['best_member_zero_based']
    pivot = row['added'][0]
    assert stream[at-1] == (m,pivot)
    evidence = {}
    for w in row['added'][1:]:
        prior = [(i,src) for i,(src,word) in enumerate(stream[:at-1],1) if word==w]
        assert prior
        evidence[w] = [{'at_stream_position':i,'member_one_based':src+1} for i,src in prior]
    return {'trial':row['trial'],'step':at,'acting_member_one_based':m+1,
            'pivot':pivot,'removed':row['removed'],'added':row['added'],
            'earlier_observers_by_word':evidence}


if __name__=='__main__':
    near, trials, seedpath = map(Path,sys.argv[1:])
    with near.open() as f:
        candidates = [r['word'] for r in csv.DictReader(f) if 1<=len(r['blockers'].split())<=3]
    rows=[r for line in trials.read_text().splitlines() if (r:=json.loads(line))['arm']=='sharing' and r['gain']]
    seed=[int(x,16) for x in seedpath.read_text().split()]
    details=[]
    for row in rows:
        result=history(row,candidates)
        add=[int(x,16) for x in row['added']]
        result['original_conflicts'] = {
            f'{w:08X}': {f'{s:08X}':(s^w).bit_count() for s in seed if (s^w).bit_count()<12} for w in add}
        result['replacement_pair_distances']=[(a^b).bit_count() for i,a in enumerate(add) for b in add[:i]]
        details.append(result)
    print(json.dumps(details,indent=2))
