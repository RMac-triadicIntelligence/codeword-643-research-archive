"""Verify 643 <= A(32,12,15) <= 2499. Requires only Python 3.10+."""
from collections import Counter
from fractions import Fraction
from hashlib import sha256
from itertools import combinations, product
from math import ceil, comb, gcd, prod
from pathlib import Path

M = 2500
# Required one bits, required zero bits, block sizes, centers, q coefficients, multiplier.
MARKS = (
    (4, 0, (),           94,  37, (-156, -440, 0, 139, 0, 0, 2352),       87),
    (1, 1, (2, 2),     -20,  -8, (6, 54, -117, 50, -208, 221, 52),   19417),
    (0, 1, (2, 2, 2),    4,   4, (24, 192, -400, 183, -750, 775, 150), 1429),
    (0, 0, (2, 2, 2, 2), 6,   1, (120, 176, -352, 61, -240, 240, 48),11813),
    (1, 0, (2, 3),     -21, -13, (20, -221, 442, 221, -884, 884, 208), 2049),
)
EXPECTED_HISTOGRAM = {12: 57364, 14: 710, 16: 105668, 18: 558,
                      20: 41333, 22: 79, 24: 691}
EXPECTED_SHA256 = "2965e01080a94d7f5cb8ff6e8409d2397231bc6e6e2a034eb0ba020bb4239522"


def require(truth, message):
    if not truth:
        raise ValueError(message)


def verify_construction():
    raw = Path(__file__).with_name("code643.txt").read_bytes()
    rows = raw.decode("ascii").splitlines()
    require(all(len(row) == 8 for row in rows), "Expected eight hexadecimal digits per word")
    words = [int(row, 16) for row in rows]
    require(len(words) == len(set(words)) == 643, "Incorrect cardinality or duplicate word")
    require(all(0 <= w < 2**32 and w.bit_count() == 15 for w in words), "Invalid word")
    histogram = Counter((x ^ y).bit_count() for x, y in combinations(words, 2))
    require(sum(histogram.values()) == comb(643, 2), "Incomplete pair enumeration")
    require(dict(histogram) == EXPECTED_HISTOGRAM, "Incorrect distance distribution")
    require(sha256(raw).hexdigest() == EXPECTED_SHA256, "Word file differs from certificate")
    print("643 distinct words of weight 15. All 206403 unordered pairs checked. Minimum distance 12.")


def falling(a, k):
    if a < k:
        return 0
    return prod(range(a - k + 1, a + 1))


def assignments(cells, a, b, blocks, signs):
    """Yield each signed assignment probability and the remaining cell sizes."""
    marked = a + b + sum(blocks)
    denominator = falling(sum(cells), marked)
    for choices in product(range(len(cells)), repeat=len(blocks)):
        taken = [0] * len(cells)
        taken[0], taken[-1] = a, b
        sign = 1
        for cell, width in zip(choices, blocks):
            taken[cell] += width
            sign *= signs[cell] ** (width - 1)
        numerator = sign * prod(falling(u, k) for u, k in zip(cells, taken))
        if numerator:
            yield Fraction(numerator, denominator), tuple(u-k for u, k in zip(cells, taken))


def prove_lattice_inequality(mark):
    a, b, blocks, alpha, beta, coeff, _ = mark
    n = 32-a-b-sum(blocks)
    A, B, C, D, E, F, G = coeff
    require(G >= 0, "Negative variance coefficient")
    if not blocks:
        # The exact number of fresh ones summed over matching words is (15-a)Z.
        for Z in range(M+1):
            z = Z-alpha
            r = ((15-a)*Z) % n
            value = (A+B*z+D*z*z)*n*n + G*r*(n-r)
            require(value >= 0, "Literal mark is negative")
        return
    require(F > 0, "Missing convexity in t")
    modulus = gcd(*blocks)
    period = n*modulus
    for z in range(-M-alpha, M-alpha+1):
        base = A+B*z+D*z*z
        slope = C+E*z
        if 4*F*base >= slope*slope:
            continue  # Already nonnegative at the real minimum in t.
        for j0 in range(period):
            if (j0+n*beta-(15-a)*(z+alpha)) % modulus:
                continue
            # j/n is closest to -slope/(2F) among j congruent to j0 modulo period.
            offset = Fraction(-slope*n-2*F*j0, 2*F*period)
            j = j0+period*round(offset)
            r = j % n
            value = base*n*n+slope*j*n+F*j*j+G*r*(n-r)
            require(value >= 0, "Block mark is negative on the integer lattice")


def pair_bound(mark, s):
    a, b, blocks, alpha, beta, coeff, weight = mark
    A, B, C, D, E, F, G = coeff
    n = 32-a-b-sum(blocks)
    mean_h = Fraction(0)
    mean_fresh = Fraction(0)
    for probability, remaining in assignments((15, 17), a, b, blocks, (1, -1)):
        mean_h += probability
        mean_fresh += probability*Fraction(remaining[0], n)
    m0, m1 = M*mean_h, M*mean_fresh
    require((m0//1, m1//1) == (alpha, beta), "Incorrect centers")
    constant = (A+B*(m0-alpha)+C*(m1-beta)+D*(alpha**2-2*alpha*m0)
                +E*(alpha*beta-alpha*m1-beta*m0)+F*(beta**2-2*beta*m1))

    def kernel(overlap):
        value = Fraction(0)
        cells = (overlap, 15-overlap, 15-overlap, overlap+2)
        for probability, left in assignments(cells, a, b, blocks, (1, -1, -1, 1)):
            both, x_only, y_only, _ = left
            x = Fraction(both+x_only, n)
            y = Fraction(both+y_only, n)
            value += probability*(D+E*y+F*x*y+G*(Fraction(both, n)-x*y))
        return value
    return weight*(constant+M*kernel(15)+M*(M-1)*kernel(s))


def verify_upper_bound():
    for mark in MARKS:
        prove_lattice_inequality(mark)
    conditional = [sum(pair_bound(mark, s) for mark in MARKS) for s in range(10)]
    worst = max(conditional)
    require(all(x < 0 for x in conditional), "Missing strict contradiction")
    require(worst == Fraction(-91770437, 105183), "Unexpected exact maximum")
    print("Ceilings of the ten conditional bounds:", list(map(ceil, conditional)))
    print("Largest exact value:", worst, "at intersection", conditional.index(worst))
    print("An assumed 2500-word code gives a negative expectation. Upper bound 2499.")


if __name__ == "__main__":
    verify_construction()
    verify_upper_bound()
