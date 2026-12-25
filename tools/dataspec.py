"""Definitions tools/defdata.py cannot type by itself, written from a one-line description each (b7x).

usage: python tools/dataspec.py SPEC [--only NAME ..] [--apply] [--tus F]          dry run prints the definitions
SPEC: one object per line, `#` comments:
    0x0039F7E8 src/frontend/widgets/C_vt_003AB4D0.cpp | extern const int g_pickBgIcons[18] | 18i
       address, owner file, declaration as it stands in the definition, format of the bytes. The values come from the XBE.
Formats (a number in front repeats): i int  u hex dword  f float  F float set at start-up (StartValue)  h short  H unsigned short
    b signed char  B unsigned char  ? bool  q CgsID  d double  s text pointer or 0  x a zero byte (padding, checked)  { .. } a nested brace
    N"  N chars as text   *  pointer to an object src/ or symbols.csv names (`g_x`; an array or function by its name)
    0 N  the N bytes are zero (or .bss): no initialiser      v N  a class of N bytes, its vtable pointer and zeros: no initialiser
    @ in front of a format takes the bytes start-up code leaves there (F: a float, I: any dword, both as StartValue)
    = text   the initialiser as it stands (start-up values; the bytes are not checked: tools/initcheck.py does that after a link)
    ( text   constructor arguments as they stand
A line `0xADDR = text` says how a pointer to that address is written (`HudDrawFontText`, `(char *)&g_saveGame`).
The definition goes into the owner's data block (tools/defdata.py put_block), and the harness's own definition of the name in every
harness that contains the owner becomes `extern`. Shared harness files are named and left: by hand. --tus F writes the TUs to build again.
tools/tablesize.py's question (does the table go on behind its end?) is asked for every array.
"""
import argparse
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datadefs  # noqa: E402
import defdata  # noqa: E402
import tablesize  # noqa: E402
import undefdata  # noqa: E402

ROOT = undefdata.ROOT
SIZE = {"i": 4, "u": 4, "f": 4, "F": 4, "I": 4, "h": 2, "H": 2, "b": 1, "B": 1, "?": 1, "q": 8, "d": 8, "s": 4, "*": 4, "x": 1, '"': 1}
TYPE = {"i": "int", "u": "unsigned int", "f": "float", "h": "short", "H": "unsigned short", "b": "signed char", "B": "unsigned char",
        "?": "bool", "q": "CgsID", "d": "double"}


def parse(fmt):
    """`2{i 3f}` -> [(2, [(1, 'i'), (3, 'f')])]"""
    def items(i):
        out = []
        while i < len(fmt):
            if fmt[i].isspace():
                i += 1
                continue
            if fmt[i] == "}":
                return out, i + 1
            m = re.match(r"\d*", fmt[i:])
            n = int(m.group(0) or 1)
            i += len(m.group(0))
            if fmt[i] == "{":
                sub, i = items(i + 1)
                out.append((n, sub))
            elif fmt[i] in SIZE:
                out.append((n, fmt[i]))
                i += 1
            else:
                raise ValueError("format: %r" % fmt[i:])
        return out, i
    return items(0)[0]


def size(tree):
    return sum(n * (SIZE[k] if isinstance(k, str) else size(k)) for n, k in tree)


