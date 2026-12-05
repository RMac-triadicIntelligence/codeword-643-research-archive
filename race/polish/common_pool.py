"""Collect words in the union of orientations and define a stable common set."""
from pathlib import Path
from align import BASE,ROOT,read
def write(name,book):
    (BASE/name).write_text(''.join(f'{w:08X}\n' for w in sorted(book)))
a=read(ROOT/'structure/alternate_642.hex');b=read(ROOT/'structure/wide_642.hex');c=read(BASE/'aligned_dot_0.hex')
fixed=a&b&c
write('common584.hex',fixed)
write('partial_a.hex',a-fixed);write('partial_dot.hex',c-fixed)
print('fixed',len(fixed),'exterior',len(a-fixed))
