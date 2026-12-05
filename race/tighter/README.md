# Exploratory upper-bound checks

Stone’s upper bound of 2,499 is reproduced in the upstream and independent verifiers. We also tested whether related inequalities could exclude 2,499 words. Reweighting the five published marking inequalities and ordinary Johnson-scheme inequalities reproduced the strict contradiction at 2,500. The same procedure did not rule out 2,499. Varying the mark patterns and fitting new quadratic statistics did not produce a valid stronger bound. One restricted fit appeared negative at 2,499, but evaluating over the full integer lattice exposed a counterexample to one fitted row. Its log is retained.

`base.py` computes exact conditional averages. `search.py` reweights and varies known valid marking rows. `fit_initial.py` records the exploratory grid fit and the counterexample. `fit.py` adds a wider grid and a cutting-plane loop. Candidate inequalities are checked with rational arithmetic. `../upper_shell/solve.py` independently fits the standard Delsarte LP and shellwise two-block bounds. Both of those return the earlier 2,511 ceiling. The newer 2,499 proof uses additional integer-valued statistics.

Run, for example, `python3 race/tighter/search.py base 2500 2499` and `python3 race/tighter/fit.py 2499 2 3` with NumPy and SciPy installed. These upper-bound experiments do not construct codes.
