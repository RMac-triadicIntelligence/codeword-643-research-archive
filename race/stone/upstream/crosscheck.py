"""Check the generator and recompute the 50 rational overlap entries in a second basis."""
from pathlib import Path

import generate_643 as johnson
import verify as direct


def expected_for_each_overlap(mark):
    a, b, blocks, alpha, beta, coefficients, weight = mark
    A, B, C, D, E, F, G = coefficients
    n, mean_h, mean_u, channels = johnson.joint_moments(a, b, blocks)
    z = direct.M * mean_h - alpha
    t = direct.M * mean_u - beta
    constant = A + B*z + C*t + D*z*z + E*z*t + F*t*t
    row = []
    for order in range(1, 6):
        zz, zu, same, distinct = (channel[order] for channel in channels)
        average_product = (same + (n - 1) * distinct) / n
        variance = (n - 1) * (same - distinct) / n
        row.append(D*zz + E*zu + F*average_product + G*variance)

    def kernel(overlap):
        return sum(value * johnson.kernel(order, overlap)
                   for order, value in enumerate(row, 1))

    diagonal = direct.M * kernel(15)
    ordered_distinct = direct.M * (direct.M - 1)
    return [weight * (constant + diagonal + ordered_distinct * kernel(s)) for s in range(10)]


def main():
    raw = Path(__file__).with_name("code643.txt").read_bytes()
    if johnson.verify_words(johnson.generate()) != raw:
        raise ValueError("The reconstruction differs from the published word list")
    for number, mark in enumerate(direct.MARKS, 1):
        for overlap, expected in enumerate(expected_for_each_overlap(mark)):
            if expected != direct.pair_bound(mark, overlap):
                raise ValueError(f"Calculations disagree for row {number}, overlap {overlap}")
    print("The reconstructed 643-word list is byte-identical.")
    print("Both calculations agree exactly on all 50 row-by-overlap values.")


if __name__ == "__main__":
    main()
