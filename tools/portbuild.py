"""PC-port build census: compile every src/ TU for Win32 x86 with a modern MSVC against port/include shims.

usage: python tools/portbuild.py [--jobs 8] [--cl clang|msvc] [--link] [filter-substr ..]
       --link: link every object into build/port/deburn3.exe and tally the unresolved symbols by owner
       (game = a function not decompiled yet, xbox-api / renderware / ea-online = port layers to write)
       -> build/reports/portlink.tsv
       --data: also generate the data definitions (tools/portdata.py, from the first link's log) and link again
       (build/port/link2.log; the report then describes the second link)
       Linking fetches the third-party dependencies first (tools/portdeps.py: Vulkan headers, volk, SDL3, DXC into
       build/port/deps/), adds their include paths to port/ sources only, links SDL3.lib delay-loaded, and copies
       SDL3.dll and dxc.exe (+ its DLLs) next to build/port/deburn3.exe. It also builds b3wma.dll (FFmpeg's WMA v2
       decoder, portdeps.build_wma) and b3xmv.dll (FFmpeg's WMV2 decoder for the XMV movies, portdeps.build_xmv),
       delay-loaded and copied next to the exe the same way.
       --noasm (or B3_PORT_NOASM=1): the no-asm configuration (tools/portnoasm.py; pc-port.md "No-asm build"):
       every inline-asm site replaced by C, headers from build/port/xinc_noasm/, objects in build/port/obj_noasm/,
       reports portbuild_noasm*.tsv; with --link / --data it links build/port/deburn3_noasm.exe (or $B3_PORT_EXE)
       from the default build's generated build/port/data (run a default --data build of the same tree first).

- No game file is needed: what the build has to know about the game's program is in config/ as lists of addresses
  (tools/portpointers.py). With orig/default.xbe there, tools/portdatacheck.py compares the exe's data with it at the end.
- Compiler: Visual Studio 2022's x86 cl.exe (default) or clang-cl -m32, found through vswhere. Never the XDK's.
- Include order: port/include (Xbox shim headers: xtl.h, xgraphics.h, xgmath.h, d3dx8math.h, xmv.h, winsockx.h),
  include/, then the Windows SDK. sdk/ is never on the path: the port must build without the XDK.
- The port is a separate code path (user rule, 2026-11-23): src/ and include/ are compiled exactly as they are, with
  no port define to switch on. Port code lives under port/. A matched TU that cannot build for the PC unchanged gets
  a whole-file replacement at port/src/<same path>, which this tool compiles instead (status column says so).
- RenderWare's graphics half (src/renderware/ without audio/) is C: compiled as C from a copy (renderware_text()) in which
  the globals that the game's code uses too are declarations, bound to their Xbox addresses. What a PC does otherwise is in
  partial overrides, port/src/renderware/<same path>.
- Objects go to build/port/obj/ (never src/); compile only, no link yet.

Writes build/reports/portbuild.tsv (tu, status, errors, first error) and portbuild_idents.tsv (undeclared /
unknown identifiers and missing headers by how many TUs hit them: the shim to-do list) and prints totals.
"""
import collections
import concurrent.futures
import csv
import glob
import os
import re
import shutil
import subprocess
import sys

import portdeps
import portnoasm
import repo_paths

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OBJ = os.path.join(ROOT, "build", "port", "obj")
OUT = os.path.join(ROOT, "build", "reports")
# The no-asm configuration (--noasm or B3_PORT_NOASM=1; docs/research/pc-port.md "No-asm build"): every inline-asm
# site replaced by C (tools/portnoasm.py), headers from build/port/xinc_noasm/, its own xsrc / obj folders, and a
# link that reuses the default build's generated data sources (build/port/data). Set in main().
NOASM = False

FLAGS = ["/nologo", "/c", "/TP", "/std:c++14", "/permissive", "/Zc:forScope-", "/Zc:wchar_t-", "/W0", "/O1", "/Oy-", "/arch:AVX",
         "/EHs-c-", "/bigobj", "/diagnostics:classic", "/errorReport:none",
         "/DWIN32_LEAN_AND_MEAN", "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS",
         "/D_CRT_NONSTDC_NO_DEPRECATE"]

# RenderWare's C files: no C++ switches, /O2 as in the original, and a call of a function without a declaration is an error
C_FLAGS = ["/TC" if f == "/TP" else "/O2" if f == "/O1" else f for f in FLAGS
           if not f.startswith(("/std:", "/permissive", "/Zc:", "/EH"))] + ["/we4013"]


def flags_for(rel):
    return C_FLAGS if rel.endswith(".c") else FLAGS


def stem(rel):
    """an object's name without extension, from a path below src/"""
    return os.path.splitext(rel)[0].replace("/", "__")


ERR_RE = re.compile(r"^(.*?)\((\d+)\)\s*:\s*(?:fatal )?error (C\d+):\s*(.*)$")
IDENT_RES = [
    (re.compile(r"'([^']+)': undeclared identifier"), "undeclared"),
    (re.compile(r"'([^']+)': identifier not found"), "undeclared"),
    (re.compile(r"'([^']+)': is not a member of"), "not-member"),
    (re.compile(r"Cannot open include file: '([^']+)'"), "header"),
    (re.compile(r"syntax error: identifier '([^']+)'"), "type"),
    (re.compile(r"'([^']+)': unknown override specifier"), "type"),
    (re.compile(r"missing type specifier"), "type?"),
]


def find_vs():
    vswhere = r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
    path = subprocess.run([vswhere, "-latest", "-property", "installationPath"], capture_output=True,
                          text=True).stdout.strip()
    msvc = sorted(glob.glob(os.path.join(path, "VC", "Tools", "MSVC", "*")))[-1]
    kits = r"C:\Program Files (x86)\Windows Kits\10"
    kver = sorted(os.listdir(os.path.join(kits, "Include")))[-1]
    env = dict(os.environ)
    env["INCLUDE"] = ";".join([os.path.join(ROOT, "port", "include")] +
                              ([portnoasm.XINC] if NOASM else []) +
                              [os.path.join(ROOT, "include"), os.path.join(msvc, "include")] +
                              [os.path.join(kits, "Include", kver, d) for d in ("ucrt", "um", "shared")] +
                              # the no-asm copy of rwmath.h includes its neighbour rwplcore.h by its bare name
                              ([os.path.join(ROOT, "include", "renderware")] if NOASM else []))
    env["PATH"] = ";".join([os.path.join(msvc, "bin", "Hostx64", "x86"), os.path.join(msvc, "bin", "Hostx64", "x64"),
                            os.path.join(kits, "bin", kver, "x64"),      # mt.exe, for the exe's manifest
                            env.get("PATH", "")])
    cl = os.path.join(msvc, "bin", "Hostx64", "x86", "cl.exe")
    clang = os.path.join(path, "VC", "Tools", "Llvm", "bin", "clang-cl.exe")
    return env, cl, clang


