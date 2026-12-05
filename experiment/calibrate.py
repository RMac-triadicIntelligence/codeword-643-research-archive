"""Exploratory natural-clue partition calibration, registered after the primary null."""
import argparse
import csv
import gzip
import hashlib
import io
import itertools
import json
import random
import time
from collections import defaultdict
from pathlib import Path

import run as pilot

HERE = Path(__file__).resolve().parent / "calibration"


def calibration_cues(family, seed, book):
    n, d, w = family
    rng = random.Random(3141592653 + seed)
    bank = {anchor:[[] for _ in range(6)] for anchor in book}
    words_examined = 0
    for coords in itertools.combinations(range(n), w):
        x = sum(1 << c for c in coords)
        words_examined += 1
        blocked = pilot.blockers(x, book, d)
        if len(blocked) == 1 and x != blocked[0]:
            bank[blocked[0]][rng.randrange(6)].append(x)
    viable = [a for a, parts in bank.items() if sum(map(len,parts)) >= 2]
    def neighbor(word):
        k = d // 2 - 1
        ones = [i for i in range(n) if word & (1 << i)]
        zeros = [i for i in range(n) if not word & (1 << i)]
        for i in rng.sample(ones,k) + rng.sample(zeros,k):
            word ^= 1 << i
        return word
    batches = []
    focuses = []
    for block in range(8):
        focus = rng.choice(viable or book)
        focuses.append(focus)
        for offset in range(6):
            batch = []
            for seat in range(6):
                local = bank[focus][seat]
                lead = rng.choice(local) if local else neighbor(focus)
                others = [x for x in local if x != lead]
                fresh = rng.choice(others) if others else neighbor(focus)
                batch.append(pilot.Cue(focus, lead, fresh, rng.randrange(2), rng.random(),
                                       rng.randrange(2), rng.random()))
            batches.append(batch)
    info = dict(seed=seed, eligible_anchors=len(viable), focus_by_block=focuses,
                singly_blocked=sum(len(part) for lanes in bank.values() for part in lanes),
                compilation_checks=len(book)*words_examined)
    return batches, bank, info


def characterize(bank, focuses, min_distance):
    # This ceiling is computed only after all five solver runs; no pair label is used to generate cues.
    eligible_pairs = 0
    local_pairs = 0
    for focus in set(focuses):
        tagged = [(seat,x) for seat, subset in enumerate(bank[focus]) for x in subset]
        for (u,x),(v,y) in itertools.combinations(tagged,2):
            if (x ^ y).bit_count() >= min_distance:
                eligible_pairs += 1
                local_pairs += int(u == v)
    return eligible_pairs, local_pairs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=HERE / "results")
    args = parser.parse_args()
    digest = hashlib.sha256((HERE / "PROTOCOL.md").read_bytes()).hexdigest()
    if digest != (HERE / "protocol.sha256").read_text().split()[0]:
        raise ValueError("Exploratory protocol checksum changed")
    args.out.mkdir(parents=True,exist_ok=True)
    rows, rooms, certs, layouts = [], [], [], []
    elapsed = defaultdict(float)
    with (args.out/"attempts.csv.gz").open("wb") as raw:
        with gzip.GzipFile(filename="",fileobj=raw,mode="wb",mtime=0) as gz:
            with io.TextIOWrapper(gz,encoding="ascii",newline="") as pipe:
                trace = csv.writer(pipe,lineterminator="\n")
                trace.writerow(("seed","arm","round","seat","anchor","lead","fresh","blocker_count",
                                "available_notes","action","companion","source_seat","source_round",
                                "word_distance","valid"))
                for i,family in enumerate(pilot.FAMILIES):
                    for j in range(pilot.REPEATS):
                        seed = 410001 + i*pilot.REPEATS + j
                        book = pilot.room(family,seed)
                        start = time.perf_counter()
                        cues,bank,layout = calibration_cues(family,seed,book)
                        elapsed["common_setup"] += time.perf_counter() - start
                        rooms.append(dict(seed=seed,n=family[0],d=family[1],w=family[2],words=book))
                        for arm in pilot.ARMS:
                            start = time.perf_counter()
                            metrics,patches = pilot.run_arm(family,seed,book,cues,arm,trace)
                            elapsed[arm] += time.perf_counter()-start
                            rows.append(metrics)
                            certs.append(dict(seed=seed,arm=arm,patches=patches))
                        all_pairs,local_pairs = characterize(bank,layout["focus_by_block"],family[1])
                        layout.update(compatible_focused_pairs=all_pairs, same_owner_pairs=local_pairs)
                        layouts.append(layout)
    with (args.out/"metrics.csv").open("w",newline="") as f:
        writer = csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    pilot.json_file(args.out/"rooms.json",rooms)
    pilot.json_file(args.out/"patches.json",certs)
    pilot.json_file(args.out/"opportunities.json",layouts)
    summary=dict(protocol_sha256=digest, all_rooms=pilot.summarize(rows),
                 families={str(f):pilot.summarize([r for r in rows if (r["n"],r["d"],r["w"])==f])
                           for f in pilot.FAMILIES},
                 common_compilation_distance_checks=sum(x["compilation_checks"] for x in layouts),
                 rooms_with_any_compatible_focused_pair=sum(x["compatible_focused_pairs"]>0 for x in layouts),
                 rooms_with_a_same_owner_compatible_focused_pair=sum(x["same_owner_pairs"]>0 for x in layouts))
    pilot.json_file(args.out/"summary.json",summary)
    pilot.json_file(args.out/"timing.json", dict(seconds=elapsed, explanation="Search varies with host; separate common_setup includes exhaustive input compilation, not greedy seed generation."))
    print(json.dumps(summary["all_rooms"],indent=2))


if __name__ == "__main__":
    main()
