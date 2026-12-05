"""Extract the fixed historical parity test from Rusty's original research archive.

Usage: python3 lineage/build_fixture.py /path/to/archive.zip
Requires NumPy only to unpack the archive's own .npz and recover its random coins.
The resulting fixture and ordinary replay use only the standard library.
"""
import argparse
import gzip
import hashlib
import io
import json
from pathlib import Path
from zipfile import ZipFile

import numpy as np

ROOT = Path(__file__).resolve().parent
ARCHIVE_HASH = '2dfc3f467312841c9ef9f883660c4766d53d1a9627ec0d4e3cb67603598aa855'
PREFIX = 'Memory_to_Contemplation/work/six_room/'
EXPECTED_HASHES = {
    'room.py': 'aeaf0dbdff56627d1c4213efeec6c8494e0bfa9c467db0db7806f12a238bb1d7',
    'physics.json': 'f0c47d681f53c971358ba88316abb8aca766d77d89598d1e4d071a2ce8bfb7ad',
    'room_receipts.npz': '6d2aa54423f3bc47e3ddf96deebeedd58ab28c6f422810f4ee4c5accc98d8909',
}
TEST_IDS = [0, 7, 15, 23, 24, 31, 39, 47, 48, 55, 63, 71, 72, 79, 87, 95]


def build(source, destination):
    if hashlib.sha256(source.read_bytes()).hexdigest() != ARCHIVE_HASH:
        raise ValueError('December 3 source archive digest mismatch')
    with ZipFile(source) as archive:
        files = {name: archive.read(PREFIX + name) for name in EXPECTED_HASHES}
    for name, raw in files.items():
        if hashlib.sha256(raw).hexdigest() != EXPECTED_HASHES[name]:
            raise ValueError(f'{name} digest mismatch')
    data = json.loads(files['physics.json'])['cases']
    train, test = ([r['observation'] for r in data if r['split'] == split]
                   for split in ('train', 'test'))
    fixture = dict(archive_sha256=ARCHIVE_HASH, member_sha256=EXPECTED_HASHES,
                   train=train, test=[test[i] for i in TEST_IDS], test_indices=TEST_IDS, runs=[])
    with np.load(io.BytesIO(files['room_receipts.npz']), allow_pickle=False) as receipts:
        fixture['checkpoints'] = receipts['checkpoints'].tolist()
        for seed in (41000, 41023):
            k = list(receipts['seeds']).index(seed)
            rng = np.random.default_rng(seed)
            # Draw order is fixed by the historical room.py draws() function.
            cases = rng.integers(len(train), size=(128, 6))
            explore = rng.random((128, 6))
            random_actions = rng.integers(2, size=(128, 6))
            ties = rng.integers(2, size=(128, 6))
            test_ties = rng.integers(2, size=(6, len(test)))[:, TEST_IDS]
            conditions = {}
            for arm, name in enumerate(receipts['arms'].tolist()):
                if not np.array_equal(cases, receipts['train_cases'][arm, k]):
                    raise ValueError('archived assignment differs from regenerated assignment')
                conditions[name] = dict(
                    acts=receipts['train_actions'][arm, k].tolist(),
                    outcomes=receipts['train_outcomes'][arm, k].tolist(),
                    policies=receipts['test_actions'][arm, k][..., TEST_IDS].tolist())
            fixture['runs'].append(dict(seed=seed, cases=cases.tolist(), explore=explore.tolist(),
                                    random_actions=random_actions.tolist(), ties=ties.tolist(),
                                    test_ties=test_ties.tolist(), conditions=conditions))
    body = json.dumps(fixture, separators=(',', ':'), sort_keys=True).encode()
    destination.write_bytes(gzip.compress(body, compresslevel=9, mtime=0))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('source', type=Path)
    p.add_argument('--output', type=Path, default=ROOT / 'historical_fixture.json.gz')
    args = p.parse_args()
    build(args.source, args.output)
