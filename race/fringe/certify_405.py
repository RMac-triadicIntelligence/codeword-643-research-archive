"""Exact independent-set recurrence on all words compatible with the 405-word intersection."""
from functools import cache
from pathlib import Path
from itertools import combinations
import json

here = Path(__file__).resolve().parent
read = lambda name: [int(x, 16) for x in (here/name).read_text().split()]
fixed = read("w13_open_all_fixed.hex")
outside = read("w13_405_free.hex")
all_ok = all((x^y).bit_count() >= 12 for x,y in combinations(fixed,2))
assert all_ok and len(fixed)==405 and len(outside)==len(set(outside))==95
assert all(x.bit_count()==13 and 0<=x<1<<32 for x in fixed+outside)
assert all((x^f).bit_count()>=12 for x in outside for f in fixed)
neighbors = [sum(1<<j for j,y in enumerate(outside) if i!=j and (x^y).bit_count()<12)
             for i,x in enumerate(outside)]

@cache
def alpha(remaining):
    if not remaining:
        return 0
    todo = remaining
    worst_degree = -1
    while todo:
        singleton = todo & -todo
        vertex = singleton.bit_length()-1
        degree = (neighbors[vertex] & remaining).bit_count()
        if degree <= 1:
            # A vertex of degree 0 or 1 belongs to some maximum independent set.
            return 1 + alpha(remaining & ~(neighbors[vertex] | singleton))
        if degree > worst_degree:
            pivot, worst_degree = vertex, degree
        todo ^= singleton
    # Independent components are additive. Check the component of the pivot.
    component = fringe = 1<<pivot
    while fringe:
        singleton = fringe & -fringe
        fringe ^= singleton
        discovered = neighbors[singleton.bit_length()-1] & remaining & ~component
        component |= discovered
        fringe |= discovered
    if component != remaining:
        return alpha(component)+alpha(remaining ^ component)
    without = remaining ^ (1<<pivot)
    return max(alpha(without), 1+alpha(without & ~neighbors[pivot]))

free_max=alpha((1<<len(outside))-1)
print(json.dumps(dict(fixed=len(fixed),candidates=len(outside),
    conflict_edges=sum(x.bit_count() for x in neighbors)//2,
    exact_free_independence_number=free_max,
    exact_maximum_containing_all_fixed=len(fixed)+free_max,
    memoized_subproblems=alpha.cache_info().currsize),indent=2))
