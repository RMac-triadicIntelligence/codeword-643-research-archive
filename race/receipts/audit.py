"""Inventory distinct top books saved in this checkout and independently verify each."""
import argparse
import hashlib
from itertools import combinations
import json
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"verify"))
from codebook import check,read_words
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    hashes={};distances={}
    paths=list((ROOT/"race").rglob("*.hex"))
    paths.extend(ROOT/"structure"/n for n in ("alternate_642.hex","wide_642.hex"))
    for path in sorted(paths):
        # Bounds avoid reading huge search catalogs. All top codebooks here have one word per line.
        if not 3600<=path.stat().st_size<=16000:continue
        try: words=sorted(read_words(path,32))
        except ValueError:continue
        if not words:continue
        w=words[0].bit_count()
        if not ((w==15 and len(words)>=642) or (w==13 and len(words)>=440)):continue
        if len(set(words))!=len(words) or any(x.bit_count()!=w for x in words):continue
        h=hashlib.sha256(''.join(f'{x:08X}\n' for x in words).encode()).hexdigest()
        if h not in hashes:
            try: report=check(words,32,12,w,len(words))
            except ValueError:continue
            assert report['canonical_sorted_hex_sha256']==h
            hashes[h]=dict(report,paths=[])
            signature=(w,len(words),tuple(sorted(report['distance_histogram'].items())))
            distances.setdefault(signature,[]).append(h)
        hashes[h]['paths'].append(path.relative_to(ROOT).as_posix())
    summary={}
    for weight in (13,15):
        relevant=[r for r in hashes.values() if r['weight']==weight]
        maximum=max(r['size'] for r in relevant)
        summary[str(weight)]=dict(best=maximum,distinct_sorted_lists=sum(r['size']==maximum for r in relevant),
            distinct_distance_spectra=sum((w,n)==(weight,maximum) for w,n,s in distances))
    result={'summary':summary,'books':list(hashes.values())}
    args.output.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
