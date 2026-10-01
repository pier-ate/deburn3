"""LTCG data-layout experiments: build each experiment with and without /GL and
print where every symbol and every anonymous byte run landed.

usage: python research/phase1/dataorder2/run.py [experiment[:mode] ...] [--sections .rdata,.data]
                                                [--list] [--show-text]

  experiment  a name from EXPERIMENTS below (default: all)
  mode        gl | nogl (default: both)

Build output goes to build/agent_dataorder/<experiment>/<mode>/. Every experiment
links a DLL with /DLL /NOENTRY /NODEFAULTLIB /OPT:REF (+ /LTCG for gl) plus a
non-/GL support object (support.c: _fltused, atexit stub). Layout lines are

  <section>+<offset>  <size>  <symbol>  [<object>]  <preview>

Symbols come from the linker map (publics; LTCG maps list no statics). Bytes not
covered by a map symbol are printed as <anon>; dwords that are base relocations
are shown as &symbol. Statics are labelled through "probe" functions: an exported
`void *probe_<name>() { return &<name>; }` compiles to `mov eax, imm32; ret`, and
the runner labels imm32 as #<name>. Each .text line lists the function's
relocated references in address order (`refs:`), which identifies anonymous data.
Recognise unlabelled data by marker values (0xA1, 0xB2 ...) or by distinct sizes.

`python run.py vars:gl --sections .data` builds one mode and prints only .data
(.text is always listed). See docs/research/ltcg-data-layout.md for the conclusions.
"""
import argparse
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import xdk  # noqa: E402

OUT = os.path.join(ROOT, "build", "agent_dataorder")
CL_FLAGS = ["/O2", "/Ob1", "/G6", "/GF", "/Gy", "/arch:SSE"]
LINK_BASE = ["/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:REF"]

