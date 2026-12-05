#!/usr/bin/env bash
# Run from the archive root, using GCC 12+ and Python 3 with NumPy.
set -eu
G=race/geometry
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT
compile() { g++ -std=c++17 -O3 -march=native "$1" -o "$2"; }
compile structure/dual_search.cpp "$D/dual"
compile race/core/orbit_search.cpp "$D/orbit"
compile "$G/orbit_pairs.cpp" "$D/pairs"
compile "$G/cyclic31.cpp" "$D/cyclic"
compile "$G/deep_extensions.cpp" "$D/deep"
compile "$G/local/trades642.cpp" "$D/trades"
g++ -std=c++17 -O3 -fopenmp -march=native "$G/local/scanbook.cpp" -o "$D/scan"
python3 -B "$G/geometry.py" "$D/families"
for i in 0 1 2 3 4; do
    "$D/dual" "$D/families/d3/core_0$i.hex" "$D/probe$i.hex" 18 420 "$((35200+i))" guided
done
"$D/dual" "$D/probe0.hex" "$D/archived.hex" 135 740 66873 wide
cmp "$D/archived.hex" race/records/gold_d3_642.hex
python3 verify/codebook.py "$D/archived.hex" --expected 642
"$D/dual" "$D/probe0.hex" "$D/wide.hex" 210 740 66873 wide
"$D/dual" "$D/archived.hex" "$D/follow.hex" 260 700 42388 guided
for i in 0 1; do
    core="$D/families/d3/core_0$i.hex"
    python3 -B race/core/stabilizers.py "$core" > "$D/map$i.txt"
    "$D/orbit" "$core" "$D/map$i.txt" "$D/orbit$i.hex" 360 8000 "$((7832+i))"
    "$D/pairs" "$core" "$D/map$i.txt" "$D/exact$i.hex" 642 10000 2 315
done
"$D/pairs" "$D/families/d3/core_00.hex" "$D/map0.txt" "$D/three.hex" 642 2500 3 315
python3 -B "$G/other_slices.py" "$D/slices"
for d in 3 5; do
    "$D/cyclic" "$D/slices"/d"${d}"_527_*.hex "$D/cyclic$d.hex" 5 21
    "$D/deep" "$D/slices"/d"${d}"_572_00.hex "$D/deep$d.tsv"
done
python3 -B "$G/switch_graph.py"
python3 -B "$G/screen_switched.py"
python3 -B "$G/rank_extensions.py"
for d in 3 5; do
    for mask in 28 26 25; do python3 -B "$G/quotient_pack.py" "$d" "$mask"; done
done
python3 -B "$G/quotient_pack.py" 3 24
python3 -B "$G/inspect_packs.py" 3 24
python3 -B "$G/full_slices.py"
for book in "$G"/full/*.hex; do
    OMP_NUM_THREADS=2 "$D/scan" "$book" 1 "$D/candidates.tsv"
done
OMP_NUM_THREADS=2 "$D/scan" "$D/archived.hex" 9 "$D/near9.tsv"
"$D/trades" "$D/near9.tsv" 9 1
python3 -B "$G/other_slices.py" "$D/w13" 13 270
python3 race/fringe/build13.py "$D/search13"
"$D/search13" "$D/w13/d3_400_00.hex" "$D/w13/d3_400_00.hex" "$D/w13run" 400 260 54021
compile "$G/global155.cpp" "$D/global155"
g++ -std=c++17 -O3 -fopenmp -march=native "$G/join155.cpp" -o "$D/join155"
"$D/global155" "$D/semilinear.tsv" "$D/unused.hex"
OMP_NUM_THREADS=4 "$D/join155" "$D/semilinear.tsv" "$D/semilinear_best.hex"
python3 "$G/coordinates31.py" "$D/semilinear_best.hex" "$D/semilinear_field.hex"
"$D/cyclic" "$D/semilinear_field.hex" "$D/semilinear_repair.hex" 5 21
"$D/cyclic" "$D/semilinear_field.hex" "$D/semilinear_repair7.hex" 7 21
