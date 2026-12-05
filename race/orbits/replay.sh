#!/usr/bin/env bash
# Rebuild the screenshot and the exact neighborhoods inside a fresh output directory.
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd)
dest=$(mkdir -p "$1" && cd "$1" && pwd)
mode=${2:-proof}
if test "$dest" = "$src"; then echo "Choose a separate output directory." >&2; exit 2; fi
mkdir -p "$dest/bin" "$dest/books" "$dest/singletons"
cp "$src/screenshot.py" "$dest/books/"
python "$dest/books/screenshot.py" |tee "$dest/screenshot.log"
cmp "$src/dot_w15.hex" "$dest/books/dot_w15.hex"
cmp "$src/dot_w13.hex" "$dest/books/dot_w13.hex"
python - "$src" "$dest" <<'PY'
from pathlib import Path
import sys
sys.path.insert(0,sys.argv[1])
from screenshot import D
a=sorted(x^0x134d34d3 for x in D if (x^0x134d34d3).bit_count()==15)
(Path(sys.argv[2])/'books/core572.hex').write_text(''.join(f'{x:08x}\n' for x in a))
PY
cxx=${CXX:-c++}
"$cxx" -O3 -march=native -std=c++17 "$src/orbit_search.cpp" -o "$dest/bin/orbit_search"
"$cxx" -O3 -march=native -std=c++17 -fopenmp "$src/scan_orbit.cpp" -o "$dest/bin/scan_orbit"
"$cxx" -O3 -march=native -std=c++17 "$src/exact3.cpp" -o "$dest/bin/exact3"
python "$src/audit_witnesses.py" "$dest/witness_audit.json"
"$dest/bin/scan_orbit" "$dest/books/core572.hex" 2 "$dest/complete572.hex" 2 > "$dest/scan572.log"
cmp "$dest/complete572.hex" "$src/alternate/complete572.hex"
"$dest/bin/orbit_search" 0 2 0 30000 642 "$dest" "$dest/complete572.hex" > "$dest/certify572.log"
python "$src/singletons.py" "$dest/singletons" > "$dest/singleton_sets.log"
python "$src/certify_singles.py" > "$dest/eligible_singletons.log"
d="$dest/singletons/single3_0"
"$dest/bin/scan_orbit" "$d/core.hex" 3 "$d/all_reps.hex" 2 > "$d/scan.log"
python "$src/filter_fixed.py" "$d"
"$dest/bin/orbit_search" @134d34d3 0 0 200000 642 "$d" "$d/allowed_reps.hex" "$d/core.hex" > "$d/certificate.log"
cat "$dest/certify572.log" "$d/certificate.log"
if [[ "$mode" = proof3 || "$mode" = extended ]]; then
 "$dest/bin/scan_orbit" "$dest/books/core572.hex" 3 "$dest/complete572_to3.hex" 2 > "$dest/scan572_to3.log"
 cmp "$dest/complete572_to3.hex" "$src/alternate/complete572_to3.hex"
 "$dest/bin/exact3" "$dest/books/core572.hex" "$dest/complete572_to3.hex" 0 116 > "$dest/exact3.log"
fi
if [[ "$mode" = extended ]]; then
 mkdir -p "$dest/anchor77"
 python - "$src" "$dest" <<'PYTHON'
from pathlib import Path
import sys
sys.path.insert(0,sys.argv[1])
from screenshot import D,orbit
w={x^0x134d34d3 for x in D if (x^0x134d34d3).bit_count()==15}-set(orbit(0x43a73296))
(Path(sys.argv[2])/'anchor77/core.hex').write_text(''.join(f'{x:08X}\n' for x in sorted(w)))
PYTHON
 "$dest/bin/scan_orbit" "$dest/anchor77/core.hex" 3 "$dest/anchor77/complete.hex" 2 >"$dest/anchor77/scan.log"
 "$dest/bin/exact3" "$dest/anchor77/core.hex" "$dest/anchor77/complete.hex" 0 115 > "$dest/anchor77/exact.log"
 mkdir -p "$dest/alternate"
 python "$src/shift_classes.py" "$dest/alternate" > "$dest/alternate/class_summary.log"
 for k in 527 500; do
  "$dest/bin/scan_orbit" "$dest/alternate/core_${k}.hex" 2 "$dest/alternate/complete${k}.hex" 2 > "$dest/alternate/scan${k}.log"
  cmp "$dest/alternate/complete${k}.hex" "$src/alternate/complete${k}.hex"
 done
 "$cxx" -O3 -march=native -std=c++17 "$src/orbit_walk.cpp" -o "$dest/bin/orbit_walk"
 "$cxx" -O3 -march=native -std=c++17 "$src/coset_crossover.cpp" -o "$dest/bin/coset_crossover"
 "$dest/bin/coset_crossover" "$src/dot_w15.hex" "$src/dot_core572.hex" 45 88151 "$dest" > "$dest/donor_cross.log"
 "$dest/bin/orbit_walk" "$d/seed.hex" "$src/catalog_walk.hex" 3500 32894 "$dest" > "$dest/singleton_walk.log"
fi