def render(tree, g, name=None, text=None, at=0):
    """([C values], next offset) of the bytes g. name(address) -> C text of a pointer; text(address) -> C string or None."""
    out = []
    for n, k in tree:
        if k == '"':
            b = g[at:at + n]
            s = b.rstrip(b"\0")
            if len(s) >= n or b"\0" in s:
                raise ValueError("no text at +%#x: %r" % (at, b))
            out.append(defdata.cstr(s))
            at += n
            continue
        for _ in range(n):
            if not isinstance(k, str):
                v, at = render(k, g, name, text, at)
                out.append("{ %s }" % ", ".join(v))
                continue
            b = g[at:at + SIZE[k]]
            if len(b) != SIZE[k]:
                raise ValueError("format is longer than the bytes")
            at += SIZE[k]
            if k == "x":
                if b != b"\0":
                    raise ValueError("padding at +%#x is %s" % (at - 1, b.hex()))
            elif k == "u":
                out.append("0x%08X" % struct.unpack("<I", b)[0])
            elif k == "I":
                out.append("StartValue((int)0x%08X)" % struct.unpack("<I", b)[0])
            elif k == "F":
                out.append("StartValue(%s)" % undefdata.literal(b, "float"))
            elif k in "s*":
                p = struct.unpack("<I", b)[0]
                v = "0" if not p else (text if k == "s" else name)(p)
                if v is None:
                    raise ValueError("pointer %#x at +%#x has no name / text" % (p, at - 4))
                out.append(v)
            else:
                out.append(undefdata.literal(b, TYPE[k]))
    return out, at


def layout(head, vals, scalar, width=120):
    """`head = { .. };` in lines of at most `width` characters."""
    if scalar:
        return "%s = %s;" % (head, vals[0])
    n = len(vals)
    while n > 1 and vals[n - 1][0] == "{" and not re.sub(r"0x0+(?:ui64)?|0\.0f|false|[0{}, ]", "", vals[n - 1]):
        n -= 1
    if len(vals) - n < 3:                                        # zero rows at the end of a table: the bound says how many
        n = len(vals)
    vals = vals[:n]
    one = "%s = { %s };" % (head, ", ".join(vals))
    if len(one) <= 110:
        return one
    lines, cur = ["%s = {" % head], "   "
    for v in vals:
        while len(v) > width - 4 and ", " in v[:width - 5]:      # a long row
            if cur.strip():
                lines.append(cur)
                cur = "   "
            at = v.rindex(", ", 0, width - 5) + 1
            lines.append("    " + v[:at])
            v = "  " + v[at + 1:]
        if len(cur) + len(v) + 2 > width and cur.strip():
            lines.append(cur)
            cur = "   "
        cur += " %s," % v
    return "\n".join(lines + [cur, "};"])


NAMED = {}                                                       # address -> C text, from the spec's `0xADDR = text` lines


def read_spec(path):
    out = []
    for n, l in enumerate(open(path, encoding="utf-8"), 1):
        l = l.strip()
        if not l or l[0] == "#":
            continue
        m = re.match(r"(0x[0-9A-Fa-f]+)\s*=\s*(\S.*)$", l)
        if m:
            NAMED[int(m.group(1), 16)] = m.group(2)
            continue
        m = re.match(r"(0x[0-9A-Fa-f]+)\s+(\S+)\s*\|\s*(.*?)\s*\|\s*(.*)$", l)
        if not m:
            raise SystemExit("%s:%d not understood" % (path, n))
        decl = m.group(3)
        out.append(dict(addr=int(m.group(1), 16), owner=m.group(2), decl=decl, fmt=m.group(4),
                        name=re.search(r"(\w+)\s*(\)\s*\([^()]*\))?\s*(\[[^\]]*\]\s*)*$", decl).group(1)))
    return out


def definition(W, o):
    """(text, bytes) of one object."""
    f, a = o["fmt"], o["addr"]
    if f[0] == "=":
        return "%s = %s;" % (o["decl"], f[1:].strip()), None
    if f[0] == "(":
        return "%s%s;" % (o["decl"], f), None
    m = re.fullmatch(r"([0v])\s*(\d*)", f)
    if m:
        g = W.R.file.read(a, int(m.group(2) or 4)) if a < datadefs.BSS[0] else b""
        if any(g[4 if m.group(1) == "v" else 0:]):
            raise ValueError("not zero: %s" % g[:16].hex())
        return o["decl"] + ";", None
    start = f[0] == "@"                                          # the bytes start-up code leaves there (tools/xcuvals.py)
    t = parse(f[1:] if start else f)
    z = size(t)

    def name(p):
        if p in NAMED:
            return NAMED[p]
        for nm in sorted(W.R.names.by.get(p, ())):
            ds = W.R.decls.get(nm, [])
            return ("" if ds and "[" in ds[0]["decl"] else "&") + nm
        return None
    g = bytes(W.R.gmem[a:a + z]) if start else W.R.file.read(a, z)
    vals, _ = render(t, g, name, W.string)
    g = None if start else g
    return layout(o["decl"], vals, "[" not in o["decl"] and len(t) == 1 and t[0][0] == 1 and isinstance(t[0][1], str)), g


