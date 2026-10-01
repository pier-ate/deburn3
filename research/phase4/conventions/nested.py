"""For each call site of a game function: walk back from the call collecting the callee's stack-argument
pushes; report sites where another call happens in between (an argument was pushed before a nested call)."""
import bisect, os, re, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import convprobe as cp
from xbe import Xbe
img = cp.xbe_image()
xb = Xbe(os.path.join(cp.ROOT, "orig", "default.xbe"))
s = xb.section(".text"); text = xb.d[s["raw"]:s["raw"] + s["rsize"]]


def sites(target):
    for m in re.finditer(b"\xE8", text):
        i = m.start()
        if i + 5 <= len(text) and s["va"] + i + 5 + struct.unpack_from("<i", text, i + 1)[0] == target:
            site = s["va"] + i
            f = img.starts[bisect.bisect_right(img.starts, site) - 1]
            ins = img.func(f)
            k = next((n for n, x in enumerate(ins) if x.address == site), None)
            if k is not None:
                yield f, ins, k


def nested(target, nbytes):
    out = []
    for f, ins, k in sites(target):
        need, inner, seen_call = nbytes, 0, None
        j = k - 1
        while j >= 0 and need > 0:
            x = ins[j]
            if x.mnemonic == "push":
                if inner > 0:
                    inner -= 4
                else:
                    need -= 4
            elif x.mnemonic == "add" and x.op_str.startswith("esp,") and x.operands[1].type == 2:
                inner += x.operands[1].imm
            elif x.mnemonic == "sub" and x.op_str.startswith("esp,"):
                break
            elif x.mnemonic == "call":
                t = x.operands[0].imm if x.operands[0].type == 2 else None
                rb = img.ret_bytes(t) if t else 0
                inner += rb or 0
                seen_call = seen_call or x.address
            elif x.mnemonic.startswith("j") or x.mnemonic == "ret":
                break
            j -= 1
        out.append((ins[k].address, f, seen_call if need <= 0 else None, need))
    return out


if __name__ == "__main__":
    for v in sys.argv[1:]:
        va = int(v, 16)
        c = cp.analyse(img, va)
        nb = (max([o for o in c["stack"] if o < 0x40] + [4]) // 4) * 4 if c["stack"] else 0
        nb = (c["ret"] or nb) if c["ret"] else nb
        r = nested(va, nb)
        print(f"{va:#x} {cp.fmt_conv(c)}: {len(r)} sites, stack bytes {nb}")
        for site, f, nc, need in r:
            if nc:
                print(f"   site {site:#x} in {f:#x}: arg pushed before nested call at {nc:#x}")
