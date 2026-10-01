"""LTCG experiments on dynamically initialised globals without probe functions: destinations are
read from the .CRT$XCU initialisers (`... movss [dest], xmm0`), which run in definition order.

build(tag, modules) -> per module, list of destination RVAs in initialiser (definition) order."""
import os, re, struct, sys, time
import capstone
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import xdk
OUT = os.path.join(ROOT, "build", "agent_bsshash", "ltcgx")
CL = ["/nologo", "/c", "/O2", "/Ob1", "/G6", "/GF", "/Gy", "/arch:SSE"]
SUPPORT = "int _fltused = 1;\nint opaque_(void) { return 7; }\nint atexit(void (*f)(void)) { return 0; }\n"
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def _write(path, text):
    for k in range(50):
        try:
            if os.path.exists(path) and open(path).read() == text:
                return
            open(path, "w").write(text); return
        except PermissionError:
            time.sleep(0.2)
    raise


def build(tag, modules, headers=None, link_extra=()):
    d = os.path.join(OUT, tag); os.makedirs(d, exist_ok=True)
    for name, text in (headers or {}).items():
        _write(os.path.join(d, name), text)
    _write(os.path.join(d, "support.c"), SUPPORT)
    r = xdk.run("cl", CL + ["/Fo" + os.path.join(d, "support.obj"), os.path.join(d, "support.c")], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout
    objs = []
    for stem, src in modules:
        _write(os.path.join(d, stem + ".cpp"), src)
        r = xdk.run("cl", CL + ["/GL", "/Fo" + os.path.join(d, stem + ".obj"), os.path.join(d, stem + ".cpp")], capture_output=True, text=True)
        assert r.returncode == 0, r.stdout
        objs.append(os.path.join(d, stem + ".obj"))
    dll = os.path.join(d, "t.dll"); mp = os.path.join(d, "t.map")
    r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:REF", "/LTCG", "/MAP:" + mp,
                         "/OUT:" + dll, *link_extra, *objs, os.path.join(d, "support.obj")], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout
    pe = open(dll, "rb").read()
    peo = struct.unpack_from("<I", pe, 0x3c)[0]
    nsec = struct.unpack_from("<H", pe, peo + 6)[0]; opt = struct.unpack_from("<H", pe, peo + 20)[0]
    base = struct.unpack_from("<I", pe, peo + 24 + 28)[0]
    secs = []
    for i in range(nsec):
        o = peo + 24 + opt + 40 * i
        secs.append((pe[o:o + 8].rstrip(b"\0").decode(),) + struct.unpack_from("<IIII", pe, o + 8))
    def rd(rva, n):
        for nm, vs, va, rs, ro in secs:
            if va <= rva < va + vs:
                return (pe[ro + rva - va: ro + min(rs, rva - va + n)] + bytes(n))[:n]
    def sec_of(rva):
        for nm, vs, va, rs, ro in secs:
            if va <= rva < va + vs: return nm
    # .CRT$XCU from the map
    xcu = None
    for line in open(mp):
        m = re.match(r"\s*(\d{4}):([0-9a-f]{8}) ([0-9a-f]{8})H \.CRT\$XCU", line)
        if m:
            secno, off, ln = int(m.group(1)), int(m.group(2), 16), int(m.group(3), 16)
            xcu = (secs[secno - 1][2] + off, ln)
    dests = []
    if xcu:
        tbl = rd(xcu[0], xcu[1])
        for k in range(0, len(tbl), 4):
            fva = struct.unpack_from("<I", tbl, k)[0]
            if not fva: continue
            ds = []
            for ins in md.disasm(rd(fva - base, 64), fva):
                m = re.search(r"dword ptr \[(0x[0-9a-f]+)\], ", ins.mnemonic + " " + ins.op_str)
                if ins.mnemonic in ("movss", "mov") and m:
                    ds.append(int(m.group(1), 16) - base)
                if ins.mnemonic in ("ret", "jmp"): break
            dests.append(ds)
    return dests, sec_of, mp


def bss_rank(dests):
    """dests: list of [rva] per initialiser -> rank (0..n-1) of each initialiser's .bss address."""
    flat = [d[0] for d in dests if len(d) == 1]
    order = sorted(flat)
    return [order.index(d[0]) if len(d) == 1 else None for d in dests]
