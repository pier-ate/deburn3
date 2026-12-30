"""LTCG matching harness: compile a case file with /GL, link /LTCG, and compare
selected functions against the original XBE.

usage: python tools/harness.py <case.cpp> [more.cpp ...] [--flags "<cl flags>"] [--show]

Several source files may be given; each compiles to its own object and all
are linked together with /LTCG, which is how cross-file inlining and
cross-file calling conventions are tested. TARGET lines are read from all
files. The build directory is named after the first file.

A case file declares its targets in comments, one per line:
    // TARGET 0x00017390 ?IsFoo@CThing@@QAE_NXZ
(original VA, then a substring of the symbol name to find in the linker map).
Game source in src/ instead annotates each function directly above its definition:
    // FUNCTION: 0x00017390
    bool CThing::IsFoo()
and the map symbol is derived from the definition (give it explicitly after the
address for operators, constructors and destructors).

The case must also define an exported, extern "C" entry point that calls the
targets the way the game does, so LTCG sees real call sites:
    extern "C" __declspec(dllexport) void HarnessEntry() { ... }

Comparison is instruction by instruction. Branches inside the function must
match exactly. Call targets and absolute addresses (anything that is a
relocated pointer in either image) are masked, since layouts differ.
"""
import argparse
import collections
import os
import re
import shlex
import struct
import sys

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import datacheck  # noqa: E402
import repo_paths  # noqa: E402
import srcsets  # noqa: E402
import xdk  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = xdk.ROOT
DEFAULT_FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"   # the project flags (progress.py, tryfn.py); esc157 was misled by a default without /Ob1
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True


BUILD_ERROR = "build_error.txt"         # in the output directory of a build that failed: what the tool said


class BuildError(Exception):
    """A compile, lib or link step failed; the message is the tool's output."""


def compile_obj(src, flags, obj, extra_includes=()):
    """Compile one source file to an object (raises BuildError). `extra_includes` go before the standard
    include/ and harness/ paths (tools/permuter.py uses it for a TU copied out of src/)."""
    r = xdk.run("cl", ["/nologo", "/c", *shlex.split(flags), "/D_XBOX", "/DNDEBUG",
                       *[f"/I{d}" for d in extra_includes],
                       f"/I{os.path.join(ROOT, 'include')}", f"/I{os.path.join(ROOT, 'harness')}", src, f"/Fo{obj}"],
                capture_output=True, text=True)
    if r.returncode:
        raise BuildError(r.stdout + r.stderr)
    return obj


# CRT symbols the compiler references implicitly (we link with /NODEFAULTLIB). They go in a .lib, one
# object per stub, so a stub is pulled in only when unresolved and a case's own definition wins.
CRT_STUBS = {
    "fltused": "int _fltused = 0x9875;\n",
    "purecall": "int __cdecl _purecall(void) { return 0; }\n",
    "ftol2": "long __cdecl _ftol2(void) { return 0; }\n",
    "chkstk": "void __cdecl _chkstk(void) { }\n",
    # The CRT's 64-bit helpers are undecorated (__allmul etc.), take two __int64s on the stack and pop
    # them (ret 16); the *dvrm ones return quotient in EDX:EAX and remainder in EBX:ECX.
    # esc330: each body differs (`mov eax, N`): identical ones were folded into one address, so a function calling
    # two helpers (0x1B58E0: __alldiv and __allmul) paid a mapping conflict (tools/foldaudit.py FOLD/CALL/icf).
    "allmul": "__declspec(naked) void _allmul(void) { __asm mov eax, 1 __asm ret 16 }\n",
    "alldiv": "__declspec(naked) void _alldiv(void) { __asm mov eax, 2 __asm ret 16 }\n",
    "allrem": "__declspec(naked) void _allrem(void) { __asm mov eax, 3 __asm ret 16 }\n",
    "aulldiv": "__declspec(naked) void _aulldiv(void) { __asm mov eax, 4 __asm ret 16 }\n",
    "aullrem": "__declspec(naked) void _aullrem(void) { __asm mov eax, 5 __asm ret 16 }\n",
    "alldvrm": "__declspec(naked) void _alldvrm(void) { __asm mov eax, 6 __asm ret 16 }\n",
    "aulldvrm": "__declspec(naked) void _aulldvrm(void) { __asm mov eax, 7 __asm ret 16 }\n",
    "allshl": "__declspec(naked) void _allshl(void) { __asm mov eax, 8 __asm ret }\n",
    "allshr": "__declspec(naked) void _allshr(void) { __asm mov eax, 9 __asm ret }\n",
    "aullshr": "__declspec(naked) void _aullshr(void) { __asm mov eax, 10 __asm ret }\n",
    "atexit": "int __cdecl atexit(void (__cdecl *f)(void)) { return f != 0; }\n",
    "memset": "void *__cdecl memset(void *d, int c, unsigned n) { char *p = (char *)d; while (n--) *p++ = (char)c; return d; }\n",
    "memcpy": "void *__cdecl memcpy(void *d, const void *s, unsigned n) { char *p = (char *)d; const char *q = (const char *)s; while (n--) *p++ = *q++; return d; }\n",
}


