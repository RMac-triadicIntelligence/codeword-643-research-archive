#!/bin/sh
set -eu
out=${1:?supply an output directory}
mkdir -p "$out"
out=$(cd "$out" && pwd)
cd "$(dirname "$0")/../.."
g++ -O3 -march=native -std=c++17 race/guided_next/switch.cpp -o "$out/switch"
g++ -O3 -march=native -std=c++17 race/guided_next/coupled.cpp -o "$out/coupled"
G=race/guided
"$out/switch" "$G/inputs/first642.hex" "$out/core102" 752501 14 60 2100 "$G/inputs/second642.hex" "$G/inputs/symmetric642.hex" "$G/runs/elite102.hex" > "$out/core102.log"
"$out/switch" "$G/inputs/orbit114.hex" "$out/core114" 752502 12 56 1700 "$G/runs/elite114.hex" "$G/runs/aug114.hex" > "$out/core114.log"
"$out/coupled" "$G/inputs/first642.hex" "$out/coupled102" 831761 1000 3500 race/fringe/core_global_le3.hex race/fringe/w15_642_le5.hex race/bridge/lifted_candidates.hex "$G/inputs/second642.hex" "$G/runs/elite102.hex" > "$out/coupled102.log"
"$out/coupled" "$G/inputs/orbit114.hex" "$out/coupled114" 831762 1000 3500 "$G/runs/elite114.hex" "$G/runs/aug114.hex" > "$out/coupled114.log"
"$out/coupled" race/records/gold_d3_642.hex "$out/coupled_d3" 831763 1000 3500 race/records/gold_d3_642.hex > "$out/coupled_d3.log"
