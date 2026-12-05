"""Exactly optimize over the union of the five rotated versions of our 441 and Dot's 440."""
from itertools import combinations
from pathlib import Path
import json
import numpy as np
from scipy.optimize import Bounds, LinearConstraint, milp
from scipy.sparse import csr_matrix

root = Path(__file__).resolve().parents[2]
here = Path(__file__).resolve().parent

def load(path):
    return {int(w, 16) for w in path.read_text().split()}

def rotate(w):
    return (w & 0xC0000000) | ((w & 0x00FFFFFF) << 6) | ((w & 0x3FFFFFFF) >> 24)

start = load(root / "race/records/fringe_w13_441.hex")
books = [load(root / "race/orbits/dot_w13.hex")]
for r in range(5):
    books.append(start)
    start = {rotate(w) for w in start}
common = set.intersection(*books)
options = sorted(set.union(*books) - common)
edges = [(i,j) for i,j in combinations(range(len(options)),2) if (options[i]^options[j]).bit_count()<12]
row = np.repeat(range(len(edges)), 2)
col = np.array(edges).ravel()
rows = csr_matrix((np.ones(len(col)), (row, col)), shape=(len(edges), len(options)))
result = milp(-np.ones(len(options)), integrality=np.ones(len(options)),
              bounds=Bounds(0,1), constraints=LinearConstraint(rows,-np.inf,1),
              options={"mip_rel_gap":0})
if not result.success or result.mip_gap!=0:
    raise RuntimeError(result.message)
witness = sorted(common | {w for w,keep in zip(options,result.x) if keep>.5})
assert all(w.bit_count()==13 and w.bit_length()<=32 for w in witness)
assert min((x^y).bit_count() for x,y in combinations(witness,2))==12
out = here / f"w13_orbit_merge_{len(witness)}.hex"
out.write_text("".join(f"{w:08X}\n" for w in witness))
print(json.dumps({"input_sizes":[len(s) for s in books],"common":len(common),"free":len(options),
                  "edges":len(edges),"best":len(witness),"mip_gap":float(result.mip_gap),
                  "mip_nodes":int(result.mip_node_count),"message":result.message},indent=2))
