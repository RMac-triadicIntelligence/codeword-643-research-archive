# Explicit bounds for A(32,12,15)

**643 ≤ A(32,12,15) ≤ 2,499.** The exact value remains open. Here A(32,12,15) is the largest number of 15-element subsets of a 32-element set such that two distinct subsets share at most nine elements.

The three-page proof gives the full construction and the upper-bound certificate. The lower bound comes from 643 distinct length-32 words, each of weight 15. Counting differing bits across all 206,403 unordered pairs gives minimum distance 12. For the upper bound, suppose 2,500 words exist. Five nonnegative statistics, obtained by marking random coordinates, must then have a nonnegative weighted average. Its value at each of the ten allowed pair overlaps is strictly negative. The largest of the ten is −91,770,437/105,183, at overlap six. Every larger family would also contain 2,500 words. [Read the proof (PDF)](proof.pdf)

## Verify the bounds

Run these commands in this directory with Python 3.10 or later. They use the standard library and require no network access.

```sh
python3 verify.py
python3 generate_643.py
python3 crosscheck.py
```

- [verify.py](verify.py) reads the [643 raw words](code643.txt), checks every pair, and verifies every inequality and rational comparison in the direct upper proof.
- [generate_643.py](generate_643.py) reconstructs the word list from ten binary generators and a finite patch. It also verifies a second upper-bound certificate in the Johnson scheme. Run `python3 generate_643.py --words` to emit the sorted word list.
- [crosscheck.py](crosscheck.py) compares the reconstructed list to the raw file and checks each of the 50 conditional expectations by a separate kernel calculation. The [LaTeX source](proof.tex) includes all the numerical data in the manuscript.

The word file uses eight uppercase hexadecimal digits and one LF per word. Its SHA-256 is `2965e01080a94d7f5cb8ff6e8409d2397231bc6e6e2a034eb0ba020bb4239522`.

## Construction history

The search began from a subfamily of Drake Stapleton’s 630-word construction. William Echols described a 633-word improvement found by his dot. On December 5, 2026, Andries Brouwer’s table listed a lower bound of 640, credited to Aleksander Allen, and an upper bound of 2,511 for these parameters. The certificates above establish 643 and 2,499. [Stapleton’s seed](https://aeb.win.tue.nl/codes/cwc/d12/a32.12.15.630H) · [Echols’s account](https://echo.ls/dots-cwc/) · [Brouwer’s table](https://aeb.win.tue.nl/codes/Andw.html)