def tus(filters):
    out = []
    for p in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        rel = os.path.relpath(p, os.path.join(ROOT, "src")).replace("\\", "/")
        if os.path.basename(p).startswith("_variant_"):
            continue
        # on1 (2026-11-29): src/eaonline/ (the EA online SDK, tools/srcsets.py) is built into the port; it used to be
        # left out while port/online/offline.cpp stubbed the same extern "C" names. port/online/ now supplies only
        # what it calls (XNet / XOnline / kernel imports on host sockets: docs/research/pc-port-online.md)
        if filters and not any(f in rel for f in filters):
            continue
        out.append(rel)
    return out + [rel for rel in renderware_units() if not filters or any(f in rel for f in filters)]


def renderware_units():
    """RenderWare's C files, all of which the port compiles."""
    files = glob.glob(os.path.join(ROOT, "src", "renderware", "**", "*.c"), recursive=True)
    return sorted(os.path.relpath(p, os.path.join(ROOT, "src")).replace("\\", "/") for p in files)


EXTERN_INLINE_RE = re.compile(r"\bextern(\s+)(?:inline|__forceinline)\b")
XSRC = os.path.join(ROOT, "build", "port", "xsrc")


def transformed(src, rel):
    """Mechanical source transforms for constructs VC 7.1 accepted and VS 2022 does not. Applied to a copy under
    build/port/xsrc/ (src/ is never edited); `#line` keeps diagnostics on the original file. Returns the path to
    compile and extra flags.
    - `extern inline` and `extern __forceinline` (esc514's game-COMDAT idiom) -> a plain definition: VS 2022's front end ICEs (C1001) on it for
      member definitions, and plain `inline` would not emit the out-of-line copy other TUs call (VC 7.1's
      `extern inline` does). Only src/ .cpp files use it (one definition each), so plain is equivalent.
    - reference_templates(): a template parameter `const float &X` -> a pointer."""
    with open(src, encoding="utf-8", errors="replace") as f:
        text = f.read()
    new = EXTERN_INLINE_RE.sub(r"/*extern inline*/", text)
    new = reference_templates(new)
    if NOASM:
        # the no-asm configuration (tools/portnoasm.py): `defined(_M_IX86)` guards off, SUBST blocks replaced
        new = portnoasm.noasm_text(new, os.path.relpath(src, ROOT).replace("\\", "/"))
    if rel.endswith(".c"):
        new, made = renderware_text(new, rel)
        skipped, statics = [], []
    else:
        new, made, skipped, statics = addressed_globals(new, rel.replace("\\", "/"))
    manifest = os.path.join(XSRC, rel + ".addressed")
    if made or skipped or statics:
        os.makedirs(os.path.dirname(manifest), exist_ok=True)
        with open(manifest, "w", encoding="utf-8") as f:
            f.writelines(f"extern\t{ident}\t{addr:#010x}\t{line}\n" for ident, addr, line in made)
            f.writelines(f"static\t{ident}\t{addr:#010x}\t{line}\n" for ident, addr, line in statics)
            f.writelines(f"skipped\t{ident}\t{addr:#010x}\t{line}\t{why}\n" for ident, addr, line, why in skipped)
    elif os.path.exists(manifest):
        os.remove(manifest)
    if new == text:
        return src, []
    out = os.path.join(XSRC, rel)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8") as f:
        f.write('#line 1 "%s"\n' % src.replace("\\", "/"))
        f.write(new)
    return out, [f"/I{os.path.dirname(src)}"]


RW_GLOBAL_RE = re.compile(r"^(?://|/\*)\s*GLOBAL:\s*0x([0-9A-Fa-f]{8})[^\n]*\n((?:extern\s+)?[^\n;=(]*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*;)", re.M)
RW_STATIC_RE = re.compile(r"^//\s*FUNCTION:\s*0x([0-9A-Fa-f]{8})[^\n]*\n(?://[^\n]*\n)*static\s+(?:[\w\s\*]*?[\s\*])??(\w+)\(", re.M)
_RW_HEADER_GLOBALS = None
_RW_DATA_TARGETS = None


def renderware_text(text, rel):
    """(new text, [(ident, addr, line)]) of a C file of src/renderware:
    - a global without `static` and without initial value (`// GLOBAL: 0x..` in front of it here or of its declaration in
      include/renderware) becomes `extern`: tools/portdata.py binds it to its Xbox address, where the game's code reads and writes
      it under names of its own (the state caches, the engine's globals, the offset of the driver's part of a raster). All other
      variables are the C file's own.
    - a static function whose address stands in the XBE's data gets a name with the file's in front and external linkage, so that
      tools/portcode.py can bind the address to it."""
    global _RW_HEADER_GLOBALS, _RW_DATA_TARGETS
    if _RW_HEADER_GLOBALS is None:
        import portcode
        found = {}
        for p in glob.glob(os.path.join(ROOT, "include", "renderware", "**", "*.h"), recursive=True):
            for m in RW_GLOBAL_RE.finditer(open(p, encoding="utf-8").read()):
                found[m.group(3)] = int(m.group(1), 16)
        _RW_DATA_TARGETS = set(portcode.code_targets())
        _RW_HEADER_GLOBALS = found
    here = {m.group(3): int(m.group(1), 16) for m in RW_GLOBAL_RE.finditer(text)}
    made, edits = [], []
    for s, e in _top_level_statements(text):
        m = re.match(r"^(?!static\b|extern\b|typedef\b|struct\s+\w+\s*;)[A-Za-z_][\w\s\*]*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*;$", text[s:e])
        addr = m and (here.get(m.group(1)) or _RW_HEADER_GLOBALS.get(m.group(1)))
        if addr:
            made.append((m.group(1), addr, text.count("\n", 0, s) + 1))
            edits.append(s)
    for s in reversed(edits):
        text = text[:s] + "extern " + text[s:]
    prefix = os.path.basename(rel)[:-2].replace(".orig", "")
    for m in RW_STATIC_RE.finditer(text):
        if int(m.group(1), 16) in _RW_DATA_TARGETS:
            name = m.group(2)
            text = re.sub(rf"^static(\s+(?:[\w\s\*]*?[\s\*])??{name}\()", r"\1", text, flags=re.M)
            text = re.sub(rf"\b{name}\b", f"{prefix}__{name}", text)
    return text, made


REF_TEMPLATE_RE = re.compile(r"^template <const (\w+) &(\w+)>[ \t]*\n(.*?)^\}", re.M | re.S)


def reference_templates(text):
    """`template <const T &X> void F(..)` called as `F<k>(..)` -> a pointer parameter, called as `F<&k>(..)`: VS 2022
    evaluates the constant behind a reference argument and refuses one (C2672) whose value is computed at start-up from
    another such constant (krSecondX, frontend/widgets/recordlist.cpp). Line numbers stay."""
    for m in list(REF_TEMPLATE_RE.finditer(text)):
        type_, param, body = m.groups()
        name = re.search(r"(\w+)\s*\(", body).group(1)
        body = re.sub(rf"\b{param}\b", f"(*{param})", re.sub(r"//[^\n]*", "", body))
        text = text.replace(m.group(0), f"template <const {type_} *{param}>\n{body}" + "}")
        text = re.sub(rf"\b{name}<(\w+)>\(", rf"{name}<&\1>(", text)
    return text


