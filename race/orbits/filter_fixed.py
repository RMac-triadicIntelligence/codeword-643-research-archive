"""Retain representatives compatible with every prescribed singleton."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('folder',type=Path);d=p.parse_args().folder
fixed=[int(w,16) for w in (d/'fixed.hex').read_text().split()]
words=(d/'all_reps.hex').read_text().split()
(d/'allowed_reps.hex').write_text(''.join(w+'\n' for w in words if all((int(w,16)^s).bit_count()>=12 for s in fixed)))