# name: dict(dir, objs, cl (extra cl flags), drop_cl (cl flags to remove), link (extra link flags))
# objs is the link order: "a" = a.cpp (/GL in gl mode), "x!" = x.cpp never /GL,
# "lib:rw=r1,r2" = static lib rw.lib of /GL objects, "lib!:ng=n1,n2" = lib of non-/GL objects.
EXPERIMENTS = {
    # 1. variables: initialised / zero / static / local static, definition vs reference order
    "vars":        dict(dir="vars", objs=["a", "b", "c", "main"]),
    "vars_rev":    dict(dir="vars", objs=["main", "c", "b", "a"]),
    "bss":         dict(dir="bss", objs=["p", "q", "r", "s", "main"]),
    "bss_p":       dict(dir="bss", objs=["p", "mainp"]),
    "bss_prev":    dict(dir="bss", objs=["p_rev", "mainp"]),
    "bss_pren":    dict(dir="bss", objs=["p_ren", "mainp"]),
    "bss_big":     dict(dir="bss", objs=["big", "let", "mainbig"]),
    # 2. const data: internal-linkage const, extern const, header const
    "consts":      dict(dir="consts", objs=["a", "b", "main"]),
    "consts_icf":  dict(dir="consts", objs=["a", "b", "main"], link=["/OPT:ICF"]),
    # 3. string literals: per-file, shared (/GF), inline-only, dead-only, char arrays
    "strings":     dict(dir="strings", objs=["a", "b", "c", "main"]),
    "strings_rev": dict(dir="strings", objs=["main", "c", "b", "a"]),
    "strings_nogf": dict(dir="strings", objs=["a", "b", "c", "main"], drop_cl=["/GF"]),
    "strord_s1":   dict(dir="strord", objs=["s1", "main"]),
    "strord_s1callrev": dict(dir="strord", objs=["s1", "main_r"]),
    "strord_s3":   dict(dir="strord", objs=["s3", "main"]),
    "strord_s4":   dict(dir="strord", objs=["s4", "main"]),
    "strord_s5":   dict(dir="strord", objs=["s5", "main"]),
    "strord_s6":   dict(dir="strord", objs=["s6", "main_f"]),
    "strord_c1":   dict(dir="strord", objs=["c1", "main"]),
    "strord_c2":   dict(dir="strord", objs=["c2", "main"]),
    "strord_c3":   dict(dir="strord", objs=["c3", "main"]),
    "strord_c4":   dict(dir="strord", objs=["c4", "main"]),
    "strord_c5":   dict(dir="strord", objs=["c5", "main"]),
    "strord_c6":   dict(dir="strord", objs=["c6", "main"]),
    "strord_c7":   dict(dir="strord", objs=["c7", "main"]),
    "own":         dict(dir="own", objs=["a", "b", "main"]),
    # 4. float / double literals
    "floats":      dict(dir="floats", objs=["a", "b", "c", "main"]),
    "floats_rev":  dict(dir="floats", objs=["main", "c", "b", "a"]),
    "floats_callrev": dict(dir="floats", objs=["a", "b", "c", "main_r"]),
    "fchain":      dict(dir="fchain", objs=["a", "b", "c", "main"]),
    "fchain_rev":  dict(dir="fchain", objs=["main", "c", "b", "a"]),
    "mix":         dict(dir="mix", objs=["a", "b", "c", "main"]),
    # 5. switch jump tables
    "switch":      dict(dir="switch", objs=["a", "main"]),
    # 6. vtables
    "vtables":     dict(dir="vtables", objs=["a", "b", "main"]),
    "vtables_rev": dict(dir="vtables", objs=["main", "b", "a"]),
    # 7. dynamic initialisers
    "xcu":         dict(dir="xcu", objs=["a", "b", "c", "main"], link=["/MERGE:.CRT=.data"]),
    "xcu_rev":     dict(dir="xcu", objs=["main", "c", "b", "a"], link=["/MERGE:.CRT=.data"]),
    "xcu5":        dict(dir="xcu5", objs=["a", "b", "c", "d", "e", "main"], link=["/MERGE:.CRT=.data"]),
    "xcu5_mainfirst": dict(dir="xcu5", objs=["main_hk", "a", "b", "c", "d", "e"], link=["/MERGE:.CRT=.data"]),
    "xcu5_edyn":   dict(dir="xcu5", objs=["a", "b", "c", "d", "e_dyn", "main_ext"], link=["/MERGE:.CRT=.data"]),
    "xcu5_edyn_first": dict(dir="xcu5", objs=["e_dyn", "a", "b", "c", "d", "main_ext"], link=["/MERGE:.CRT=.data"]),
    "xcu5_edyn_opaque": dict(dir="xcu5", objs=["a", "b", "e_dyn", "c", "d", "main_ext!"], link=["/MERGE:.CRT=.data"]),
    "xcu5_callrev": dict(dir="xcu5", objs=["e", "d", "c", "b", "a", "main"], link=["/MERGE:.CRT=.data"]),
    # 8. /OPT:ICF on data
    # (consts_icf above; vtables_noicf checks that /OPT:REF alone already folds functions)
    "vtables_noicf": dict(dir="vtables", objs=["a", "b", "main"], link=["/OPT:NOICF"]),
    # 9. functions vs data inside one file: see strord_* (definition position, not reference order)
    # 10. /GL static libraries and non-/GL objects mixed with /GL objects
    "libs":        dict(dir="libs", objs=["a", "x!", "lib:rw=r1,r2", "lib!:ng=n1,n2", "main"]),
    "libs_xfirst": dict(dir="libs", objs=["x!", "a", "lib:rw=r1,r2", "lib!:ng=n1,n2", "main"]),
    "libs_xfirst_nogy": dict(dir="libs", objs=["x!", "a", "lib:rw=r1,r2", "lib!:ng=n1,n2", "main"], drop_cl=["/Gy"]),
    "align_o1":    dict(dir="libs", objs=["x!", "n1!", "n2!", "a", "lib:rw=r1,r2", "main"], drop_cl=["/O2"], cl=["/O1"]),
    "shared_xfirst": dict(dir="shared", objs=["x!", "a", "main"]),
    "shared_afirst": dict(dir="shared", objs=["a", "main", "x!"]),
    "libs_ngfirst": dict(dir="libs", objs=["lib!:ng=n1,n2", "a", "x!", "lib:rw=r1,r2", "main"]),
}


def run(tool, args):
    r = xdk.run(tool, args, capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"{tool} {' '.join(args)}\n{r.stdout}{r.stderr}")
    return r.stdout


