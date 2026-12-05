"""Run the frozen constant-weight exchange experiment using only standard Python."""
import argparse
import csv
import gzip
import hashlib
import io
import itertools
import json
import random
import sys
import time
from collections import defaultdict
from dataclasses import dataclass
from math import comb
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "lineage"))
from controller import Member, distribute, epsilon

ARMS = ("community", "private", "pooled", "scrambled", "fixed")
FAMILIES = ((12, 4, 5), (14, 4, 6), (14, 6, 7), (16, 6, 7))
SEATS = 6
ROUNDS = 48
REPEATS = 12


def json_file(path, data):
    path.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n", encoding="utf-8")


def freeze_check():
    expected = (HERE / "protocol.sha256").read_text().split()[0]
    digest = hashlib.sha256((HERE / "PROTOCOL.md").read_bytes()).hexdigest()
    if digest != expected:
        raise ValueError("The frozen protocol checksum changed.")
    return digest


def room(family, seed):
    n, d, w = family
    rng = random.Random(seed)
    words = [sum(1 << i for i in ones) for ones in itertools.combinations(range(n), w)]
    rng.shuffle(words)
    book = []
    for candidate in words:
        if all((candidate ^ old).bit_count() >= d for old in book):
            book.append(candidate)
    return sorted(book)


@dataclass(frozen=True)
class Cue:
    anchor: int
    lead: int
    fresh: int
    tie: int
    explore: float
    random_action: int
    select: float


