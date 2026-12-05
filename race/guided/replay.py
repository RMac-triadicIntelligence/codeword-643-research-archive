#!/usr/bin/env python3
"""Replay the declared guided/graph searches to a fresh directory. Run under Linux with GCC."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile
from hashlib import sha256

HERE=Path(__file__).resolve().parent
PROGRAMS={'base':'original.cpp','walk':'adaptive.cpp','guide':'relink.cpp','aug':'augment.cpp','elite':'elite.cpp'}
# name, program, input, numeric options and, when relevant, extra input files.
RUNS=[
 ('base1','base','inputs/first642.hex',[140,880,12103,'guided'],[]),
 ('base2','base','inputs/second642.hex',[145,750,12104,'wide'],[]),
 ('symmetric1','base','inputs/symmetric642.hex',[140,830,12105,'guided'],[]),
 ('otherorbit','base','inputs/orbit114.hex',[150,750,12106,'guided'],[]),
 ('walk1','walk','inputs/first642.hex',[110,16000,12301],[]),
 ('walk2','walk','inputs/second642.hex',[110,16000,12302],[]),
 ('symmetricwalk','walk','inputs/symmetric642.hex',[90,16000,12303],[]),
 ('otherwalk','walk','inputs/orbit114.hex',[150,24000,12304],[]),
 ('relink1','guide','inputs/first642.hex',[370,10500,12401],['inputs/symmetric642.hex','inputs/second642.hex']),
 ('relink2','guide','inputs/symmetric642.hex',[370,10500,12402],['inputs/first642.hex','inputs/second642.hex']),
 ('otherrelink','guide','inputs/orbit114.hex',[275,15000,12403],['inputs/orbit114.hex']),
 ('aug114','aug','inputs/orbit114.hex',[95,1800,12601],[]),
 ('aug102','aug','inputs/first642.hex',[95,1800,12602],[]),
 ('elite102','elite','inputs/first642.hex',[2000,12702],['../fringe/core_global_le3.hex','inputs/second642.hex','inputs/symmetric642.hex','runs/base1.hex','runs/base2.hex','runs/aug102.hex','runs/walk1.hex','runs/walk2.hex','runs/symmetric1.hex','runs/symmetricwalk.hex','runs/relink2.hex']),
 ('elite114','elite','inputs/orbit114.hex',[2000,12703],['-','runs/aug114.hex','runs/otherorbit.hex','runs/otherrelink.hex','runs/otherwalk.hex']),
]
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('out',type=Path,help='new or empty destination')
    p.add_argument('--run',choices=[r[0] for r in RUNS],help='replay only this run')
    a=p.parse_args();out=a.out.resolve();out.mkdir(parents=True,exist_ok=True)
    if any(out.iterdir()):p.error('destination should be empty')
    with tempfile.TemporaryDirectory() as d:
        compiled={}
        for name,prog,seed,opts,extra in RUNS:
            if a.run and a.run!=name:continue
            if prog not in compiled:
                exe=Path(d)/prog
                subprocess.run([os.environ.get('CXX','c++'),'-O3','-march=native','-std=c++17',str(HERE/PROGRAMS[prog]),'-o',str(exe)],check=True)
                compiled[prog]=exe
            target=out/(name+'.hex' if prog=='base' else name)
            files=[]
            for f in extra:
                cand=out/Path(f).name
                files.append(cand if f.startswith('runs/') and cand.exists() else f if f=='-' else HERE/f)
            with (out/(name+'.log')).open('w') as log:
                subprocess.run([str(y) for y in [compiled[prog],HERE/seed,target,*opts,*files]],stdout=log,check=True)
            result=out/(name+'.hex')
            if sha256(result.read_bytes()).digest()!=sha256((HERE/'runs'/result.name).read_bytes()).digest():raise RuntimeError(name+' differs from frozen result')
            print(name,'matched',flush=True)
if __name__=='__main__': main()