IDENT_RANGE = (0x2CC000, 0x76C000)     # the Xbox data range the exe reserves (port/platform/xbedata.cpp)
ADDR_COMMENT_RE = re.compile(r"//\s*(?:0x)?0*([0-9A-Fa-f]{6})\b")
# a global named after its address: g_fe_570730, g_44D1BC, g_feScr_559680 (the hex after `_` or a non-hex letter)
NAME_ADDR_RE = re.compile(r"(?:_|(?<=[g-zG-Z]))0*([0-9A-Fa-f]{6})\s*(?:\[[^\]]*\]\s*)*$")
GLOBAL_HEAD_RE = re.compile(r"^(?P<spec>(?:__declspec\([^()]*\)\s*)*[A-Za-z_][\w:<>,\s\*&]*?[\s\*&])"
                            r"(?P<ident>[A-Za-z_]\w*)\s*(?P<dims>(?:\[[^\]]*\]\s*)*)$")
# file-scope statics that may become references to their Xbox storage: plain data only (no vtable / constructor)
STATIC_REF_TYPES = re.compile(r"^(?:volatile\s+)?(?:unsigned\s+|signed\s+)?(?:bool|char|short|int|long|float|double|"
                              r"unsigned|BOOL|BYTE|WORD|DWORD|UINT|INT|FLOAT|u8|u16|u32|s8|s16|s32|UInt8|UInt16|UInt32|"
                              r"RwReal|RwInt32|RwUInt32|RwUInt16|RwUInt8|RwBool|CVec2|CVec3|CVec4)(?:\s*\*)?$")
_PORT_ADDRS = None
_CLASS_BODIES = None


def plain_type(name):
    """A type a file-scope static may be redirected to the XBE's storage with: STATIC_REF_TYPES, `__m128`, or a
    src/include struct or class without base classes or virtual functions (CFeUVRect, SHudSignStyle, ..)."""
    global _CLASS_BODIES
    name = name.strip()
    if STATIC_REF_TYPES.match(name) or name in ("__m128", "RwFileFunctions"):
        return True
    if not re.match(r"^[A-Za-z_]\w*$", name):
        return False
    if _CLASS_BODIES is None:
        bodies = collections.defaultdict(list)
        rx = re.compile(r"^\s*(?:struct|class)\s+(?:__declspec\([^()]*\)\s*)?([A-Za-z_]\w*)\s*(:[^{;]*)?\{", re.M)
        for top in ("include", "src"):
            for f in glob.glob(os.path.join(ROOT, top, "**", "*.*"), recursive=True):
                if not f.endswith((".h", ".cpp")):
                    continue
                t = open(f, encoding="utf-8", errors="replace").read()
                for mm in rx.finditer(t):
                    i, depth = mm.end(), 1
                    while i < len(t) and depth:
                        depth += {"{": 1, "}": -1}.get(t[i], 0)
                        i += 1
                    bodies[mm.group(1)].append((mm.group(2) or "", t[mm.end():i]))
        _CLASS_BODIES = bodies
    defs = _CLASS_BODIES.get(name)
    return bool(defs) and all(not base and "virtual" not in body for base, body in defs)


_PORT_STATICS = None


def port_static_addresses():
    """{(src path rel to src/, identifier): addr} from `// PORT-STATIC <path> <ident> 0x<addr>` lines under port/:
    the Xbox address of a file-scope static whose src definition has no address comment (kRowWindow)."""
    global _PORT_STATICS
    if _PORT_STATICS is None:
        _PORT_STATICS = {}
        rx = re.compile(r"\s*//\s*PORT-STATIC\s+(?:src/)?(\S+)\s+([A-Za-z_]\w*)\s+0x0*([0-9A-Fa-f]{6})\b")
        for f in glob.glob(os.path.join(ROOT, "port", "**", "*.*"), recursive=True):
            if f.endswith((".h", ".cpp")):
                for line in open(f, encoding="utf-8", errors="replace"):
                    mm = rx.match(line)
                    if mm:
                        _PORT_STATICS[(mm.group(1), mm.group(2))] = int(mm.group(3), 16)
    return _PORT_STATICS


def port_addresses():
    """{identifier: addr} of the single-line address externs under port/ (tools/portdata.py port_declarations' port
    part): src definitions without an address of their own take it from there."""
    global _PORT_ADDRS
    if _PORT_ADDRS is None:
        _PORT_ADDRS = {}
        rx = re.compile(r'\s*extern\s+(?:"C"\s+)?[^;{}()]*?([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*;\s*//.*?\b0x0*'
                        r'([0-9A-Fa-f]{6})\b')
        for f in glob.glob(os.path.join(ROOT, "port", "**", "*.*"), recursive=True):
            if f.endswith((".h", ".cpp")):
                for line in open(f, encoding="utf-8", errors="replace"):
                    mm = rx.match(line)
                    if mm:
                        _PORT_ADDRS.setdefault(mm.group(1), int(mm.group(2), 16))
    return _PORT_ADDRS


SKIP_HEAD_RE = re.compile(r"^(?:static|extern|typedef|template|namespace|using|inline|struct|class|union|enum|"
                          r"friend|return|goto|case|default|public|private|protected|__forceinline|virtual)\b")


def _top_level_statements(text):
    """(start, end) offsets of the statements that begin at the start of a line at file scope (brace depth 0),
    ending at their `;` at depth 0; comments, strings and preprocessor lines skipped."""
    out = []
    i, n, depth = 0, len(text), 0
    stmt = None
    paren = 0
    branches = []                       # (depth, paren) at each open #if
    at_line_start = True
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
            continue
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
            continue
        if c == "\n":
            at_line_start = True
            i += 1
            continue
        if at_line_start and c == "#":
            # The branches of an #if inside a function may each open the same block (`#if A / if (x) { / #else / {`): every
            # branch starts at the depth of the #if, else the braces run on and no later statement is at depth 0 (b5x,
            # onlinemode.cpp).
            directive = re.match(r"#\s*(\w+)", text[i:i + 24])
            name = directive.group(1) if directive else ""
            if name in ("if", "ifdef", "ifndef"):
                branches.append((depth, paren))
            elif name in ("else", "elif") and branches:
                depth, paren = branches[-1]
            elif name == "endif" and branches:
                branches.pop()
            # preprocessor line (with continuations)
            while i < n:
                j = text.find("\n", i)
                if j < 0:
                    i = n
                    break
                if text[j - 1] == "\\" or (j >= 2 and text[j - 2:j] == "\\\r"):
                    i = j + 1
                    continue
                i = j
                break
            continue
        if c in " \t\r":
            i += 1
            continue
        if at_line_start and depth == 0 and stmt is None and text[i - 1:i] in ("\n", ""):
            stmt = i
        at_line_start = False
        if c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            i = j + 1
            continue
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0 and stmt is not None and paren == 0:
                # a function body or a namespace / class block closed: not a data statement unless `};`
                k = i + 1
                while k < n and text[k] in " \t":
                    k += 1
                if k >= n or text[k] != ";":
                    stmt = None
        elif c == "(":
            paren += 1
        elif c == ")":
            paren -= 1
        elif c == ";" and depth == 0 and paren == 0:
            if stmt is not None:
                out.append((stmt, i + 1))
            stmt = None
        elif depth == 0 and stmt is None and c not in ";":
            pass
        i += 1
    return out


