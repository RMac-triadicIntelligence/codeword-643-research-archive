#!/usr/bin/env python3
"""Exact maximum feasible union of two feasible constant-weight codes."""
import argparse
import collections
import hashlib
import itertools
import json
import random
from pathlib import Path


def words_from_file(file):
    lines=file.read_text().split()
    if any(len(w)!=8 or any(c not in '0123456789abcdefABCDEF' for c in w) for w in lines):
        raise ValueError(f'{file}: invalid hex')
    words=frozenset(int(s,16) for s in lines)
    if len(words)!=len(lines): raise ValueError(f'{file}: duplicate')
    validate(words)
    return words


def validate(words):
    if any(w.bit_count()!=15 or w<0 or w>=2**32 for w in words):
        raise ValueError('invalid word')
    if any((u^v).bit_count()<12 for u,v in itertools.combinations(words,2)):
        raise ValueError('conflicting pair')


def serialize(words):
    return ''.join(f'{w:08X}\n' for w in sorted(words))


def digest(words):
    return hashlib.sha256(serialize(words).encode()).hexdigest()


def hexcodes(words):
    return [f'{w:08X}' for w in sorted(words)]


def pack(paths, output):
    # Select the least expensive predecessor to store for each validated book.
    books=[]; known=set(); encoded=[]
    for path in paths:
        book=words_from_file(path)
        if book in known: continue
        pred=min(range(len(books)),key=lambda i:len(books[i]^book)) if books else -1
        base=books[pred] if books else frozenset()
        encoded.append(dict(label=path.name,parent=pred,remove=hexcodes(base-book),
                            add=hexcodes(book-base),sha256=digest(book)))
        books.append(book); known.add(book)
    output.write_text(json.dumps(encoded,separators=(',',':'))+'\n')


def unpack(path):
    books=[]
    for r in json.loads(path.read_text()):
        parent=r['parent']; assert parent == -1 or 0<=parent<len(books)
        base=books[parent][1] if parent>=0 else frozenset()
        removed=frozenset(int(s,16) for s in r['remove'])
        added=frozenset(int(s,16) for s in r['add'])
        assert removed <= base and base.isdisjoint(added)
        book=(base-removed)|added
        assert digest(book)==r['sha256']
        validate(book)
        books.append((r['label'],book))
    return books


def bits(mask):
    while mask:
        low=mask & -mask
        yield low.bit_length()-1
        mask ^= low


class Universe:
    def __init__(self, parents):
        self.words=sorted(set().union(*(b for _,b in parents)))
        self.index={w:i for i,w in enumerate(self.words)}
        self.edge=[]
        for w in self.words:
            self.edge.append(sum(1<<j for j,v in enumerate(self.words) if v!=w and (w^v).bit_count()<12))

    def mask(self, book):
        return sum(1<<self.index[w] for w in book)

    def decode(self, book):
        return frozenset(self.words[i] for i in bits(book))

    def hybrid(self,a,b,rng):
        left=a&~b; right=b&~a
        # Random orientation per pair retains different balanced-component
        # solutions; either orientation has the same certified optimum size.
        if rng.getrandbits(1): left,right=right,left
        ln=list(bits(left))
        adj={i:self.edge[i]&right for i in ln}
        mateL,mateR={},{}
        # Initialize an arbitrary maximal matching. A layered augmenting path
        # search terminates at a maximum matching (Hopcroft–Karp).
        for u,neighbors in adj.items():
            for v in bits(neighbors):
                if v not in mateR:
                    mateL[u]=v;mateR[v]=u;break
        while True:
            level={u:0 for u in ln if u not in mateL}
            queue=collections.deque(level)
            sink=float('inf')
            while queue:
                u=queue.popleft()
                if level[u]>=sink: continue
                for v in bits(adj[u]):
                    other=mateR.get(v)
                    if other is None: sink=level[u]+1
                    elif other not in level: level[other]=level[u]+1;queue.append(other)
            if sink==float('inf'): break
            def augment(u):
                for v in bits(adj[u]):
                    t=mateR.get(v)
                    if ((t is None and level[u]+1==sink)
                        or (t is not None and level.get(t)==level[u]+1 and augment(t))):
                        mateL[u]=v;mateR[v]=u;return True
                level[u]=float('inf')
                return False
            for u in ln:
                if u not in mateL: augment(u)
        # Reach alternating paths from every unmatched left vertex. Reached
        # left and unreached right form the complement of a minimum cover.
        reachL=sum(1<<i for i in ln if i not in mateL);reachR=0
        queue=collections.deque(bits(reachL))
        while queue:
            u=queue.popleft()
            new=adj[u]&~reachR
            reachR |= new
            for v in bits(new):
                if v in mateR:
                    t=mateR[v]
                    if not (reachL>>t)&1: reachL|=1<<t;queue.append(t)
        result=(a&b)|reachL|(right&~reachR)
        # Matching is a checkable upper bound, retained words are a feasible
        # lower bound; equal cardinalities prove this union's optimum exactly.
        assert len(set(mateL.values()))==len(mateL) and all((adj[u]>>v)&1 for u,v in mateL.items())
        assert not any(adj[u]&(right&~reachR) for u in bits(reachL))
        assert result.bit_count()==(a|b).bit_count()-len(mateL)
        return result,len(mateL)


