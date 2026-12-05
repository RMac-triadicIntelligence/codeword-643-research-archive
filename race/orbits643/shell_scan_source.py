"""Specialize the archived half-word scanner to find every outside word compatible with all fixed words."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[2]
s=(root/'exhaustive/scan.cpp').read_text()
s=s.replace('std::vector<Mask> one(chunks), two(chunks), four(chunks), overflow(chunks);','std::vector<Mask> overflow(chunks);')
i=s.index('                    Mask hit = row[b]');j=s.index('                }',i)
s=s[:i]+'                    overflow[b] |= row[b];\n'+s[j:]
Path(sys.argv[1]).write_text(s)
