"""A native object that defines every undefined symbol of a finished whole-program link, each at an address of its own (b3x).

ltcgfull.py links with /FORCE:UNRESOLVED, so every call to a library or online function without a body, and every global
without a definition, points at the image base: nobody can see WHICH one our code names. With this object in the link each
undefined function is a 16-byte stub and each undefined global a 4 KB zero block, so the map names them and tools/addrcheck.py
can compare them with the game. It is native code, as opaque to LTCG as the undefined symbol was.

usage: python tools/undefobj.py LINK_LOG OUT.obj
       python tools/relink.py NAME --dir build/ltcgfull_x --name-undefined [--replace ..]     (does it and links)
"""
import re
import struct
import sys

SYM = re.compile(r'unresolved external symbol (?:"[^"]*" \((\S+?)\)|(\S+))')
BLOCK = 0x1000


def undefined(log):
    """[decorated name] of a link log, in name order."""
    out = set()
    for m in SYM.finditer(open(log, errors="replace").read()):
        out.add(m.group(1) or m.group(2))
    return sorted(out)


def is_data(s):
    if s.startswith("??_7"):
        return True
    if s.startswith("?"):
        return bool(re.search(r"@@[23]", s)) and not s.startswith("??")
    return bool(re.match(r"_(g|k|s)_|_[A-Z][A-Za-z]*Table$", s))


def coff(names):
    """Bytes of an i386 object: section 1 .text (a `ret` per function), section 2 .bss (a block per global)."""
    code, data = [n for n in names if not is_data(n)], [n for n in names if is_data(n)]
    text = b"\xC3" * (16 * max(1, len(code)))
    strs, syms = b"", b""
    for sec, step, l in ((1, 16, code), (2, BLOCK, data)):
        for i, n in enumerate(l):
            b = n.encode("latin1")
            if len(b) <= 8:
                nm = b.ljust(8, b"\0")
            else:
                nm = struct.pack("<II", 0, 4 + len(strs))
                strs += b + b"\0"
            syms += nm + struct.pack("<IhHBB", i * step, sec, 0x20 if sec == 1 else 0, 2, 0)
    raw = 20 + 2 * 40
    head = struct.pack("<HHIIIHH", 0x14C, 2, 0, raw + len(text), len(code) + len(data), 0, 0)
    s1 = b".text".ljust(8, b"\0") + struct.pack("<IIIIIIHHI", 0, 0, len(text), raw, 0, 0, 0, 0, 0x60500020)
    s2 = b".bss".ljust(8, b"\0") + struct.pack("<IIIIIIHHI", 0, 0, BLOCK * max(1, len(data)), 0, 0, 0, 0, 0, 0xC0500080)
    return head + s1 + s2 + text + syms + struct.pack("<I", 4 + len(strs)) + strs


def in_source(s, text):
    """True if a replaced source defines the member (a second definition here would win over it: 0x6FDA0 under --name-undefined)."""
    m = re.match(r"\?(\w+)@(\w+)@@", s)
    return bool(m) and "%s::%s(" % (m.group(2), m.group(1)) in text


def build(log, out, text=""):
    alias = set(re.findall(r'"/alternatename:([^=\s"]+)=', text))       # (b4x) a stub would win over the source's alias
    names = [n for n in undefined(log) if not in_source(n, text) and n not in alias]
    with open(out, "wb") as f:
        f.write(coff(names))
    return names


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    n = build(sys.argv[1], sys.argv[2])
    print("%d symbols (%d data) -> %s" % (len(n), sum(map(is_data, n)), sys.argv[2]))
