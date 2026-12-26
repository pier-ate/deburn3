"""(q21x) The compiler's own numbers of a file's start-up functions, read instead of guessed (header-constants.md "q8x" rule 5): the file compiled
without /GL gives every start-up function the symbol `_$E<n>`, and `$S<n>` is the name that takes part in the .bss order (docs/research/bss-order.md).

usage: python tools/initnums.py ROW                 per own start-up function: number in ours, number tools/ownconsts.py expects, the bucket of $S<n>, the least
                                                    bucket the game's order asks for (!! = too low: this number cannot be the game's)
       python tools/initnums.py ROW --hidden        the same as `hidden iN <count>` lines for tools/ownwrite.py's spec
"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import ownconsts as O  # noqa: E402
import xdk  # noqa: E402

ROOT = repo_paths.ROOT


def numbers(src):
    """numbers of the start-up functions of a source file, in the order of .CRT$XCU"""
    d = os.path.join(ROOT, "build", "initnums")
    os.makedirs(d, exist_ok=True)
    obj = os.path.join(d, os.path.basename(src)[:-4] + ".obj")
    r = xdk.run("cl", ["/nologo", "/c", "/Od", "/Ob1", "/G6", "/GF", "/Gy", "/arch:SSE", "/D_XBOX", "/DNDEBUG", "/DB3_HEADER_CONSTS", "/DB3_WHOLE_PROGRAM",
                       "/I" + os.path.join(ROOT, "include"), "/I" + os.path.join(ROOT, "src"), "/Fo" + obj, os.path.join(ROOT, src)], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit((r.stdout or "") + (r.stderr or ""))
    b = open(obj, "rb").read()
    ns, _t, sp, n = struct.unpack_from("<HIII", b, 2)
    st = sp + 18 * n
    name = lambda q: (b[st + struct.unpack_from("<I", q, 4)[0]:][:300].split(b"\0", 1)[0] if q[:4] == b"\0\0\0\0" else q[:8].rstrip(b"\0")).decode("latin-1")
    syms = [name(b[sp + 18 * i:sp + 18 * i + 8]) for i in range(n)]
    secs = []
    for i in range(ns):
        q = b[20 + 40 * i:60 + 40 * i]
        if q[:8] == b".CRT$XCU":
            _rs, _ro, rel, _l, nr = struct.unpack_from("<IIIIH", q, 16)
            for k in range(nr):
                a, s, _ty = struct.unpack_from("<IIH", b, rel + 10 * k)
                secs.append((i, a, syms[s], struct.unpack_from("<h", b, sp + 18 * s + 12)[0]))
    out = []
    for _i, _a, s, sec in sorted(secs):
        q = b[20 + 40 * (sec - 1):60 + 40 * (sec - 1)]
        rel, nr = struct.unpack_from("<I", q, 24)[0], struct.unpack_from("<H", q, 32)[0]
        refs = [syms[struct.unpack_from("<I", b, rel + 10 * k + 4)[0]] for k in range(nr)]
        data = [r for r in refs if not r.startswith(("__real", "__xmm", "??", "$", ".")) and not re.search(r"@@[QYISA]", r)]
        m = re.search(r"\$E(\d+)", s)
        # a CVec4F made from numbers has a start-up function here, but LTCG runs it itself (core/vec4init.h)
        if m and not any("UCVec4F@@" in r for r in data[-1:]):
            out.append((int(m.group(1)), (data[-1:] or refs[-1:] or [""])[0]))
    return out


def main():
    row = [a for a in sys.argv[1:] if not a.startswith("-")][0]
    import hdrlink
    src = next("src/" + tu + ".cpp" for tu, r in hdrlink.rows().items() if r["row"] == row)
    F = O.File(row)
    order, _S, lo, _hi, num, ef = F.intervals()
    low, last = 0, 0
    for k in reversed(order):           # the least bucket: equal ones stand in the order of their numbers
        if k in ef:
            if ef[k] >= low:
                low, last = ef[k], k
            continue
        low += k > last
        last = k
        lo[k] = low
    text = open(os.path.join(ROOT, src), encoding="utf-8").read()
    lit = set(re.findall(r"^(?:extern )?const float (\w+)\s*= -?[\d.]+(?:e[-+]?\d+)?f;", text, re.M))
    folded = {n for n, a in re.findall(r"const CVec[24]F? +(\w+)\(([^()]*)\);", text)      # vectors of plain numbers: no start-up function in the link
              if all(re.fullmatch(r"-?[\d.]+(e[-+]?\d+)?f?", x.strip()) or x.strip() in lit for x in a.split(","))}
    names = {q[3] for q in F.inits if q[3]}
    all_, got = [(n, re.sub(r"^[_?](\w+?)(@@.*)?$", r"\1", o)) for n, o in numbers(src)], []
    for q in F.inits:                   # the header constants by name, the own ones in order
        while all_ and (all_[0][1] != q[3] if q[3] else all_[0][1] in folded or all_[0][1] in names or not re.search(r"\b%s\b" % all_[0][1], text)):
            all_.pop(0)
        if all_:
            got.append(all_.pop(0))
    if len(got) != len(F.inits):
        print("%d start-up functions in ours, %d in the game's file: paired from the front" % (len(got), len(F.inits)))
    base, at = got[0][0] - num[0], 0
    for k, (n, obj) in zip(range(len(F.inits)), got):
        if "--names" in sys.argv:
            print("  i%-4d $S%-4d %-24s %s" % (k, n, F.inits[k][3], obj))
        n -= base
        more = n - num[k]
        if F.inits[k][3] is None or more != at:
            if "--hidden" in sys.argv:
                if more != at:
                    print("hidden i%d %d" % (k, more - at))
            else:
                b = O.bucket("$S%d" % n)
                print("  i%-4d $S%-4d expected $S%-4d (%+d)  bucket %4d  needs %s%s" % (k, n, num[k], more, b, lo.get(k, "-"), "  !!" if k in lo and F.inits[k][3] is None and b < lo[k] else ""))
        at = more


if __name__ == "__main__":
    main()