def run(config, outdir, descendants):
    initial=unpack(config)
    universe=Universe(initial);rng=random.Random(20261205)
    books=[universe.mask(b) for _,b in initial]; n_original=len(books)
    known=set(books)
    best=max(books,key=int.bit_count)
    base_size=best.bit_count()
    receipt={'initial_best':base_size,'parents':n_original,'universe_words':len(universe.words),
             'rng_seed':20261205,'descendant_cap_per_round':descendants,'new_highs':[],'rounds':[]}
    outdir.mkdir(parents=True,exist_ok=True)
    tested=0; first_new=0; provenance={};labels={b:name for b,(name,_) in zip(books,initial)}
    for generation in range(3):
        sizes=collections.Counter();candidates=set();n_pairs=0;strict=0
        for j in range(max(1,first_new),len(books)):
            for i in range(j):
                a,b=books[i],books[j]
                result,matching=universe.hybrid(a,b,rng)
                n_pairs+=1;tested+=1;sz=result.bit_count();sizes[sz]+=1
                if sz>max(a.bit_count(),b.bit_count()):
                    strict+=1
                    if 'strict_witness' not in receipt:
                        checked=universe.decode(result);validate(checked)
                        (outdir/'strict_witness.hex').write_text(serialize(checked))
                        receipt['strict_witness']={'size':sz,'generation':generation,'pair_number':tested,
                            'parent_labels':[labels.get(a),labels.get(b)],'parent_sizes':[a.bit_count(),b.bit_count()],
                            'parent_sha256':[digest(universe.decode(a)),digest(universe.decode(b))],
                            'shared':(a&b).bit_count(),'union':(a|b).bit_count(),'matching':matching,
                            'sha256':digest(checked)}
                if result not in known and result not in candidates:
                    candidates.add(result)
                    provenance.setdefault(result,(a,b,matching))
                if sz>best.bit_count():
                    wordlist=universe.decode(result);validate(wordlist)
                    best=result
                    receipt['new_highs'].append({'size':sz,'generation':generation,'pair_number':tested,
                        'parent_sizes':[a.bit_count(),b.bit_count()],'common':(a&b).bit_count(),
                        'union':(a|b).bit_count(),'matching':matching})
                    (outdir/'best.hex').write_text(serialize(wordlist))
                    print(f'certified improved code: {sz}, pair {tested}',flush=True)
        receipt['rounds'].append({'round':generation,'pairs':n_pairs,'strict_improvements_on_both_parents':strict,
                                  'sizes':dict(sorted(sizes.items())),'distinct_new_hybrids':len(candidates)})
        first_new=len(books)
        if not candidates or generation==2: break
        # Favor size, retain diversity by seed-shuffling equal-size ties.
        choices=sorted(candidates)
        rng.shuffle(choices);choices.sort(key=int.bit_count,reverse=True)
        selected=choices[:descendants]
        known.update(selected);books.extend(selected)
    winner=universe.decode(best);validate(winner)
    (outdir/'best.hex').write_text(serialize(winner))
    receipt.update(best_size=len(winner),best_sha256=digest(winner),pairs=tested)
    def parent_receipt(item):
        if item in labels:
            return {'input':labels[item],'sha256':digest(universe.decode(item))}
        a,b,matched=provenance[item]
        row={'size':item.bit_count(),'sha256':digest(universe.decode(item)),'matching':matched,
             'parents':[parent_receipt(a),parent_receipt(b)]}
        return row
    receipt['best_lineage']=parent_receipt(best)
    (outdir/'results.json').write_text(json.dumps(receipt,indent=2,sort_keys=True)+'\n')
    print(f'{tested} exact unions, best {len(winner)}',flush=True)


def selftest():
    # Cross-check matching-based optimum against independent exhaustive subset
    # enumeration for synthetic bipartite graphs, including common vertices.
    rng=random.Random(7011)
    cases=0
    for nl in range(6):
        for nr in range(6):
            for density in (0,0.2,0.6,1):
                n=nl+nr
                u=Universe([])
                u.edge=[0]*(n+1)
                for i in range(nl):
                    for j in range(nl,n):
                        if rng.random()<density:
                            u.edge[i]|=1<<j;u.edge[j]|=1<<i
                common=1<<n
                left=common|((1<<nl)-1)
                right=common|(((1<<nr)-1)<<nl)
                result,_=u.hybrid(left,right,rng)
                brute=max(x.bit_count() for x in range(1<<(n+1))
                          if all(not (u.edge[i]&x) for i in bits(x)))
                assert result.bit_count()==brute
                cases+=1
    print(f'{cases} bipartite fixtures agreed with exhaustive enumeration.')


if __name__=='__main__':
    if not __debug__: raise RuntimeError('use Python without -O to retain certificate checks')
    ap=argparse.ArgumentParser(); sub=ap.add_subparsers(dest='command',required=True)
    sub.add_parser('selftest')
    p=sub.add_parser('pack');p.add_argument('output',type=Path);p.add_argument('inputs',type=Path,nargs='+')
    p=sub.add_parser('run');p.add_argument('input',type=Path);p.add_argument('output',type=Path);p.add_argument('--descendants',type=int,default=24)
    opts=ap.parse_args()
    if opts.command=='selftest': selftest()
    elif opts.command=='pack': pack(opts.inputs,opts.output)
    else: run(opts.input,opts.output,opts.descendants)
