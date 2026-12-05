"""Check the published 643, our 441, and the stored upper-bound proof from the archive."""
from pathlib import Path
from collections import Counter
from itertools import combinations
from hashlib import sha256
import subprocess,sys
root=Path(__file__).resolve().parents[2]
def verify_text(path,n,w):
    rows=path.read_text().splitlines();assert len(rows)==n and all(len(s)==8 for s in rows)
    sets=[frozenset(i for i,c in enumerate(f'{int(s,16):032b}') if c=='1') for s in rows]
    assert all(len(s)==w for s in sets) and len(set(sets))==n
    distances=Counter(len(a.symmetric_difference(b)) for a,b in combinations(sets,2))
    assert min(distances)==12 and sum(distances.values())==n*(n-1)//2
    print(f'{path.name}: {n} words, weight {w}, {sum(distances.values()):,} pairs, minimum {min(distances)}, SHA-256 {sha256(path.read_bytes()).hexdigest()}',flush=True)
def run(path,*args):
    return subprocess.run([sys.executable,str(root/path),*args],check=True,capture_output=True).stdout
verify_text(root/'race/stone/stone_643.hex',643,15)
verify_text(root/'race/records/fringe_w13_441.hex',441,13)
assert run('race/fringe/construct_441.py','--hex')==(root/'race/records/fringe_w13_441.hex').read_bytes()
assert run('race/stone/upstream/generate_643.py','--words')==(root/'race/stone/stone_643.hex').read_bytes()
print(run('race/stone/upstream/verify.py').decode('utf8').strip())
print(run('race/stone/upstream/crosscheck.py').decode('utf8').strip())
print('Both constructions reproduce byte for byte.')