def _skip_macros(code):
    """Offset past leading macro invocations (`NAME(..)` with an all-caps name, balanced parentheses)."""
    k = 0
    while True:
        m = re.match(r"\s*[A-Z_][A-Z0-9_]*\s*\(", code[k:])
        if not m:
            break
        j, depth = k + m.end(), 1
        while j < len(code) and depth:
            depth += {"(": 1, ")": -1}.get(code[j], 0)
            j += 1
        if depth:
            break
        k = j
    while k < len(code) and code[k] in " \t\r\n":
        k += 1
    return k


def _split_head(stmt):
    """(head, rest) of a statement: the declarator part before its initialiser (`=`, `{` or `;` at depth 0)."""
    depth = 0
    for i, c in enumerate(stmt):
        if c in "(<":
            depth += 1
        elif c in ")>":
            depth -= 1
        elif depth == 0 and c in "={;":
            return stmt[:i], stmt[i:]
    return stmt, ""


def addressed_globals(text, rel=None):
    """(new text, [(ident, addr, line)], [(ident, addr, line, why)]): file-scope, non-static definitions of globals
    with an Xbox address in the identity range (their `// 0x..` comment) become `extern` declarations, so
    tools/portdata.py makes them absolute symbols and every name of the object shares the XBE's storage (the
    image and the replayed .CRT$XCU initialisers supply the value; constructors run from port/platform/xcu.cpp).
    The statement's other lines are blanked (line numbers stay). Internal-linkage consts stay; file-scope statics
    of plain types become references to their Xbox storage (4th result: [(ident, addr, line)])."""
    made, skipped, statics = [], [], []
    edits = []
    for s, e in _top_level_statements(text):
        stmt = text[s:e]
        first_nl = text.find("\n", e)
        line_end = len(text) if first_nl < 0 else first_nl
        tail = text[e:line_end]                                     # the comment after the `;`
        line_no = text.count("\n", 0, s) + 1
        first_line = text[s:text.find("\n", s) if text.find("\n", s) >= 0 else len(text)]
        m = ADDR_COMMENT_RE.search(tail) or ADDR_COMMENT_RE.search(first_line)
        if not m:
            # no address comment: an identifier that spells its address (`float g_fe_570730;`). Without this such a
            # definition was a zero port-side variable while other TUs' externs (with comments) used the XBE's storage:
            # the front-end title bar's layout floats (heading.cpp) read 0 and the bar, its caption and the
            # selection arrows were never drawn.
            code0 = re.sub(r"//[^\n]*|/\*.*?\*/", " ", stmt, flags=re.S).strip().rstrip(";")
            head0 = _split_head(code0)[0].strip()
            m = NAME_ADDR_RE.search(head0)
            if not m:
                # agent 16: an address the port declares for it (`extern T g_x;  // 0x..` under port/, e.g.
                # port/gamegaps/data_alias.cpp): src defines the global without one
                hm0 = re.search(r"([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*$", head0)
                if not hm0:
                    pa = None
                elif re.match(r"\s*static\s", head0):      # `// PORT-STATIC <src path> <ident> 0x..` under port/
                    pa = port_static_addresses().get((rel, hm0.group(1)))
                else:
                    pa = port_addresses().get(hm0.group(1))
                if pa:
                    m = re.match(r"(.*)", f"{pa:06X}")
        if not m:
            continue
        addr = int(m.group(1), 16)
        if not IDENT_RANGE[0] <= addr < IDENT_RANGE[1]:
            continue
        # comments blanked keeping offsets; leading macro invocations (`HEADER_INLINE(..)` lines) kept as they are
        code = re.sub(r"//[^\n]*|/\*.*?\*/", lambda mm: re.sub(r"[^\n]", " ", mm.group(0)), stmt, flags=re.S)
        k = _skip_macros(code)
        s, code = s + k, code[k:]
        stmt = text[s:e]
        # agent 16: file-scope statics with an address too (below: a reference to the Xbox storage)
        is_static = bool(re.match(r"\s*static\s", code)) and not re.match(r"\s*static\s+(?:inline|__forceinline)\b",
                                                                         code)
        if is_static:
            code = re.sub(r"^(\s*)static\s", r"\1", code, count=1)
        if SKIP_HEAD_RE.match(code.strip()):
            continue
        head, rest = _split_head(code.strip().rstrip(";"))
        head = " ".join(head.split())
        di = re.match(r"^(.*?[\w\]])\s*\((.*)\)$", head)
        if not rest and di and re.search(r"\(|\b\d|\"", di.group(2)) and GLOBAL_HEAD_RE.match(di.group(1)):
            head, rest = di.group(1), "(" + di.group(2) + ")"            # direct-init `T g(1.0f, ..)`
        hm = GLOBAL_HEAD_RE.match(head)
        if not hm:
            if re.search(r"\(\s*[\w:]*\*", head):
                skipped.append(("?", addr, line_no, "function pointer: " + head[:80]))
            elif "(" in head.replace("__declspec(", ""):
                args = re.search(r"\w\s*\((.*)\)\s*(?:const\s*)?$", head)
                if args and not rest and not re.search(r"\(|\b\d", args.group(1)):
                    continue                                         # a function declaration
                skipped.append(("?", addr, line_no, "direct-init or function: " + head[:80]))
            else:
                skipped.append(("?", addr, line_no, "unparsed: " + head[:80]))
            continue
        ident, spec, dims = hm.group("ident"), hm.group("spec").strip(), hm.group("dims").replace(" ", "")
        depth = 0
        commas = 0
        for ch in re.sub(r"'(?:\\.|[^'\\])*'|\"(?:\\.|[^\"\\])*\"", "0", rest):     # not the comma in `= ',';`
            depth +={"(": 1, "{": 1, "[": 1, ")": -1, "}": -1, "]": -1}.get(ch, 0)
            commas += ch == "," and depth == 0
        if commas or ("," in spec and "<" not in spec):
            skipped.append((ident, addr, line_no, "several declarators"))
            continue
        toks = spec.replace("*", " * ").replace("&", " & ").split()
        stars = [k for k, t in enumerate(toks) if t == "*"]
        top_const = ("const" in toks and not stars) or (stars and "const" in toks[stars[-1] + 1:])
        if top_const:
            skipped.append((ident, addr, line_no, "const (internal linkage)"))
            continue
        if is_static:
            # A file-scope static at a known address (`static CVec2 s_errPos = CVec2(0.0f, 168.0f);  // 0x405E90`)
            # becomes a reference to the Xbox storage: `static CVec2 &s_errPos = *(CVec2 *)0x405E90;` (constant-
            # initialised: no dynamic initialiser, so it is valid before the .CRT$XCB fill; internal linkage kept,
            # so two TUs' statics of one name stay apart). The XBE image and the replayed .CRT$XCU initialisers give
            # the value: src initialisers that the matching project inferred (kRowWindow 0.4 where the game has 0.1,
            # the online screens' `CVec2(0.0f, 168.0f)` boxes the game centres at x = 320) no longer decide it, and
            # other names of the object (s_signStyle 0x54F510 = DrawBoostGlow's g_bfSignStyle) share it.
            # Only plain data types (STATIC_REF_TYPES): an object with a vtable or a constructor would keep the XBE's
            # cleared vtable pointer instead of being constructed.
            base = re.sub(r"__declspec\([^()]*\)\s*", "", spec).strip()
            if "[]" in dims:
                skipped.append((ident, addr, line_no, "static unsized array"))
                continue
            if not plain_type(base):
                skipped.append((ident, addr, line_no, "static of a non-plain type: " + base[:40]))
                continue
            if dims:
                decl = f"static {base} (&{ident}){dims} = *({base} (*){dims}){addr:#x};"
            else:
                decl = f"static {base} &{ident} = *({base} *){addr:#x};"
            nls = stmt.count("\n")
            edits.append((s, e, decl + "\n" * nls))
            statics.append((ident, addr, line_no))
            continue
        if "[]" in dims and re.search(r"\b(?:sizeof|countof|ARRAY_SIZE|_countof)\s*\(\s*" + ident + r"\b", text):
            skipped.append((ident, addr, line_no, "unsized array whose size the TU uses"))
            continue
        decl = f"extern {spec} {ident}{dims};"
        nls = stmt.count("\n")
        edits.append((s, e, decl + "\n" * nls))
        made.append((ident, addr, line_no))
    for s, e, rep in reversed(edits):
        text = text[:s] + rep + text[e:]
    return text, made, skipped, statics


