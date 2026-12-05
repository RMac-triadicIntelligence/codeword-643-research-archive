"""Extract the candidates enabled by releasing exactly one shared word."""
import json,sys
from pathlib import Path
base=Path(__file__).resolve().parent
old=set((base/'common584.hex').read_text().split())
shelves={s:[] for s in sorted(old)}
with open(sys.argv[1]) as src:
    next(src)
    for l in src:
        p=l.split()
        if len(p)==2 and p[0] not in old:shelves[p[1]].append(p[0])
(base/'single_release.json').write_text(json.dumps(shelves,separators=(',',':'))+'\n')
(base/'single_release.txt').write_text(''.join(' '.join([k,*v])+'\n' for k,v in sorted(shelves.items(),key=lambda it:-len(it[1]))))
