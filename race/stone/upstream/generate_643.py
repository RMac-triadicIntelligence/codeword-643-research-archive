"""Reconstruct and verify a binary constant-weight code with Python 3.10+.

Run without arguments to check the code and upper-bound identities.
Run with --words to print the sorted hexadecimal certificate, one word per line.
"""
import argparse
from collections import Counter
from fractions import Fraction
from hashlib import sha256
from itertools import combinations, product
from math import comb, factorial, gcd, prod

TRANSLATE = int("001714F8", 16)
GENERATORS = tuple(int(x, 16) for x in """
401ABC94 0819EB06 801328E7 200D5E4A 101587C3 0114DFBE 041FDD65 00994739
004CA39D 002651CF
""".split())
REMOVALS = frozenset(int(x, 16) for x in """
11A95A73 402BF9A3 60BFE0D0 64866C7A A1511E76 A8E33C38 B085A2AF B5C203E9
C12C0EFA E846965A
""".split())
ADDITIONS = frozenset(int(x, 16) for x in """
0355BE91 065E3876 06B0A6E7 072C9D4E 078D5B51 0A8F52AB 0F3A5C23 133764C6
1B82AED4 1BEEB006 1E0C45E7 1F09919D 22ABD447 26964E69 278A0F87 2AA93E19
2ADDC132 2B526593 2EA3C958 32A831EB 3671247A 3783A2A9 3AF72A40 42A6F0F4
42E0DDC9 439EA989 43E338A3 474BC58A 4A049FBC 4E74D262 52F92398 563148B7
5A57861A 5A9E4853 5E8B3740 6381726E 66BD8254 67270CD1 6A0BA47C 6E84255B
7316DD04 7B02172B 7BC191E0 7BD4089C 7E6DE008 82699B17 8671C52D 8AF03D32
8E51738A 9309547B 9342C7E1 96C5A827 9E825275 A230E9F1 A24D6369 AA43F0A5
ABC60734 AE110B76 AFF808C1 B2A48AEC BA435D42 BB30CE09 BED8440E BF243431
C27A6554 C3AC649A C3D11F44 C73C0327 C7C9B038 D29CD3C0 D30438CF D7080FD8
DF523484 E2D72186 E642CE26 EA6E0D88 EB21A18B EFA2428C F22AF882 F2EB0071
F7055192
""".split())
SIZE = 643
UPPER_BOUND = 2499
UPPER_TESTS = (
    ((4, 0, ()), '-65/98 -275/147 695/1176 10', 30106),
    ((1, 1, (2, 2)), '30000221/221000000 270/221 -45/17 250221/221000 -80/17 5001/1000 20/17', 1274080),
    ((0, 1, (2, 2, 2)), '4800031/31000000 192/155 -80/31 36631/31000 -150/31 5001/1000 30/31', 329084),
    ((0, 0, (2, 2, 2, 2)), '18750011/11000000 5/2 -5 38169/44000 -75/22 37511/11000 15/22', 1251697),
    ((1, 0, (2, 3)), '25000221/221000000 -5/4 5/2 1251/1000 -5 5001/1000 20/17', 532490),
)
EXPECTED_MARGIN = Fraction(4342663650247470940859,3410782791416000000)
EXPECTED_DISTANCES = {12: 57364, 14: 710, 16: 105668, 18: 558, 20: 41333, 22: 79, 24: 691}
EXPECTED_DIGEST = "2965e01080a94d7f5cb8ff6e8409d2397231bc6e6e2a034eb0ba020bb4239522"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def generate():
    coset = [TRANSLATE]
    for generator in GENERATORS:
        coset += [x ^ generator for x in coset]
    require(len(coset) == len(set(coset)) == 1024, "Dependent or missing generators")
    layer = {x for x in coset if x.bit_count() == 15}
    require(len(layer) == 572, "Incorrect coset layer size")
    require(REMOVALS <= layer and ADDITIONS.isdisjoint(layer), "Invalid patch")
    return sorted((layer - REMOVALS) | ADDITIONS)


