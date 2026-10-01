"""Compile a set of zero-initialised globals with the XDK compiler and return their .bss order.

Plain (non-/GL) objects have the same in-module .bss order as /GL+/LTCG links
(docs/research/ltcg-data-layout.md §3), so the order is read from the COFF .obj
symbol table: the external symbols defined in .bss, sorted by value.

    from objbss import bss_order
    bss_order(["int a[1];", "int b[2];"])   -> ['?a@@3PAHA', '?b@@3PAHA'] in .bss order
"""
import os
import struct
import sys
import hashlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import xdk  # noqa: E402

OUT = os.path.join(ROOT, "build", "agent_bsshash")
CL_FLAGS = ["/O2", "/Ob1", "/G6", "/GF", "/Gy", "/arch:SSE", "/nologo", "/c"]


def coff_symbols(path):
    d = open(path, "rb").read()
    mach, nsec, _, symoff, nsym = struct.unpack_from("<HHIII", d, 0)
    opt = struct.unpack_from("<H", d, 16)[0]
    secs = []
    for i in range(nsec):
        o = 20 + opt + 40 * i
        nm = d[o:o + 8].rstrip(b"\0").decode("latin1")
        secs.append(nm)
    strtab = symoff + 18 * nsym
    out = []
    i = 0
    while i < nsym:
        o = symoff + 18 * i
        raw = d[o:o + 8]
        if raw[:4] == b"\0\0\0\0":
            so = struct.unpack_from("<I", raw, 4)[0]
            e = d.index(b"\0", strtab + so)
            name = d[strtab + so:e].decode("latin1")
        else:
            name = raw.rstrip(b"\0").decode("latin1")
        val, sec, typ, cls, naux = struct.unpack_from("<IhHBB", d, o + 8)
        out.append((name, val, sec, cls, secs[sec - 1] if 0 < sec <= nsec else None))
        i += 1 + naux
    return out


def bss_order(decls, extra="", flags=(), tag=None, all_classes=False):
    """decls: list of C++ declaration lines. Returns decorated names in .bss offset order."""
    src = "\n".join(decls) + "\n" + extra + "\n"
    h = hashlib.sha1((src + repr(flags)).encode()).hexdigest()[:16]
    d = os.path.join(OUT, "obj")
    os.makedirs(d, exist_ok=True)
    cpp = os.path.join(d, (tag or h) + ".cpp")
    obj = cpp[:-4] + ".obj"
    if not os.path.exists(obj) or tag:
        open(cpp, "w").write(src)
        r = xdk.run("cl", [*CL_FLAGS, *flags, "/Fo" + obj, cpp], capture_output=True, text=True)
        if r.returncode:
            raise RuntimeError(r.stdout + r.stderr)
    syms = [s for s in coff_symbols(obj) if s[4] == ".bss" and (all_classes or s[3] == 2)]
    syms.sort(key=lambda s: s[1])
    return [s[0] for s in syms]


if __name__ == "__main__":
    names = sys.argv[1:] or list("abcdefghijklmnopqrstuvwxyz")
    print(bss_order([f"int {n}[{i+1}];" for i, n in enumerate(names)]))
