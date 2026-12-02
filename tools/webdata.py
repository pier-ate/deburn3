"""deburn3 web build, link step (tools/webbuild.py --link; docs/research/pc-port-web.md).

Generates for the wasm objects what the native build gets from MSVC-specific files, then links with emcc:
- build/web/gen/xboxrange.s: the Xbox data range 0x2CC000..0x76C000 as the FIRST data segment of the module (linked
  first, --global-base 0x2CC000), with every game global of the native build's absolute-symbol list
  (build/port/data/portdata_abs.asm, MSVC EQU) as a label at its Xbox address. wasm-ld has no absolute symbols
  (`.set sym, 0x..` is rejected: "absolute addressing not supported"), but labels inside one segment at fixed
  offsets give the same result: all names of an object share the XBE's storage. MSVC data names are translated to
  the Itanium ones (`?g_x@@3HA` -> g_x, `?m_x@CFoo@@2HA` -> _ZN4CFoo3m_xE, `_cname` -> cname).
- build/web/gen/portcode.s + portcode_web.cpp: tools/portcode.py's table (XBE code address -> the port's function)
  bound against the wasm objects' symbols (names demangled with llvm-cxxfilt, matched by qualified name as
  portcode.py does with dumpbin), each function referenced with its exact wasm signature (`.functype`, read from
  the defining object by tools/wasmobj.py: a mismatched one would make wasm-ld insert a trapping stub), traps for the
  rest; the names / leaves / not-pointer tables are portcode_alt.cpp's (its /alternatename lines dropped).
- build/web/gen/datatraps.s: a zeroed 64 KB block for every data symbol nothing defines (porttraps.cpp's data part).
  Undefined functions are left to Emscripten (-sERROR_ON_UNDEFINED_SYMBOLS=0): a call aborts naming the function.
"""
import collections
import concurrent.futures
import glob
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import portcode  # noqa: E402
import wasmobj  # noqa: E402
import webbuild  # noqa: E402

ROOT = webbuild.ROOT
GEN = webbuild.GEN
DATA = os.path.join(ROOT, "build", "port", "data")
XBOX_LO, XBOX_HI = 0x2CC000, 0x76C000
MEMORY = 256 * 1024 * 1024     # fixed: every address stays below 0x10000000 (port/web/include/port/contiguous.h)


def itanium_data(msvc):
    """The Itanium name of a data symbol from its MSVC decorated name, or None (templates, anonymous namespaces)."""
    if not msvc.startswith("?"):
        return msvc[1:] if msvc.startswith("_") else msvc            # C: _name
    m = re.match(r"\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@[0-9]", msvc)
    if not m:
        return None
    name = m.group(1)
    scopes = [s for s in m.group(2).split("@") if s]
    if not scopes:
        return name
    parts = list(reversed(scopes)) + [name]
    return "_ZN" + "".join(f"{len(p)}{p}" for p in parts) + "E"


def read_objects(objs, jobs):
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        return dict(zip(objs, ex.map(wasmobj.read, objs)))


