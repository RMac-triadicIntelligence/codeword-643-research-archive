"""Convert cyclic site labels to the field-coordinate labels of cyclic31.cpp."""
import sys
from pathlib import Path
p=Path(sys.argv[1]);out=Path(sys.argv[2])
perm=[1]
for _ in range(30):
    x=perm[-1]<<1;perm.append(x^37 if x>=32 else x)
perm.append(0)
words=[int(i,16) for i in p.read_text().split()]
v=[sum(1<<j for i,j in enumerate(perm) if (w>>i)&1) for w in words]
out.write_text(''.join(f'{w:08X}\n' for w in sorted(v)))