# b6x: the game's big static objects, whose members src/ names through IN_OBJECT (include/core/inobject.h). A harness that does
# not define one itself gets it from here in its full size, so that no place in it runs into another object's address.
OBJECT_STUBS = {
    "g_soundMgr": ("class CSoundMgr", 0x6B68), "g_game": ("struct CB3Game", 0x2E220),
    "g_widgetMgr": ("class CWidgetMgr", 0x7638), "g_screenMgr": ("class CScreenMgr", 0xDD20),
    "g_netSession": ("struct CNetSession", 0x30DF0), "g_world": ("class CB3World", 0x144388),
    "g_vehicleAudioMgr": ("struct CVehicleAudioMgr", 0x3500), "g_carSlots": ("class CCarSlots", 0x70C),
}


def object_stubs():
    out = {n: "%s { public: char m[%#x]; };\n%s %s;\n" % (t, z, t.split()[1], n) for n, (t, z) in OBJECT_STUBS.items()}
    p = os.path.join(ROOT, "config", "harness_objects.csv")         # the same for the objects second names stand for
    if os.path.exists(p):
        import csv
        for r in csv.DictReader(open(p, encoding="utf-8")):
            out.setdefault(r["name"], r["definition"] + "\n")
    return out


POOL_DECL = re.compile(r"^extern const float (g_k([0-9A-Fa-f]{6,8}))(\[\])?;", re.M)


def pool_stubs():
    """Default definitions of the .rdata pool constants declared in include/core/rdataconst.h, read from the XBE.

    A src file that reads `g_k<addr>` is also #included as a callee by other harnesses, which then fail to link
    unless each defines it (ddcb5, 2026-11-01: menuinput.cpp's g_k384A80 broke 29 harnesses). One object per
    constant in support.lib, compiled without /GL (so LTCG can't fold the value, as the .nogl.cpp definitions
    do): the linker pulls one in only when a harness leaves the symbol unresolved, so a harness's own
    definition still wins."""
    hdr = os.path.join(ROOT, "include", "core", "rdataconst.h")
    if not os.path.exists(hdr):
        return {}
    orig = Xbe(repo_paths.orig("default.xbe"))
    out = {}
    for m in POOL_DECL.finditer(open(hdr, encoding="utf-8", errors="replace").read()):
        name, va, arr = m.group(1), int(m.group(2), 16), m.group(3)
        for s in orig.sections:
            if s["va"] <= va < s["va"] + s["rsize"]:
                v = struct.unpack_from("<f", orig.d, s["raw"] + va - s["va"])[0]
                if v != v or v in (float("inf"), float("-inf")):
                    break  # (not representable as a literal; a harness must define it)
                lit = "%.9gf" % v
                if "." not in lit and "e" not in lit:
                    lit = lit[:-1] + ".0f"
                out[name] = (f"extern const float {name}[] = {{ {lit} }};\n" if arr
                             else f"extern const float {name} = {lit};\n")
                break
    return out


def build_support(outdir):
    """The CRT stub library (support.lib) in outdir (raises BuildError).

    esc497: the ~120 pool stubs are compiled one cl.exe each, which took ~3.5 of a harness build's ~4 minutes
    on a loaded machine. The library depends only on the stub bodies, so it is cached under
    build/harness_support/<sha1 of the bodies>/support.lib and copied into outdir."""
    import hashlib
    import shutil
    pools = {**pool_stubs(), **object_stubs()}
    key = hashlib.sha1(repr((sorted(pools.items()), sorted(CRT_STUBS.items()))).encode()).hexdigest()[:16]
    cached = os.path.join(ROOT, "build", "harness_support", key, "support.lib")
    support_obj = os.path.join(outdir, "support.lib")
    if os.path.exists(cached):
        shutil.copyfile(cached, support_obj)
        return support_obj
    support_obj = _build_support_uncached(outdir, pools)
    try:
        os.makedirs(os.path.dirname(cached), exist_ok=True)
        tmp = f"{cached}.{os.getpid()}.tmp"
        shutil.copyfile(support_obj, tmp)
        os.replace(tmp, cached)
    except OSError:
        pass  # (a concurrent build won the race; the cache is an optimisation only)
    return support_obj


def _build_support_uncached(outdir, pools):
    stub_objs = []
    for name, body in pools.items():
        stem = name.replace("::", ".")          # a static member of a class
        c = os.path.join(outdir, f"pool_{stem}.cpp")
        o = os.path.join(outdir, f"pool_{stem}.obj")
        with open(c, "w") as f:
            f.write(body)
        r = xdk.run("cl", ["/nologo", "/c", "/O1", c, f"/Fo{o}"], capture_output=True, text=True)
        if r.returncode:
            raise BuildError(r.stdout + r.stderr)
        stub_objs.append(o)
    for name, body in CRT_STUBS.items():
        c = os.path.join(outdir, f"crt_{name}.c")
        o = os.path.join(outdir, f"crt_{name}.obj")
        with open(c, "w") as f:
            f.write("#pragma function(memset, memcpy)\n" + body)
        r = xdk.run("cl", ["/nologo", "/c", "/O1", c, f"/Fo{o}"], capture_output=True, text=True)
        if r.returncode:
            raise BuildError(r.stdout + r.stderr)
        stub_objs.append(o)
    support_obj = os.path.join(outdir, "support.lib")
    r = xdk.run("lib", ["/nologo", f"/OUT:{support_obj}", *stub_objs], capture_output=True, text=True)
    if r.returncode:
        raise BuildError(r.stdout + r.stderr)
    return support_obj


