from common import *
# how many pointers in .rdata/.data point into code (aligned dwords), function starts vs not
import collections
for name in ('.rdata', '.data'):
    s = X.section(name) if hasattr(X,'section') else None
for sec in SECS:
    if sec['name'] not in ('.rdata', '.data'): continue
    c = collections.Counter()
    for va in range(sec['va'], sec['va'] + sec['rsize'] - 3, 4):
        v = u32(va)
        if 0x11000 <= v < 0x2CC200:
            c['start' if v in FUNCS else 'mid'] += 1
            c[region(v) + ('S' if v in FUNCS else 'M')] += 1
    print(sec['name'], dict(c))