def build(name, mode):
    e = EXPERIMENTS[name]
    src = os.path.join(HERE, e["dir"])
    out = os.path.join(OUT, name, mode)
    os.makedirs(out, exist_ok=True)
    flags = [f for f in CL_FLAGS + e.get("cl", []) if f not in e.get("drop_cl", [])]
    gl = ["/GL"] if mode == "gl" else []

    def cl(stem, use_gl):
        obj = os.path.join(out, stem + ".obj")
        run("cl", ["/nologo", "/c", *flags, *(gl if use_gl else []), f"/I{src}",
                   os.path.join(src, stem + ".cpp"), f"/Fo{obj}"])
        return obj

    support = os.path.join(out, "support.c")
    with open(support, "w") as f:
        f.write("int _fltused = 0x9875;\n"
                "typedef void (__cdecl *_PVFV)(void);\n"
                "int __cdecl atexit(_PVFV f) { return f != 0; }\n")
    support_obj = os.path.join(out, "support.obj")
    run("cl", ["/nologo", "/c", "/O2", support, f"/Fo{support_obj}"])

    inputs = []
    for item in e["objs"]:
        if item.startswith("lib"):              # lib:name=s1,s2 (/GL in gl mode) or lib!:name=... (never /GL)
            kind, _, rest = item.partition(":")
            lname, _, stems = rest.partition("=")
            lib = os.path.join(out, lname + ".lib")
            if os.path.exists(lib):
                os.remove(lib)
            run("lib", ["/nologo", f"/OUT:{lib}", *[cl(x, kind == "lib") for x in stems.split(",")]])
            inputs.append(lib)
        elif item.endswith("!"):                # x! = never /GL
            inputs.append(cl(item[:-1], False))
        else:
            inputs.append(cl(item, True))
    dll = os.path.join(out, "t.dll")
    mapf = os.path.join(out, "t.map")
    run("link", ["/nologo", *LINK_BASE, *(["/LTCG"] if gl else []), *e.get("link", []),
                 f"/MAP:{mapf}", f"/OUT:{dll}", *inputs, support_obj])
    return dll, mapf


# ---------------------------------------------------------------- PE / map parsing

class Pe:
    def __init__(self, path):
        d = self.d = open(path, "rb").read()
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        nsec = struct.unpack_from("<H", d, pe + 6)[0]
        opt = struct.unpack_from("<H", d, pe + 20)[0]
        self.base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
        reloc_rva, reloc_size = struct.unpack_from("<2I", d, pe + 24 + 96 + 5 * 8)
        sh = pe + 24 + opt
        self.sections = []
        for i in range(nsec):
            o = sh + i * 40
            name = d[o:o + 8].rstrip(b"\0").decode()
            vsz, va, rsz, raw = struct.unpack_from("<4I", d, o + 8)
            chars = struct.unpack_from("<I", d, o + 36)[0]
            self.sections.append(dict(name=name, va=va, vsize=vsz, rsize=rsz, raw=raw, chars=chars))
        self.relocs = set()
        if reloc_rva:
            o = self.rva2off(reloc_rva)
            end = o + reloc_size
            while o < end:
                page, size = struct.unpack_from("<2I", d, o)
                if size == 0:
                    break
                for j in range(8, size, 2):
                    ent = struct.unpack_from("<H", d, o + j)[0]
                    if ent >> 12 == 3:
                        self.relocs.add(page + (ent & 0xFFF))
                o += size

    def section_of(self, rva):
        for s in self.sections:
            if s["va"] <= rva < s["va"] + max(s["vsize"], s["rsize"]):
                return s
        return None

    def rva2off(self, rva):
        s = self.section_of(rva)
        return s["raw"] + rva - s["va"]

    def read(self, rva, n):
        s = self.section_of(rva)
        out = b""
        for i in range(n):
            r = rva + i
            if s and r - s["va"] < s["rsize"]:
                out += self.d[s["raw"] + r - s["va"]:s["raw"] + r - s["va"] + 1]
            else:
                out += b"\0"
        return out


def parse_map(mapf, base):
    """[(rva, name, obj, is_static)] from publics and static symbols."""
    syms, static = [], False
    for line in open(mapf, errors="replace"):
        if line.strip().startswith("Static symbols"):
            static = True
        m = re.match(r"\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)?", line)
        if m and int(m.group(1), 16) > 0:
            va = int(m.group(4), 16)
            if va >= base:
                syms.append((va - base, m.group(3), m.group(5) or "", static))
    return syms


def preview(pe, rva, size, by_rva, name):
    b = pe.read(rva, min(size, 64))
    parts = []
    if name.startswith("__real@"):
        if len(name) == 7 + 8:
            return "float %r" % struct.unpack("<f", pe.read(rva, 4))[0]
        if len(name) == 7 + 16:
            return "double %r" % struct.unpack("<d", pe.read(rva, 8))[0]
    nul = b.find(b"\0")
    if nul > 0 and all(32 <= c < 127 for c in b[:nul]) and nul >= 3:
        return repr(b[:nul].decode())
    i = 0
    while i + 4 <= len(b) and len(parts) < 10:
        if rva + i in pe.relocs:
            tgt = struct.unpack_from("<I", b, i)[0] - pe.base
            parts.append("&" + by_rva.get(tgt, f"rva_{tgt:x}"))
        else:
            parts.append("%08x" % struct.unpack_from("<I", b, i)[0])
        i += 4
    if size > len(b):
        parts.append("...")
    return " ".join(parts)