def dep_flags():
    """Include paths of the third-party dependencies (tools/portdeps.py), for port/ sources only."""
    return [f"/I{p}" for p in portdeps.paths()["include"]]


def compile_path(src, objname, env, compiler):
    """Compile a port-side source (port/**, build/port/data/**) as is; .asm with MASM."""
    obj = os.path.join(OBJ, objname + ".obj")
    if src.endswith(".asm"):
        ml = os.path.join(os.path.dirname(find_vs()[1]), "ml.exe")
        r = subprocess.run([ml, "/nologo", "/c", "/coff", "/Cp", f"/Fo{obj}", src], env=env, capture_output=True,
                           text=True, timeout=300, cwd=OBJ)
        errs = [("", "", "A", l.strip()) for l in (r.stdout + r.stderr).splitlines() if "error" in l]
        return objname, "ok" if r.returncode == 0 else "fail", errs
    cmd = [compiler, *FLAGS, "/EHsc", *(dep_flags() if src.startswith(os.path.join(ROOT, "port")) else []), src,
           f"/Fo{obj}"]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=300, cwd=OBJ)
    errs = [m.groups() for m in (ERR_RE.match(l.strip()) for l in (r.stdout + r.stderr).splitlines()) if m]
    return objname, "ok" if r.returncode == 0 else "fail", errs


def port_sources():
    """port/**/*.cpp except the src/ overrides (compiled in place of their src/ TU)."""
    out = []
    for p in sorted(glob.glob(os.path.join(ROOT, "port", "**", "*.cpp"), recursive=True)):
        rel = os.path.relpath(p, os.path.join(ROOT, "port")).replace("\\", "/")
        # port/lobbyserver/ is a separate program (the lobby server, docs/research/pc-port-online.md), not the exe
        # port/web/ and port/gfx/webgpu/ are the WebAssembly build's (tools/webbuild.py, docs/research/pc-port-web.md)
        if not rel.startswith(("src/", "lobbyserver/", "web/", "gfx/webgpu/")):
            out.append((p, "port__" + rel[:-4].replace("/", "__")))
    return out


def compile_many(items, env, compiler, jobs):
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        res = list(ex.map(lambda it: compile_path(it[0], it[1], env, compiler), items))
    for name, st, errs in res:
        if st != "ok":
            print(f"  {name}: {len(errs)} errors; first: {errs[0] if errs else '?'}")
    return res


UNDEF_TYPE_RE = re.compile(r"(?:uses undefined|use of undefined type) (?:struct|class|union) '([A-Za-z_]\w*)'")


def type_headers():
    """{type name: include path} for every struct/class/union defined (not just declared) in include/."""
    out = {}
    for p in sorted(glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True)):
        rel = os.path.relpath(p, os.path.join(ROOT, "include")).replace("\\", "/")
        for line in open(p, encoding="utf-8", errors="replace"):
            m = re.match(r"\s*(?:struct|class|union)\s+(?:__declspec\([^)]*\)\s*)?([A-Za-z_]\w*)\b[^;]*$", line)
            if m:
                out.setdefault(m.group(1), rel)
    return out


def compile_data(paths, env, compiler, jobs):
    """Compile the generated data TUs; a TU that fails on a type its header only forward-declares gets the header
    that defines the type and is retried (the files are tools/portdata.py output under build/, rewritten here)."""
    items = [(p, "data__" + os.path.basename(p)[:-4]) for p in sorted(paths)]
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        res = dict(zip([i[0] for i in items], ex.map(lambda it: compile_path(it[0], it[1], env, compiler), items)))
    headers = None
    for _round in range(4):
        retry = []
        for p, (name, st, errs) in res.items():
            if st == "ok":
                continue
            missing = {m.group(1) for *_, msg in errs for m in [UNDEF_TYPE_RE.search(msg)] if m}
            if headers is None and missing:
                headers = type_headers()
            inc = sorted({headers[t] for t in missing if headers and t in headers})
            text = open(p, encoding="utf-8").read()
            add = [f'#include "{h}"' for h in inc if f'#include "{h}"' not in text]
            if add:
                with open(p, "w", encoding="utf-8") as f:
                    f.write("\n".join(add) + "\n" + text)
                retry.append(p)
        if not retry:
            break
        with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
            for p, r in zip(retry, ex.map(lambda q: compile_path(q, "data__" + os.path.basename(q)[:-4], env,
                                                                   compiler), retry)):
                res[p] = r
    for name, st, errs in res.values():
        if st != "ok":
            print(f"  {name}: {len(errs)} errors; first: {errs[0][2:] if errs else '?'}")
    return list(res.values())


def code_table(env, compiler, jobs):
    """tools/portcode.py (the XBE's code pointers -> port functions, from the compiled objects' symbols), compiled."""
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "portcode.py")], capture_output=True, text=True,
                       timeout=600)
    print((r.stdout + r.stderr).strip()[-2000:])
    d = os.path.join(ROOT, "build", "port", "data")
    return compile_many([(os.path.join(d, "portcode.asm"), "data__portcode"),
                         (os.path.join(d, "portcode_alt.cpp"), "data__portcode_alt")], env, compiler, jobs)


