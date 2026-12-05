"""Replay the coding workbench controller against historical chosen actions."""
import gzip
import json
from pathlib import Path

from controller import Member, distribute, epsilon

ROOT = Path(__file__).resolve().parent


def check():
    with gzip.open(ROOT / 'historical_fixture.json.gz', 'rt') as f:
        fixture = json.load(f)
    train, test = fixture['train'], fixture['test']
    checkpoints = fixture['checkpoints']
    heldout, encountered = 0, 0
    for run in fixture['runs']:
        for arm, expected in run['conditions'].items():
            members = [Member(state_order=train) for _ in range(6)]
            for t in range(len(run['cases']) + 1):
                if t in checkpoints:
                    for seat, member in enumerate(members):
                        decisions = [member.choose(state, coin) for state, coin in
                                     zip(test, run['test_ties'][seat])]
                        if decisions != expected['policies'][checkpoints.index(t)][seat]:
                            raise ValueError(f'held-out mismatch: seed={run["seed"]}, arm={arm}, round={t}, seat={seat}')
                        heldout += len(decisions)
                if t == len(run['cases']):
                    break
                records = []
                for seat, member in enumerate(members):
                    state = train[run['cases'][t][seat]]
                    action = member.choose(state, run['ties'][t][seat])
                    if run['explore'][t][seat] < epsilon(t + 1):
                        action = run['random_actions'][t][seat]
                    if action != expected['acts'][t][seat]:
                        raise ValueError(f'training mismatch: seed={run["seed"]}, arm={arm}, round={t}, seat={seat}')
                    records.append((state, action, expected['outcomes'][t][seat]))
                    encountered += 1
                distribute(members, records, arm)
    print(f'{encountered} historical training actions and {heldout} held-out decisions matched exactly.')
    print('Six members, two historical room seeds, all three communication arms.')


if __name__ == '__main__':
    check()