def link_flags(cases):
    """Extra linker flags from `// HARNESS-LINK: <flags>` lines in the case files, plus $HARNESS_LINKFLAGS.
    Used for `/d2:"-inlT56 -inlfcsw20"`, the game's LTCG inliner thresholds: c2 loosens -inlT/-inlfcsw for small
    programs (+15/+10 below 50k IL instructions), so a harness passes the game's 71/30 minus that (esc27,
    ltcg-matching.md "Inliner thresholds scale with whole-program size"). link.exe takes a single /d2:."""
    out = []
    for c in cases:
        for m in re.finditer(r"//\s*HARNESS-LINK:[ \t]*([^\r\n]+)", open(c, encoding="utf-8", errors="replace").read()):
            out += shlex.split(m.group(1).strip())
    env = shlex.split(os.environ.get("HARNESS_LINKFLAGS", ""))
    if any(f.lower().startswith("/d2:") for f in env):
        # link.exe takes a single /d2: (LNK1239), so $HARNESS_LINKFLAGS's replaces the driver's (esc27).
        out = [f for f in out if not f.lower().startswith("/d2:")]
    return out + env


LINK_FIRST = re.compile(r"^// HARNESS-ORDER: link-first\b", re.M)


def link_order(cases, objs):
    """(q22x) The objects in link order: those of case files with a `// HARNESS-ORDER: link-first` line in front of the
    rest (in front of the TU). For the source file that stands before the TU in the game's link order: LTCG's tie
    breaks follow the object order (entitytable.cpp 0x112E70 matches only with contactimpulse.cpp in front of it)."""
    first = [bool(LINK_FIRST.search(open(c, encoding="utf-8", errors="replace").read())) for c in cases]
    return [o for o, f in zip(objs, first) if f] + [o for o, f in zip(objs, first) if not f]


def link_dll(objs, support_obj, flags, outdir, extra=()):
    """Link the objects into outdir/case.dll with a map (raises BuildError)."""
    dll = os.path.join(outdir, "case.dll")
    mapf = os.path.join(outdir, "case.map")
    ltcg = ["/LTCG"] if "/GL" in flags else []
    r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:REF", *ltcg,
                         f"/MAP:{mapf}", f"/OUT:{dll}", *extra, *objs, support_obj], capture_output=True, text=True)
    if r.returncode:
        raise BuildError(r.stdout + r.stderr)
    return dll, mapf


def failed(outdir, text=None):
    """Notes in outdir that the last build failed with `text`, and takes away the DLL and map of the build before it: a tool
    that scores the directory (tuscore.py) would take them for today's. Without `text`: forgets the note."""
    names = [BUILD_ERROR] if text is None else ["case.dll", "case.map"]
    for name in names:
        if os.path.exists(os.path.join(outdir, name)):
            os.remove(os.path.join(outdir, name))
    if text is not None:
        with open(os.path.join(outdir, BUILD_ERROR), "w", encoding="utf-8") as f:
            f.write(text)


def build(cases, flags, outdir, nogl_tu=False):
    os.makedirs(outdir, exist_ok=True)
    failed(outdir)
    try:
        # A file named *.nogl.cpp is compiled without /GL: a stand-in for non-LTCG code (RenderWare, CRT,
        # XDK libraries), which LTCG cannot see into (esc5: such callees count as alignment-needing, R7b).
        # ea1: so is a src TU of a non-/GL library (tools/srcsets.py NOGL_DIRS: src/eaonline/, the EA online SDK).
        # ea3e: nogl_tu (--nogl-tu) = cases[0] is a scratch copy of such a TU (variants.py / stmtsweep.py copies
        # under build/ have lost the src/eaonline/ path)
        objs = [compile_obj(case, flags.replace("/GL", "") if ".nogl." in os.path.basename(case)
                            or srcsets.is_nogl_src(case) or (nogl_tu and i == 0) else flags,
                            os.path.join(outdir, f"case{i}.obj" if i else "case.obj"))
                for i, case in enumerate(cases)]
        return link_dll(link_order(cases, objs), build_support(outdir), flags, outdir, link_flags(cases))
    except BuildError as e:
        failed(outdir, str(e))
        sys.exit(str(e))