def write_traps(log, path):
    """Map every symbol the link still lacks onto a generated trap (`/alternatename`): a function prints its name
    and stops, a data symbol gets its own zeroed 64 KB block. Returns (functions, data)."""
    syms = {}
    for line in open(log, errors="replace"):
        m = LNK_RE.search(line)
        if m and m.group(1) in ("LNK2019", "LNK2001"):
            sym = m.group(4) or m.group(5)
            syms[sym] = m.group(3) or m.group(5)
    lines = ["// tools/portbuild.py: traps for every symbol the port does not provide yet (generated; build/ only).",
             "#include <stdio.h>", "#include <stdlib.h>",
             'extern "C" void __cdecl PortTrap(const char *name) {',
             '    fprintf(stderr, "deburn3: TRAP: %s is not ported yet\\n", name);', "    fflush(stderr);",
             "    abort();", "}"]
    nf = nd = 0
    for k, (sym, pretty) in enumerate(sorted(syms.items())):
        is_data = bool(re.match(r"\?[^@]+(@[^@]+)*@@[23]", sym))
        if not sym.startswith("?") and not re.search(r"@\d+$", sym) and not sym.startswith("@"):
            # C names: g_ globals and the XDK's data (D3D__pDevice, XDEVICE_TYPE_*_TABLE, D3D__RenderState ..)
            is_data = bool(re.match(r"_(g_|D3D__|XDEVICE_TYPE_|[A-Z0-9_]+_TABLE$)", sym))
        cname = f"port_trap_{k}"
        esc = pretty.replace("\\", "\\\\").replace('"', '\\"')
        if is_data:
            lines.append(f'extern "C" __declspec(align(16)) char {cname}[0x10000];  // {esc}')
            lines.append(f'__declspec(align(16)) char {cname}[0x10000];')
            nd += 1
        else:
            lines.append(f'extern "C" void __cdecl {cname}() {{ PortTrap("{esc}"); }}')
            nf += 1
        lines.append(f'#pragma comment(linker, "/alternatename:{sym}=_{cname}")')
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    return nf, nd


# The whole-program configuration the final link builds src/ with (docs/RULES.md esc64 / ltcgfull g8): draft bodies
# kept out of the harness (`#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)`) and the bodies only a whole-program
# link can build (`B3_WHOLE_PROGRAM`). The port is a whole program; without them their callers link to traps
# (DrawFePanelEx 0xFAE00, the front end's panels).
SRC_DEFINES = ["/DB3_FINAL_DRAFTS", "/DB3_WHOLE_PROGRAM"]


def compile_one(rel, env, compiler):
    src = os.path.join(ROOT, "port", "src", rel)
    override = os.path.exists(src)
    if not override:
        src = os.path.join(ROOT, "src", rel)
    src, extra = transformed(src, rel)
    if override:
        # a partial override (docs/research/pc-port.md "Port build"): one that names PORT_ORIGINAL_TU gets the src/ TU,
        # transformed as usual, through `#include PORT_ORIGINAL_TU`, so it replaces single functions (rename the
        # original with a function-like macro around the include) instead of copying the whole file
        with open(src, encoding="utf-8", errors="replace") as f:
            partial = "PORT_ORIGINAL_TU" in f.read()
        if partial:
            base, ext = os.path.splitext(rel)
            orig, oextra = transformed(os.path.join(ROOT, "src", rel), base + ".orig" + ext)
            extra = extra + oextra + ['/DPORT_ORIGINAL_TU="%s"' % orig.replace("\\", "/")]
    obj = os.path.join(OBJ, stem(rel) + ".obj")
    cmd = [compiler, *flags_for(rel), *SRC_DEFINES, *extra, src, f"/Fo{obj}"]
    if compiler.endswith("clang-cl.exe"):
        cmd[1:1] = ["-m32", "-fms-compatibility", "-fms-extensions", "-Wno-everything", "-ferror-limit=200"]
    try:
        r = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=300, cwd=OBJ)
        text = r.stdout + r.stderr
        rc = r.returncode
    except subprocess.TimeoutExpired:
        return rel, "timeout", []
    errs = [m.groups() for m in (ERR_RE.match(l.strip()) for l in text.splitlines()) if m]
    if rc != 0 and not errs:
        # a failure without a `file(line): error Cnnnn` line (out of heap space under --jobs, a crashed compiler):
        # keep its last output line so the report says why, and retry once alone (it is usually transient)
        try:
            r = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=300, cwd=OBJ)
            text = r.stdout + r.stderr
            rc = r.returncode
        except subprocess.TimeoutExpired:
            return rel, "timeout", []
        errs = [m.groups() for m in (ERR_RE.match(l.strip()) for l in text.splitlines()) if m]
        if rc != 0 and not errs:
            tail = [l.strip() for l in text.splitlines() if l.strip()]
            errs = [("", "", "?", (tail[-1] if tail else f"exit code {rc}")[:200])]
    st = "ok" if rc == 0 else "fail"
    return rel, st + ("(port/src)" if override else ""), errs


def set_noasm():
    """Switch this module to the no-asm configuration (also used by tools/portnoasm.py)."""
    global NOASM, OBJ, XSRC
    NOASM = True
    OBJ = os.path.join(ROOT, "build", "port", "obj_noasm")
    XSRC = os.path.join(ROOT, "build", "port", "xsrc_noasm")


def link_noasm(env, results, compiler, jobs):
    """The no-asm executable: this configuration's src/ objects, port/ sources compiled again (they include the game
    headers), and the default build's generated data sources (build/port/data: data definitions, the code-pointer
    table, the traps) compiled again into obj_noasm. Nothing under build/port/data is regenerated, so a default
    `--data` build of the same tree must come first (the asm sites change no symbol, so its tables fit)."""
    d = os.path.join(ROOT, "build", "port", "data")
    need = [os.path.join(d, n) for n in ("portcode.asm", "portdata_abs.asm", "porttraps.cpp", "portcode_alt.cpp")]
    if not all(os.path.exists(p) for p in need):
        print("no-asm link: build/port/data is incomplete; run a default `portbuild.py --data` first")
        return False
    if not portdeps.ensure():
        print("portdeps: dependencies not ready (python tools/portdeps.py)")
        return False
    if not portdeps.build_juice(env, find_vs()[1]):   # juice.dll (on6): libjuice, port/online/nat.cpp
        print("portdeps: juice.dll did not build")
        return False
    items = [(p, "data__" + os.path.splitext(os.path.basename(p))[0])
             for p in sorted(glob.glob(os.path.join(d, "*.cpp")) + glob.glob(os.path.join(d, "*.asm")))]
    extra = compile_many(port_sources(), env, compiler, jobs) + compile_many(items, env, compiler, jobs)
    os.environ.setdefault("B3_PORT_EXE", "deburn3_noasm.exe")
    ok = link(env, results, extra, "link_noasm.log", report=False)
    print(f"no-asm executable: {'build/port/' + os.environ['B3_PORT_EXE'] if ok else 'NOT LINKED (build/port/link_noasm.log)'}")
    return ok


