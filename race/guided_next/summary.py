"""Read the search logs and summarize every valid pivot and completed repair."""
from pathlib import Path
from collections import Counter
import json
import re

root = Path(__file__).resolve().parent
stats = {}
for log in sorted(root.glob('*.log')):
    if log.name == 'pilot.log':
        continue
    counts = [Counter(), Counter()]
    for line in log.read_text().splitlines():
        match = re.search(r' pivots(.*) fits(.*)$', line)
        if match:
            for cnt, part in zip(counts, match.groups()):
                cnt.update({int(k): int(v) for k, v in re.findall(r'(\d+)=(\d+)', part)})
    stats[log.stem] = dict(trials=sum(counts[0].values()), pivot_histogram=dict(sorted(counts[0].items())),
                           repair_histogram=dict(sorted(counts[1].items())))
print(json.dumps(stats, indent=2))
