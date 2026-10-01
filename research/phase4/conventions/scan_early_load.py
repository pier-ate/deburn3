"""Game functions whose first instructions load a stack argument into a scratch register that isn't an
argument register ("could have been passed in a register"). Tallies by number of register args, call-site
count and address range."""
import collections, json, os, re, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import convprobe as cp
from xbe import Xbe
d = json.load(open("build/agent_conv/game_conv.json"))
img = cp.xbe_image()
xb = Xbe(os.path.join(cp.ROOT, "orig", "default.xbe"))
s = xb.section(".text"); text = xb.d[s["raw"]:s["raw"] + s["rsize"]]
calls = collections.Counter()
for m in re.finditer(b"\xE8", text):
    i = m.start()
    if i + 5 <= len(text):
        calls[s["va"] + i + 5 + struct.unpack_from("<i", text, i + 1)[0]] += 1
rows = []
for k, c in d.items():
    va = int(k, 16)
    if not c["stack"] or c["ret"] is None:
        continue
    gp = [r for r in c["reg_in"] if r != "ebp"]
    ins = img.func(va)[:3]
    early = None
    for n, i in enumerate(ins):
        mm = re.match(r"mov (e[acd]x), dword ptr \[esp \+ (0x[0-9a-f]+|\d+)\]", f"{i.mnemonic} {i.op_str}")
        if mm and mm.group(1) not in gp:
            early = (n, mm.group(1), int(mm.group(2), 0))
            break
    rows.append((va, gp, c["stack"], c["ret"], calls[va], early))
json.dump([(hex(r[0]), r[1], r[2], r[3], r[4], r[5]) for r in rows], open("build/agent_conv/early.json", "w"))
t = collections.Counter()
for va, gp, st, ret, nc, early in rows:
    t[(len([r for r in gp if r in ("eax", "ecx", "edx")]), bool(early), "pop" if ret else "cdecl")] += 1
for k in sorted(t):
    print(k, t[k])
