# Neighboring weight layers

The public screenshot generators reconstruct a code of 900 weight-14 words and a code of 1,144 weight-16 words. The builder checks every pair in each. Flipping one coordinate gives 64 eligible weight-15 donor lists across the two constructions. A maximum bipartite matching solves the largest compatible subset in each union of an incumbent and a donor. Fifty sweeps and 3,200 matching problems produced 60 changes to the search state. The best size was 642. These sweeps used the public 642 before recovery of Stone’s higher-scoring input.

```sh
python3 race/neighbor_layers/build.py
c++ -O3 -std=c++17 race/neighbor_layers/search.cpp -o /tmp/layers
/tmp/layers race/orbits/dot_w15.hex 95451 50 race/neighbor_layers/w14.hex race/neighbor_layers/w16.hex /tmp/improved.hex
```