def map_sections(mapf):
    """The map's 'Start Length Name Class' table (section contributions after merging)."""
    out = []
    for line in open(mapf, errors="replace"):
        m = re.match(r"\s*([0-9a-f]{4}):([0-9a-f]{8})\s+([0-9a-f]{8})H\s+(\S+)\s+(\S+)", line)
        if m:
            out.append(f"{m.group(1)}:{m.group(2)} len={m.group(3)} {m.group(4)}")
    return out


def add_probes(pe, syms):
    """Functions named probe_<x> that compile to `mov eax, imm32; ret` label imm32 as #<x>."""
    extra = []
    for rva, name, obj, st in syms:
        m = re.search(r"probe_(\w+?)@@", name)
        if m:
            b = pe.read(rva, 6)
            if b[0] == 0xB8 and b[5] == 0xC3:
                extra.append((struct.unpack_from("<I", b, 1)[0] - pe.base, "#" + m.group(1), obj, True))
    return syms + extra


def where(pe, rva, by_rva):
    if rva in by_rva:
        return by_rva[rva]
    s = pe.section_of(rva)
    return f"{s['name']}+{rva - s['va']:x}" if s else f"rva_{rva:x}"


def layout(dll, mapf, sections, show_text):
    pe = Pe(dll)
    syms = add_probes(pe, parse_map(mapf, pe.base))
    by_rva = {}
    for rva, name, obj, st in sorted(syms, key=lambda x: x[1].startswith("#")):
        by_rva.setdefault(rva, name)
    lines = ["   map: " + " | ".join(map_sections(mapf))]
    for s in pe.sections:
        if s["name"] in (".reloc", ".edata") or (sections and s["name"] not in sections and s["name"] != ".text"):
            continue
        lo, hi = s["va"], s["va"] + max(s["vsize"], s["rsize"])
        ss = sorted({(r, n, o, st) for r, n, o, st in syms if lo <= r < hi})
        lines.append(f"== {s['name']} rva={lo:#x} vsize={s['vsize']:#x} rawsize={s['rsize']:#x}")
        if s["name"] == ".text":
            for i, (r, n, o, st) in enumerate(ss):
                nxt = ss[i + 1][0] if i + 1 < len(ss) else hi
                refs = []
                for site in sorted(x for x in pe.relocs if r <= x < nxt):
                    t = struct.unpack("<I", pe.read(site, 4))[0] - pe.base
                    refs.append(("code:" if lo <= t < hi else "") + where(pe, t, by_rva))
                if show_text or refs:
                    lines.append(f"   .text+{r - lo:04x} {nxt - r:5x}  {n}  [{o}]  refs: {' '.join(refs)}")
                else:
                    lines.append(f"   .text+{r - lo:04x} {nxt - r:5x}  {n}  [{o}]")
            continue
        cur = lo
        for i, (r, n, o, st) in enumerate(ss):
            if r > cur:
                lines.append(f"   {s['name']}+{cur - lo:04x} {r - cur:5x}  <anon>  {preview(pe, cur, r - cur, by_rva, '')}")
            nxt = ss[i + 1][0] if i + 1 < len(ss) else hi
            if nxt == r:
                continue
            lines.append(f"   {s['name']}+{r - lo:04x} {nxt - r:5x}  {by_rva.get(r, n)}  [{o}]  "
                         f"{preview(pe, r, nxt - r, by_rva, n)}")
            cur = nxt
        if not ss and s["rsize"]:
            lines.append(f"   <anon> {preview(pe, lo, s['rsize'], by_rva, '')}")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("exps", nargs="*")
    ap.add_argument("--sections", default="")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--show-text", action="store_true", help="one line per .text symbol")
    a = ap.parse_args()
    if a.list:
        for k, v in EXPERIMENTS.items():
            print(k, v)
        return
    secs = [s for s in a.sections.split(",") if s]
    todo = []
    for x in a.exps or EXPERIMENTS:
        name, _, mode = x.partition(":")
        for m in ([mode] if mode else ["gl", "nogl"]):
            todo.append((name, m))
    for name, m in todo:
        dll, mapf = build(name, m)
        print(f"######## {name} [{m}]  link order: {EXPERIMENTS[name]}")
        print(layout(dll, mapf, secs, a.show_text))
        print()


if __name__ == "__main__":
    main()
