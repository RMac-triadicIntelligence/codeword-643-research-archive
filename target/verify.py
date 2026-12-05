#!/usr/bin/env python3
"""Independently reconstruct and exhaustively certify all recorded winning patches."""
import argparse
import collections
import itertools
import json
from pathlib import Path


def validated_words(items):
    assert all(isinstance(w,str) and len(w)==8 and all(c in '0123456789ABCDEFabcdef' for c in w) for w in items)
    words = {int(w,16) for w in items}
    assert len(words)==len(items), 'duplicate word'
    assert all(w.bit_count()==15 for w in words), 'weight violation'
    return words


def verify(results, data, emit=None):
    summary = {}
    for n in (630,633,640):
        seed = validated_words((data/f'seed{n}.hex').read_text().split())
        assert len(seed)==n
        trials = [json.loads(line) for line in (results/f'trials{n}.jsonl').read_text().splitlines()]
        lookup = {(r['trial'],r['arm']): r for r in trials}
        arms = ['private','sharing','central']
        assert len(trials)==48 and set(lookup)==set(itertools.product(range(1,17),arms))
        sizes = {a:collections.Counter() for a in arms}
        best_record, best_words = None, None
        verified_pairs = 0
        for rec in trials:
            assert rec['seed_size']==n and rec['observations']==3072 and rec['popcounts']==1105920
            deleted, added = validated_words(rec['removed']),validated_words(rec['added'])
            assert deleted <= seed and added.isdisjoint(seed)
            full = sorted(seed.difference(deleted).union(added))
            assert len(full)==n+rec['gain']
            assert min((x^y).bit_count() for x,y in itertools.combinations(full,2))>=12
            verified_pairs += len(full)*(len(full)-1)//2
            sizes[rec['arm']][len(full)] += 1
            if best_words is None or len(full)>len(best_words):
                best_record,best_words = rec,full
        comparisons={}
        for control in ('private','central'):
            counts = collections.Counter()
            for trial in range(1,17):
                s,c=lookup[trial,'sharing']['gain'],lookup[trial,control]['gain']
                counts['win' if s>c else 'loss' if s<c else 'tie'] += 1
            comparisons[control]={name:counts[name] for name in ('win','tie','loss')}
        summary[str(n)] = {
            'best':len(best_words), 'witness_trial':best_record['trial'],'witness_arm':best_record['arm'],
            'verified_pairs_across_trials':verified_pairs,'sizes':sizes, 'sharing_vs':comparisons,
            'trials_starting_per_arm':16,
            'first_gain_observation_if_present':{
                a:[lookup[i,a]['first_gain_at'] or None for i in range(1,17)] for a in arms}
        }
        if emit:
            (emit/f'best_from_{n}.hex').write_text(''.join(f'{w:08X}\n' for w in best_words))
    return summary


if __name__=='__main__':
    arg=argparse.ArgumentParser()
    arg.add_argument('--results',type=Path,default=Path(__file__).parent/'results')
    arg.add_argument('--data',type=Path,default=Path(__file__).resolve().parents[1]/'data')
    arg.add_argument('--emit',type=Path,help='optional output directory for one maximum validated list per seed')
    a=arg.parse_args()
    if not __debug__:
        raise RuntimeError('run without python -O so all checks are enabled')
    print(json.dumps(verify(a.results,a.data,a.emit),sort_keys=True,indent=2))
