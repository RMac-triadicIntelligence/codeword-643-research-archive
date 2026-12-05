"""Locate (or reproduce) the archived intermediate incumbent of the deterministic search."""
from pathlib import Path
import sys,subprocess,tempfile
root=Path(__file__).resolve().parents[2]
source=(root/'structure/dual_search.cpp').read_text()
old='best=fixed;save(best,argv[2]);'
replacement=old+'''
            if (best.size() == 642) {
                auto comparison=best; std::sort(comparison.begin(),comparison.end());
                const auto reference=read_words("race/records/gold_d3_642.hex");
                if (comparison==reference) {std::cout<<"archived intermediate epoch "<<epoch<<std::endl;return 0;}
            }'''
assert source.count(old)==1
with tempfile.TemporaryDirectory() as tmp:
    tmp=Path(tmp);(tmp/'checkpoint.cpp').write_text(source.replace(old,replacement))
    subprocess.run(['g++','-std=c++17','-O3','-march=native',str(tmp/'checkpoint.cpp'),'-o',str(tmp/'checkpoint')],check=True)
    subprocess.run([str(tmp/'checkpoint'),'race/geometry/probes/d3_00.hex',sys.argv[1],'210','740','66873','wide'],cwd=root,check=True)
