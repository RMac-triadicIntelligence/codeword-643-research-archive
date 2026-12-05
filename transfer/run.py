"""Run the December 3 learner directly on verified 32-bit constant-weight codes."""
import argparse
import csv
import hashlib
import itertools
import json
from collections import defaultdict
from pathlib import Path
import random
import sys
from time import perf_counter

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(ROOT / 'lineage'))
from controller import Member, distribute, epsilon

ARMS = ('private', 'shared', 'shuffled', 'fixed', 'central')
ROUNDS = 240


class Notebook:
    def __init__(self):
        self.exact = defaultdict(set)
        self.related = defaultdict(set)

    def save(self, word, blocked):
        self.exact[blocked].add(word)
        for i in blocked:
            self.related[i].add(word)


def subset_words(books, blocked):
    items = set()
    for n in range(1, len(blocked) + 1):
        for key in itertools.combinations(blocked, n):
            for book in books:
                items.update(book.exact.get(key, ()))
    return items


def random_order(items, draw):
    # Rotate a stable order by one matched random address; no future note is read.
    items = sorted(items)
    if not items:
        return []
    offset = draw % len(items)
    return items[offset:] + items[:offset]


def make_cues(eligible, trial):
    groups = {k: sorted(word for word, b in eligible.items() if len(b) == k) for k in (1, 2, 3)}
    rng = random.Random(trial)
    return [[(rng.choice(groups[rng.randint(1, 3)]), rng.random(), rng.randrange(2),
              rng.randrange(2), rng.getrandbits(32), rng.getrandbits(32)) for _ in range(6)]
            for _ in range(ROUNDS)]


def offer(pivot, tight, peers, broad, bridge_draw, probe_draw, eligible):
    removal = tight
    bridge = None
    if broad:
        linked = set()
        for book in peers:
            for k in tight:
                linked.update(book.related.get(k, ()))
        linked.discard(pivot)
        choices = random_order(linked, bridge_draw)
        if choices:
            candidate = choices[0]
            combined = tuple(sorted(set(tight).union(eligible[candidate])))
            if len(combined) <= 4:
                removal = combined
                bridge = candidate
    options = subset_words(peers, removal)
    options.discard(pivot)
    if bridge is not None:
        options.discard(bridge)
    ranked = ([bridge] if bridge is not None else []) + random_order(options, probe_draw)
    chosen = [pivot]
    for j in range(12):
        real = j < len(ranked)
        word = ranked[j] if real else 0
        # Exactly five Hamming calculations per reserved slot, even for padding.
        distances = [(word ^ (chosen[k] if k < len(chosen) else 0)).bit_count() for k in range(5)]
        if real and len(chosen) < 5 and all(x >= 12 for x in distances[:len(chosen)]):
            chosen.append(word)
    return removal, tuple(sorted(chosen))


def trial_run(seed, eligible, cues, arm):
    minds = [Member() for _ in range(6)]
    local, public = ([Notebook() for _ in range(6)] for _ in range(2))
    pooled = Notebook()
    successes = {}
    first = None
    count = [0, 0]
    gains = [0, 0]
    emitted = 0
    best = len(seed)
    for t, round_cues in enumerate(cues):
        episodes, memory = [], []
        for seat, (pivot, explore, random_action, tie, bridge_draw, probe_draw) in enumerate(round_cues):
            blocked = eligible[pivot]
            prior = subset_words([local[seat]], blocked)
            prior.discard(pivot)
            state = (len(blocked) / 3, min(4, len(prior)) / 4)
            if arm == 'fixed':
                action = (seat + t) % 2
            else:
                mind = minds[0] if arm == 'central' else minds[seat]
                learned = mind.choose(state, tie)
                action = random_action if explore < epsilon(t + 1) else learned
            count[action] += 1
            books = [local[seat]]
            if action and arm == 'central':
                books = [pooled]
            elif action and arm != 'private':
                peer = (seat + 1 + t % 5) % 6
                books.append(public[peer])
            removed, added = offer(pivot, blocked, books, action, bridge_draw, probe_draw, eligible)
            gain = len(added) - len(removed)
            if gain > 0:
                slot = 6*t + seat + 1
                first = slot if first is None else first
                gains[action] += 1
                best = max(best, len(seed) + gain)
                successes.setdefault((removed, added), slot)
            episodes.append((state, action, int(gain > 0)))
            memory.append((pivot, blocked, action))
        if arm == 'central':
            for episode in episodes:
                minds[0].remember(*episode)
        elif arm != 'fixed':
            distribute(minds, episodes, arm)
        for seat, (word, blocked, action) in enumerate(memory):
            local[seat].save(word, blocked)
            if arm == 'central':
                pooled.save(word, blocked)
            elif action and arm != 'private':
                public[seat].save(word, blocked)
                emitted += 1
    return dict(best=best, first=first, actions=count, gain_events=gains,
                public_clue_events=emitted, positive_patches=len(successes)), successes


