"""Explore large neutral trades by removing a cluster and repairing it exactly within a node cap."""
import argparse
import random
from pathlib import Path

def read_hex(path):
    return [int(s, 16) for s in Path(path).read_text().split()]

def bits(mask):
    while mask:
        low = mask & -mask
        yield low.bit_length() - 1
        mask ^= low

def repair(allowed, target, adjacent, preference, node_limit):
    calls = 0
    def visit(mask, needed):
        nonlocal calls
        calls += 1
        if calls > node_limit:
            return None
        forced = 0
        while needed > 0:
            if mask.bit_count() < needed:
                return None
            pivot = -1
            largest = 0
            for v in bits(mask):
                neighborhood = adjacent[v] & mask
                degree = neighborhood.bit_count()
                if degree < 2:
                    # Including an isolated vertex or leaf preserves some maximum set.
                    forced |= 1 << v
                    mask &= ~((1 << v) | neighborhood)
                    needed -= 1
                    break
                if degree > largest:
                    pivot, largest = v, degree
            else:
                break
        if needed <= 0:
            return forced
        mask ^= 1 << pivot
        take = lambda: visit(mask & ~adjacent[pivot], needed - 1)
        omit = lambda: visit(mask, needed)
        if preference >> pivot & 1:
            candidate = take()
            if candidate is not None:
                return forced | candidate | (1 << pivot)
            candidate = omit()
        else:
            candidate = omit()
            if candidate is not None:
                return forced | candidate
            candidate = take()
            if candidate is not None:
                return forced | candidate | (1 << pivot)
        return None if candidate is None else forced | candidate
    return visit(allowed, target), calls

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for label in ['core','pool','seed','output']:
        parser.add_argument(label)
    for label in ['random_seed','steps','node_limit']:
        parser.add_argument(label,type=int)
    args = parser.parse_args()
    rng=random.Random(args.random_seed)
    core=read_hex(args.core)
    pool=read_hex(args.pool)
    rng.shuffle(pool)
    nd=len(pool)
    adjacent=[sum(1<<j for j,y in enumerate(pool) if i!=j and (x^y).bit_count()<12) for i,x in enumerate(pool)]
    given=set(read_hex(args.seed))
    selected=sum(1<<i for i,word in enumerate(pool) if word in given)
    assert len(given)==len(core)+selected.bit_count()
    best=selected
    print('core',len(core),'pool',nd,'start',len(core)+best.bit_count(),flush=True)
    counts=nodes=0
    visited={selected}
    for step in range(args.steps):
        if step%150==0:selected=best
        current=list(bits(selected))
        outsiders=[i for i in range(nd) if not selected>>i&1]
        k=rng.randrange(15, min(60,len(current)))
        removed=0
        # Target interacting groups by explicitly releasing each proposed word's blockers.
        while removed.bit_count()<k:
            removed |= selected & adjacent[rng.choice(outsiders)]
        keep=selected^removed
        forbidden=keep
        for v in bits(keep):forbidden |= adjacent[v]
        allowed=(1<<nd)-1 ^ forbidden
        k=removed.bit_count()
        changed=False
        for gain in (1,0):
            candidate,used=repair(allowed,k+gain,adjacent,allowed^removed,args.node_limit)
            nodes+=used
            if candidate is None:continue
            trial=keep|candidate
            if trial in visited:continue
            visited.add(trial);selected=trial;changed=True;counts+=1
            if selected.bit_count()>best.bit_count():
                best=selected
                words=sorted(core+[pool[i]for i in bits(best)])
                Path(args.output).write_text(''.join(f'{x:08X}\n' for x in words))
                print('new',len(words),'step',step,'nodes',nodes,flush=True)
            break
    print('end',len(core)+best.bit_count(),'accepted',counts,'nodes',nodes,flush=True)
if __name__=='__main__':main()
