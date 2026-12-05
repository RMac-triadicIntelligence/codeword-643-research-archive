"""Standalone verifier for every supplied pivot and repaired word list."""
from pathlib import Path
from collections import Counter
from hashlib import sha256
from itertools import combinations
import json

def audit(path):
    raw = path.read_bytes()
    rows = raw.decode('ascii').splitlines()
    assert all(len(s) == 8 and all(c in '0123456789ABCDEF' for c in s) for s in rows)
    words = [int(s, 16) for s in rows]
    assert len(words) == len(set(words))
    assert all(w.bit_count() == 15 for w in words)
    spectrum = Counter((a ^ b).bit_count() for a, b in combinations(words, 2))
    assert min(spectrum) >= 12
    return {'words': len(words), 'pairs': sum(spectrum.values()), 'minimum': min(spectrum),
            'spectrum': dict(sorted(spectrum.items())), 'sha256': sha256(raw).hexdigest()}

if __name__ == '__main__':
    folder = Path(__file__).resolve().parent
    print(json.dumps({p.name: audit(p) for p in sorted(folder.glob('*.hex'))}, indent=2))