def make_cues(family, seed, book):
    n, d, _ = family
    rng = random.Random(2718281828 + seed)
    coords = {}
    for word in book:
        coords[word] = ([i for i in range(n) if (word >> i) & 1],
                        [i for i in range(n) if not (word >> i) & 1])
    def neighbor(word):
        occupied, empty = coords[word]
        for i in rng.sample(occupied, d // 2 - 1) + rng.sample(empty, d // 2 - 1):
            word ^= 1 << i
        return word
    rounds = []
    for _ in range(ROUNDS):
        batch = []
        for _ in range(SEATS):
            anchor = rng.choice(book)
            batch.append(Cue(anchor, neighbor(anchor), neighbor(anchor), rng.randrange(2),
                             rng.random(), rng.randrange(2), rng.random()))
        rounds.append(batch)
    return rounds


@dataclass(frozen=True)
class Note:
    word: int
    seat: int
    round: int


class Notebook:
    def __init__(self):
        self.by_anchor = defaultdict(dict)

    def admit(self, anchor, note):
        self.by_anchor[anchor].setdefault(note.word, note)

    def partners(self, anchor, candidate):
        bucket = self.by_anchor.get(anchor, {})
        return [bucket[w] for w in sorted(bucket) if w != candidate]


def choose(arm, member, state, cue, turn, seat):
    if arm == "fixed":
        return (turn + seat) % 2
    if cue.explore < epsilon(turn):
        return cue.random_action
    return member.choose(state, cue.tie)


def blockers(word, book, d):
    # No short circuit. This charges exactly one distance per anchor entry.
    return [old for old in book if (word ^ old).bit_count() < d]


def run_arm(family, seed, book, cues, arm, trace):
    n, d, w = family
    readers = [Member() for _ in range(SEATS)]
    books = [Notebook() for _ in range(SEATS)]
    patches = {}
    actions = [0, 0]
    recalled = 0
    peer_helps = 0
    first_round = None
    hits = 0
    for turn, batch in enumerate(cues, 1):
        records = []
        outgoing = []
        for seat, cue in enumerate(batch):
            reader_index = 0 if arm == "pooled" else seat
            book_index = 0 if arm == "pooled" else seat
            eligible = books[book_index].partners(cue.anchor, cue.lead)
            left_blocks = blockers(cue.lead, book, d)
            state = (min(3, len(left_blocks)) / 3, min(4, len(eligible)) / 4)
            action = choose(arm, readers[reader_index], state, cue, turn, seat)
            actions[action] += 1
            source = None
            companion = cue.fresh
            if action and eligible:
                source = eligible[int(cue.select * len(eligible))]
                companion = source.word
                recalled += 1
            right_blocks = blockers(companion, book, d)
            separation = (cue.lead ^ companion).bit_count()
            valid = left_blocks == right_blocks == [cue.anchor] and separation >= d
            if valid:
                hits += 1
                if first_round is None:
                    first_round = turn
                patch = (cue.anchor, *sorted((cue.lead, companion)))
                patches.setdefault(patch, (turn, seat))
                peer_helps += int(source is not None and source.seat != seat)
            if action and left_blocks == [cue.anchor]:
                outgoing.append((seat, cue.anchor, Note(cue.lead, seat, turn)))
            records.append((state, action, int(valid)))
            trace.writerow((seed, arm, turn, seat, cue.anchor, cue.lead, cue.fresh,
                            len(left_blocks), len(eligible), action, companion,
                            source.seat if source else "", source.round if source else "",
                            separation, int(valid)))
        # No member sees a peer's experience from its own current round.
        if arm == "pooled":
            for record in records:
                readers[0].remember(*record)
        elif arm != "fixed":
            channel = {"private": "private", "community": "shared", "scrambled": "shuffled"}[arm]
            distribute(readers, records, channel)
        for seat, anchor, note in outgoing:
            if arm == "pooled":
                books[0].admit(anchor, note)
                continue
            books[seat].admit(anchor, note)
            if arm != "private":
                partner = (seat + 1 + (turn - 1) % (SEATS - 1)) % SEATS
                books[partner].admit(anchor, note)
    metrics = dict(seed=seed, n=n, d=d, w=w, anchor_size=len(book), arm=arm,
                   first_round=first_round, capped_first_slots=(first_round or ROUNDS) * SEATS,
                   distinct_patches=len(patches), successful_slots=hits, reopen=actions[1],
                   recalled= recalled, successes_using_peer_clue=peer_helps,
                   proposal_slots=ROUNDS * SEATS,
                   distance_checks=ROUNDS * SEATS * (2 * len(book) + 1))
    patch_rows = [(*patch, *when) for patch, when in sorted(patches.items())]
    return metrics, patch_rows


def sign_test(wins, losses):
    n = wins + losses
    if n == 0:
        return 1.0
    return min(1.0, 2 * sum(comb(n, k) for k in range(min(wins, losses) + 1)) / (2 ** n))


def summarize(rows):
    out = {}
    for arm in ARMS:
        curr = [r for r in rows if r["arm"] == arm]
        out[arm] = dict(rooms=len(curr), improved=sum(r["first_round"] is not None for r in curr),
                        mean_capped_first_slots=sum(r["capped_first_slots"] for r in curr)/len(curr),
                        distinct_patches_total=sum(r["distinct_patches"] for r in curr),
                        successful_slots=sum(r["successful_slots"] for r in curr),
                        successes_using_peer_clue=sum(r["successes_using_peer_clue"] for r in curr),
                        total_proposal_slots=sum(r["proposal_slots"] for r in curr),
                        total_distance_checks=sum(r["distance_checks"] for r in curr))
    private = {r["seed"]: r["capped_first_slots"] for r in rows if r["arm"] == "private"}
    differences = [private[r["seed"]] - r["capped_first_slots"]
                   for r in rows if r["arm"] == "community"]
    wins = sum(x > 0 for x in differences)
    losses = sum(x < 0 for x in differences)
    return dict(arms=out, primary=dict(faster_community=wins, faster_private=losses,
                ties=len(differences)-wins-losses, mean_slots_saved=sum(differences)/len(differences),
                sign_test_p=sign_test(wins, losses)))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", type=Path, default=HERE / "results")
    args = ap.parse_args()
    digest = freeze_check()
    out = args.out
    out.mkdir(parents=True, exist_ok=True)
    rows, certificates, rooms = [], [], []
    elapsed = defaultdict(float)
    with (out / "attempts.csv.gz").open("wb") as raw:
        with gzip.GzipFile(filename="", fileobj=raw, mode="wb", mtime=0) as gz:
            with io.TextIOWrapper(gz, encoding="ascii", newline="") as pipe:
                trace = csv.writer(pipe, lineterminator="\n")
                trace.writerow(("seed", "arm", "round", "seat", "anchor", "lead", "fresh", "blocker_count",
                                "available_notes", "action", "companion", "source_seat", "source_round",
                                "word_distance", "valid"))
                for i, family in enumerate(FAMILIES):
                    for j in range(REPEATS):
                        seed = 310001 + i * REPEATS + j
                        book = room(family, seed)
                        cues = make_cues(family, seed, book)
                        rooms.append(dict(seed=seed, n=family[0], d=family[1], w=family[2], words=book))
                        for arm in ARMS:
                            start = time.perf_counter()
                            metrics, patches = run_arm(family, seed, book, cues, arm, trace)
                            elapsed[arm] += time.perf_counter() - start
                            rows.append(metrics)
                            certificates.append(dict(seed=seed, arm=arm, patches=patches))
    with (out / "metrics.csv").open("w", newline="", encoding="ascii") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0]), lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    json_file(out / "rooms.json", rooms)
    json_file(out / "patches.json", certificates)
    summary = dict(protocol_sha256=digest, all_rooms=summarize(rows),
                   families={str(f): summarize([r for r in rows if (r["n"],r["d"],r["w"]) == f])
                             for f in FAMILIES})
    json_file(out / "summary.json", summary)
    json_file(out / "timing.json", dict(explanation="Search wall seconds incl. writing trace, excluding common input generation and independent verification. Varies with host.", seconds=elapsed))
    print(json.dumps(summary["all_rooms"], indent=2))


if __name__ == "__main__":
    main()
