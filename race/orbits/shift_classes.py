"""Enumerate distinct cosets admitting a rotation-fixed representative, and produce alternate starter inputs."""
from pathlib import Path
from collections import defaultdict
import argparse
from screenshot import D, orbit
def hexf(path,values):
    path.write_text(''.join(f'{w:08X}\n' for w in sorted(values)))
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path);args=p.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    buckets=defaultdict(list)
    for high in range(4):
        for block in range(64):
            shift=(high<<30)|block*0x01041041
            buckets[min(shift^x for x in D)].append(shift)
    sizes=defaultdict(list)
    for key,shifts in buckets.items():
        c={x^shifts[0] for x in D if (x^shifts[0]).bit_count()==15}
        sizes[len(c)].append((key,shifts,c))
    with (args.output/'classes.tsv').open('w') as f:
        f.write('size\tcoset_key\tfixed_shifts\n')
        for k in sorted(sizes,reverse=True):
            for key,shifts,c in sorted(sizes[k]):
                f.write(f'{k}\t{key:08X}\t'+','.join(f'{s:08X}' for s in shifts)+'\n')
                if k in (527,500):
                    hexf(args.output/f'core_{k}.hex',c)
    cov=set()
    for k in sizes:
        for key,shifts,c in sizes[k]:cov.update(min(orbit(x)) for x in c if len(set(orbit(x)))==5)
    hexf(args.output/'all_fixed_reps.hex',cov)
    print('one row per physical coset',[(k,len(sizes[k])) for k in sorted(sizes,reverse=True)],'total eligible regular orbit reps',len(cov))
if __name__=='__main__':main()
