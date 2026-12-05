"""Post hoc: join compatible patches already found within one 630-word room."""
import argparse
from collections import Counter
import itertools
import json
from pathlib import Path

from run import ARMS, HERE, ROOT, audit


def analyze(results, output):
    d = json.loads((results / 'transfer630.json').read_text())
    seed = [int(w, 16) for w in (ROOT / 'data' / 'seed630.hex').read_text().split()]
    index = {w: i for i, w in enumerate(seed)}
    patches = {key: ({int(w, 16) for w in p['removed']}, {int(w, 16) for w in p['added']})
               for key, p in d['witnesses'].items()}
    rows, checked_books = [], {}
    best_shared = []
    for r in d['trials']:
        best = len(seed)
        winner = []
        ids = sorted(r['witnesses'])
        for k in range(1, len(ids) + 1):
            for trial in itertools.combinations(ids, k):
                removed = set().union(*(patches[i][0] for i in trial))
                added = set().union(*(patches[i][1] for i in trial))
                size = len(seed) - len(removed) + len(added)
                if size <= best or any((a ^ b).bit_count() < 12 for a, b in itertools.combinations(added, 2)):
                    continue
                key = tuple(sorted(removed)), tuple(sorted(added))
                if key not in checked_books:
                    checked_books[key] = audit(seed, {index[w] for w in removed}, added)
                best, winner = size, trial
                if r['arm'] == 'shared' and best > len(best_shared):
                    best_shared = sorted((set(seed) - removed) | added)
        rows.append(dict(run=r['run'], arm=r['arm'], size=best, witness_ids=winner))
    histogram = {a: dict(Counter(r['size'] for r in rows if r['arm']==a)) for a in ARMS}
    output.mkdir(exist_ok=True, parents=True)
    (output/'posthoc_combinations.json').write_text(json.dumps(dict(
        purpose='Post hoc combinations of already discovered patches within the same run and arm',
        histograms=histogram, trials=rows), indent=2)+'\n')
    (output/'posthoc_shared_632.hex').write_text(''.join(f'{w:08X}\n' for w in best_shared))
    print('Post hoc verified best-size counts',histogram)


if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--results', type=Path, default=HERE/'results')
    p.add_argument('--output', type=Path, default=HERE/'results')
    args=p.parse_args()
    analyze(args.results,args.output)