def verify_words(words):
    require(len(words) == len(set(words)) == SIZE, "Size or uniqueness failure")
    require(all(0 <= x < 2**32 and x.bit_count() == 15 for x in words),
            "Length or weight failure")
    distances = Counter((x ^ y).bit_count() for x, y in combinations(words, 2))
    require(min(distances) == 12 and distances == EXPECTED_DISTANCES, "Distance failure")
    require(sum(distances.values()) == comb(SIZE, 2), "Pair count failure")
    data = "".join(f"{x:08X}\n" for x in words).encode("ascii")
    require(sha256(data).hexdigest() == EXPECTED_DIGEST, "Certificate checksum failure")
    return data


def falling(a, j):
    return comb(a, j) * factorial(j)


def kernel(k, s):
    numerator = sum(
        (-1)**j * comb(k, j) * falling(s, k-j) * falling(s+2, k-j)
        * falling(15-s, j)**2 for j in range(k+1)
    )
    return Fraction(numerator, falling(15, k) * falling(17, k))


def expand_kernel(values):
    """Solve six equations over the rationals, then check all sixteen."""
    rows = [[kernel(k,s) for k in range(6)] + [Fraction(values[s])] for s in range(6)]
    for k in range(6):
        pivot = next(i for i in range(k,6) if rows[i][k])
        rows[k], rows[pivot] = rows[pivot], rows[k]
        divisor = rows[k][k]
        rows[k] = [x/divisor for x in rows[k]]
        for i in range(6):
            if i != k:
                multiplier = rows[i][k]
                rows[i] = [x-multiplier*y for x,y in zip(rows[i],rows[k])]
    coeffs = [row[-1] for row in rows]
    for s in range(16):
        require(sum(coeffs[k]*kernel(k,s) for k in range(6)) == values[s],
                f"Kernel identity failed at intersection {s}")
    return coeffs


def joint_moments(a, b, blocks):
    """Compute four pair kernels after revealing one or two unused coordinates."""
    n = 32-a-b-sum(blocks)
    denominator = falling(32,32-n)
    single_word = []
    for assignment in product(range(2), repeat=len(blocks)):
        inside = sum(d for d,side in zip(blocks,assignment) if side)
        outside = sum(blocks)-inside
        sign = (-1)**sum(d-1 for d,side in zip(blocks,assignment) if not side)
        term = sign * falling(15,a+inside) * falling(17,b+outside)
        single_word.append((term,15-a-inside))
    mean_z = Fraction(sum(w for w,_ in single_word), denominator)
    mean_u = Fraction(sum(w*ones for w,ones in single_word), denominator*n)
    kernels = [[],[],[],[]]
    for s in range(16):
        sums = [Fraction(0)]*4
        for assignment in product(range(4), repeat=len(blocks)):
            # Class 0 is common ones, 1 is X-only, 2 is Y-only, 3 is common zeros.
            i,j,k,ell = [sum(d for d,side in zip(blocks,assignment) if side == part)
                         for part in range(4)]
            sign = (-1)**sum(d-1 for d,side in zip(blocks,assignment) if side in (1,2))
            coefficient = Fraction(sign*falling(s,a+i)*falling(15-s,j)*falling(15-s,k)
                                   *falling(s+2,b+ell),denominator)
            if not coefficient:
                continue
            both = s-a-i
            x = both+15-s-j
            y = both+15-s-k
            factors = (1,Fraction(y,n),Fraction(both,n),Fraction(x*y-both,n*(n-1)))
            for channel, factor in enumerate(factors):
                sums[channel] += coefficient*factor
        for row,value in zip(kernels,sums):
            row.append(value)
    expanded = [expand_kernel(row) for row in kernels]
    require([row[0] for row in expanded] ==
            [mean_z**2, mean_z*mean_u, mean_u**2, mean_u**2],
            "Invalid constant component of a joint test")
    return n, mean_z, mean_u, expanded