def pe_text(dll):
    d = open(dll, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    opt = struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    sh = pe + 24 + opt
    for i in range(nsec):
        name = d[sh + i * 40:sh + i * 40 + 8].rstrip(b"\0")
        vsz, va, rsz, raw = struct.unpack_from("<4I", d, sh + i * 40 + 8)
        if name == b".text":
            return base, base + va, d[raw:raw + rsz]
    raise ValueError("no .text")


def map_symbols(mapf):
    syms = {}
    for line in open(mapf, errors="replace"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s", line)
        if m:
            syms[m.group(1)] = int(m.group(2), 16)
    return syms


LTCG_REGIONS = [(0x11000, 0x1CF05E), (0x1D7030, 0x20F9AE), (0x257580, 0x2CC200)]


def original_function_starts():
    """Function starts for ending original functions: the vetted start set inside the aligned code regions
    (Ghidra's list still has a few fragments there, e.g. 0x484C5 inside 0x48430), Ghidra's list elsewhere."""
    vetted_csv = os.path.join(ROOT, "config", "function_starts_vtable_agent.csv")
    ghidra_csv = repo_paths.build_map("functions.csv")
    inside = lambda v: any(lo <= v < hi for lo, hi in LTCG_REGIONS)
    starts = set()
    if os.path.exists(vetted_csv):
        starts |= {int(l, 16) for l in open(vetted_csv).read().split()[1:]}
    if os.path.exists(ghidra_csv):
        starts |= {v for v in (int(l.split(",")[0], 16) for l in open(ghidra_csv).read().splitlines()[1:])
                   if not (inside(v) and os.path.exists(vetted_csv))}
    return sorted(starts)


def orig_code(orig, va, end):
    """The original's bytes from va to the next known function start (plus a little, for a jump table placed
    after the code), so functions over 4 KB are compared in full. Until 2026-10-11 every read was a fixed 4096
    bytes, so the last part of a >4 KB function (RenderBloom 0x3E520 runs to 0x3FA16) was never compared."""
    size = (end - va + 0x40) if end is not None and end > va else 0x8000
    return orig.read_va(va, min(size, 0x10000))


def func_insns(code, va, end=None, limit=None):
    """Linear disassembly until a ret/jmp that isn't skipped over by an earlier forward branch.
    `end` (the next known function start) is only used to recognise tail calls: an unconditional jmp
    past all earlier branches whose target lies outside [va, end) ends the function. Conditional
    branches extend the function unless they leave [va, end) (a conditional tail call); so a false start
    inside a function can truncate it. Keep config/function_starts_vtable_agent.csv clean.
    A switch's `jmp [reg*4 + table]` extends it to the furthest case target, and disassembly stops at
    the first jump table (MSVC places the tables after the function's code)."""
    out, reach, table_at = [], va, None
    for ins in md.disasm(code[:limit], va):
        if table_at is not None and ins.address >= table_at:
            break
        out.append(ins)
        is_imm = bool(ins.operands) and ins.operands[0].type == capstone.x86.X86_OP_IMM
        if ins.mnemonic == "jmp" and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_MEM:
            m = ins.operands[0].mem
            if m.scale == 4 and m.base == 0 and va < m.disp < va + len(code):
                table_at = m.disp if table_at is None else min(table_at, m.disp)
                o = m.disp - va
                while o + 4 <= len(code):
                    t = int.from_bytes(code[o:o + 4], "little")
                    if not va <= t < m.disp:
                        break
                    reach = max(reach, t)
                    o += 4
        if ins.mnemonic.startswith("j") and is_imm:
            t = ins.operands[0].imm
            tail = ins.mnemonic == "jmp" and ins.address >= reach and (t < va or (end is not None and t >= end))
            if tail:
                break
            if t > va and not (end is not None and t >= end):
                reach = max(reach, t)       # (a jump out of the function, e.g. a conditional tail call, doesn't extend it)
        if ins.mnemonic in ("ret", "jmp") and ins.address >= reach:
            # ret, an indirect jmp, or a direct jmp backwards (a loop or shared tail placed last) with no
            # earlier branch past it: nothing falls through, so the function ends here.
            if ins.mnemonic == "ret" or not is_imm or ins.operands[0].imm <= ins.address:
                break
    return out


NUM = re.compile(r"0x[0-9a-f]+|\b\d+\b")


def text(ins, lo, hi):
    """Instruction text, with in-function branch targets made relative; external call/jump targets
    stay absolute so the address mapping check below can tell different callees apart."""
    if ins.mnemonic == "call" or ins.mnemonic.startswith("j"):
        if ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            t = ins.operands[0].imm
            return f"{ins.mnemonic} " + (f"+{t - lo:#x}" if lo <= t < hi else f"ext {t:#x}")
    return f"{ins.mnemonic} {ins.op_str}"


def same(x, y, orig_img, new_img, pairs):
    """Equal, or equal once numbers that are image addresses on *both* sides are treated as alike.
    Address pairs are recorded so compare() can insist on a consistent 1:1 mapping."""
    if NUM.sub("#", x) != NUM.sub("#", y):
        return False
    for a, b in zip(NUM.findall(x), NUM.findall(y)):
        va, vb = int(a, 0), int(b, 0)
        in_img = orig_img[0] <= va < orig_img[1] and new_img[0] <= vb < new_img[1]
        if in_img:
            pairs.append((va, vb))
        elif va != vb:
            return False
    return True


def _vtables():
    p = os.path.join(ROOT, "config", "vtables.csv")
    if not os.path.exists(p):
        return set()
    return {int(l.split(",")[0], 16) for l in open(p).read().splitlines()[1:] if l.startswith("0x")}


VTABLES = _vtables()


def mapping_conflicts(pairs):
    """Address pairs that break a 1:1 original<->new mapping (swapped globals/callees). Returns (fatal, notes).
    An *original vtable* used for several classes is a whole-program ICF fold (identical vtables merged by the
    game's link) that a synthetic harness context can't reproduce, so it's only a note."""
    fwd, back, fatal, notes = {}, {}, [], []
    for a, b in pairs:
        if fwd.setdefault(a, b) != b:
            (notes if a in VTABLES else fatal).append(f"orig {a:#x} -> new {fwd[a]:#x} and {b:#x}")
        if back.setdefault(b, a) != a:
            fatal.append(f"new {b:#x} <- orig {back[b]:#x} and {a:#x}")
    return fatal, notes


def compare(orig_ins, new_ins, orig_img, new_img, show, unresolved=None, out_pairs=None, quiet=False):
    """`unresolved` (lo, hi): new-side addresses that are /FORCE:UNRESOLVED references (tools/ltcgfull.py). They all
    land at the image base, so they are wildcards: excluded from the 1:1 address mapping check.
    `out_pairs`: a list that receives the (original, ours) address pairs (tools/datacheck.py)."""
    o_lo, o_hi = orig_ins[0].address, orig_ins[-1].address + orig_ins[-1].size
    n_lo, n_hi = new_ins[0].address, new_ins[-1].address + new_ins[-1].size
    a = [text(i, o_lo, o_hi) for i in orig_ins]
    b = [text(i, n_lo, n_hi) for i in new_ins]
    pairs = []
    eq = [k < len(a) and k < len(b) and same(a[k], b[k], orig_img, new_img, pairs) for k in range(max(len(a), len(b)))]
    if unresolved:
        pairs = [(x, y) for x, y in pairs if not unresolved[0] <= y < unresolved[1]]
    if out_pairs is not None:
        out_pairs += pairs
    conflicts, fold_notes = mapping_conflicts(pairs)
    mapping_ok = not conflicts
    for n in sorted(set(fold_notes))[:4]:
        print(f"    note: original vtable folded by whole-program ICF, not reproduced here: {n}")
    ok = all(eq) and [i.size for i in orig_ins] == [i.size for i in new_ins] and mapping_ok
    if all(eq) and not mapping_ok:
        print("    !! instructions agree but addresses map inconsistently (swapped globals/callees, or folding differs):")
        for c in sorted(set(conflicts))[:8]:
            print(f"         {c}")
    # quiet: a function --only did not ask for. Its diff was printed anyway until 2026-10-16, so every tryfn call
    # carried the diff of every other differing function in the TU (188 KB for physics/partdamage) into a session's context.
    if show or (not ok and not quiet):
        # the score (as --score and the permuter compute it) only when asked to show: it costs O(n*m) per function
        sc = score(orig_ins, new_ins, orig_img, new_img) if show else None
        print(render_diff(diff_rows(orig_ins, new_ins, a, b, orig_img, new_img), full=show == "full", score=sc))
    return ok


# Diff display (after decomp.wtf's scoring.render_rows): the two listings are aligned on their mnemonic sequences,
# so one extra instruction shows as one '>' row instead of shifting every later pair; each mismatch says what kind
# it is. Display only: compare() decides MATCH as before. Row markers (column 4-5; diff rows all start with '!'):
KINDS = {"r": "regalloc", "s": "stack-slot", "i": "operand", "e": "encoding", "x": "different", "<": "missing",
         ">": "extra", "o": "moved"}
_REG = re.compile(r"^(e?[abcd]x|[abcd][lh]|e?[sd]il?|e?[sb]pl?|xmm\d|mm\d|st\(\d\)|st)$")
_TOK = re.compile(r"st\(\d\)|[\w.]+|\S")
_STACK = re.compile(r"\b(esp|ebp)\b")


def _kind(x, y, sx, sy, orig_img, new_img):
    if same(x, y, orig_img, new_img, []):
        return " " if sx == sy else "e"
    tx, ty = _TOK.findall(x), _TOK.findall(y)
    if len(tx) == len(ty):
        d = [(p, q) for p, q in zip(tx, ty) if p != q]
        if all(_REG.match(p) and _REG.match(q) for p, q in d):
            return "r"
        if all(NUM.fullmatch(p) and NUM.fullmatch(q) for p, q in d) and _STACK.search(x):
            return "s"
    return "i"


def diff_rows(orig_ins, new_ins, a, b, orig_img, new_img):
    """[(marker, original offset or None, original text, our text)], aligned (difflib on mnemonics)."""
    from difflib import SequenceMatcher
    o_lo = orig_ins[0].address
    sm = SequenceMatcher(None, [i.mnemonic for i in orig_ins], [i.mnemonic for i in new_ins], autojunk=False)
    rows = []
    for op, a0, a1, b0, b1 in sm.get_opcodes():
        if op == "equal":
            for i, j in zip(range(a0, a1), range(b0, b1)):
                k = _kind(a[i], b[j], orig_ins[i].size, new_ins[j].size, orig_img, new_img)
                rows.append((k, orig_ins[i].address - o_lo, a[i], b[j]))
            continue
        for k in range(max(a1 - a0, b1 - b0)):
            i, j = a0 + k if a0 + k < a1 else None, b0 + k if b0 + k < b1 else None
            rows.append(("x" if i is not None and j is not None else "<" if i is not None else ">",
                         orig_ins[i].address - o_lo if i is not None else None,
                         a[i] if i is not None else "", b[j] if j is not None else ""))
    # an instruction that is only in the wrong place (it is missing on one side and extra on the other) is "moved"
    key = lambda t: NUM.sub("#", t)
    missing = collections.Counter(key(t) for m, _, t, _ in rows if m in "x<")
    extra = collections.Counter(key(u) for m, _, _, u in rows if m in "x>")
    moved = missing & extra
    return [("o" if m in "x<>" and ((t and moved[key(t)]) or (u and moved[key(u)])) else m, off, t, u)
            for m, off, t, u in rows]


def render_diff(rows, full=False, context=2, max_rows=None, run=6, score=None):
    """A summary line (the score when given, counts per kind), then the mismatching rows with `context` rows around
    them; runs of more than `run` missing/extra rows are shortened, and output stops after `max_rows` rows (fix
    those first; default 80, or $HARNESS_MAX_ROWS: supervisor sessions use 40, since every printed row is re-read on
    each later turn). full=True prints every row."""
    if max_rows is None:
        max_rows = int(os.environ.get("HARNESS_MAX_ROWS") or 80)
    counts = collections.Counter(m for m, *_ in rows if m != " ")
    n_o = sum(1 for r in rows if r[1] is not None)
    n_n = sum(1 for r in rows if r[3])
    head = (", ".join(f"{n} {KINDS[m]}" for m, n in counts.most_common()) or "instructions agree") \
        + f" (orig {n_o} insns, ours {n_n})"
    w = min(max((len(r[2]) for r in rows), default=10) + 2, 48)
    line = lambda r: (f"    {'!' + r[0] if r[0] != ' ' else '  '} {'' if r[1] is None else f'+{r[1]:x}':>5}  "
                      f"{r[2]:<{w}}| {r[3]}")
    out = [f"    diff: {'' if score is None else f'score {score}; '}{head}"]
    if full:
        return "\n".join(out + [line(r) for r in rows])
    show = set()
    for k, r in enumerate(rows):
        if r[0] != " ":
            show.update(range(max(0, k - context), min(len(rows), k + context + 1)))
    order, prev, p = sorted(show), -1, 0
    while p < len(order):
        k = order[p]
        if k != prev + 1:
            out.append("    ...")
        m, j = rows[k][0], k
        while m in "<>" and j + 1 < len(rows) and rows[j + 1][0] == m:
            j += 1
        if j - k + 1 > run:
            out += [line(rows[k]), line(rows[k + 1]), f"    ... {j - k - 2} more {KINDS[m]} rows ...", line(rows[j])]
            prev = j
            while p < len(order) and order[p] <= j:
                p += 1
        else:
            out.append(line(rows[k]))
            prev, p = k, p + 1
        if len(out) > max_rows and p < len(order):
            out.append(f"    ... {sum(1 for r in rows[prev + 1:] if r[0] != ' ')} more mismatches not shown "
                       f"(fix these first; --full prints everything)")
            break
    else:
        if prev != len(rows) - 1 and order:
            out.append("    ...")
    return "\n".join(out)


# Score weights (tools/permuter.py). An instruction pair that differs only in operands (registers, displacements,
# immediates) costs SCORE_OPERAND; one whose mnemonic or encoded length differs costs SCORE_MNEMONIC; an inserted
# or deleted instruction costs SCORE_INDEL; each inconsistent address mapping costs SCORE_MAPPING.
SCORE_OPERAND, SCORE_MNEMONIC, SCORE_INDEL, SCORE_MAPPING = 1, 3, 4, 2


def score(orig_ins, new_ins, orig_img, new_img, unresolved=None):
    """Distance between two instruction lists: a weighted edit distance over the same address-masked
    instruction text that compare() uses. 0 exactly when compare() reports MATCH.
    `unresolved` (lo, hi): as in compare(), new-side addresses left out of the 1:1 mapping check. Pass it for a
    whole-program link: every undefined table there is the image base, and counting those pairs as conflicts made
    41 of 78 functions look worse in the link than in their harness (k1t, snapshot ltcgfull_i9)."""
    o_lo, o_hi = orig_ins[0].address, orig_ins[-1].address + orig_ins[-1].size
    n_lo, n_hi = new_ins[0].address, new_ins[-1].address + new_ins[-1].size
    a = [(text(i, o_lo, o_hi), i.mnemonic, i.size) for i in orig_ins]
    b = [(text(i, n_lo, n_hi), i.mnemonic, i.size) for i in new_ins]
    na, nb = len(a), len(b)
    cache = {}

    def sub(x, y):
        k = (x, y)
        c = cache.get(k)
        if c is None:
            if x[1] != y[1] or x[2] != y[2]:
                c = SCORE_MNEMONIC
            elif same(x[0], y[0], orig_img, new_img, []):
                c = 0
            else:
                c = SCORE_OPERAND
            cache[k] = c
        return c

    # Levenshtein with a traceback, so the address mapping check runs over the aligned equal pairs.
    d = [[0] * (nb + 1) for _ in range(na + 1)]
    for i in range(1, na + 1):
        d[i][0] = i * SCORE_INDEL
    for j in range(1, nb + 1):
        d[0][j] = j * SCORE_INDEL
    for i in range(1, na + 1):
        di, dp, xi = d[i], d[i - 1], a[i - 1]
        for j in range(1, nb + 1):
            v = dp[j - 1] + sub(xi, b[j - 1])
            u = dp[j] + SCORE_INDEL
            if u < v:
                v = u
            u = di[j - 1] + SCORE_INDEL
            if u < v:
                v = u
            di[j] = v
    pairs, i, j = [], na, nb
    while i and j:
        c = sub(a[i - 1], b[j - 1])
        if d[i][j] == d[i - 1][j - 1] + c:
            if c == 0:
                same(a[i - 1][0], b[j - 1][0], orig_img, new_img, pairs)
            i, j = i - 1, j - 1
        elif d[i][j] == d[i - 1][j] + SCORE_INDEL:
            i -= 1
        else:
            j -= 1
    if unresolved:
        pairs = [(x, y) for x, y in pairs if not unresolved[0] <= y < unresolved[1]]
    fatal, _ = mapping_conflicts(pairs)
    return d[na][nb] + SCORE_MAPPING * len(set(fatal))


# "// FUNCTION: 0x<va> [symbol] [(NONMATCHING: note)]": the symbol is optional and must not start with "(".
# The declaration may be missing (last group empty): an annotation whose body stands elsewhere in the file. It must be found all the same;
# find_targets() then asks for a symbol. (Before 2026-12-29 such a line was skipped without a word, unless a comment under it held a bracket.)
FUNC_RE = re.compile(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)(?:[ \t]+(?!\(|NONMATCHING\b)(\S+))?[^\n]*\n((?:[ \t]*//[^\n]*\n|[ \t]*\n)*)([^\n{;]*\(|)")


def symbol_hint(decl):
    """Map-symbol substring for a definition line like 'bool CRaceObj::Is390(' or 'int Foo('.
    MSVC mangles A::B::f as ?f@B@A@@ and a free function f as ?f@@."""
    head = decl[:decl.rindex("(")].strip()
    name = re.split(r"[\s*&]+", head)[-1]
    parts = name.split("::")
    last = parts[-1]
    if last.startswith("operator") or last.startswith("~") or (len(parts) > 1 and last == parts[-2]):
        return None  # operators, constructors and destructors need an explicit symbol
    return "?" + "@".join([last] + parts[-2::-1]) + "@@"


def find_targets(paths):
    """TARGET lines (research cases) and FUNCTION annotations (src/ files) from the given files."""
    out = []
    for c in paths:
        text = open(c, encoding="utf-8", errors="replace").read()
        out += re.findall(r"//\s*TARGET\s+(0x[0-9a-fA-F]+)\s+(\S+)", text)
        for va, sym, _, decl in FUNC_RE.findall(text):
            sym = sym or (symbol_hint(decl) if decl else None)
            if sym is None:
                sys.exit(f"{c}: FUNCTION {va}: give an explicit symbol substring (operator/ctor/dtor, or no declaration below the line)")
            out.append((va, sym))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cases", nargs="+")
    ap.add_argument("--flags", default=DEFAULT_FLAGS)
    ap.add_argument("--show", action="store_true",
                    help="print each target's diff: a summary line, then the mismatching rows with context (see render_diff)")
    ap.add_argument("--full", action="store_true", help="with --show, print every row of the aligned listing")
    ap.add_argument("--dump", action="append", default=[], metavar="SUBSTRING",
                    help="disassemble every built function whose map symbol contains SUBSTRING (stand-ins, callers, "
                         "HarnessEntry...) to see the convention LTCG chose; may be repeated")
    ap.add_argument("--only", action="append", default=[], metavar="VA",
                    help="with --show, print the diff only for these targets (others get one status line); "
                         "may be repeated. Agents kept writing wrapper scripts to do this filtering")
    ap.add_argument("--score", metavar="VA",
                    help="print only one number for the target at VA: a weighted instruction edit distance to the "
                         "original, 0 meaning MATCH (see score()); exit 0 on a match, 1 otherwise. --score all prints 'va score' "
                         "for every target from one build")
    ap.add_argument("--no-datacheck", action="store_true",
                    help="skip the data-operand check of MATCHes (tools/datacheck.py)")
    ap.add_argument("--no-conv", action="store_true",
                    help="with --show, skip the calling-convention lines (tools/convverdict.py: game vs ours per target "
                         "and direct callee, then a verdict line)")
    ap.add_argument("--data-verbose", action="store_true",
                    help="print every data-operand finding (also WRONG? and LIT), not only FLOAT/STR/WRONG")
    ap.add_argument("--nogl-tu", action="store_true",
                    help="compile the first case without /GL: a scratch copy of a non-/GL library TU (tools/srcsets.py; "
                         "variants.py / stmtsweep.py pass it for src/eaonline/ copies, ea3e)")
    args = ap.parse_args()

    targets = find_targets(args.cases)
    rel = os.path.relpath(os.path.abspath(args.cases[0]), ROOT)
    outdir = os.path.join(ROOT, "build", "harness", os.path.splitext(rel)[0].replace(os.sep, "__").replace("/", "__"))
    dll, mapf = build(args.cases, args.flags, outdir, nogl_tu=args.nogl_tu)
    base, tva, text = pe_text(dll)
    syms = map_symbols(mapf)
    orig = Xbe(repo_paths.orig("default.xbe"))
    orig_starts = original_function_starts()
    new_starts = sorted(set(syms.values()))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    new_img = (base, base + 0x1000000)

    if args.score == "all":
        # esc35: one build, one "va score" line per target (0 = MATCH); for before/after comparisons of a
        # harness-wide change (tools/standinaudit.py fixes) where MATCH counts alone hide progress
        for v, name in targets:
            want = int(v, 16)
            cand = [s for s in syms if name in s]
            if len(cand) > 1 and name in syms:
                cand = [name]
            if len(cand) != 1:
                print(f"{want:#010x} ?")
                continue
            sva = syms[cand[0]]
            o_end = next((f for f in orig_starts if f > want), None)
            o = func_insns(orig_code(orig, want, o_end), want, o_end)
            n = func_insns(text[sva - tva:], sva, next((v2 for v2 in new_starts if v2 > sva), None))
            print(f"{want:#010x} {score(o, n, orig_img, new_img)}")
        sys.exit(0)
    if args.score:
        want = int(args.score, 16)
        name = next((n for v, n in targets if int(v, 16) == want), None)
        if name is None:
            sys.exit(f"--score: no target at {want:#x}")
        cand = [s for s in syms if name in s]
        if len(cand) > 1 and name in syms:
            cand = [name]
        if len(cand) != 1:
            sys.exit(f"--score: {want:#x} {name}: symbol {'not found' if not cand else 'ambiguous'}")
        sva = syms[cand[0]]
        o_end = next((f for f in orig_starts if f > want), None)
        o = func_insns(orig_code(orig, want, o_end), want, o_end)
        n = func_insns(text[sva - tva:], sva, next((v for v in new_starts if v > sva), None))
        s = score(o, n, orig_img, new_img)
        print(s)
        sys.exit(0 if s == 0 else 1)

    print(f"flags: {args.flags}")
    for want in args.dump:
        for sym in sorted(k for k in syms if want in k):
            sva = syms[sym]
            if not tva <= sva < tva + len(text):
                continue
            n_end = next((v for v in new_starts if v > sva), None)
            print(f"  --- dump {sym} @ {sva:#x}")
            for ins in func_insns(text[sva - tva:], sva, n_end):
                print(f"      {ins.address:#x}  {ins.mnemonic} {ins.op_str}")
    matched, data_img = 0, None
    conv, conv_rows, conv_err = None, [], None
    for va_s, name in targets:
        va = int(va_s, 16)
        cand = [s for s in syms if name in s]
        if len(cand) > 1 and name in syms:     # an exact name wins over longer names that contain it
            cand = [name]                       # (_DirtyMemFree vs _DirtyMemFreeEx-style neighbours)
        if len(cand) != 1:
            print(f"  {va:#010x} {name}: symbol {'not found' if not cand else 'ambiguous: ' + str(cand)}")
            continue
        sva = syms[cand[0]]
        o_end = next((f for f in orig_starts if f > va), None)
        n_end = next((v for v in new_starts if v > sva), None)
        o = func_insns(orig_code(orig, va, o_end), va, o_end)
        n = func_insns(text[sva - tva:], sva, n_end)
        only = {int(x, 16) for x in args.only}
        pairs = []
        want_show = args.show and (not only or va in only)
        ok = compare(o, n, orig_img, new_img, ("full" if args.full else True) if want_show else False, out_pairs=pairs,
                     quiet=bool(only) and va not in only)
        matched += ok
        # esc62: a MATCH masks addresses, so check that each data operand is the game's object (tools/datacheck.py).
        # Reported as `  0x<va> DATA? <kind> ...` lines after the status line; MATCH still counts as MATCH.
        findings = []
        if ok and not args.no_datacheck:
            if data_img is None:
                data_img = datacheck.Image(dll, mapf)
            findings = [f for f in datacheck.check(pairs, orig, data_img)
                        if args.data_verbose or f[0] in datacheck.ERRORS]
        # $HARNESS_CALLCOUNT=1: append direct-call counts (orig/ours), a cheap view of out-of-line vs inlined
        # helpers when comparing inliner settings (esc27, research/esc27/brackets.py).
        cc = (f"  calls {sum(i.mnemonic == 'call' for i in o)}/{sum(i.mnemonic == 'call' for i in n)}"
              if os.environ.get("HARNESS_CALLCOUNT") else "")
        print(f"  {va:#010x} {cand[0]}: {'MATCH' if ok else 'differs'}{cc}")
        for kind, msg in findings:
            print(f"  {va:#010x} DATA? {kind} {msg}")
        if want_show and not args.no_conv:
            try:
                if conv is None:
                    import convverdict
                    conv = convverdict.Checker(orig, orig_starts, dll, mapf)
                    # esc607: every resolved target's (our address -> game address), so a callee that is
                    # another target of this harness pairs by identity even when its name is not unique in
                    # symbols.csv (flow/twoplayer's FlowStepB 0x6B830 vs flow/awards's 0x655A0)
                    for tv_s, tname in targets:
                        tc = [s for s in syms if tname in s]
                        if len(tc) > 1 and tname in syms:
                            tc = [tname]
                        if len(tc) == 1:
                            conv.known[syms[tc[0]]] = int(tv_s, 16)
                conv_rows += conv.rows(va, sva, o, n, matched=ok)
            except Exception as e:  # noqa: BLE001 - the verdict is advice; it must never change the result
                conv_err = f"{type(e).__name__}: {e}"
    if args.show and not args.no_conv and (conv_rows or conv_err):
        # tools/convverdict.py: game vs our convention per target and paired direct callee (lines start with
        # "conv", so the status-line parsers of progress.py/tryfn.py/supervisor.py never see them)
        import convverdict
        skipped = conv.skipped if conv is not None else 0
        for line in convverdict.format_rows(conv_rows, skipped):
            print(line)
        print(convverdict.verdict(conv_rows, skipped) if conv_rows else f"conv verdict: unavailable ({conv_err})")
    print(f"{matched}/{len(targets)} matched")
    sys.exit(0 if matched == len(targets) else 1)


if __name__ == "__main__":
    main()
