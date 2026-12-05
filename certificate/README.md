# A(32,12,15) is at least 642

This explicit construction contains 642 distinct binary strings, each 32 bits long with exactly 15 ones. No two strings differ in fewer than 12 positions. Two explicitly different constructions are included. Their different distance histograms prove that no Hamming isometry can turn one into the other. Each list is written as eight hexadecimal digits per line, padded on the left with zeroes when necessary. Sorting and reformatting the same words does not change the code.

From inside this folder, run `python3 verify.py` with Python 3.10 or newer. The standalone checker reads both full lists, checks all 205,761 pairs per list by two methods, and verifies the fingerprints of both released constructions. Only the Python standard library is required. The JSON file contains the full pair-distance histogram.

Canonical SHA-256: `3a1bbb3c021acc9d922ee1edbf05006fec6dc074a0025284b89d48657266a576`

Research direction: Rusty Williams McMurray. Constructed in the December 5, 2026 six-member codeword workbench using a separate structure-guided search derived from Aleksander Allen’s published 640-word code. The full workbench contains the construction procedure, search controls, and offline replay. This certificate establishes a lower bound on the maximum. Priority and the exact maximum remain open.

[Andries E. Brouwer’s bounds table](https://aeb.win.tue.nl/codes/Andw.html#d12) · [Aleksander Allen’s 640-word starting construction](https://aeb.win.tue.nl/codes/cwc/d12/a32.12.15.640H)