def literal_bound(key, q, size):
    """Without blocks, Z counts words and the sum of all U_i equals (15-a)Z."""
    a,b,blocks = key
    n, mean_z, _, coeff = joint_moments(a,b,blocks)
    c,l,d,g = q
    shift = (size*mean_z)//1
    require(g >= 0,"Invalid literal test")
    for count in range(size+1):
        r = ((15-a)*count)%n
        z = count-shift
        require(c+l*z+d*z*z+g*Fraction(r*(n-r),n*n) >= 0, "Literal test failed")
    fraction = (size*mean_z)%1
    row = [d*coeff[0][k] + g*(n-1)*(coeff[2][k]-coeff[3][k])/n for k in range(1,6)]
    return row, -(c+l*fraction+d*fraction*fraction)


def verify_lattice(q, a, n, shift_z, shift_u, modulus):
    """Certify the test for all integer z and every allowed residue of n*t."""
    c, l, m, d, e, f, g = q
    A, B, C = 4*d*f-e*e, 4*f*l-2*m*e, 4*f*c-m*m
    require(d > 0 and f > 0 and g >= 0 and A > 0, "Invalid quadratic")
    limit = 1
    while A*limit**2 - abs(B)*limit - abs(C) < 0:
        limit *= 2
    for z in range(-limit,limit+1):
        if A*z*z+B*z+C >= 0:
            continue
        for residue in range(modulus*n):
            if (residue+n*shift_u-(15-a)*(z+shift_z)) % modulus:
                continue
            center = -(m+e*z)/(2*f)
            t = modulus*round((center-Fraction(residue,n))/modulus) + Fraction(residue,n)
            r = residue % n
            value = c+l*z+m*t+d*z*z+e*z*t+f*t*t+g*Fraction(r*(n-r),n*n)
            require(value >= 0, f"Lattice test failed at {(z,t)}")


def joint_bound(key, q, size):
    a,b,p = key
    n, mean_z, mean_u, coeff = joint_moments(a,b,p)
    shift_z, shift_u = int((size*mean_z)//1), int((size*mean_u)//1)
    verify_lattice(q,a,n,shift_z,shift_u,gcd(*p))
    z, t = (size*mean_z)%1, (size*mean_u)%1
    terms = (1,z,t,z*z,z*t,t*t,0)
    lower = -sum(x*y for x,y in zip(q,terms))
    row = []
    for k in range(1,6):
        G00,G01,G11,G12 = [channel[k] for channel in coeff]
        row.append(q[3]*G00 + q[4]*G01
                   + q[5]*(G11+(n-1)*G12)/n + q[6]*(n-1)*(G11-G12)/n)
    return row, lower


def verify_upper_bound():
    size = UPPER_BOUND + 1
    f = [prod(s-i for i in (3,4,6,7,9)) for s in range(16)]
    require(f[15] == 57024 and max(f[:10]) <= 0, "Invalid polynomial sign")
    coefficients = expand_kernel(f)
    require(coefficients[0] == Fraction(1317,58), "Invalid constant coefficient")
    residual = coefficients[1:].copy()
    total = Fraction(0)
    for key, q, weight in UPPER_TESTS:
        require(weight > 0, "Test needs a positive weight")
        coeffs = tuple(Fraction(x) for x in q.split())
        if key[2]:
            row, lower = joint_bound(key,coeffs,size)
        else:
            row, lower = literal_bound(key,coeffs,size)
        total += weight*lower
        residual = [u-weight*v for u,v in zip(residual,row)]
    require(min(residual) >= 0, "Negative residual coefficient")
    margin = total + coefficients[0]*size*size - size*f[15]
    require(margin == EXPECTED_MARGIN and margin > 0, "Upper bound failed")
    return margin

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--words", action="store_true", help="emit the verified hexadecimal list")
    args = parser.parse_args()
    data = verify_words(generate())
    margin = verify_upper_bound()
    if args.words:
        import sys
        sys.stdout.buffer.write(data)
    else:
        print(f"{SIZE} distinct 32-bit words of weight 15.")
        print(f"All {comb(SIZE, 2):,} unordered pairs checked. Minimum distance 12.")
        print(f"SHA-256 {EXPECTED_DIGEST}")
        print(f"Exact upper-bound contradiction margin for {UPPER_BOUND+1} words: {margin}.")
        print(f"{SIZE} <= A(32,12,15) <= {UPPER_BOUND}.")


if __name__ == "__main__":
    main()
