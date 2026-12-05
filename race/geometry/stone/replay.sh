#!/usr/bin/env bash
set -eu
G=race/geometry
S="$G/stone"
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT
python3 -B "$S/compare.py"
python3 -B "$S/pool.py"
python3 -B "$S/channels.py"
python3 -B "$S/sister.py"
g++ -std=c++17 -O3 -march=native race/fringe/mix.cpp -o "$D/mix"
"$D/mix" "$G/families/d3/core_00.hex" "$S/union.hex" "$D/stone_mix" 900 540 88481 "$S"/stone_map{0,1,2,3,4}.hex race/records/gold_d3_642.hex "$G"/probes/d3_{wide,follow}.hex
for i in 1 2 3 4; do
    "$D/mix" "$G/families/d3/core_0$i.hex" "$S/sister_candidates.hex" "$D/sister$i" 260 280 "$((78810+i))" "$S/sister_core_0$i.hex" "$G/probes/d3_0$i.hex"
done
