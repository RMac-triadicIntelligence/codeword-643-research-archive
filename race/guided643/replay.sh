#!/bin/sh
set -eu
out=${1:?supply an output directory}
mkdir -p "$out"
out=$(cd "$out" && pwd)
cd "$(dirname "$0")/../.."
W=race/guided643
G=race/guided
S=$W/public643.hex
for prog in original adaptive augment elite relink; do
    c++ -std=c++17 -O3 -march=native "$G/$prog.cpp" -o "$out/run_$prog"
done
c++ -std=c++17 -O3 -march=native race/guided_next/coupled.cpp -o "$out/run_coupled"
c++ -std=c++17 -O3 -march=native "$W/implicit.cpp" -o "$out/run_implicit"
python3 race/bridge/align.py "$S" "$S" "$out/self_maps.json" > "$out/self_maps.log"
"$out/run_original" "$S" "$out/original.hex" 220 950 93271 wide > "$out/original.log"
"$out/run_adaptive" "$S" "$out/adaptive" 230 14000 93272 > "$out/adaptive.log"
"$out/run_augment" "$S" "$out/augment" 240 2400 93273 > "$out/augment.log"
python3 "$W/map_donors.py" "$out/self_maps.json" "$out/mapped" "$S" "$out/augment.hex" "$out/adaptive.hex"
"$out/run_elite" "$S" "$out/elite" 4500 93274 - "$out"/mapped/*.hex > "$out/elite.log"
"$out/run_relink" "$S" "$out/relink" 1100 14000 93275 "$out"/mapped/*.hex > "$out/relink.log"
"$out/run_coupled" "$S" "$out/coupled" 93276 1000 3400 "$out"/mapped/*.hex > "$out/coupled.log"
"$out/run_implicit" "$S" "$out/implicit" 100 5500 93277 "$out"/mapped/*.hex > "$out/implicit.log"
"$out/run_implicit" "$S" "$out/implicit_full" 290 8500 93278 +race/fringe643/near_core.hex +race/fringe643/near_seed.hex "$out"/mapped/*.hex > "$out/implicit_full.log"
