#!/usr/bin/env bash
set -euo pipefail
root_dir="$(cd "$(dirname "$0")/.." && pwd)"
build_dir="$(mktemp -d)"
trap 'rm -rf "$build_dir"' EXIT
cd "$root_dir"
python3 - <<'PYTHON'
import hashlib
from pathlib import Path
digest, path = Path('target/protocol.sha256').read_text().split()
if hashlib.sha256(Path(path).read_bytes()).hexdigest() != digest:
    raise ValueError("protocol hash mismatch")
PYTHON
"${CXX:-c++}" -O3 -march=native -std=c++20 target/enumerate.cpp -o "$build_dir/enumerate"
"${CXX:-c++}" -O3 -march=native -std=c++20 target/benchmark.cpp -o "$build_dir/benchmark"
for size in 630 633 640; do
    "$build_dir/enumerate" "data/seed${size}.hex" "$build_dir/near.csv" "$build_dir/enum${size}.json"
    cmp "$build_dir/enum${size}.json" "target/results/enum${size}.json"
    "$build_dir/benchmark" "data/seed${size}.hex" "$build_dir/near.csv" "$build_dir/trials${size}.jsonl"
    cmp "$build_dir/trials${size}.jsonl" "target/results/trials${size}.jsonl"
    if [[ "$size" != 640 ]]; then
        python3 target/exact_small.py "data/seed${size}.hex" "$build_dir/near.csv" > "$build_dir/exact${size}.json"
        cmp "$build_dir/exact${size}.json" "target/results/exact${size}.json"
    fi
    if [[ "$size" == 630 ]]; then
        python3 target/trace.py "$build_dir/near.csv" "$build_dir/trials630.jsonl" data/seed630.hex > "$build_dir/peer_trace630.json"
        cmp "$build_dir/peer_trace630.json" target/results/peer_trace630.json
    fi
done
python3 target/verify.py --results "$build_dir" --emit "$build_dir" > "$build_dir/summary.json"
cmp "$build_dir/summary.json" target/results/summary.json
for size in 630 633 640; do
    cmp "$build_dir/best_from_${size}.hex" "target/results/best_from_${size}.hex"
done
echo "All enumeration counts, paired trials, independent audits and three best lists matched."
