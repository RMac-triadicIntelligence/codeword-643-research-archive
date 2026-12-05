#!/usr/bin/env python3
"""Independent all-pairs audit and inequivalence census for this search branch."""
import json
import re
import itertools
from hashlib import sha256
from collections import Counter
from pathlib import Path
ROOT=Path(__file__).resolve().parent
def main():
    rows={}
    spectra={'inputs':set(),'runs':set()}
    for role in ('inputs','runs'):
        for p in sorted((ROOT/role).glob('*.hex')):
            tokens=p.read_text().split()
            if any(not re.fullmatch(r'[a-fA-F0-9]{8}',t) for t in tokens):raise ValueError(str(p))
            codes=[frozenset(j for j in range(32) if int(t,16)>>j&1) for t in tokens]
            if len(set(codes))!=len(codes) or any(len(c)!=15 for c in codes):raise ValueError(str(p))
            counts=Counter(30-2*len(a&b) for a,b in itertools.combinations(codes,2))
            if min(counts)<12:raise ValueError(str(p)+' bad distance')
            sig=tuple(sorted(counts.items()))
            spectra[role].add((len(codes),sig))
            rows[str(p.relative_to(ROOT))]=dict(size=len(codes),pairs=sum(counts.values()),min_distance=min(counts),distance_histogram=dict(sig),file_sha256=sha256(p.read_bytes()).hexdigest())
    result=dict(records=rows,distinct_input_spectra=len(spectra['inputs']),distinct_run_spectra=len(spectra['runs']),distinct_combined_spectra=len(spectra['runs']|spectra['inputs']),run_spectra_absent_from_inputs=len(spectra['runs']-spectra['inputs']))
    print(json.dumps(result,indent=2))
if __name__=='__main__':main()