def doubt(W, o, g):
    """tools/tablesize.py's reason to distrust the end of an array, or None."""
    if g is None or "[" not in o["decl"]:
        return None
    t = parse(o["fmt"])
    unit = min(size([(1, t[0][1])]), 4) if isinstance(t[0][1], str) else size([(1, t[0][1])])
    ks = W.R.names.addrs if hasattr(W.R.names, "addrs") else sorted(W.R.names.by)
    nxt = next((k for k in ks if k > o["addr"] + len(g) - 1), o["addr"] + len(g))
    rest = W.R.file.read(o["addr"] + len(g), min(nxt - o["addr"] - len(g), 64)) if nxt > o["addr"] + len(g) else b""
    return tablesize.tail(rest, unit, t[0][1] == "f", t[0][1] in ("s", "*"))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("spec")
    ap.add_argument("--dir")
    ap.add_argument("--only", nargs="*")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--quiet", action="store_true", help="no definitions, only the remarks")
    ap.add_argument("--tus")
    a = ap.parse_args(argv)
    W, H = defdata.Writer(a.dir or undefdata.newest()), defdata.Harness()
    blocks, tus, bad = {}, set(), 0
    for o in read_spec(a.spec):
        if a.only and o["name"] not in a.only:
            continue
        try:
            txt, g = definition(W, o)
        except ValueError as e:
            print("BAD   %s: %s" % (o["name"], e))
            bad += 1
            continue
        why = doubt(W, o, g)
        if why:
            print("END?  %s (%d bytes): %s" % (o["name"], len(g), why))
        blocks.setdefault(o["owner"], []).append(defdata.entry(dict(addr=o["addr"]), txt))
        tus |= H.of_src[o["owner"]] | {o["owner"]}
        sites = H.sites(o["owner"], o["name"])
        for s in sites:
            if len(H.users_of[s[0]] - H.of_src[o["owner"]]):
                print("SHARED %s: %s (also %s)" % (o["name"], s[0], ", ".join(sorted(H.users_of[s[0]] - H.of_src[o["owner"]])[:4])))
        why = H.blocked(o["owner"], o["name"], sites)
        if why:
            print("HARNESS %s: %s" % (o["name"], why))
        for rel in {s[0] for s in sites if not len(H.users_of[s[0]] - H.of_src[o["owner"]])}:
            tus |= H.users_of[rel]
            for _ in range(8):
                here = [s for s in H.sites(o["owner"], o["name"]) if s[0] == rel]
                if not here:
                    break
                if not H.to_extern(rel, here[0][1], here[0][2], o["name"]):
                    print("HARNESS %s: definition in %s not understood" % (o["name"], rel))
                    break
    if not a.quiet:
        for tu, ent in blocks.items():
            print("// " + tu)
            print("\n".join(ent))
    if a.tus:
        with open(a.tus, "w") as f:
            f.write("\n".join(sorted(tus)) + "\n")
    print("%d definitions in %d files, %d bad, %d TUs to build%s" % (sum(map(len, blocks.values())), len(blocks), bad, len(tus),
                                                                       "" if a.apply else " (dry run)"))
    if a.apply and not bad:
        for rel, t in H.text.items():
            p = os.path.join(ROOT, rel)
            with open(p, encoding="utf-8", errors="replace", newline="") as f:
                old = f.read()
            if old != t:
                with open(p, "w", encoding="utf-8", newline="") as f:
                    f.write(t)
        for tu, ent in blocks.items():
            defdata.put_block(W.R, tu, ent)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
