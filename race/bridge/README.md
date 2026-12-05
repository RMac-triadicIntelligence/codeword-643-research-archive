# Alignment, orbit openings and lifts

`align.py` maps the coordinates of one rank-ten core to another using the incidence of the rare weight layers of its coset. The output lists the old position to new position map for every isomorphism recovered. For the screenshot 642, all five maps take the reconstructed list to the same symmetric code on core 102. The ordinary 642 lists from the preceding round have different pair-distance spectra.

```sh
python3 race/bridge/align.py race/orbits/dot_w15.hex structure/alternate_642.hex /tmp/dot_maps.json
c++ -O3 -std=c++17 race/bridge/partial_orbits.cpp -o /tmp/open_orbits
/tmp/open_orbits race/core/best102.hex race/core/map_102.txt /tmp/partial102 1500 5000 5117 14 race/fringe/core_global_le3.hex
python3 race/bridge/lift.py
```

The partial-orbit search lets individual words enter and leave the selected groups. Its 1,500 openings explored 630,465 clique nodes and reached 642. The 32 coordinate deletions of the 1,144 weight-16 parents each give a 572-word starter.
