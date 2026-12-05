# Fivefold generator changes

The search replaces two, three or four of the rotating coordinate blocks in the pair of generator seeds from Dot’s screenshot. It examines 208 rotation-reduced block shapes, enforces minimum distance 12 for the generated rank-ten code, and counts the weight-15 words in each invariant shift. The three experiments yielded 23, 144 and 2,960 valid designs, respectively. Their best direct slices contained 572 words. The classes in these directories are distinguished by shift-count spectra only.

Compile with `c++ -std=c++17 -O3 race/core_design/design.cpp -o /tmp/design`. Run `mkdir -p /tmp/design4` and `/tmp/design /tmp/design4 4` for the four-block experiment. Use 2 or 3 as the last argument for the smaller searches.
