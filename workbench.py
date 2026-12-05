#!/usr/bin/env python3
"""Verify the release, replay the smaller experiments, or reproduce the exhaustive Allen scan."""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parent
PYTHON = sys.executable


def run(args, **kwargs):
    return subprocess.run([str(x) for x in args], cwd=ROOT, check=True, **kwargs)


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as file:
        for block in iter(lambda: file.read(2**20), b""):
            h.update(block)
    return h.hexdigest()


def integrity():
    file_count = 0
    for line in (ROOT / "SHA256SUMS").read_text().splitlines():
        checksum, name = line.split("  ", 1)
        path = ROOT / name
        if not path.resolve().is_relative_to(ROOT) or digest(path) != checksum:
            raise ValueError(f"file integrity mismatch: {name}")
        file_count += 1
    print(f"All {file_count} manifest entries matched.", flush=True)


def compare(left, right):
    if digest(left) != digest(right):
        raise ValueError(f"replay differs for {right.relative_to(ROOT)}")


def small(tmp, generate):
    for script, result in [("run", ROOT/"experiment/results"),
                           ("calibrate", ROOT/"experiment/calibration/results")]:
        output = tmp/script
        if generate:
            run([PYTHON, f"experiment/{script}.py", "--out", output], stdout=subprocess.DEVNULL)
        else:
            shutil.copytree(result, output)
        run([PYTHON, "experiment/verify.py", "--out", output], stdout=subprocess.DEVNULL)
        for expected in result.iterdir():
            if expected.name != "timing.json":
                compare(output/expected.name, expected)
        print(f"Verified {script} and its complete attempts and patches.", flush=True)


def verify(tmp):
    integrity()
    receipt = run([PYTHON, "verify/seeds.py"], capture_output=True).stdout
    if json.loads(receipt) != json.loads((ROOT / "verify/seed_certificates.json").read_text()):
        raise ValueError("seed certificate differs")
    run([PYTHON, "lineage/check_controller.py"])
    small(tmp, False)
    sys.path.insert(0, str(ROOT / "verify"))
    from codebook import check, read_words
    for case in json.loads((ROOT / "verify/constructions.json").read_text()):
        words = read_words(ROOT / case["path"], 32)
        report = check(words, 32, 12, 15, case["size"])
        if report["canonical_sorted_hex_sha256"] != case["canonical_sorted_hex_sha256"]:
            raise ValueError(f"construction mismatch: {case['path']}")
    print("Verified complete released 32-bit constructions, including exploratory results.", flush=True)


def landscape(tmp, workers):
    compiler = os.environ.get("CXX", "c++")
    options = ["-O3", "-std=c++17", "-march=native"]
    if workers > 1:
        options.append("-fopenmp")
    env = dict(os.environ, OMP_NUM_THREADS=str(workers))
    first, second = tmp/"near640.tsv", tmp/"independent.tsv"
    for source, program in [("exhaustive/scan.cpp","scan"),("audit/independent_scan.cpp","counter")]:
        run([compiler, *options, source, "-o", tmp/program])
    with (tmp/"scan_summary").open("wb") as out:
        run([tmp/"scan", "data/seed640.hex", first], env=env, stdout=out)
    compare(tmp/"scan_summary", ROOT/"exhaustive/scan640_summary.txt")
    with gzip.open(ROOT/"exhaustive/near640.tsv.gz", "rb") as g, first.open("rb") as f:
        for original in iter(lambda:g.read(2**20), b""):
            if original != f.read(len(original)):
                raise ValueError("exhaustive blocker lists differ")
        if f.read(1):
            raise ValueError("unexpected additional near misses")
    run([tmp/"counter", "data/seed640.hex", 7, second], env=env)
    with (tmp/"trades.json").open("wb") as out:
        run([PYTHON, "audit/check_trades.py", "data/seed640.hex", second, "--other-near", first], stdout=out)
    compare(tmp/"trades.json", ROOT/"audit/trades.json")
    run([PYTHON, "exhaustive/connected_trades.py", "data/seed640.hex", first, 7, tmp/"seven_removals.json"])
    compare(tmp/"seven_removals.json", ROOT/"exhaustive/seven_removals.json")
    print("Both full-space scans and the seven-removal trade certificate matched.", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", nargs="?", default="verify", choices=["verify","small","target","landscape"])
    parser.add_argument("--workers", type=int, default=1, help="landscape only; >1 requires OpenMP")
    a = parser.parse_args()
    if a.workers < 1:
        parser.error("workers must be positive")
    with TemporaryDirectory(prefix="codeword_workbench_") as tmp:
        path = Path(tmp)
        if a.mode == "verify":
            verify(path)
        elif a.mode == "small":
            small(path, True)
        elif a.mode == "target":
            run(["bash", "target/replay.sh"])
        else:
            landscape(path, a.workers)

if __name__ == "__main__":
    main()
