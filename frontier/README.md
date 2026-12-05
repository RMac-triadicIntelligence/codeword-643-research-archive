# Exploratory coding-theory searches

These are auxiliary optimization runs for A(32,12,15). Their construction scores measure the searcher on each specified seed. The equal-budget six-member comparisons are in the main experiment.

| Search | Input | Best output | Scope |
|---|---|---|---|
| Catalog of small trades | Stapleton 630 | 634 | Word list supplied to this run was the 630 seed alone. Six accepted trades sufficed. The run completed 300 trades. |
| Catalog of small trades | Echols 633 | 634 | A different 634-word construction. |
| Affine-span plateau walk | Echols 633 | 634 | A third 634-word construction. |
| Catalog of small trades | Allen 640 | 640 | Completed 172 trades through equally large codebooks. Best score held at 640. |
| Affine-span plateau walks | Allen 640 | 640 | Two configurations at starting blocker limits 3 and 4. |
| Catalog of small trades | Newly constructed 641 | 641 | Completed 840 neutral trades. |
| Catalog of small trades | Newly constructed 642 | 642 | Completed 140 neutral trades. |
| Rebuild with all 572 affine core words fixed | Allen-derived core, no starting fringe | 635 | Built a 63-word fringe from the 328 globally compatible candidates. |
| Remove and repair larger overlapping groups | Allen 640 with 555 core members fixed | 640 | 3,000 neighborhoods, 35 distinct accepted changes, 825,233 bounded search nodes. |

Every 634-word list passes 200,661 distance checks, every 635-word list passes 201,295, and the 640 list passes 204,480. All have minimum distance 12. The 634-word construction from Stapleton's seed differs by 13 deletions and 17 additions. Its first four gains came on accepted trades 1, 2, 5 and 6. This is a retrospective engineering benchmark. The earlier public construction and its swap method were known during algorithm design.

## Offline reproduction

Run from the archive root. Use a C++20 compiler and Python 3.10 or later. These commands put replay products in a temporary directory. GCC and libstdc++ were used for the recorded searches. Other implementations of the standard library can use different shuffles even with the same random seed, giving different search trajectories. The certificates always support independent verification.

```sh
w=$(mktemp -d)
g++ -O3 -std=c++20 -march=native frontier/trades.cpp -o "$w/trades"
g++ -O3 -std=c++20 -march=native frontier/full_scan.cpp -o "$w/full_scan"
g++ -O3 -std=c++20 -march=native frontier/frontier.cpp -o "$w/frontier"
g++ -O3 -std=c++20 -march=native frontier/core_search.cpp -o "$w/core_search"

"$w/full_scan" data/seed630.hex 5 "$w/near630.hex" > "$w/630-hist.txt"
"$w/full_scan" data/seed633.hex 5 "$w/near633.hex" > "$w/633-hist.txt"
"$w/full_scan" data/seed640.hex 5 "$w/near640.hex" > "$w/640-hist.txt"
"$w/trades" data/seed630.hex "$w/near630.hex" "$w/trade630.hex" 35019 4 75 3
"$w/trades" data/seed633.hex "$w/near633.hex" "$w/trade633.hex" 219055 2 40 3
"$w/trades" data/seed640.hex "$w/near640.hex" "$w/trade640.hex" 689396 8 50 4
cmp "$w/trade630.hex" frontier/trade630.hex
cmp "$w/trade633.hex" frontier/trade633.hex
cmp "$w/trade640.hex" frontier/trade640.hex
"$w/full_scan" structure/alternate_641.hex 5 "$w/near641.hex" > "$w/641-hist.txt"
"$w/trades" structure/alternate_641.hex "$w/near641.hex" "$w/trade641.hex" 450181 12 70 4
cmp "$w/trade641.hex" frontier/trade641.hex
"$w/full_scan" structure/alternate_642.hex 5 "$w/near642.hex" > "$w/642-hist.txt"
"$w/trades" structure/alternate_642.hex "$w/near642.hex" "$w/trade642.hex" 772651 4 35 4
cmp "$w/trade642.hex" frontier/trade642.hex

"$w/frontier" data/seed633.hex "$w/probe.hex" 549316 2 100 1200 3
"$w/frontier" data/seed640.hex "$w/from640.hex" 123732 2 100 1200 3
"$w/frontier" data/seed640.hex "$w/wide640.hex" 810377 3 150 500 4
cmp "$w/probe.hex" frontier/probe.hex

python frontier/build_core.py data/seed640.hex "$w/core555.hex" "$w/core572.hex"
"$w/full_scan" "$w/core555.hex" 0 "$w/fringe555.hex" > "$w/555-hist.txt"
"$w/full_scan" "$w/core572.hex" 0 "$w/fringe572.hex" > "$w/572-hist.txt"
cmp "$w/fringe555.hex" frontier/core555_candidates.hex
cmp "$w/fringe572.hex" frontier/core572_candidates.hex
"$w/core_search" "$w/core572.hex" "$w/fringe572.hex" "$w/fullcore635.hex" 19025 100 1200
cmp "$w/fullcore635.hex" frontier/fullcore635.hex
python frontier/ruin_repair.py "$w/core555.hex" "$w/fringe555.hex" data/seed640.hex "$w/strict_gain.hex" 991145 3000 280
python verify/codebook.py frontier/trade630.hex --expected 634
python verify/codebook.py frontier/trade633.hex --expected 634
python verify/codebook.py frontier/probe.hex --expected 634
python verify/codebook.py frontier/fullcore635.hex --expected 635
python verify/codebook.py frontier/trade640.hex --expected 640
```

Adding GCC's optional `-fopenmp` switch to the scan build and setting `OMP_NUM_THREADS=3` parallelizes the high-bit blocks. Output order and values remain fixed. The last histogram bin, labeled `32+`, aggregates all larger blocker counts. Each input word blocks itself under this histogram convention. The blocked-candidate pool files are not codebooks. `ruin_repair.py` writes an output only when it finds a strict gain.
