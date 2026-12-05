#!/usr/bin/env bash
set -euo pipefail
root_dir="$(cd "$(dirname "$0")/.." && pwd)"
work_dir="$(mktemp -d)"
trap 'rm -rf "$work_dir"' EXIT
cd "$root_dir"
python3 - <<'PY'
from pathlib import Path
import hashlib
digest, name = Path('transfer/protocol.sha256').read_text().split()
if hashlib.sha256(Path(name).read_bytes()).hexdigest() != digest:
    raise RuntimeError('protocol hash mismatch')
PY
"${CXX:-c++}" -O3 -std=c++20 target/enumerate.cpp -o "$work_dir/enumerate"
for size in 630 633 640; do
    "$work_dir/enumerate" "data/seed${size}.hex" "$work_dir/near${size}.csv" "$work_dir/enum${size}.json"
    cmp "$work_dir/enum${size}.json" "target/results/enum${size}.json"
done
python3 transfer/run.py --near-dir "$work_dir" --output "$work_dir/replay"
for size in 630 633 640; do
    cmp "$work_dir/replay/transfer${size}.json" "transfer/results/transfer${size}.json"
done
printf '%s\n' 'All 180 direct-controller runs, paired outcomes, and verified patches reproduced.'
python3 transfer/combine.py --results "$work_dir/replay" --output "$work_dir/replay"
cmp "$work_dir/replay/posthoc_combinations.json" transfer/results/posthoc_combinations.json
cmp "$work_dir/replay/posthoc_shared_632.hex" transfer/results/posthoc_shared_632.hex