def write_xboxrange(defined_data):
    """xboxrange.s; returns (labels, skipped)."""
    syms = []
    for line in open(os.path.join(DATA, "portdata_abs.asm"), encoding="utf-8", errors="replace"):
        m = re.match(r"^(\S+) EQU 0([0-9A-Fa-f]+)h", line.strip())
        if m:
            syms.append((int(m.group(2), 16), m.group(1)))
    # port/ declarations the native generator also makes absolute (portdata.py port_declarations) are in the list
    labels = {}
    skipped = []
    for addr, msvc in syms:
        it = itanium_data(msvc)
        if not it:
            skipped.append((msvc, "untranslatable"))
            continue
        if not XBOX_LO <= addr < XBOX_HI:
            skipped.append((msvc, "outside the range"))
            continue
        if it in defined_data:
            skipped.append((msvc, "defined by " + defined_data[it]))
            continue
        if it in labels and labels[it] != addr:
            skipped.append((msvc, f"{it} also at {labels[it]:#x}"))
            continue
        labels[it] = addr
    # src/'s data aliases (`#pragma comment(linker, "/alternatename:A=B")`, MSVC only): A at B's address
    for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        for a, b in re.findall(r'/alternatename:(\S+?)=(\S+?)"', open(p, encoding="utf-8", errors="replace").read()):
            ia, ib = itanium_data(a), itanium_data(b)
            if "@@3" in a and ia and ib in labels and ia not in defined_data:
                labels[ia] = labels[ib]
    out = ["# tools/webdata.py: the Xbox data range with the game's globals at their Xbox addresses (generated)",
           '\t.section\t.rodata.0xboxrange,"",@', "\t.globl\txbox_range_lo", "\t.p2align\t12", "xbox_range_lo:"]
    at = XBOX_LO
    for it, addr in sorted(labels.items(), key=lambda kv: (kv[1], kv[0])):
        if addr > at:
            out.append(f"\t.skip\t{addr - at}")
            at = addr
        out += [f"\t.globl\t{it}", f"{it}:", f"\t.size\t{it}, 1"]
    if XBOX_HI > at:
        out.append(f"\t.skip\t{XBOX_HI - at}")
    out.append(f"\t.size\txbox_range_lo, {XBOX_HI - XBOX_LO}")
    with open(os.path.join(GEN, "xboxrange.s"), "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
    return labels, skipped


def demangle(names):
    names = list(names)
    exe = os.path.join(webbuild.EMSDK, "upstream", "bin", "llvm-cxxfilt.exe")
    r = subprocess.run([exe], input="\n".join(names), capture_output=True, text=True, timeout=600)
    out = r.stdout.split("\n")
    return dict(zip(names, out))


def qual_name(sym, dem):
    if not sym.startswith("_Z"):
        return sym
    q = portcode.qual_name(sym, dem)
    return q


def write_codetable(objinfo):
    """portcode.s + portcode_web.cpp; returns a summary."""
    # defined functions per object
    by_name = collections.defaultdict(list)        # qualified name -> [(obj, symbol, sig)]
    sig_of = {}
    allnames = set()
    for obj, info in objinfo.items():
        for name, (sig, flags, defined) in info["funcs"].items():
            if defined and not flags & wasmobj.BINDING_LOCAL:
                allnames.add(name)
    dem = demangle(sorted(allnames))
    for obj, info in objinfo.items():
        base = os.path.basename(obj)[:-2].lower() + ".obj"
        for name, (sig, flags, defined) in info["funcs"].items():
            if not defined:
                continue
            local = bool(flags & wasmobj.BINDING_LOCAL)
            q = qual_name(name, dem.get(name, name)) if not local else None
            if q:
                by_name[q].append((base, name, "Static" if local else "External"))
                sig_of.setdefault(name, sig)
    targets = portcode.code_targets()
    bound, why = {}, collections.Counter()
    for va, name, obj, kind in portcode.annotations():
        if va not in targets or va in bound:
            continue
        cands = by_name.get(name, [])
        own = [c for c in cands if c[0] == obj]
        pick = own or cands
        ext = sorted({c[1] for c in pick if c[2] == "External"})
        if len(ext) == 1:
            bound[va] = (ext[0], kind)
        elif len(ext) > 1:
            why["ambiguous"] += 1
        else:
            why["no symbol"] += 1
    # (wb4) __fastcall functions with a dummy EDX parameter (`F(T *self, int, float dt)`): on x86 they are thiscall-
    # compatible (this in ECX, EDX unused, the rest on the stack), and the XBE's vtables / callbacks call them that way
    # (EntityBankUpdate's `slot->Update(dt)` -> Mvp_PlayerCarUpdate_117870). WebAssembly has no registers: the caller's
    # dt landed in the dummy and the real parameter read 0 (the player car's physics step ran with dt = 0: 0 * inf =
    # NaN in CPlayerCar_TyreBicycle at the first race step). The table holds a thunk without the dummy instead.
    fastcall = set()
    asm = os.path.join(DATA, "portcode.asm")
    if os.path.exists(asm):
        atext = open(asm, encoding="utf-8", errors="replace").read()
        fastcall = set(re.findall(r"\?([A-Za-z_]\w*)@@YI", atext)) | set(re.findall(r"\B@([A-Za-z_]\w*)@\d+\b", atext))
    edx_thunks = {}
    rows = []
    traps = []
    for va in sorted(targets):
        if va in bound:
            sym, kind = bound[va]
            q = qual_name(sym, dem.get(sym, sym))
            if q in fastcall and len(parse_sig(sig_of[sym])[0]) >= 2:
                edx_thunks[sym] = sym + "__web_noedx"
                sym = edx_thunks[sym]
            rows.append((va, sym, kind))
        else:
            kind = 4 if portcode.RW[0] <= va < portcode.RW[1] else 3 if va < portcode.RW[0] else 5
            rows.append((va, f"pct_{va:06X}", kind))
            traps.append(va)
    s = ["# tools/webdata.py: XBE code pointers -> port functions for the wasm build (generated)"]
    thunk_of = {t: f for f, t in edx_thunks.items()}
    for sym in sorted({sym for _, sym, k in rows if k in (1, 2)} - set(thunk_of)):
        s.append(f"\t.functype\t{sym} {sig_of[sym]}")
    for f, t in sorted(edx_thunks.items()):
        params, results = parse_sig(sig_of[f])
        tsig = f"({', '.join(params[:1] + params[2:])}) -> ({', '.join(results)})"
        s += [f"\t.functype\t{f} {sig_of[f]}", f'\t.section\t.text.{t},"",@', f"\t.globl\t{t}",
              f"\t.type\t{t},@function", f"{t}:", f"\t.functype\t{t} {tsig}", "\tlocal.get\t0",
              f"\t{ZERO[params[1]]}"] + [f"\tlocal.get\t{k - 1}" for k in range(2, len(params))] + \
             [f"\tcall\t{f}", "\tend_function"]
    for va in traps:
        s.append(f"\t.functype\tpct_{va:06X} () -> ()")
    s += ['\t.section\t.rodata.b3portcode,"",@', "\t.globl\tg_portCodeCount", "\t.p2align\t2", "g_portCodeCount:",
          f"\t.int32\t{len(rows)}", "\t.size\tg_portCodeCount, 4", "\t.globl\tg_portCodeTable", "\t.p2align\t2",
          "g_portCodeTable:"]
    for va, sym, kind in rows:
        s += [f"\t.int32\t{va:#x}", f"\t.int32\t{sym}", f"\t.int32\t{kind}"]
    s.append(f"\t.size\tg_portCodeTable, {12 * len(rows)}")
    with open(os.path.join(GEN, "portcode.s"), "w", encoding="utf-8") as f:
        f.write("\n".join(s) + "\n")
    # the trap thunks and portcode_alt.cpp's tables
    c = ["// tools/webdata.py: trap thunks of the code table and portcode_alt.cpp's tables (generated)",
         'extern "C" void PortCodeTrap(unsigned va);']
    for va in traps:
        c.append(f'extern "C" void pct_{va:06X}(void) {{ PortCodeTrap({va:#x}u); }}')
    alt = open(os.path.join(DATA, "portcode_alt.cpp"), encoding="utf-8", errors="replace").read()
    c += [ln for ln in alt.split("\n") if not ln.startswith("#pragma comment")]
    with open(os.path.join(GEN, "portcode_web.cpp"), "w", encoding="utf-8") as f:
        f.write("\n".join(c) + "\n")
    kinds = collections.Counter(k for _, _, k in rows)
    return f"code table: {len(rows)} targets, src {kinds[1]}, port {kinds[2]}, traps {len(traps)}, " \
        f"fastcall EDX thunks {len(edx_thunks)} ({', '.join(sorted(edx_thunks))}); unbound: " + \
        ", ".join(f"{k} {n}" for k, n in why.items())


def write_datatraps(names):
    out = ["# tools/webdata.py: a zeroed 64 KB block for each data symbol nothing defines (generated)"]
    for k, n in enumerate(sorted(names)):
        out += [f'\t.section\t.bss.trap{k},"",@', f"\t.globl\t{n}", "\t.p2align\t4", f"{n}:", "\t.skip\t65536",
                f"\t.size\t{n}, 65536"]
    with open(os.path.join(GEN, "datatraps.s"), "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")


RENAMES = os.path.join(GEN, "renames.json")
ZERO = {"i32": "i32.const 0", "i64": "i64.const 0", "f32": "f32.const 0", "f64": "f64.const 0"}
CONVERT = {("i32", "i64"): "i64.extend_i32_u", ("i64", "i32"): "i32.wrap_i64", ("f32", "f64"): "f64.promote_f32",
           ("f64", "f32"): "f32.demote_f64"}


def load_renames():
    import json
    if os.path.exists(RENAMES):
        with open(RENAMES, encoding="utf-8") as f:
            return json.load(f)
    return {}


def parse_sig(sig):
    m = re.match(r"\((.*)\) -> \((.*)\)", sig)
    return [t for t in m.group(1).split(", ") if t], [t for t in m.group(2).split(", ") if t]


def signature_renames(objinfo):
    """{object name: {function: (its signature there, the definition's)}} for every C function an object declares
    with another WebAssembly signature than the defining object's (the game's headers and the EA SDK's own
    decompilation disagree on void / int returns and argument lists: 27 functions). x86 calls such a function
    anyway; wasm-ld would put a trapping stub in its place. Each such object is compiled again with
    `-D<name>=<name>__web_<object>` (tools/webbuild.py reads renames.json) and calls an adapter with its own signature
    that calls the real function (adapters.s: arguments converted, dropped or zero-filled, the result dropped or 0)."""
    defs = {}
    for o, info in objinfo.items():
        for name, (sig, flags, defined) in info["funcs"].items():
            if defined and not flags & wasmobj.BINDING_LOCAL and not name.startswith("_Z"):
                defs.setdefault(name, sig)
    out = {}
    for o, info in objinfo.items():
        objname = os.path.basename(o)[:-2]
        for name, (sig, flags, defined) in info["funcs"].items():
            if defined or name not in defs or name.startswith("_Z") or "__web_" in name:
                continue
            if sig != defs[name]:
                out.setdefault(objname, {})[name] = (sig, defs[name])
    return out


def write_adapters(renames):
    s = ["# tools/webdata.py: signature adapters (signature_renames; generated)"]
    seen = set()
    for objname, funcs in sorted(renames.items()):
        for name, (sig, dsig) in sorted(funcs.items()):
            a = f"{name}__web_{objname}"
            if a in seen:
                continue
            seen.add(a)
            (pa, ra), (pd, rd) = parse_sig(sig), parse_sig(dsig)
            body = []
            for i, t in enumerate(pd):
                if i < len(pa):
                    body.append(f"\tlocal.get\t{i}")
                    if pa[i] != t:
                        body.append("\t" + CONVERT[(pa[i], t)])
                else:
                    body.append("\t" + ZERO[t])
            body.append(f"\tcall\t{name}")
            if rd and not ra:
                body.append("\tdrop")
            elif ra and not rd:
                body.append("\t" + ZERO[ra[0]])
            elif ra and rd and ra[0] != rd[0]:
                body.append("\t" + CONVERT[(rd[0], ra[0])])
            s += [f"\t.functype\t{name} {dsig}", f'\t.section\t.text.{a},"",@', f"\t.globl\t{a}",
                  f"\t.type\t{a},@function", f"{a}:", f"\t.functype\t{a} {sig}", *body, "\tend_function"]
    with open(os.path.join(GEN, "adapters.s"), "w", encoding="utf-8") as f:
        f.write("\n".join(s) + "\n")
    return len(seen)


def assemble(src, obj):
    cmd = [webbuild.clang(), *webbuild.base_cflags(), "-pthread", "-c", src, "-o", obj]
    if src.endswith(".cpp"):
        cmd[1:1] = ["-x", "c++", "-std=gnu++17", "-O1", "-w"]
    r = subprocess.run(cmd, env=webbuild.emenv(), capture_output=True, text=True, timeout=600)
    if r.returncode != 0:
        print(r.stdout + r.stderr)
    return r.returncode == 0


LINK_FLAGS = [
    "-pthread", "-sPROXY_TO_PTHREAD=1", "-sPTHREAD_POOL_SIZE=8", "-sEXIT_RUNTIME=1",
    "-sENVIRONMENT=node", "-sNODERAWFS=1",
    f"-sINITIAL_MEMORY={MEMORY}", "-sALLOW_MEMORY_GROWTH=0",
    f"-sGLOBAL_BASE={XBOX_LO}", "-sSTACK_SIZE=4MB", "-sDEFAULT_PTHREAD_STACK_SIZE=2MB",
    "-sERROR_ON_UNDEFINED_SYMBOLS=0", "-sWARN_ON_UNDEFINED_SYMBOLS=1", "-Wl,--error-limit=0", "-Wl,--no-demangle",
    "--profiling-funcs", "-fno-exceptions",
    # calls through function pointers whose type differs from the function's (the matched source's casts: the
    # vector constructor iterator's member pointer to a `this`-returning function, tables typed void (*)(void *),
    # ..): a WebAssembly call_indirect traps on any signature difference, x86 does not care
    "-sEMULATE_FUNCTION_POINTER_CASTS=1",
    # SDL3 through Emscripten's port (file helpers in port/platform/gamefolder.cpp; later input and audio)
    "-sUSE_SDL=3",
    # the host's environment variables (B3_*) for getenv
    "--pre-js", os.path.join(ROOT, "port", "web", "shell", "node_env.js"),
    # the browser's file layer (port/web/platform/browserfs.cpp: synchronous HTTP, saves; inert under Node)
    "--js-library", os.path.join(ROOT, "port", "web", "shell", "browserio.js"),
    "--js-library", os.path.join(ROOT, "port", "web", "shell", "webaudio.js"),
    "-Wl,--wrap=fopen", "-Wl,--wrap=fclose",
]

BROWSER = False        # set by tools/webbuild.py --browser (docs/research/pc-port-web.md "Browser shell")
# the page build: the same module for a browser tab. NODERAWFS and the Node environment go; the WebGPU backend's
# requirements (docs/research/pc-port-web.md "What the page and the build must provide"); the game's own thread runs on
# a worker, the render thread is one more.
BROWSER_REPLACE = {
    "-sENVIRONMENT=node": "-sENVIRONMENT=web,worker",
    "-sPTHREAD_POOL_SIZE=8": "-sPTHREAD_POOL_SIZE=16",
    os.path.join(ROOT, "port", "web", "shell", "node_env.js"): os.path.join(ROOT, "port", "web", "shell",
                                                                              "browser_env.js"),
}
BROWSER_DROP_FLAGS = {"-sNODERAWFS=1"}
BROWSER_FLAGS = ["--use-port=emdawnwebgpu", "-sOFFSCREENCANVAS_SUPPORT=1", "-sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE=$GL",
                 "-sEXPORTED_FUNCTIONS=_main,_b3_wgpu_set_output_size,_b3_web_pad,_b3_wgpu_frames",
                 "-sEXPORTED_RUNTIME_METHODS=ENV,FS"]


def link_flags():
    # (wb4) $B3_WEB_LDFLAGS: extra link flags for a debug build (instrumented builds put more functions in the table:
    # -sBINARYEN_EXTRA_PASSES=--pass-arg=max-func-params@24 for fpcast-emu)
    extra = os.environ.get("B3_WEB_LDFLAGS", "").split()
    if not BROWSER:
        return list(LINK_FLAGS) + extra
    return [BROWSER_REPLACE.get(f, f) for f in LINK_FLAGS if f not in BROWSER_DROP_FLAGS] + BROWSER_FLAGS + extra


def emlink(objs, out_js, log):
    rsp = os.path.join(webbuild.WEB, "link_browser.rsp" if BROWSER else "link.rsp")
    with open(rsp, "w") as f:
        f.write("\n".join('"%s"' % o.replace("\\", "/") for o in objs))
    empp = [webbuild.emsdk_python(), os.path.join(webbuild.EMSDK, "upstream", "emscripten", "em++.py")]   # libc++
    os.makedirs(os.path.dirname(out_js), exist_ok=True)
    cmd = empp + [webbuild.OPT, *link_flags(), f"-Wl,--Map={out_js[:-3]}.map", "-o", out_js, "@" + rsp]
    r = subprocess.run(cmd, env=webbuild.emenv(), capture_output=True, text=True, timeout=1800)
    text = r.stdout + r.stderr
    with open(log, "w", encoding="utf-8") as f:
        f.write(text)
    return r.returncode == 0, text


UNDEF_RE = re.compile(r"undefined symbol: (\S+)")
UNDEF_OBJ_RE = re.compile(r"error: (\S+?\.o): undefined symbol: (\S+)")
VT_HEAD_RE = re.compile(r"^Vtable for '(.+)' \((\d+) entries\)\.$")
VT_ENTRY_RE = re.compile(r"^\s*(\d+) \| (.*)$")


def vtable_layouts(unit_objs):
    """{class: [entry text]} from clang's -fdump-vtable-layouts of the src units behind `unit_objs` (object names)."""
    import portbuild
    out = {}
    for objname in sorted(unit_objs):
        rel = objname.replace("__", "/") + ".cpp"
        if not os.path.exists(os.path.join(ROOT, "src", rel)):
            print(f"  vtables: no src unit for {objname}")
            continue
        p, n, e = webbuild.src_unit(rel)
        tmp = os.path.join(GEN, "vtdump.o")
        cmd = [webbuild.clang(), *webbuild.base_cflags(), *webbuild.COMMON, *webbuild.SRC_FLAGS,
               *webbuild.include_flags(False), *e, "-O0", "-c", "-o", tmp, "-Xclang", "-fdump-vtable-layouts", p]
        r = subprocess.run(cmd, env=webbuild.emenv(), capture_output=True, text=True, encoding="utf-8",
                           errors="replace", timeout=600)
        cls, entries = None, []
        for ln in r.stdout.split("\n"):
            m = VT_HEAD_RE.match(ln)
            if m:
                cls, entries = m.group(1), []
                out.setdefault(cls, entries)
                continue
            if not ln.strip():
                cls = None
                continue
            if cls and out.get(cls) is entries:
                m = VT_ENTRY_RE.match(ln)
                if m:
                    entries.append(m.group(2).strip())
    return out


def write_vtables(missing, objinfo, layouts):
    """vtables.s: the Itanium vtables nothing emits. Clang emits a class's vtable only beside its key function (the
    first virtual function not defined inline); for a class whose key function is not decompiled yet, no object has
    it (MSVC emits vtables wherever they are used, with traps for the missing functions). Entries: offset-to-top /
    RTTI words (0: -fno-rtti), defined functions by their mangled names, trap thunks for the rest."""
    dem_to_sym, sig_of = {}, {}
    names = set()
    for info in objinfo.values():
        for name, (sig, flags, defined) in info["funcs"].items():
            if defined and not flags & wasmobj.BINDING_LOCAL:
                names.add(name)
                sig_of.setdefault(name, sig)
    for sym, d in demangle(sorted(names)).items():
        dem_to_sym.setdefault(d.strip(), sym)
    dem = demangle(missing)
    s = ["# tools/webdata.py: vtables of classes whose key function is not decompiled (generated)"]
    c = ['extern "C" void PortVtableTrap(const char *slot);']
    refs, traps = set(), []
    body = []
    done = 0
    for vt in sorted(missing):
        cls = dem.get(vt, "").replace("vtable for ", "").strip()
        entries = layouts.get(cls)
        if entries is None:
            print(f"  vtables: no layout for {cls} ({vt}): left as a data trap")
            continue
        body += [f'\t.section\t.rodata.{vt},"",@', f"\t.globl\t{vt}", "\t.weak\t" + vt, "\t.p2align\t2", f"{vt}:"]
        for e in entries:
            m = re.match(r"^(offset_to_top|vcall_offset|vbase_offset) \((-?\d+)\)$", e)
            if m:
                body.append(f"\t.int32\t{int(m.group(2))}")
                continue
            if e.endswith(" RTTI"):
                body.append("\t.int32\t0")
                continue
            text = re.sub(r"\s*\[(pure|deleted)\]$", "", e)
            sym = None
            for k in range(len(text)):
                if text[k] in " *&" and text[k + 1:] in dem_to_sym:
                    sym = dem_to_sym[text[k + 1:]]
                    break
            if sym is None and text in dem_to_sym:
                sym = dem_to_sym[text]
            if sym:
                refs.add(sym)
                body.append(f"\t.int32\t{sym}")
            else:
                t = f"pvt_{len(traps)}"
                traps.append((t, text))
                body.append(f"\t.int32\t{t}")
        body.append(f"\t.size\t{vt}, {4 * len(entries)}")
        done += 1
    for sym in sorted(refs):
        s.append(f"\t.functype\t{sym} {sig_of[sym]}")
    for t, text in traps:
        s.append(f"\t.functype\t{t} () -> ()")
        esc = text.replace("\\", "\\\\").replace('"', '\\"')
        c.append(f'extern "C" void {t}(void) {{ PortVtableTrap("{esc}"); }}')
    with open(os.path.join(GEN, "vtables.s"), "w", encoding="utf-8") as f:
        f.write("\n".join(s + body) + "\n")
    with open(os.path.join(GEN, "vtables_traps.cpp"), "w", encoding="utf-8") as f:
        f.write("\n".join(c) + "\n")
    print(f"vtables: {done} of {len(missing)} generated, {len(traps)} slots trap (build/web/gen/vtables.s)")
    return done


def link(objs, jobs):
    """Returns True (linked), False (failed) or "recompile" (new signature renames: compile again, then link)."""
    import json
    os.makedirs(GEN, exist_ok=True)
    objinfo = read_objects(objs, jobs)
    renames = signature_renames(objinfo)
    old = load_renames()
    flat = {o: {n: f"{n}__web_{o}" for n in fs} for o, fs in renames.items()}
    merged = {o: dict(v) for o, v in old.items()}
    for o, fs in flat.items():
        merged.setdefault(o, {}).update(fs)
    if merged != old:
        with open(RENAMES, "w", encoding="utf-8") as f:
            json.dump(merged, f, indent=1, sort_keys=True)
        print(f"signature renames: {sum(len(v) for v in flat.values())} in {len(flat)} objects: recompiling them")
        return "recompile"
    # the adapters for every rename in force (the renamed objects no longer show the mismatch themselves)
    adapt = {}
    for o, fs in merged.items():
        for n, a in fs.items():
            p = os.path.join(webbuild.OBJ, o + ".o")
            info = objinfo.get(p) or wasmobj.read(p)
            ent = info["funcs"].get(a)
            defsig = next((i["funcs"][n][0] for i in objinfo.values() if n in i["funcs"] and i["funcs"][n][2]), None)
            if ent and defsig:
                adapt.setdefault(o, {})[n] = (ent[0], defsig)
    n_adapt = write_adapters(adapt)
    defined_data = {}
    for o, info in objinfo.items():
        for n, (flags, defined, size) in info["data"].items():
            if defined and not flags & wasmobj.BINDING_LOCAL:
                defined_data.setdefault(n, os.path.basename(o))
    labels, skipped = write_xboxrange(defined_data)
    print(f"xbox range: {len(labels)} game globals at their Xbox addresses; {len(skipped)} skipped "
          f"(build/web/gen/xboxrange_skipped.tsv)")
    with open(os.path.join(GEN, "xboxrange_skipped.tsv"), "w", encoding="utf-8") as f:
        f.writelines(f"{a}\t{b}\n" for a, b in skipped)
    print(write_codetable(objinfo))
    print(f"signature adapters: {n_adapt} (build/web/gen/adapters.s)")
    gen_objs = []
    for src in ("xboxrange.s", "portcode.s", "portcode_web.cpp", "adapters.s"):
        o = os.path.join(GEN, os.path.splitext(src)[0] + ".gen.o")
        if not assemble(os.path.join(GEN, src), o):
            return False
        gen_objs.append(o)
    # data symbols nothing defines -> data traps. Only what the linker reports: a name the libraries define (stderr,
    # errno, ..) must not get a trap, which would take its place (a first build did that to stderr)
    data_refs = set()
    for o, info in objinfo.items():
        for n, (flags, defined, size) in info["data"].items():
            if not defined:
                data_refs.add(n)
    out_js = os.path.join(webbuild.SITE, "deburn3.js") if BROWSER else os.path.join(webbuild.WEB, "deburn3.js")
    link_log = os.path.join(webbuild.WEB, "link_browser.log" if BROWSER else "link.log")
    # the Xbox range must be the first data segment: its object goes first
    ok, text = emlink([gen_objs[0]] + objs + gen_objs[1:], out_js, link_log)
    undef = {n for n in UNDEF_RE.findall(text) if n in data_refs}
    vts = {n for n in undef if n.startswith("_ZTV")}
    if vts:
        users = {os.path.basename(o)[:-2] for o, n in UNDEF_OBJ_RE.findall(text) if n in vts}
        if write_vtables(vts, objinfo, vtable_layouts(users)):
            for src in ("vtables.s", "vtables_traps.cpp"):
                o = os.path.join(GEN, os.path.splitext(src)[0] + ".gen.o")
                if not assemble(os.path.join(GEN, src), o):
                    return False
                gen_objs.append(o)
            ok, text = emlink([gen_objs[0]] + objs + gen_objs[1:], out_js, link_log)
            undef ={n for n in UNDEF_RE.findall(text) if n in data_refs}
    if undef:
        write_datatraps(undef)
        o = os.path.join(GEN, "datatraps.gen.o")
        if not assemble(os.path.join(GEN, "datatraps.s"), o):
            return False
        gen_objs.append(o)
        print(f"data traps: {len(undef)} (build/web/gen/datatraps.s)")
        ok, text = emlink([gen_objs[0]] + objs + gen_objs[1:], out_js, link_log)
    und =sorted(set(UNDEF_RE.findall(text)))
    mism = sorted(set(re.findall(r"function signature mismatch: (\S+)", text)))
    print(f"link: {'OK' if ok else 'FAILED'}; {len(und)} undefined symbols (JS stubs that abort when called), "
          f"{len(mism)} signature mismatches (build/web/link.log)")
    for m in mism[:30]:
        print("  signature mismatch:", m)
    if ok:
        mp = open(out_js[:-3] + ".map", encoding="utf-8", errors="replace").read()
        m = re.search(r"^\s*([0-9a-f]+)\s+\S+\s+\S+\s+\S*xboxrange\.gen\.o:\(\.rodata\.0xboxrange\)", mp, re.M)
        at = int(m.group(1), 16) if m else None
        print(f"xbox range segment at {at:#x}" if at is not None else "xbox range segment: not found in the map",
              "(must be 0x2cc000)" if at != XBOX_LO else "")
        if at != XBOX_LO:
            return False
    return ok
