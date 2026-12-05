#!/usr/bin/env bash
# Run in a writable copy. Quick verification uses the Python standard library.
# Full reconstruction also needs a C++17 compiler and scipy for the optional MILP.
set -eo pipefail
cd "$(dirname "$0")"
p=${PYTHON:-python3}
"$p" read_screenshot.py
"$p" check_books.py > distance_histograms.json
"$p" cover_tree.py
if [[ ${1:-quick} != full ]]; then exit 0; fi
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cxx=${CXX:-c++}
"$cxx" -O3 -std=c++17 -march=native -fopenmp reference/scan.cpp -o "$tmp/scan"
for src in decide dual_baseline dual13 orbit_reopen shell_lns fixed_cardinality single_release test_decision decide_symmetric; do
    "$cxx" -O3 -std=c++17 -march=native "$src.cpp" -o "$tmp/$src"
done
"$cxx" -O3 -std=c++17 -march=native -fopenmp scan9.cpp -o "$tmp/scan9"
"$cxx" -O3 -std=c++17 -march=native reference/trades.cpp -o "$tmp/trades"
"$p" align.py
"$p" common_pool.py
"$p" rotate_pool.py
OMP_NUM_THREADS=${OMP_NUM_THREADS:-2} "$tmp/scan" screenshot_642.hex "$tmp/dot.tsv" > universe.log
awk 'NR==FNR {old[$1]=1;next} FNR>1 && !($1 in old)' screenshot_642.hex "$tmp/dot.tsv" > "$tmp/external.tsv"
"$tmp/decide" "$tmp/external.tsv" 7 > shot_neighborhood.log
OMP_NUM_THREADS=${OMP_NUM_THREADS:-2} "$tmp/scan9" screenshot_642.hex "$tmp/dot9.tsv" > universe9.log
awk 'NR==FNR {old[$1]=1;next} FNR>1 && !($1 in old)' screenshot_642.hex "$tmp/dot9.tsv" > "$tmp/external9.tsv"
"$tmp/decide" "$tmp/external9.tsv" 8 8 > shot_neighborhood8.log
"$tmp/decide_symmetric" "$tmp/external9.tsv" 9 9 > shot_neighborhood9.log
awk 'NR>1 && NF<=6 {print $1}' "$tmp/dot.tsv" > "$tmp/pool.hex"
"$tmp/trades" screenshot_642.hex "$tmp/pool.hex" shot_trades.hex 420194 5 50 4 > shot_trades.log
"$tmp/dual_baseline" screenshot_642.hex baseline_first.hex 45 650 23590 guided > direct.log
"$tmp/dual13" screenshot_440.hex secondary13.hex 60 600 479204 guided > secondary13.log
"$tmp/dual_baseline" alternate114_seed.hex alternate114_wide.hex 120 680 824194 wide > alternate114_wide.log
"$tmp/orbit_reopen" screenshot_642.hex orbit_reopen_a 12051008 160 650 > orbit_reopen_a.log
"$tmp/shell_lns" screenshot_642.hex shell_a 912042 600 140 > shell_a.log
"$tmp/fixed_cardinality" oriented_pool.hex aligned_dot_0.hex card 912044 900000 > card.log
OMP_NUM_THREADS=${OMP_NUM_THREADS:-2} "$tmp/scan" common584.hex "$tmp/common.tsv" > common_scan.log
awk 'NR>1 && NF==1 {print $1}' "$tmp/common.tsv" > raw_common_available.hex
"$tmp/fixed_cardinality" raw_common_available.hex partial_a.hex partial_a_card 77104 2000000 > common_a_card.log
"$p" enumerate_one.py "$tmp/common.tsv"
"$tmp/single_release" raw_common_available.hex single_release.txt > single_release.log
"$tmp/test_decision" > test_decision.log
"$p" cluster_release.py "$tmp/common.tsv"
"$tmp/single_release" raw_common_available.hex cluster_release.txt cluster_hit > cluster_release.log
"$p" orbit_release.py "$tmp/common.tsv"
"$tmp/single_release" raw_common_available.hex orbit_release.txt orbit_hit > orbit_release.log
"$tmp/single_release" raw_common_available.hex cluster_release.txt cluster_optional_hit optional > cluster_optional.log
"$tmp/single_release" raw_common_available.hex orbit_release.txt orbit_optional_hit optional > orbit_optional.log
"$p" common_mip.py
"$p" cover_tree.py --build > cover_tree.log
