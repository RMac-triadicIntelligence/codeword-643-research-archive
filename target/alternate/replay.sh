#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
build_dir="$(mktemp -d)"
trap 'rm -rf "$build_dir"' EXIT
seed_file="structure/alternate_640.hex"
"${CXX:-c++}" -std=c++20 -O3 -march=native target/enumerate.cpp -o "$build_dir/enumerate"
"${CXX:-c++}" -std=c++20 -O3 -march=native target/benchmark.cpp -o "$build_dir/benchmark"
"$build_dir/enumerate" "$seed_file" "$build_dir/near.csv" "$build_dir/enumeration.json"
"$build_dir/benchmark" "$seed_file" "$build_dir/near.csv" "$build_dir/trials.jsonl"
python3 target/alternate/check.py "$seed_file" "$build_dir/trials.jsonl" > "$build_dir/summary.json"
python3 target/exact_small.py "$seed_file" "$build_dir/near.csv" > "$build_dir/exact.json"
for output in enumeration.json trials.jsonl summary.json exact.json; do
    cmp "$build_dir/$output" "target/alternate/$output"
done
echo "Held-out alternate construction, 48 trials, independent audits and affine exchange certificates matched."