def audit(seed, removed, added):
    # Independent whole-code check in the representation of sets of occupied bit positions.
    book = [word for i, word in enumerate(seed) if i not in removed] + list(added)
    if len(book) <= len(seed) or len(set(book)) != len(book) or any(not 0 <= x < 2**32 for x in book):
        raise ValueError('size, width or uniqueness check failed')
    sets = [frozenset(i for i in range(32) if (word >> i) & 1) for word in book]
    if any(len(row) != 15 for row in sets):
        raise ValueError('weight check failed')
    if any(len(a & b) > 9 for a, b in itertools.combinations(sets, 2)):
        raise ValueError('pairwise distance check failed')
    return len(book) * (len(book)-1) // 2


def run(anchor, near_dir, output):
    path = ROOT / 'data' / f'seed{anchor}.hex'
    seed = [int(x, 16) for x in path.read_text().split()]
    eligible = {}
    csv_path = near_dir / f'near{anchor}.csv'
    with csv_path.open() as f:
        for row in csv.DictReader(f):
            blockers = tuple(map(int, row['blockers'].split()))
            if 1 <= len(blockers) <= 3:
                eligible[int(row['word'], 16)] = blockers
    rows, witnesses, refs = [], {}, {}
    seconds = defaultdict(float)
    for trial in range(83101, 83113):
        cues = make_cues(eligible, trial)
        for arm in ARMS:
            start = perf_counter()
            summary, successes = trial_run(seed, eligible, cues, arm)
            seconds[arm] += perf_counter() - start
            for key in successes:
                if key not in refs:
                    ref = str(len(refs) + 1)
                    refs[key] = ref
                    removed, added = key
                    witnesses[ref] = dict(removed=[f'{seed[i]:08X}' for i in removed],
                        added=[f'{w:08X}' for w in added], pair_checks=audit(seed, removed, added))
            rows.append(dict(run=trial, arm=arm, **summary,
                             witnesses={refs[key]: slot for key, slot in successes.items()}))
    summary = {arm: dict(improved=sum(r['first'] is not None for r in rows if r['arm']==arm),
        best=max(r['best'] for r in rows if r['arm']==arm),
        mean_capped_first=sum((r['first'] or 6*ROUNDS) for r in rows if r['arm']==arm)/12)
        for arm in ARMS}
    paired = {}
    shared = [r for r in rows if r['arm']=='shared']
    for arm in ARMS:
        other = [r for r in rows if r['arm']==arm]
        pairs = [(s['best'], o['best']) for s,o in zip(shared, other)]
        paired[arm] = [sum(a>b for a,b in pairs), sum(a==b for a,b in pairs), sum(a<b for a,b in pairs)]
    result = dict(seed_size=anchor, seed_sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
        near_sha256=hashlib.sha256(csv_path.read_bytes()).hexdigest(), per_trial_observations=6*ROUNDS,
        per_trial_candidate_pair_distance_calls=6*ROUNDS*12*5, trials=rows,
        summary=summary, shared_best_win_tie_loss_vs=paired, witnesses=witnesses)
    output.mkdir(parents=True, exist_ok=True)
    (output / f'transfer{anchor}.json').write_text(json.dumps(result, indent=2)+'\n')
    (output / f'elapsed{anchor}.json').write_text(json.dumps(dict(seconds), indent=2)+'\n')
    print(anchor, json.dumps(summary), 'verified distinct patches',len(witnesses), 'paired', paired, flush=True)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--near-dir', type=Path, required=True)
    p.add_argument('--output', type=Path, default=HERE / 'results')
    p.add_argument('--anchor', type=int, choices=(630,633,640), nargs='+', default=[630,633,640])
    args = p.parse_args()
    for size in args.anchor:
        run(size, args.near_dir, args.output)
