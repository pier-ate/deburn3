"""Does the 1024-bucket rule survive a big TU (xtl.h + thousands of other declarations)?"""
import random
from objbss import bss_order as compiled
from predict import bss_order as predicted
from validate import rname, KW
rng = random.Random(7)
names = []
while len(names) < 600:
    s = rname(rng)
    if s not in names and s not in KW and not s.startswith("_") and len(s) > 2:
        names.append(s)
prelude = ["#include <xtl.h>"]
prelude += [f"extern int dummy_ext_{i}; void dummy_fn_{i}(int); struct dummy_st_{i} {{ int m{i}; }};" for i in range(20000)]
prelude += [f"int dzi_{i} = {i+1};" for i in range(3000)]           # .data, not .bss
decls = prelude + [f"int g_{n};" for n in names]
got = [g[1:].split("@")[0] for g in compiled(decls, flags=["/D_XBOX"])]
got = [g for g in got if g.startswith("g_")]
exp = predicted(["g_" + n for n in names])
print("big TU predicted exactly:", got == exp, len(got))