def main():
    args = sys.argv[1:]
    jobs = 8
    compiler_kind = "msvc"
    do_link = do_data = False
    filters = []
    i = 0
    while i < len(args):
        if args[i] == "--jobs":
            jobs = int(args[i + 1]); i += 2
        elif args[i] == "--cl":
            compiler_kind = args[i + 1]; i += 2
        elif args[i] == "--link":
            do_link = True; i += 1
        elif args[i] == "--data":
            do_data = True; i += 1
        elif args[i] == "--noasm":
            os.environ["B3_PORT_NOASM"] = "1"; i += 1
        else:
            filters.append(args[i]); i += 1
    if os.environ.get("B3_PORT_NOASM") == "1":
        set_noasm()
        print(f"no-asm configuration: {portnoasm.write_headers()} headers in build/port/xinc_noasm/, objects in "
              f"build/port/obj_noasm/")
    env, cl, clang = find_vs()
    compiler = clang if compiler_kind == "clang" else cl
    os.makedirs(OBJ, exist_ok=True)
    os.makedirs(OUT, exist_ok=True)
    units = tus(filters)
    results = []
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for res in ex.map(lambda u: compile_one(u, env, compiler), units):
            results.append(res)

    idents = collections.defaultdict(lambda: [set(), 0])  # (kind, name) -> tus, hits
    codes = collections.Counter()
    sfx = "_noasm" if NOASM else ""
    with open(os.path.join(OUT, f"portbuild{sfx}.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["tu", "status", "errors", "first_error"])
        for rel, st, errs in results:
            first = ""
            if errs:
                fpath, line, code, msg = errs[0]
                first = f"{os.path.basename(fpath)}:{line} {code} {msg}"[:300]
            w.writerow([rel, st, len(errs), first])
            for fpath, line, code, msg in errs:
                codes[code] += 1
                for rx, kind in IDENT_RES:
                    m = rx.search(msg)
                    if m:
                        key = (kind, m.group(1) if m.groups() else msg[:60])
                        idents[key][0].add(rel)
                        idents[key][1] += 1
                        break
    with open(os.path.join(OUT, f"portbuild_idents{sfx}.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["kind", "name", "tus", "hits", "example_tu"])
        for (kind, name), (ts, hits) in sorted(idents.items(), key=lambda kv: (-len(kv[1][0]), -kv[1][1])):
            w.writerow([kind, name, len(ts), hits, sorted(ts)[0]])

    ok = sum(1 for _, st, _ in results if st.startswith("ok"))
    print(f"port build ({compiler_kind}): {ok} of {len(results)} TUs compile; "
          f"{sum(len(e) for _, _, e in results)} errors")
    by_dir = collections.defaultdict(lambda: [0, 0])
    for rel, st, _ in results:
        d = rel.split("/")[0]
        by_dir[d][1] += 1
        by_dir[d][0] += st.startswith("ok")
    print("  " + "  ".join(f"{d} {a}/{b}" for d, (a, b) in sorted(by_dir.items())))
    print("top error codes:", ", ".join(f"{c} {n}" for c, n in codes.most_common(8)))
    print("top identifiers (TUs):")
    for (kind, name), (ts, hits) in sorted(idents.items(), key=lambda kv: -len(kv[1][0]))[:25]:
        print(f"  {len(ts):4d} {kind:10s} {name}")
    if NOASM and (do_link or do_data):
        return 0 if link_noasm(env, results, compiler, jobs) else 1
    if do_link or do_data:
        if not portdeps.ensure():
            print("portdeps: dependencies not ready (python tools/portdeps.py)")
            return 1
        if not portdeps.build_wma(env, cl):   # b3wma.dll: FFmpeg's WMA v2 decoder (port/audio/wma.cpp)
            print("portdeps: b3wma.dll did not build")
            return 1
        if not portdeps.build_xmv(env, cl, jobs=jobs):   # b3xmv.dll: FFmpeg's WMV2 decoder (port/platform/xmv.cpp)
            print("portdeps: b3xmv.dll did not build")
            return 1
        if not portdeps.build_juice(env, cl):   # juice.dll (on6): libjuice's ICE / STUN / TURN (port/online/nat.cpp)
            print("portdeps: juice.dll did not build")
            return 1
        extra = compile_many(port_sources(), env, compiler, jobs)
        extra += code_table(env, compiler, jobs)
        link(env, results, extra)
        if do_data:
            # second link with the generated data definitions (tools/portdata.py reads the first link's log)
            r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "portdata.py")], capture_output=True,
                               text=True, timeout=600)
            print((r.stdout + r.stderr).strip()[-2000:])
            # (xcu1) the XBE's .CRT$XCU initialisers are no longer evaluated here: the exe decodes them from the
            # user's default.xbe at start-up (port/platform/xcueval.cpp); tools/portxcu.py is the reference check.
            # A stale portdata_xcu.cpp of an older build must not be linked.
            stale = os.path.join(ROOT, "build", "port", "data", "portdata_xcu.cpp")
            if os.path.exists(stale):
                os.remove(stale)
            data =[p for p in glob.glob(os.path.join(ROOT, "build", "port", "data", "*.cpp"))
                    if not p.endswith(("porttraps.cpp", "portcode_alt.cpp"))]
            extra += compile_data(data, env, compiler, jobs)
            extra += compile_many([(os.path.join(ROOT, "build", "port", "data", "portdata_abs.asm"),
                                    "data__portdata_abs")], env, compiler, jobs)
            link(env, results, extra, "link2.log")
            # third link: traps for what is still missing -> a linking executable (build/port/deburn3.exe)
            traps = os.path.join(ROOT, "build", "port", "data", "porttraps.cpp")
            nf, nd = write_traps(os.path.join(ROOT, "build", "port", "link2.log"), traps)
            extra += compile_many([(traps, "data__porttraps")], env, compiler, jobs)
            ok = link(env, results, extra, "link3.log", report=False)
            print(f"traps: {nf} functions, {nd} data symbols; executable: "
                  f"{'build/port/' + os.environ.get('B3_PORT_EXE', 'deburn3.exe') if ok else 'NOT LINKED (build/port/link3.log)'}")
            if ok and os.path.exists(repo_paths.orig("default.xbe")):
                # game globals with port-side storage vs the XBE (agent 16): one summary line, the rows in
                # build/reports/portdatacheck.tsv (a few seconds once the harness references are cached)
                try:
                    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "portdatacheck.py"), "--summary",
                                        "--jobs", str(jobs)], capture_output=True, text=True, timeout=900)
                    print((r.stdout + r.stderr).strip()[-1500:])
                except subprocess.TimeoutExpired:
                    print("portdatacheck: timed out")
            if not ok:
                return 1
        # A file that does not compile leaves traps in the exe, which then stops as soon as one is called (rn6: at boot).
        broken = [rel for rel, st, _ in results if not st.startswith("ok")]
        if broken:
            print(f"FAILED: {len(broken)} files do not compile, their functions are traps: {', '.join(broken[:10])}")
            return 1


LNK_RE = re.compile(r'error (LNK\d+): (?:unresolved external symbol|(.*?) already defined in) (?:"(.*?)" \((\S+)\)|(\S+))')


def classify(name, game_names):
    """Owner of an unresolved symbol: what the port has to provide."""
    bare = re.sub(r"^_+|@\d+$", "", name)
    if re.match(r"(D3D|XG|IDirectSound|DirectSound|Wma|XWma|XMV|XInput|XInit|XGet|XFind|XCreate|XCalc|XOpen|XLaunch|"
                r"XPhysical|XNet|XMem|XDEVICE|XAuto|XSet|XMount|XLoad|XFree|XQuery|XDash|XApp|XOnline|XVoice|XHV|"
                r"WSA|XSocket|IXACT|XACT|Xbox|Mm|Ke|Nt|Hal|Ex|Io|Rtl|Ob|Ps)", bare):
        return "xbox-api"
    if re.match(r"(Rw|Rp|Rt|_rw|RwXb|RwSound|RwStream|RwDsp|RwVoice|RwAudio)", bare):
        return "renderware"
    if re.match(r"(Lobby|Buddy|Rank|Voip|NetConn|Tag[A-Z]|Proto|Socket|DirtyMem|XlUser|Session)", bare):
        return "ea-online"
    if bare in game_names:
        return "game"
    return "other"


