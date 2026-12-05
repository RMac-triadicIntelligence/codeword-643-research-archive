"""Build the weight-13 counterpart using the same geometry code with 13 ones per word."""
import argparse,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('out_binary',type=Path)
a=p.parse_args()
root=Path(__file__).resolve().parents[2]; common=(root/'structure/dual_search.cpp').read_text()
assert common.count('!=15')==1 and common.count('==15')==3
common=common.replace('!=15','!=13').replace('==15','==13')
source=(root/'race/fringe/search.cpp').read_text().replace('"../../structure/dual_search.cpp"','"dual13.cpp"')
with tempfile.TemporaryDirectory() as tmp:
 d=Path(tmp);(d/'dual13.cpp').write_text(common);(d/'search13.cpp').write_text(source)
 subprocess.run(['c++','-std=c++17','-march=native','-O3',str(d/'search13.cpp'),'-o',str(a.out_binary.resolve())],check=True)
