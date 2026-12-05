"""Verify small-room raw attempts, all successful books, and reported endpoints independently."""
import argparse
import csv
import gzip
import itertools
import json
from collections import defaultdict
from functools import lru_cache
from pathlib import Path


def distance(a, b):
    return bin(a ^ b).count("1")


def verify_book(words, n, d, w):
    if len(words) != len(set(words)) or any(
        x < 0 or x >= 2 ** n or bin(x).count("1") != w for x in words
    ):
        raise ValueError("invalid word, weight, or uniqueness")
    if any(distance(a, b) < d for a, b in itertools.combinations(words, 2)):
        raise ValueError("distance constraint failed")


def check(condition, text):
    if not condition:
        raise ValueError(text)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", type=Path, default=Path(__file__).resolve().parent / "results")
    args = ap.parse_args()
    out = args.out
    rooms = {r["seed"]:r for r in json.loads((out / "rooms.json").read_text())}
    check(len(rooms) == 48, "missing room")
    for room in rooms.values():
        words, n, d, w = (room[x] for x in ("words", "n", "d", "w"))
        verify_book(words, n, d, w)
        # Exhaust the whole fixed-weight space: every word is in the seed or blocked.
        all_words = (sum(2 ** i for i in self) for self in itertools.combinations(range(n), w))
        check(all(any(distance(x, old) < d for old in words) for x in all_words),
              "seed is not maximal")
    @lru_cache(maxsize=20000)
    def conflicts(seed, x):
        r = rooms[seed]
        check(0 <= x < (1 << r["n"]) and bin(x).count("1") == r["w"], "invalid candidate")
        return frozenset(y for y in r["words"] if distance(x,y) < r["d"])
    first = {}
    hit_counts = defaultdict(int)
    details = defaultdict(dict)
    tallies = defaultdict(int)
    observation = {}
    independent_arms = {"community", "private", "pooled", "scrambled", "fixed"}
    common = {}
    routed_peer_hits = defaultdict(int)
    with gzip.open(out / "attempts.csv.gz", "rt") as f:
        for row in csv.DictReader(f):
            seed, turn, seat, anchor, left, fresh, action, right = (
                int(row[k]) for k in ("seed","round","seat","anchor","lead","fresh","action","companion"))
            arm = row["arm"]
            group = (seed, arm)
            check(arm in independent_arms and (turn-1)*6 + seat == tallies[group],
                  "trace has missing, duplicated or reordered seats")
            cue_id = seed, turn, seat
            cue = anchor, left, fresh
            check(common.setdefault(cue_id, cue) == cue, "unmatched cross-arm cue")
            tallies[group] += 1
            r = rooms[seed]
            left_block = conflicts(seed, left)
            right_block = conflicts(seed, right)
            check(len(left_block) == int(row["blocker_count"]), "wrong blocker count")
            gap = distance(left,right)
            valid = (left_block == right_block == {anchor} and gap >= r["d"])
            check(gap == int(row["word_distance"]) and valid == bool(int(row["valid"])), "incorrect score")
            if row["source_seat"] != "":
                author, before = int(row["source_seat"]), int(row["source_round"])
                old = observation[group, before, author]
                check(action == 1 and before < turn and old == (anchor, right, True),
                      "false or premature historical clue")
                if author != seat:
                    check(arm != "private" and
                          (arm == "pooled" or (author + 1 + (before - 1) % 5) % 6 == seat),
                          "invalid peer routing")
                    routed_peer_hits[group] += int(valid)
            else:
                check(right == fresh, "untraced candidate")
            observation[group, turn, seat] = (anchor, left, action == 1 and left_block == {anchor})
            if valid:
                first.setdefault(group, turn)
                patch = (anchor, min(left,right), max(left,right))
                details[group].setdefault(patch, (turn,seat))
                hit_counts[group] += 1
    check(len(tallies) == 48*5 and all(n == 288 for n in tallies.values()), "incomplete trial")
    certs = json.loads((out / "patches.json").read_text())
    verify_once = set()
    for row in certs:
        seed, arm = row["seed"], row["arm"]
        r = rooms[seed]
        published = {tuple(p[:3]):tuple(p[3:]) for p in row["patches"]}
        check(published == details[seed,arm], "patch manifest differs from trace")
        for remove, a, b in published:
            key = seed, remove, a, b
            if key not in verify_once:
                updated = (set(r["words"]) - {remove}) | {a,b}
                check(len(updated) == len(r["words"]) + 1, "wrong exchange gain")
                verify_book(updated,r["n"],r["d"],r["w"])
                verify_once.add(key)
    with (out / "metrics.csv").open() as f:
        for row in csv.DictReader(f):
            seed, arm = int(row["seed"]), row["arm"]
            group = seed, arm
            expected_round = first.get(group)
            check(row["first_round"] == (str(expected_round) if expected_round else ""), "wrong first round")
            check(int(row["capped_first_slots"]) == 6*(expected_round or 48), "wrong work score")
            check(int(row["successful_slots"]) == hit_counts[group], "wrong hits")
            check(int(row["distinct_patches"]) == len(details[group]), "wrong unique count")
            check(int(row["successes_using_peer_clue"]) == routed_peer_hits[group], "wrong peer attribution")
            check(int(row["distance_checks"]) == (2*len(rooms[seed]["words"])+1)*288, "wrong budget")
    receipt = dict(status="PASS", maximal_anchor_books=len(rooms), paired_arm_rooms=len(tallies),
                   raw_attempts_rechecked=sum(tallies.values()), common_cues=len(common),
                   valid_search_attempts=sum(hit_counts.values()),
                   distinct_verified_patches_by_room_and_arm=sum(map(len,details.values())),
                   distinct_whole_codebooks_verified_across_arms=len(verify_once))
    (out / "verification.json").write_text(json.dumps(receipt, indent=2) + "\n")
    print(json.dumps(receipt, indent=2))


if __name__ == "__main__":
    main()