def link(env, results, extra=(), log_name="link.log", report=True):
    """Link every object into one executable and tally the unresolved symbols (the port's to-do list).
    `extra`: (objname, status, errs) rows of port-side objects (compile_path)."""
    msvc_bin = os.path.dirname(find_vs()[1])
    linker = os.path.join(msvc_bin, "link.exe")
    kits = r"C:\Program Files (x86)\Windows Kits\10"
    kver = sorted(os.listdir(os.path.join(kits, "Lib")))[-1]
    msvc = os.path.dirname(os.path.dirname(os.path.dirname(msvc_bin)))
    env = dict(env)
    env["LIB"] = ";".join([os.path.join(msvc, "lib", "x86"), os.path.join(kits, "Lib", kver, "ucrt", "x86"),
                           os.path.join(kits, "Lib", kver, "um", "x86")])
    objs = [os.path.join(OBJ, stem(rel) + ".obj") for rel, st, _ in results if st.startswith("ok")]
    objs += [os.path.join(OBJ, name + ".obj") for name, st, _ in extra if st == "ok"]
    rsp = os.path.join(ROOT, "build", "port", "link_noasm.rsp" if NOASM else "link.rsp")
    with open(rsp, "w") as f:
        f.write("\n".join(f'"{o}"' for o in objs))
    # $B3_PORT_EXE: another file name in build/port/ (beside the DLLs), so a build does not fail on, or replace,
    # an exe that another run is using
    out = os.path.join(ROOT, "build", "port", os.environ.get("B3_PORT_EXE", "deburn3.exe"))
    # no console window; the log goes to deburn3.log unless stderr is redirected (port/platform/crash.cpp)
    r = subprocess.run([linker, "/nologo", "/SUBSYSTEM:WINDOWS", "/ENTRY:mainCRTStartup", "/MACHINE:X86", "/SAFESEH:NO", f"/OUT:{out}",
                        f"/MAP:{out[:-4]}.map",
                        # UTF-8 paths (port/platform/deburn3.manifest)
                        "/MANIFEST:EMBED", f"/MANIFESTINPUT:{os.path.join(ROOT, 'port', 'platform', 'deburn3.manifest')}",
                        # based at 0x10000 with no relocations: the image's .xbox section reserves the Xbox data
                        # range, where the game globals are absolute symbols (port/platform/xbedata.cpp)
                        "/BASE:0x10000", "/FIXED", "/DYNAMICBASE:NO",
                        # the Xbox contiguous-memory aliases at 0x80000000 / 0xF0000000 (port/platform/contiguous.cpp)
                        "/LARGEADDRESSAWARE",
                        # no identical-code folding: crash reports and the map then name the real function
                        "/OPT:REF", "/OPT:NOICF",
                        f"@{rsp}", "ws2_32.lib", "winmm.lib",
                        # SDL3 (window, input, processes) is delay-loaded: headless runs never load it, and it
                        # loads after start-up has mapped the Xbox memory ranges
                        *portdeps.paths()["libs"], "delayimp.lib", "/DELAYLOAD:SDL3.dll",
                        # b3wma.dll (FFmpeg wmav2, LGPL: its own DLL), loaded at the first song
                        "/DELAYLOAD:b3wma.dll",
                        # b3xmv.dll (FFmpeg wmv2 + the XMV reader, LGPL: its own DLL), loaded at the first movie
                        "/DELAYLOAD:b3xmv.dll",
                        # juice.dll (libjuice, MPL 2.0: its own DLL; on6), loaded only for online play with NAT
                        # traversal on (port/online/nat.cpp checks it with LoadLibrary first)
                        "/DELAYLOAD:juice.dll"],
                       env=env, capture_output=True, text=True, timeout=600)
    text = r.stdout + r.stderr
    with open(os.path.join(ROOT, "build", "port", log_name), "w") as f:
        f.write(text)
    if r.returncode == 0:
        # run-time files next to the exe: SDL3.dll, and DXC (the shader compiler, run out of process)
        for p in portdeps.paths()["runtime"] + portdeps.paths()["dxc"]:
            dst = os.path.join(os.path.dirname(out), os.path.basename(p))
            if not os.path.exists(dst) or os.path.getmtime(dst) < os.path.getmtime(p):
                shutil.copy2(p, dst)
        # the 32-bit dxcompiler.dll, loaded in process (port/gfx/shadercache.cpp), in dxc32/ (dxc.exe's own
        # dxcompiler.dll beside the exe is the 64-bit one)
        for p in portdeps.paths()["dxc32"]:
            dst = os.path.join(os.path.dirname(out), "dxc32", os.path.basename(p))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            if not os.path.exists(dst) or os.path.getmtime(dst) < os.path.getmtime(p):
                shutil.copy2(p, dst)
    if not report:
        for line in text.splitlines():
            if " error " in line:
                print("  " + line.strip()[:240])
        return r.returncode == 0
    game_names = set()
    with open(os.path.join(ROOT, "config", "symbols.csv"), newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            game_names.add(row["name"].split("::")[-1])
            game_names.add(row["name"])
    unresolved = collections.Counter()
    pretty = {}
    dupes = collections.Counter()
    for line in text.splitlines():
        m = LNK_RE.search(line)
        if not m:
            continue
        code, _dup, demangled, mangled, plain = m.groups()
        sym = mangled or plain
        if code in ("LNK2019", "LNK2001"):
            unresolved[sym] += 1
            pretty[sym] = demangled or plain
        elif code == "LNK2005":
            dupes[sym] += 1
            pretty[sym] = demangled or plain
    by_owner = collections.defaultdict(list)
    for sym, n in unresolved.items():
        p = pretty[sym]
        # data: MSVC data manglings start ?name@@3 (C++) or are C names without @N; functions carry a signature
        # (a C symbol `_name` without @N can be either: counted as "c")
        if not sym.startswith("?"):
            kind = "func" if re.search(r"@\d+$", sym) or sym.startswith("@") else "c"
        else:
            kind = "data" if re.match(r"\?[^@]+(@[^@]+)*@@3", sym) else "func"
        name = re.sub(r"\(.*$", "", p)
        name = re.sub(r"^.*[ *&](?=[A-Za-z_][\w:]*$)", "", name.strip())
        owner = classify(name.split("::")[-1] if name not in game_names else name, game_names)
        by_owner[f"{owner} {kind}"].append((sym, p, n))
    with open(os.path.join(OUT, "portlink.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["owner", "symbol", "demangled", "references"])
        for owner, rows in sorted(by_owner.items()):
            for sym, p, n in sorted(rows, key=lambda t: -t[2]):
                w.writerow([owner, sym, p, n])
        for sym, n in dupes.most_common():
            w.writerow(["DUPLICATE", sym, pretty[sym], n])
    print(f"link: {len(unresolved)} unresolved symbols, {len(dupes)} duplicate definitions "
          f"(build/reports/portlink.tsv, build/port/link.log)")
    for owner, rows in sorted(by_owner.items(), key=lambda kv: -len(kv[1])):
        print(f"  {owner:11s} {len(rows):5d}  e.g. " + ", ".join(re.sub(r"\(.*", "", p)[-40:] for _, p, _ in rows[:4]))


if __name__ == "__main__":
    sys.exit(main())
