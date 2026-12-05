"""Map each specified book under the five independently found core symmetries."""
from pathlib import Path
import json
import sys

maps = json.loads(Path(sys.argv[1]).read_text())
out = Path(sys.argv[2])
out.mkdir(exist_ok=True)
for name in sys.argv[3:]:
    source = Path(name)
    words = [int(line, 16) for line in source.read_text().splitlines()]
    for i, mapping in enumerate(maps):
        conv = sorted(sum(((w >> j) & 1) << k for j, k in enumerate(mapping)) for w in words)
        (out / f'{source.stem}_{i}.hex').write_text(''.join(f'{w:08X}\n' for w in conv))
