"""Summarize the completed joint core/fringe runs from their raw logs."""
from pathlib import Path
import json
import re
from math import comb

here = Path(__file__).resolve().parent
runs = {}
for name in ("first", "dot", "global", "kick", "kick114", "gold", "mix",
             "w13", "w13_follow", "w13_global", "w13_replay", "w13_seed_a", "w13_seed_b", "w13_seed_c"):
    raw = (here / f"{name}.log").read_text()
    end = re.search(r"^complete (?:best )?(\d+) nodes (\d+)$", raw, re.M)
    if not end:
        raise RuntimeError(f"unfinished {name}")
    runs[name] = {"best": int(end[1]), "clique_nodes": int(end[2])}
exact = {}
for path in sorted(here.glob("*_trade[0-9].log")):
    raw = path.read_text()
    end = re.search(r"no improving exchange removing at most (\d+) words from the (\d+)-word book", raw)
    if not end:
        hit = re.search(r"improvement (\d+) removed (\d+) inserted (\d+)", raw)
        if not hit:
            raise RuntimeError(f"unfinished {path.name}")
        exact[path.stem] = {"improved_size": int(hit[1]), "removed": int(hit[2]), "inserted": int(hit[3])}
    else:
        exact[path.stem] = {
            "seed_size": int(end[2]), "exhaustively_excluded_removal_count_through": int(end[1]),
            "connected_blocker_sets_by_size": {n: int(count) for n,count in re.findall(
                r"removed (\d+) connected blocker sets (\d+) ", raw)}
        }
report = {"all_pairs_check_weight13": json.loads((here / "w13_verification.json").read_text()),
          "conditional_optimum_for_405": json.loads((here / "w13_405_exact.json").read_text()),
          "heuristic_searches": runs, "global_exact_exchange_checks": exact,
          "cross_weight_translation_counts_per_direction": 1520,
          "constant_weight_spaces": {"13": comb(32,13), "15": comb(32,15)}}
print(json.dumps(report, indent=2))
