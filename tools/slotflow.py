"""(m15s) slotflow.py [TU-substr ..] [--all]: stack reads whose value comes from another store than in the game.

For every NONMATCHING function: each stack read (scalar) paired by the slot-masked diff; its source = the last store to that slot
in front of it, in address order. When game and ours each have a paired source store, and they are not each other's partner, the
function may read the wrong variable (0x146530: `mulss [esp+0x20]` in front of `add esp,0xc` = the volume by distance, ours t).
Reads the last harness builds, no compile. Address order is not control flow: check each row."""
import os, re, sys, glob
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import slots as S
from difflib import SequenceMatcher
sys.path.insert(0, os.path.join(S.ROOT, "tools"))
import harness

args = [a for a in sys.argv[1:] if not a.startswith("--")]
src = os.path.join(S.ROOT, "src")
nm = {}
for f in glob.glob(src + "/**/*.cpp", recursive=True):
    tu = os.path.relpath(f, src).replace("\\", "/")[:-4]
    if "_variant_" in tu or args and not any(a in tu for a in args):
        continue
    for l in open(f, encoding="utf-8", errors="replace"):
        m = re.match(r"// FUNCTION: (0x[0-9a-fA-F]+)(.*)", l)
        if m and "NONMATCHING" in m[2]:
            nm.setdefault(tu, []).append(int(m[1], 16))
rows = 0
for tu, vas in sorted(nm.items()):
    for va in vas:
        try:
            o, n, go, gn, img = S.load(tu, va)
            S.RET.clear(); so = S.slots(o, go); S.RET.clear(); sn = S.slots(n, gn)
        except Exception as e:
            if "--err" in sys.argv: print("ERR", tu, hex(va), repr(e)[:150])
            continue
        A, B = S.norm(o, (0x40000, 0x800000)), S.norm(n, img)
        if len(A) > 2500 or abs(len(A) - len(B)) > len(A) * 0.15:
            continue
        pair, back = [None] * len(o), [None] * len(n)
        for op, a0, a1, b0, b1 in SequenceMatcher(None, A, B, autojunk=False).get_opcodes():
            if op == "equal":
                for k in range(a1 - a0):
                    pair[a0 + k] = b0 + k; back[b0 + k] = a0 + k
        lg, ln = {}, {}
        src_n = {}
        for k, (s, kd) in enumerate(sn):
            if s is None: continue
            if kd == "R": src_n[k] = ln.get(s)
            if kd in ("W", "&"): ln[s] = (k, kd)
        out = []
        for k, (s, kd) in enumerate(so):
            if s is None: continue
            if kd == "R" and pair[k] is not None and pair[k] in src_n:
                g, w = lg.get(s), src_n[pair[k]]
                if g and w and g[1] == "W" and w[1] == "W" and pair[g[0]] is not None and back[w[0]] is not None and pair[g[0]] != w[0]:
                    out.append((k, g[0], back[w[0]]))
            if kd in ("W", "&"): lg[s] = (k, kd)
        if out:
            print("%-42s 0x%X  %d of %d insns" % (tu, va, len(out), len(o)))
            for k, g, w in out[:6]:
                rows += 1
                print("      %4d %x %-44s game's value: %x %s | ours: %x %s" % (k, o[k].address, (o[k].mnemonic + " " + o[k].op_str).replace("dword ptr ", ""), o[g].address, S.maker(o, g) or o[g].op_str, o[w].address, S.maker(o, w) or o[w].op_str))
print(rows, "rows")
