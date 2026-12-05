# Quadratic-function search

The 32 coordinates represent the points of five-dimensional binary affine space. The search groups Boolean quadratic functions by their quadratic part, giving 1,024 classes of 64 affine offsets each. For a fixed translate it retains the weight-15 words of every class and constructs a conflict graph on classes using actual pair distances. A weighted independent-set search tries to assemble large codes from entire compatible classes. The three equivalence classes of odd translates modulo second-order Reed–Muller functions and affine coordinate changes were enumerated in `shifts.py`. Their sizes are 32, 4,960 and 27,776, summing to 32,768. The best result in these runs was 572. The search over compatible classes was heuristic.

```sh
python3 race/quadratic/shifts.py
c++ -std=c++17 -O3 race/quadratic/bundles.cpp -o /tmp/bundles
for s in 00000001 00000007 00000117; do
  /tmp/bundles race/geometry/slices/d3_572_00.hex "$s" 300000 9171 "/tmp/odd_$s"
done
```
