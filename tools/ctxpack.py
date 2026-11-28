"""ctxpack: a per-batch context pack, so a decompilation agent doesn't spend its first 30 calls on orientation.

usage: python tools/ctxpack.py <batch-name> [--out FILE] [--max-insns N] [--max-c-lines N] [--tokens-per-fn N]

Reads build/batch_<name>.json (a list of {tu, va, size, name}) and writes build/ctxpack_<name>.md with,
per function: address range (with the real extent when the start list cuts the function short, and a
warning when the start lies inside another function), compact disassembly (call targets and data
addresses named), the Ghidra pseudo-C, its own calling convention (with the fitting declaration for a
callee-pop free function), the vtable's base class, callees (name, convention, clobbers, where declared /
defined / stood in, header inlines), globals and data (name, type, declaring header, value; never past the
object's known size), the field offsets it touches matched against the `this` type and the structs the TU
already uses, and how two original call sites set up the call. Per TU: which source, driver and stand-in
files exist, a trimmed copy of the nearest matching sibling src + driver (when the TU has no matching
function yet), and the declaration blocks of the `this` types and callee classes. The whole pack is kept
under --tokens-per-fn x functions (default 1000) by shrinking the lowest-value parts first.

Layout of this file, so it can be ported to another platform/compiler:
  * RepoIndex       generic: scans the repo's C/C++ sources and headers (annotations, address comments,
                    extern globals, struct field-offset comments, constants, includes). No platform knowledge.
  * Tables          generic: the project's CSV tables (symbols, TU split, vtables, call graph, relocs).
  * XboxMsvcTarget  platform adapter: XBE image, x86 disassembly (capstone), MSVC 7.1 LTCG conventions
                    (tools/convprobe.py), Ghidra pseudo-C layout. Replace this class for another target.
  * Pack            generic: assembles the markdown from the two layers above.
The repo conventions it relies on: `// FUNCTION: 0x<va>` above definitions in src/ (HEADER_INLINE(...) for
out-of-line copies of header inlines), `// 0x<va>` comments on declarations in include/, `// +0x<off>`
comments on struct fields, harness/<tu>.drv.cpp and harness/<tu>.<name>.cpp next to src/<tu>.cpp,
optional build/progress.json (tools/progress.py) for per-TU match status.
"""
import argparse
import bisect
import collections
import csv
import glob
import json
import os
import re
import struct
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
HEX = re.compile(r"0x([0-9A-Fa-f]{5,8})\b")
REG32_OPERAND = re.compile(r"(?<![\w\[+*])(e[abcd]x|e[sd]i|ebp|esp|xmm\d)(?![\w\]+*])")   # a register operand outside [...]


def rel(p):
    return os.path.relpath(p, ROOT).replace("\\", "/")


def strip_comment(line):
    return line.split("//", 1)[0]


# ---------------------------------------------------------------------------------------------------------
# Generic: repository index (C/C++ sources and headers)
# ---------------------------------------------------------------------------------------------------------
class RepoIndex:
    """Everything the agent would otherwise grep for. Address range filters out small constants."""

    STRUCT_RE = re.compile(r"^\s*(?:typedef\s+)?(?:struct|class|union)\s+(?:__declspec\((?:[^()]|\([^()]*\))*\)\s*)?"
                           r"(\w+)\b([^;]*)$")
    FIELD_RE = re.compile(r";\s*//\s*\+?0x([0-9A-Fa-f]{1,6})\b")
    EXTERN_RE = re.compile(r"^\s*extern\s+(?:\"C\"\s+)?(.+?)\s*\b(\w+)\s*(\[[^\]]*\])?\s*;\s*//.*?0x([0-9A-Fa-f]{5,8})\b")
    FUNC_RE = re.compile(r"//\s*FUNCTION:\s*0x([0-9A-Fa-f]+)([^\n]*)")
    NAMED_OFF_RE = re.compile(r"\bm_[a-z]{0,3}([0-9A-Fa-f]{2,6})\s*(?:\[[^\]]*\])?\s*;")
    INCLUDE_RE = re.compile(r"^\s*#\s*include\s*[<\"]([^>\"]+)[>\"]")
    CONST_RE = re.compile(r"^\s*(?:#\s*define\s+(\w+)\s+|(\w+)\s*=\s*)(0x[0-9A-Fa-f]+|\d+)\b")
    CALLABLE_RE = re.compile(r"(~?\b[A-Za-z_]\w*|operator\s*[^\s(]+)\s*\(")
    TYPE_SIZES = {"char": 1, "bool": 1, "BYTE": 1, "UTF8": 1, "short": 2, "WORD": 2, "UTF16": 2, "wchar_t": 2,
                  "int": 4, "long": 4, "float": 4, "unsigned": 4, "signed": 4, "DWORD": 4, "BOOL": 4, "UINT": 4,
                  "INT": 4, "double": 8, "__int64": 8, "CVec4": 16, "__m128": 16, "CMatrix": 64, "CVec2": 8}

    def __init__(self, lo, hi):
        self.lines = {}                                  # path -> [lines]
        self.va_mentions = collections.defaultdict(list)  # va -> [(path, lineno)]  (include/ and harness/)
        self.fn_defs = {}                                # va -> (path, lineno, annotation tail, definition line)
        self.externs = {}                                # va -> (type, name, path, lineno, array dims or "")
        self.fields = collections.defaultdict(dict)      # struct -> {off: (decl, path, lineno)}
        self.extents = collections.defaultdict(list)     # struct -> [(path, struct line, last line)]
        self.path_structs = collections.defaultdict(set)
        self.consts = {}
        self._size = {}
        groups = {"include": ("**/*.h", "**/*.hpp", "**/*.inl"),
                  "src": ("**/*.cpp", "**/*.h"),
                  "harness": ("**/*.cpp", "**/*.h", "**/*.inc")}
        for top, pats in groups.items():
            for pat in pats:
                for p in glob.glob(os.path.join(ROOT, top, pat), recursive=True):
                    r = rel(p)
                    if r in self.lines:
                        continue
                    try:
                        self.lines[r] = open(p, encoding="utf-8", errors="replace").read().splitlines()
                    except OSError:
                        continue
        for path, ls in self.lines.items():
            top = path.split("/", 1)[0]
            if top == "src":
                self._scan_annotations(path, ls)
            else:
                self._scan_mentions(path, ls, lo, hi)
            if top in ("include", "harness") or path.endswith(".h"):
                self._scan_structs(path, ls)
            if top == "include":
                for l in ls:
                    m = self.CONST_RE.match(l)
                    if m:
                        self.consts.setdefault(m.group(1) or m.group(2), int(m.group(3), 0))

    def _scan_annotations(self, path, ls):
        for i, l in enumerate(ls):
            m = self.FUNC_RE.search(l)
            if not m:
                continue
            d = ""
            for j in range(i + 1, min(i + 12, len(ls))):
                s = ls[j].strip()
                if s and not s.startswith("//"):
                    d = s
                    break
            self.fn_defs[int(m.group(1), 16)] = (path, i + 1, m.group(2).strip(), d)

    def _scan_mentions(self, path, ls, lo, hi):
        for i, l in enumerate(ls):
            for m in HEX.finditer(l):
                v = int(m.group(1), 16)
                if lo <= v < hi:
                    self.va_mentions[v].append((path, i + 1))
            m = self.EXTERN_RE.match(l)
            if m and path.startswith("include/"):
                self.externs.setdefault(int(m.group(4), 16), (m.group(1).strip(), m.group(2), path, i + 1, m.group(3) or ""))

    def _scan_structs(self, path, ls):
        stack, pending = [], None   # stack of (name or None, struct line)
        for i, l in enumerate(ls):
            code = strip_comment(l)
            m = self.STRUCT_RE.match(code)
            if m and not code.rstrip().endswith(";"):
                pending = (m.group(1), i + 1)
            cur = next((n for n, _ in reversed(stack) if n), None)
            if cur:
                f = self.FIELD_RE.search(l)
                if "extern" in code or "(" in code or "typedef" in code:
                    f = None
                elif f:
                    self.fields[cur].setdefault(int(f.group(1), 16), (code.strip().rstrip(";").strip(), path, i + 1))
                else:  # placeholder names that encode the offset: m_220, m_w0E70, m_4D99
                    n = self.NAMED_OFF_RE.search(code)
                    if n and re.search(r"\d", n.group(1)):
                        self.fields[cur].setdefault(int(n.group(1), 16), (code.strip().rstrip(";").strip() + " (offset from name)", path, i + 1))
            for ch in code:
                if ch == "{":
                    stack.append((pending[0] if pending else None, pending[1] if pending else i + 1))
                    pending = None
                elif ch == "}" and stack:
                    n, first = stack.pop()
                    if n:
                        self.extents[n].append((path, first, i + 1))
                        self.path_structs[path].add(n)

    # ---- declarations ----
    def _decl_at(self, path, n):
        """(line number of the declaration, its code) if the address mention at path:n annotates a function
        declaration: on the declaration line itself, or a comment line that starts with the address and sits
        just above it. Prose mentions (ranges, call-site lists) return None."""
        ls = self.lines[path]
        code = strip_comment(ls[n - 1])
        if code.strip():
            return (n, code) if self.CALLABLE_RE.search(code) and "=" not in code.split("(", 1)[0] else None
        if not re.match(r"\s*//\s*0x[0-9A-Fa-f]{5,8}\b", ls[n - 1]):
            return None
        for k in range(n, min(n + 3, len(ls))):
            c = strip_comment(ls[k]).strip()
            if not c:
                if ls[k].strip().startswith("//"):
                    continue
                return None
            if HEX.search(ls[k].split("//", 1)[1] if "//" in ls[k] else ""):
                return None   # the declaration carries its own address: the comment above is about something else
            return (k + 1, c) if self.CALLABLE_RE.search(c) else None
        return None

    def enclosing(self, path, n):
        best = None
        for s in self.path_structs.get(path, ()):
            for p, a, b in self.extents[s]:
                if p == path and a <= n <= b and (best is None or a > best[1]):
                    best = (s, a)
        return best[0] if best else ""

    def decls(self, va, name=""):
        """[(path, line, qualified name, is_inline)] declarations of a function in include/."""
        out = []
        for p, n in self.mentions(va, "include/", 6):
            d = self._decl_at(p, n)
            if d:
                out.append((p, d[0], self._qualname(p, d[0], d[1]), self._is_inline(p, d[0], d[1])))
            if len(out) >= 2:
                break
        if out or not name:
            return out
        cls, _, meth = name.rpartition("::")
        pat = re.compile(r"\b" + re.escape(meth) + r"\s*\(")
        for path, ls in self.lines.items():
            if not path.startswith("include/"):
                continue
            ranges = [(a, b) for p, a, b in self.extents.get(cls, []) if p == path] if cls else None
            if cls and not ranges:
                continue
            for i, l in enumerate(ls):
                c = strip_comment(l)
                if pat.search(c) and not re.match(r"\s*(return|if|else|while|for)\b", c) \
                        and (not ranges or any(a <= i + 1 <= b for a, b in ranges)) \
                        and (cls or not self.enclosing(path, i + 1)):
                    out.append((path, i + 1, name, self._is_inline(path, i + 1, c)))
                    break
            if len(out) >= 2:
                break
        return out

    def _qualname(self, path, n, code):
        m = None
        for m in self.CALLABLE_RE.finditer(code.split("(")[0] + "("):
            pass
        nm = re.sub(r"\s+", "", m.group(1)) if m else ""
        if "::" in code.split("(")[0]:
            q = re.search(r"(\w+::~?\w+)\s*\(", code)
            if q:
                return q.group(1)
        cls = self.enclosing(path, n)
        return f"{cls}::{nm}" if cls and nm else nm

    def _is_inline(self, path, n, code):
        if re.search(r"\binline\b|__forceinline", code) or "{" in code:
            return True
        ls = self.lines[path]
        return n < len(ls) and ls[n].strip().startswith("{")

    def find_standin(self, name, va):
        """Harness files mentioning the address, or defining the name (a line with `name(` not ending in ;)."""
        hits = [f"{p}:{n}" for p, n in self.mentions(va, "harness/", 3)]
        if name and not hits:
            meth = name.rpartition("::")[2]
            pat = re.compile(r"\b" + re.escape(name if "::" in name else meth) + r"\s*\(")
            for path, ls in self.lines.items():
                if path.startswith("harness/"):
                    for i, l in enumerate(ls):
                        c = strip_comment(l).rstrip()
                        if pat.search(c) and not c.endswith(";"):
                            hits.append(f"{path}:{i + 1}")
                            break
                if len(hits) >= 3:
                    break
        return hits

    # ---- queries ----
    def mentions(self, va, top=None, limit=4):
        out = [(p, n) for p, n in self.va_mentions.get(va, []) if top is None or p.startswith(top)]
        return out[:limit]

    def includes(self, path):
        return [m.group(1) for l in self.lines.get(path, []) for m in [self.INCLUDE_RE.match(l)] if m]

    def struct_fields(self, name):
        return self.fields.get(name, {})

    def extent(self, name):
        ex = self.extents.get(name, [])
        return next((e for e in ex if e[0].startswith("include/")), ex[0] if ex else None)

    def eval_dim(self, expr):
        e = expr.strip()
        if not e:
            return None
        e = re.sub(r"\b[A-Za-z_]\w*\b", lambda m: str(self.consts.get(m.group(0), "X")), e)
        if not re.fullmatch(r"[0-9a-fA-Fx+\-*/() ]+", e):
            return None
        try:
            return int(eval(e, {"__builtins__": {}}))   # digits and operators only (checked above)
        except Exception:
            return None

    def type_size(self, ty, depth=0):
        if "*" in ty:
            return 4
        w = [x for x in re.sub(r"[^\w]", " ", ty).split() if x not in ("const", "volatile", "unsigned", "signed", "struct", "class")]
        if not w:
            return 4 if "unsigned" in ty or "signed" in ty else None
        t = w[-1]
        if t in self.TYPE_SIZES:
            return self.TYPE_SIZES[t]
        return self.struct_size(t, depth + 1) if depth < 4 else None

    def struct_size(self, name, depth=0):
        """Size from a `0x50 bytes` / `size 0x50` comment at the struct, else last field offset + its size."""
        if name in self._size:
            return self._size[name]
        self._size[name] = None
        ext = self.extent(name)
        size = None
        if ext:
            ls = self.lines[ext[0]]
            for l in ls[max(0, ext[1] - 4):ext[1]]:
                m = re.search(r"(0x[0-9A-Fa-f]+|\b\d+)\s*bytes\b|\bsize\s*(?:=|:)?\s*(0x[0-9A-Fa-f]+)", l)
                if m and "//" in l:
                    size = int(m.group(1) or m.group(2), 0)
        f = self.fields.get(name)
        if size is None and f:
            top = max(f)
            decl = f[top][0].replace(" (offset from name)", "")
            m = re.match(r"(.*?)\b(\w+)\s*((?:\[[^\]]*\])*)\s*$", decl)
            if m:
                n = 1
                for d in re.findall(r"\[([^\]]*)\]", m.group(3)):
                    v = self.eval_dim(d)
                    n = n * v if v else None
                    if n is None:
                        break
                es = self.type_size(m.group(1), depth)
                if n and es:
                    size = (top + n * es + 3) & ~3
        self._size[name] = size
        return size

    def class_block(self, name, keep_offs=(), keep_vas=(), cap=80):
        """The struct/class declaration, without blank and comment-only lines; lines naming a touched offset
        or address are kept first when it has to be cut to `cap` lines."""
        ext = self.extent(name)
        if not ext:
            return None
        path, a, b = ext
        ents = []
        for k, l in enumerate(self.lines[path][a - 1:b]):
            st = l.strip()
            if not st or st.startswith("//"):
                continue
            t = l.rstrip()
            t = t if len(t) <= 118 else t[:115] + "..."
            pri = 0
            f = self.FIELD_RE.search(l)
            if f and int(f.group(1), 16) in keep_offs:
                pri = 1
            if any(int(m.group(1), 16) in keep_vas for m in HEX.finditer(l)):
                pri = 1
            ents.append([a + k, t, pri])
        if ents:
            ents[0][2] = ents[-1][2] = 2
        if len(ents) > cap:
            keep = set(k for k, e in enumerate(ents) if e[2])
            for k in range(len(ents)):
                if len(keep) >= cap:
                    break
                keep.add(k)
            keep = sorted(keep)[:cap] if len(keep) > cap else sorted(keep)
            if len(ents) - 1 not in keep:
                keep[-1] = len(ents) - 1
            out, prev = [], -1
            for k in keep:
                if k != prev + 1:
                    out.append("    ...")
                out.append(ents[k][1])
                prev = k
            return path, a, b, out, len(ents) - len(keep)
        return path, a, b, [e[1] for e in ents], 0

    def func_blocks(self, path):
        """[(first line idx, last line idx, annotation)] of `// FUNCTION:` blocks in a source file."""
        ls = self.lines.get(path, [])
        out = []
        for i, l in enumerate(ls):
            m = self.FUNC_RE.search(l)
            if not m:
                continue
            depth, opened, j = 0, False, i + 1
            while j < len(ls):
                c = strip_comment(ls[j])
                if not opened and c.strip().startswith("HEADER_INLINE("):
                    break
                depth += c.count("{") - c.count("}")
                opened = opened or "{" in c
                if opened and depth <= 0:
                    break
                j += 1
            out.append((i, min(j, len(ls) - 1), m.group(2)))
        return out


# ---------------------------------------------------------------------------------------------------------
# Generic: project tables (CSV)
# ---------------------------------------------------------------------------------------------------------
def read_csv(path):
    p = repo_paths.build_map(path[len("build/map/"):]) if path.startswith("build/map/") else os.path.join(ROOT, path)
    if not os.path.exists(p):
        return []
    with open(p, encoding="utf-8", errors="replace", newline="") as f:
        return list(csv.DictReader(f))


class Tables:
    def __init__(self):
        self.sym = {int(r["address"], 16): r for r in read_csv("config/symbols.csv") if r.get("address", "").startswith("0x")}
        # ea1: config/tu_split_eaonline.csv = the EA online SDK's provisional modules (non-/GL; kept out of
        # tu_split.csv, which datadefs.py / finallink.py read as the game's object files)
        eap = os.path.join(ROOT, "config", "tu_split_eaonline.csv")
        self.tus = sorted((int(r["start_va"], 16), int(r["end_va"], 16), r["provisional_path"])
                          for r in read_csv("config/tu_split.csv")
                          + (read_csv("config/tu_split_eaonline.csv") if os.path.exists(eap) else []))
        self.tu_starts = [t[0] for t in self.tus]
        self.vslots = collections.defaultdict(list)
        self.vt_slots = collections.defaultdict(dict)
        for r in read_csv("config/vtable_slots.csv"):
            self.vslots[int(r["func_va"], 16)].append((int(r["vtable_va"], 16), int(r["slot"])))
            self.vt_slots[int(r["vtable_va"], 16)][int(r["slot"])] = int(r["func_va"], 16)
        vts = read_csv("config/vtables.csv")
        self.vtname = {int(r["vtable_va"], 16): r["placeholder_name"] for r in vts}
        self.vt_iface = {}
        for r in vts:   # vtables with the same interface (slot count and argument bytes per slot)
            m = re.search(r"interface (I\d+)", r.get("notes", ""))
            if m:
                self.vt_iface[int(r["vtable_va"], 16)] = m.group(1)
        self.lib = {int(r["address"], 16): (r["symbol"], r["lib"]) for r in read_csv("build/map/libhits.csv")}
        self.strings = {int(r["va"], 16): r["text"] for r in read_csv("build/map/strings.csv")}
        self.callers = collections.defaultdict(list)
        for r in read_csv("build/map/calls.csv"):
            self.callers[int(r["callee_va"], 16)].append((int(r["caller_va"], 16), int(r["site_va"], 16)))
        self.relocs = {}   # site -> target, absolute (DIR32) code/data references only
        for r in read_csv("build/map/relocs.csv"):
            if r["type"] == "DIR32" and r["kind"] != "jumptable":
                self.relocs[int(r["site_va"], 16)] = int(r["target_va"], 16)
        data = sorted((v, r["name"]) for v, r in self.sym.items() if r["kind"] == "data")
        self.data_vas = [v for v, _ in data]
        self.data_names = [n for _, n in data]
        self.progress = {}
        p = os.path.join(ROOT, "build", "progress.json")
        if os.path.exists(p):
            try:
                for k, v in json.load(open(p)).get("files", {}).items():
                    self.progress["src/" + k.replace("\\", "/")] = v.get("results") or {}
            except (ValueError, OSError):
                pass

    def tu_of(self, va):
        i = bisect.bisect_right(self.tu_starts, va) - 1
        return self.tus[i][2] if i >= 0 and va < self.tus[i][1] else None

    def tu_range(self, tu):
        return next(((a, b) for a, b, p in self.tus if p == tu), None)

    def name(self, va):
        if va in self.sym:
            return self.sym[va]["name"]
        if va in self.lib:
            return self.lib[va][0]
        return ""

    def vtable_base(self, vt):
        """(class, slots, peers): a named class whose methods fill slots of most vtables sharing this
        vtable's interface, i.e. the likely base class (CHudWidget for the HUD widget vtables)."""
        iface = self.vt_iface.get(vt)
        if not iface:
            return None
        peers = [v for v, i in self.vt_iface.items() if i == iface and v != vt]
        own = self.vtname.get(vt, "")
        cnt, slots = collections.Counter(), collections.defaultdict(set)
        for p in peers:
            seen = set()
            for s, f in self.vt_slots[p].items():
                n = self.name(f)
                cls = n.rpartition("::")[0]
                if cls and not cls.startswith("C_vt_") and cls != own and "::" not in cls:
                    slots[cls].add(s)
                    seen.add(cls)
            cnt.update(seen)
        if not cnt:
            return None
        cls, n = cnt.most_common(1)[0]
        if n >= max(2, 0.3 * len(peers)):
            return cls, sorted(slots[cls]), len(peers)
        return None


# ---------------------------------------------------------------------------------------------------------
# Platform adapter: original Xbox XBE, x86 (capstone), MSVC 7.1 /GL + /LTCG, Ghidra pseudo-C in build/decomp
# ---------------------------------------------------------------------------------------------------------
class XboxMsvcTarget:
    IMAGE = (0x11000, 0x780000)
    FLOAT_OPS = re.compile(r"^(movss|addss|subss|mulss|divss|comiss|ucomiss|maxss|minss|sqrtss|cvtss2si|cvttss2si|"
                           r"cvtss2sd|rcpss|rsqrtss|fld|fmul|fadd|fsub|fdiv|fcom|fcomp|fsubr|fdivr)$")
    SAVED = {"ebx", "esi", "edi", "ebp"}
    SCRATCH = ("eax", "ecx", "edx")
    INLINE_MARKER = "HEADER_INLINE("     # src/ marker for an out-of-line copy of a header inline
    SPLIT_FILE = "config/function_starts_vtable_agent.csv"

    def __init__(self, tables):
        sys.path.insert(0, os.path.join(ROOT, "tools"))
        import convprobe  # noqa: E402  (imports harness, xbe, capstone)
        from xbe import Xbe  # noqa: E402
        import harness  # noqa: E402
        self.cp, self.tables = convprobe, tables
        self.xbe = Xbe(repo_paths.orig("default.xbe"))
        self.img = convprobe.xbe_image()      # robust extents: false starts inside a function are skipped
        self.ltcg = harness.LTCG_REGIONS
        self.starts = set(self.img.starts)
        self._decomp_index = None

    # ---- code ----
    def insns(self, va):
        return self.img.func(va)

    def size(self, va):
        ins = self.insns(va)
        return ins[-1].address + ins[-1].size - va if ins else 0

    def analysis(self, va):
        try:
            return self.cp.analyse(self.img, va)
        except Exception:  # analysis is best effort
            return None

    def convention(self, va):
        c = self.analysis(va)
        if c is None:
            return "(unknown)"
        return re.sub(r"\s+\(0x[0-9a-f]+ bytes\)$", "", self.cp.fmt_conv(c))

    def first_reads(self, va):
        """Where each register input is first read (evidence that it is an argument, not a save)."""
        c = self.analysis(va) or {}
        return " ".join(f"{r}@{a:x}" for r, (a, via) in sorted(c.get("why", {}).items(), key=lambda x: x[1][0]) if not via)

    def conv_regs(self, va):
        return (self.analysis(va) or {}).get("reg_in", [])

    def decl_hint(self, va, member):
        """The declaration a callee-pop function needs (RULES R5), from its register inputs."""
        c = self.analysis(va)
        if not c or not c.get("ret") or member:
            return None
        regs = set(c["reg_in"])
        n = c["ret"]
        if {"ecx", "edx"} <= regs:
            return f"`ret {n:#x}` + ECX/EDX inputs: a free function fits `__fastcall` (ECX, EDX = first two int args, rest on the stack)"
        if regs == {"edx"}:
            return f"`ret {n:#x}` + EDX only: `__fastcall` whose first (ECX) arg is unused, or a member whose 1st arg is EDX"
        if regs == {"ecx"}:
            return f"`ret {n:#x}` + ECX: a member function (this=ECX) or `__fastcall` with one register arg"
        if not regs:
            return f"`ret {n:#x}`, no register inputs: `__stdcall` free function (or a member whose this is unused)"
        return (f"`ret {n:#x}` + {'/'.join(sorted(r.upper() for r in regs))}: a member function (this in a custom register) "
                f"or `__stdcall` whose args LTCG moved to registers")

    def align_hint(self, va):
        """Stack-alignment mode of the original (R7b, tools/alignscan.py): `and esp`, pads, aligned callers."""
        try:
            import alignscan  # noqa: E402
            return alignscan.hint(va)
        except Exception:  # best effort
            return None

    def xmm_hint(self, va, standin):
        """Where a float parameter's XMM register comes from (RULES R8, ltcg-conventions.md R8): the
        callee's own allocation. XMM0 needs nothing; XMMn (n >= 1) needs a body keeping it live across
        calls that clobber XMM0..XMMn-1. `standin`: phrase it as the harness recipe."""
        c = self.analysis(va) or {}
        xs = c.get("xmm_in") or []
        if not xs or xs == ["xmm0"]:
            return None
        why = c.get("why", {})
        bits = []
        for r in xs:
            fwd = why.get(r, (None, None))[1]
            bits.append(r.upper() + (f" (forwarded untouched to {fwd:#x})" if fwd else ""))
        hi = [int(r[3:]) for r in xs if r != "xmm0"]
        if standin:
            n = min(hi)
            rec = (f"stand-in recipe: `g_a = f; XmmBusy{n}(); g_b = f;` (harness/common/xmmparam.h; several floats "
                   f"live across it take XMM{n}, XMM{n + 1}... in first-use order)")
        else:
            rec = ("its own body picks the register: XMMn means XMM0..n-1 are busy where it is live (calls that "
                   "clobber them, or other live floats); check the callees' stand-ins clobber what the originals do")
        return ("float params in " + ", ".join(bits) + "; " + rec +
                "; declare floats before the 9th stack dword (a float after 8 stack dwords stays on the stack)")

    def clobber_note(self, va):
        """Registers a stand-in must leave alone / must change: a LTCG caller relies on the callee's real
        clobber set (RULES R6)."""
        try:
            cl = self.cp.clobbers(self.img, va)
        except Exception:
            return ""
        keeps = [r for r in self.SCRATCH if r not in cl]
        saved = sorted(r for r in cl if r in self.SAVED)
        bits = []
        if keeps:
            bits.append("keeps " + "/".join(r.upper() for r in keeps))
        if saved:
            bits.append("changes callee-saved " + "/".join(r.upper() for r in saved))
        return ", ".join(bits)

    def extent_notes(self, va):
        """Warnings about the function's extent: the start list cutting it short, or the start lying inside
        another function."""
        out = []
        ins = self.insns(va)
        fs = self.img.false_starts.get(va)
        if fs and ins:
            w = self.img.window.get(va)
            out.append(f"EXTENT: the start list cuts this function at {w:#x}, but its code continues: real extent "
                       f"{va:#x}-{va + self.size(va):#x}; starts inside it: {', '.join(f'{x:#x}' for x in fs)} "
                       f"(false starts: harness.py compares only the window, so report a split correction for {self.SPLIT_FILE})")
        i = bisect.bisect_left(self.img.starts, va) - 1
        k = 0
        while i >= 0 and k < 4 and va - self.img.starts[i] < 0x3000:
            p = self.img.starts[i]
            pins = self.insns(p)
            if pins and pins[-1].address + pins[-1].size > va:
                out.append(f"EXTENT: {va:#x} lies inside {p:#x} ({p:#x}-{pins[-1].address + pins[-1].size:#x}): probably a "
                           "false start, not a function; check the disassembly and report a split correction instead")
                break
            i, k = i - 1, k + 1
        return out

    def section(self, va):
        for s in self.xbe.sections:
            if s["va"] <= va < s["va"] + s["vsize"]:
                return s["name"]
        return None

    def link_kind(self, va):
        sec = self.section(va)
        if sec != ".text":
            return f"XDK lib ({sec}), non-LTCG"
        if any(a <= va < b for a, b in self.ltcg):
            return "LTCG"
        return "non-LTCG (CRT/RW/lib code in .text)"

    def read(self, va, n):
        try:
            return self.xbe.read_va(va, n)
        except ValueError:
            return b""

    @staticmethod
    def fmt_op(ins):
        s = f"{ins.mnemonic} {ins.op_str}".strip()
        s = s.replace(" ptr ", " ").replace(" + ", "+").replace(" - ", "-").replace(", ", ",")
        if REG32_OPERAND.search(s.split(" ", 1)[-1]) and "movzx" not in s and "movsx" not in s:
            s = s.replace("dword [", "[").replace("xmmword [", "[")   # size implied by the register operand
        return s

    def refs(self, ins):
        """Address constants in an instruction: relocated operands (call/jmp targets excluded)."""
        out = []
        for site in range(ins.address, ins.address + ins.size):
            t = self.tables.relocs.get(site)
            if t is None:
                continue
            if self.section(t) == ".text" and t not in self.starts:
                continue  # a constant that happens to fall in .text, or a jump table
            out.append(t)
        return out

    def branch_target(self, ins):
        if ins.mnemonic in ("call", "jmp") and ins.operands and ins.operands[0].type == self.cp.x86.X86_OP_IMM:
            return ins.operands[0].imm
        return None

    def vcall_slot(self, ins):
        if ins.mnemonic not in ("call", "jmp") or not ins.operands:
            return None
        op = ins.operands[0]
        if op.type == self.cp.x86.X86_OP_MEM and op.mem.base and not op.mem.index and 0 <= op.mem.disp < 0x400:
            return op.mem.disp // 4
        return None

    def mem_offsets(self, ins):
        """(base register, displacement) of memory operands that look like field accesses."""
        out = []
        for op in ins.operands:
            if op.type == self.cp.x86.X86_OP_MEM and op.mem.base:
                b = ins.reg_name(op.mem.base)
                d = op.mem.disp
                if b not in ("esp", "ebp") and 0 <= d < 0x40000:
                    out.append((b, d))
        return out

    def entry_labels(self, va, regs):
        """Linear pass: which entry register (argument) each register holds; yields (insn, labels-before)."""
        X86 = self.cp.x86
        lab = {r: r + "@entry" for r in regs}
        delta, pushes = 0, 0          # esp relative to entry (None = unknown), pushes since the last call
        for ins in self.insns(va):
            yield ins, dict(lab)
            ops, m = ins.operands, ins.mnemonic
            if m == "mov" and len(ops) == 2 and ops[0].type == X86.X86_OP_REG:
                dst = self.cp.PARENT.get(ins.reg_name(ops[0].reg))
                if ops[1].type == X86.X86_OP_REG:
                    src = self.cp.PARENT.get(ins.reg_name(ops[1].reg))
                    if src in lab:
                        lab[dst] = lab[src]
                        continue
                if ops[1].type == X86.X86_OP_MEM and ins.reg_name(ops[1].mem.base) == "esp" \
                        and not ops[1].mem.index and delta is not None and ops[1].mem.disp + delta >= 4:
                    lab[dst] = f"stack+{ops[1].mem.disp + delta:#x}@entry"
                    continue
                lab.pop(dst, None)
                continue
            _, wr = self.cp.regs_rw(ins)
            for r in wr:
                if r in lab and m != "push":
                    lab.pop(r, None)
            if delta is not None:
                if m == "push":
                    delta, pushes = delta - 4, pushes + 1
                elif m == "pop":
                    delta += 4
                elif m in ("sub", "add") and ops and ops[0].type == X86.X86_OP_REG and ins.reg_name(ops[0].reg) == "esp":
                    delta = delta + (ops[1].imm if m == "add" else -ops[1].imm) if ops[1].type == X86.X86_OP_IMM else None
                elif m == "call":
                    t = self.branch_target(ins)
                    rb = self.img.ret_bytes(t) if t is not None else None
                    delta += rb if rb is not None else 4 * pushes
                    pushes = 0
                elif "esp" in wr and m not in ("ret",):
                    delta = None
            if m == "call":
                t = self.branch_target(ins)
                try:
                    cl = self.cp.clobbers(self.img, t) if t is not None else set(self.SCRATCH)
                except Exception:
                    cl = set(self.SCRATCH)
                for r in set(self.SCRATCH) | cl:
                    lab.pop(r, None)

    def setup_consts(self, caller, site, before=7):
        """{register: address} for `mov reg, <address>` in the slice before a call site."""
        ins = self.insns(caller)
        k = next((i for i, x in enumerate(ins) if x.address == site), None)
        out = {}
        if k is None:
            return out
        for p in reversed(ins[max(0, k - before):k]):
            if p.mnemonic == "call" or p.mnemonic.startswith("j"):
                break
            if p.mnemonic == "mov" and p.operands[0].type == self.cp.x86.X86_OP_REG:
                r = self.cp.PARENT.get(p.reg_name(p.operands[0].reg))
                refs = self.refs(p)
                if refs and r not in out and p.operands[1].type == self.cp.x86.X86_OP_IMM:
                    out[r] = refs[0]
        return out

    def call_setup(self, caller, site, before=7, after=2):
        ins = self.insns(caller)
        k = next((i for i, x in enumerate(ins) if x.address == site), None)
        if k is None:
            return []
        j, pre = k - 1, []
        while j >= 0 and len(pre) < before:
            p = ins[j]
            if p.mnemonic == "call" or p.mnemonic.startswith("j") or p.mnemonic == "ret":
                break
            pre.append(p)
            j -= 1
        post = []
        for p in ins[k + 1:k + 1 + after]:
            post.append(p)
            if p.mnemonic in ("call", "ret", "jmp"):
                break
        return [self.fmt_op(p) for p in reversed(pre)] + ["<call>"] + [self.fmt_op(p) for p in post]

    def frame_hints(self, va):
        ins = self.insns(va)
        txt = [self.fmt_op(i) for i in ins]
        h = []
        if any(t.startswith("and esp,0xfffffff") for t in txt):
            h.append("aligned frame (`and esp,-N`): alignment comes from callers/callees (RULES: Alignment)")
        if len(txt) > 1 and txt[0] == "push ecx":
            h.append("prologue `push ecx`: 4-byte local or alignment pad (RULES: Alignment)")
        if any(re.match(r"jmp dword \[\w+\*4\+0x", t) for t in txt):
            h.append("jump table: a `switch` (RULES: Switch); harness MATCH may be partial past the table")
        rets = [i for i in ins if i.mnemonic == "ret"]
        if rets and rets[0].operands:
            h.append(f"callee-pop `ret {rets[0].operands[0].imm:#x}`: member function, __stdcall or __fastcall (RULES: R5)")
        if ins and ins[-1].mnemonic == "jmp" and self.branch_target(ins[-1]) is not None and not rets:
            h.append("ends in a tail jmp")
        edx_ret = sum(1 for k, i in enumerate(ins) if i.mnemonic == "ret" and any(
            "edx" in self.cp.regs_rw(p)[1] for p in ins[max(0, k - 3):k] if p.mnemonic not in ("pop", "call")))
        if edx_ret >= 2:
            h.append("returns in EDX:EAX: an __int64 or an 8-byte struct by value (e.g. CgsID)")
        if any(i.mnemonic in ("fabs", "fpatan", "frndint", "fsqrt") for i in ins):
            h.append("x87 maths: inline-asm helpers (core/maths.h), not CRT")
        if any(t.startswith("rep movs") for t in txt):
            h.append("`rep movs`: struct copy/memcpy of a fixed-size block")
        if any(t.startswith(("movaps", "movups")) for t in txt):
            h.append("movaps/movups: CVec4/__m128 copies (assignment vs copy-construct matters)")
        return h

    @staticmethod
    def harness_cmd(src, drv, standins):
        return (f'python tools/tryfn.py 0x<va>   (diff of one function; whole TU: python tools/harness.py {src} {drv} '
                f'{" ".join(standins)} --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --show)').replace("  ", " ")

    # ---- Ghidra pseudo-C (build/decomp/<tu path>.c, blocks headed `/* ==== NAME @ 0x%08x ...`) ----
    def pseudo_c(self, tu, va, max_lines):
        key = f"@ 0x{va:08x}"
        cands = []
        if tu and tu.startswith("src/"):
            cands.append(os.path.join(ROOT, "build", "decomp", tu[4:].rsplit(".", 1)[0] + ".c"))
        for p in cands:
            r = self._block(p, key)
            if r:
                return self._trim(r, max_lines)
        if self._decomp_index is None:
            self._decomp_index = {}
            for p in glob.glob(os.path.join(ROOT, "build", "decomp", "**", "*.c"), recursive=True):
                for m in re.finditer(r"@ 0x([0-9a-f]{8})", open(p, encoding="utf-8", errors="replace").read()):
                    self._decomp_index.setdefault(m.group(1), p)
        p = self._decomp_index.get(f"{va:08x}")
        return self._trim(self._block(p, key), max_lines) if p else None

    @staticmethod
    def _block(path, key):
        if not path or not os.path.exists(path):
            return None
        t = open(path, encoding="utf-8", errors="replace").read()
        i = t.find(key)
        if i < 0:
            return None
        i = t.rfind("/* ====", 0, i)
        j = t.find("/* ====", i + 7)
        return t[i:j if j > 0 else len(t)]

    LOCAL_DECL = re.compile(r"^\s+[\w\s]+?[\s*]+\w+(\s*\[\w+\])?;$")

    @classmethod
    def _trim(cls, block, max_lines):
        """Drop blank lines, Ghidra warnings and the local-variable declarations (the convention line
        already says which registers are inputs)."""
        ls, body = [], False
        for l in block.splitlines():
            l = l.rstrip()
            if not l.strip() or l.lstrip().startswith(("/* WARNING", "/* ====")):
                continue
            if not body and l.startswith("{"):
                ls.append(l)
                body = None
                continue
            if body is None:
                if cls.LOCAL_DECL.match(l) and "=" not in l and "(" not in l:
                    continue
                body = True
            ls.append(l)
        if len(ls) > max_lines:
            ls = ls[:max_lines] + [f"  ... ({len(ls) - max_lines} more lines in the decomp file)"]
        return "\n".join(ls)


# ---------------------------------------------------------------------------------------------------------
# Generic: pack assembly
# ---------------------------------------------------------------------------------------------------------
class Pack:
    # (max asm lines, max pseudo-C lines, class block lines, sibling file lines, callers shown): first level
    # that fits the budget wins; later levels give up the lowest-value lines first.
    LEVELS = [(140, 40, 80, 60, 2), (140, 40, 60, 50, 1), (140, 32, 45, 40, 1), (120, 24, 40, 36, 1),
              (100, 16, 32, 32, 1), (80, 10, 24, 24, 1), (60, 0, 16, 16, 1)]

    def __init__(self, idx, tables, target, batch, max_insns, max_c, level=0):
        self.idx, self.t, self.tg, self.batch = idx, tables, target, batch
        lv = self.LEVELS[level]
        self.max_insns, self.max_c = min(max_insns, lv[0]), min(max_c, lv[1])
        self.class_cap, self.sib_cap, self.max_sites = lv[2], lv[3], lv[4]
        self.batch_vas = {int(r["va"], 16) for r in batch}
        self.seen_callee, self.seen_data, self.seen_class = set(), set(), set()
        self.header_hits = collections.Counter()
        self.header_fns = collections.defaultdict(set)
        self.extern_vas = sorted(idx.externs)
        self.all_data = sorted(set(self.extern_vas) | set(tables.data_vas))
        self.tu_classes = collections.defaultdict(collections.OrderedDict)   # tu -> class -> priority
        self.class_offs = collections.defaultdict(set)
        self.class_vas = collections.defaultdict(set)
        self._tu_structs = {}

    # ---- naming helpers ----
    SCALARS = {"bool", "char", "short", "int", "long", "float", "double", "unsigned", "signed", "__int64",
               "BYTE", "WORD", "DWORD", "BOOL", "UINT", "INT"}

    def object_limit(self, base, ty, dims):
        """(bytes the global at base is known to span, element size or None, count or None)."""
        words = re.sub(r"\W", " ", ty).split() if ty else []
        tyn = words[-1] if words else ""
        es = 4 if "*" in ty else self.idx.type_size(ty)
        count = 1
        if dims:
            count = 1
            for d in re.findall(r"\[([^\]]*)\]", dims):
                v = self.idx.eval_dim(d)
                count = count * v if (v and count) else None
        j = bisect.bisect_right(self.all_data, base)
        nxt = self.all_data[j] - base if j < len(self.all_data) else 1 << 30
        if es and count:
            return min(es * count, max(nxt, es)), es, count
        if es:   # array of unknown length: at most 16 elements, and not past the next known global
            return min(es * 16, max(nxt, es)), es, None
        unknown = 0x40 if tyn not in self.SCALARS else 8
        return min(unknown, nxt), None, None

    def data_name(self, va):
        """(display name, type/notes, declaring header) for a data address. A global only claims an address
        inside its known size (element size x count; unknown counts stop at 16 elements or the next global)."""
        if va in self.idx.externs:
            ty, nm, p, n = self.idx.externs[va][:4]
            return nm, ty, f"{p}:{n}"
        if va in self.t.sym:
            r = self.t.sym[va]
            return r["name"], r.get("notes", ""), ""
        if va in self.t.strings:
            return '"' + self.t.strings[va][:60] + '"', "string literal", ""
        found = []
        evs = self.extern_vas
        i = bisect.bisect_right(evs, va) - 1
        while i >= 0 and va - evs[i] < 0x80000:
            base = evs[i]
            i -= 1
            ty, nm, p, n, dims = self.idx.externs[base]
            off = va - base
            lim, es, count = self.object_limit(base, ty, dims)
            if off >= lim:
                continue
            words = re.sub(r"\W", " ", ty).split() if ty else []
            tyn = words[-1] if words else ""
            label = f"{nm}+{off:#x}"
            eo = off
            if es and dims:
                label = f"{nm}[{off // es}]" + (f"+{off % es:#x}" if off % es else "")
                eo = off % es
            f = {} if "*" in ty else self.idx.struct_fields(tyn)
            fld, rank = None, 2
            if f:
                if eo in f:
                    rank, fld = 0, f[eo]
                else:
                    below = [x for x in f if x < eo]
                    if below:
                        o = max(below)
                        rank = 1
                        fld = (f[o][0] + f" @+{o:#x}, +{eo - o:#x} inside", f[o][1], f[o][2])
                        mt = re.match(r"\s*(?:const\s+)?(\w+)\s+\w+\s*(\[[^\]]*\])?", f[o][0])
                        rem = eo - o
                        if mt and mt.group(2) and "*" not in f[o][0]:   # an array member: element index
                            es_ = self.idx.type_size(mt.group(1))
                            if es_:
                                fld = (f[o][0] + f" @+{o:#x}: [{rem // es_}]+{rem % es_:#x}", f[o][1], f[o][2])
                                rem = rem % es_
                        inner = self.idx.struct_fields(mt.group(1)) if mt else {}
                        if rem in inner:
                            fld = (fld[0] + f" = {mt.group(1)} `{inner[rem][0]}`", fld[1], fld[2])
            found.append((rank, off, (label, tyn + (f" field `{fld[0]}` ({fld[1]}:{fld[2]})" if fld else ""), f"{p}:{n}")))
            if rank == 0:
                break
        best = min(found, key=lambda x: (x[0], x[1]))[2] if found else None
        j = bisect.bisect_right(self.t.data_vas, va) - 1
        if not best and j >= 0 and va - self.t.data_vas[j] < 0x40:
            nb = bisect.bisect_right(self.extern_vas, self.t.data_vas[j])
            if nb >= len(self.extern_vas) or self.extern_vas[nb] > va:
                best = (f"{self.t.data_names[j]}+{va - self.t.data_vas[j]:#x}?", "", "")
        return best or ("", "", "")

    def global_type(self, addr):
        """Struct type of a declared global at exactly addr (or the field type at a known offset)."""
        if addr in self.idx.externs:
            ty = self.idx.externs[addr][0]
            return "" if "*" in ty else (re.sub(r"\W", " ", ty).split() or [""])[-1]
        nm, ty, _ = self.data_name(addr)
        m = re.search(r"field `(?:const\s+)?(\w+)\s+\w+", ty or "")
        return m.group(1) if m and "@+" not in ty else ""

    def name_addrs(self, text):
        def sub(m):
            v = int(m.group(0), 16)
            n = self.data_name(v)[0] if self.tg.section(v) != ".text" else self.t.name(v)
            return f"{m.group(0)}{{{n}}}" if n else m.group(0)
        return re.sub(r"0x[0-9a-f]{5,8}\b", sub, text)

    def value_preview(self, va, ins_text):
        sec = self.tg.section(va)
        b = self.tg.read(va, 8)
        if sec in (".text",) or len(b) < 4:
            return sec or ""
        if self.tg.FLOAT_OPS.match(ins_text.split(" ", 1)[0]) or ins_text.startswith("fld"):
            if "qword" in ins_text and len(b) >= 8:
                return f"{sec} double {struct.unpack('<d', b)[0]:g}"
            return f"{sec} float {struct.unpack('<f', b[:4])[0]:g}" + (" (pooled literal: write the constant)" if sec == ".rdata" else "")
        if va in self.t.strings:
            return sec
        if sec == ".rdata":
            raw = self.tg.read(va, 64)
            z = raw.find(b"\0")
            if z >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in raw[:z]):
                return f'.rdata string "{raw[:z].decode("latin1")}"'
        v = struct.unpack('<I', b[:4])[0]
        return f"{sec} dword {v:#x}" if v or sec == ".rdata" else sec

    def note_header(self, ref, fn):
        if ref:
            p = ref.split(":")[0]
            if p.startswith("include/"):
                self.header_hits[p] += 1
                self.header_fns[p].add(fn)

    def want_class(self, cls, prio, offs=(), vas=()):
        """Queue a class's declaration block for this TU's Types section (prio 0 = this type, 1 = callee)."""
        if not cls or not self.idx.extent(cls):
            return
        if self.idx.extent(cls)[0].startswith("include/core/"):
            return   # maths types (CVec4, CMatrix): every agent knows them; not worth the budget
        cur = self.tu_classes[self.cur_tu]
        cur[cls] = min(prio, cur.get(cls, prio))
        self.class_offs[cls] |= set(offs)
        self.class_vas[cls] |= set(vas)

    def tu_structs(self, tu):
        """Structs the TU already uses: defined in headers its src/driver include, named in its src, or
        declared in include/<its directory>/."""
        if tu in self._tu_structs:
            return self._tu_structs[tu]
        base = tu[4:].rsplit(".", 1)[0] if tu.startswith("src/") else tu
        out = set()
        for f in (tu, f"harness/{base}.drv.cpp"):
            for inc in self.idx.includes(f):
                out |= self.idx.path_structs.get("include/" + inc, set())
            words = set(re.findall(r"\b[A-Z]\w+", "\n".join(self.idx.lines.get(f, []))))
            out |= {w for w in words if w in self.idx.fields}
        d = "include/" + os.path.dirname(base) + "/"
        for p, ss in self.idx.path_structs.items():
            if p.startswith(d) and p.count("/") == d.count("/"):
                out |= ss
        self._tu_structs[tu] = out
        return out

    def best_structs(self, offsets, allowed, limit=2):
        """Structs among `allowed` whose commented field offsets cover most of `offsets` (best effort)."""
        offs = set(offsets)
        if len(offs) < 3:
            return []
        scored = []
        for s in allowed:
            f = self.idx.struct_fields(s)
            hit = len(offs & f.keys())
            if hit >= 3 and hit >= 0.6 * len(offs):
                scored.append((hit, -len(f), s))
        scored.sort(reverse=True)
        return [s for _, _, s in scored[:limit]]

    # ---- callees ----
    def callee_line(self, va, fn):
        nm = self.t.name(va)
        d = self.idx.fn_defs.get(va)
        inline = bool(d and d[3].startswith(self.tg.INLINE_MARKER))
        if d and not nm and d[3]:
            dl = d[3][len(self.tg.INLINE_MARKER):] if inline else d[3]
            nm = self.idx._qualname(d[0], d[1], dl.split("(")[0] + "(")
        decl = self.idx.decls(va, nm)
        if not nm and decl:
            nm = decl[0][2]
        inline = inline or any(x[3] for x in decl)
        if "::" in nm:
            self.want_class(nm.rpartition("::")[0], 1, vas=(va,))
        if va in self.seen_callee:
            return f"- `{va:#x}` {nm} (see above)"
        self.seen_callee.add(va)
        fr = self.tg.first_reads(va) if not d else ""
        parts = [f"- `{va:#x}` **{nm or '?'}**: {self.tg.convention(va)}" + (f" (first reads {fr})" if fr else "")]
        kind = self.tg.link_kind(va)
        if kind != "LTCG":
            lib = self.t.lib.get(va)
            parts.append(f"{kind}" + (f" [{lib[1]}]" if lib else "") + ": stub must let pointers escape, write out-buffers, clobber EAX/ECX/EDX")
        vs = self.t.vslots.get(va)
        if vs:
            parts.append("virtual: " + ", ".join(f"slot {s} of {self.t.vtname.get(v, hex(v))}" for v, s in vs[:3]))
        if inline:
            parts.append("HEADER INLINE: called out of line here, so calling it out of line needs `#pragma inline_depth(0)` "
                         "around the caller (or the copy inlines)")
        tu = self.t.tu_of(va)
        if va in self.batch_vas:
            parts.append("in this batch")
        elif tu and tu == self.cur_tu:
            parts.append("same TU" + ("" if d else ", not yet decompiled (decompile bottom-up if small)"))
        elif tu:
            parts.append(f"TU {tu}")
        if d:
            st = "NONMATCHING" if "NONMATCHING" in d[2] else "matching"
            parts.append(f"defined {d[0]}:{d[1]} ({st}; can be included as the real callee)")
        parts.append("decl " + ", ".join(f"{p}:{n}" for p, n, _, _ in decl) if decl else "no decl")
        for p, n, _, _ in decl:
            self.note_header(f"{p}:{n}", fn)
        hint = self.tg.decl_hint(va, "::" in nm or bool(vs))
        if hint and not decl:
            parts.append(hint)
        si = self.idx.find_standin(nm, va)
        parts.append("stand-in " + ", ".join(si) if si else "no stand-in")
        xh = self.tg.xmm_hint(va, standin=not d)
        if xh:
            parts.append(xh)
        if not si and not d and kind == "LTCG":
            cn = self.tg.clobber_note(va)
            if cn:
                parts.append(f"stand-in must match its clobbers: {cn}")
        return "; ".join(parts)

    # ---- one function ----
    def function(self, r):
        va = int(r["va"], 16)
        tu = self.cur_tu = r["tu"]
        ins = self.tg.insns(va)
        size = self.tg.size(va)
        nm = r.get("name") or self.t.name(va)
        decl = self.idx.decls(va, nm)
        if not nm and decl:
            nm = decl[0][2]
        out = [f"### `{va:#x}` {nm or ''} ({size:#x} bytes, {va:#x}-{va + size:#x})", ""]
        for e in self.tg.extent_notes(va):
            out.append(f"- **{e}**")
        bsz = int(str(r.get("size") or 0), 0)
        if bsz and abs(bsz - size) > 0x10 and not self.tg.img.false_starts.get(va):
            out.append(f"- note: the batch lists {bsz:#x} bytes; the disassembly ends at {va + size:#x}")
        vs = self.t.vslots.get(va)
        fr = self.tg.first_reads(va)
        out.append(f"- **convention**: {self.tg.convention(va)}" + (f"; first reads {fr}" if fr else ""))
        hint = self.tg.decl_hint(va, "::" in (nm or "") or bool(vs))
        if hint:
            out.append(f"- **declaration**: {hint}")
        xh = self.tg.xmm_hint(va, standin=False)
        if xh:
            out.append(f"- **xmm**: {xh}")
        ah = self.tg.align_hint(va)
        if ah:
            out.append(f"- **alignment**: {ah}")
        this_cls = []
        if vs:
            out.append("- **virtual**: " + ", ".join(f"slot {s} of {self.t.vtname.get(v, hex(v))}" for v, s in vs[:4])
                       + " (virtual: keeps its declared thiscall, this=ECX)")
            for v, _ in vs[:2]:
                b = self.t.vtable_base(v)
                if b:
                    cls, sl, n = b
                    out.append(f"- **base class**: the {n} vtables sharing {self.t.vtname.get(v, hex(v))}'s interface "
                               f"have {cls} methods in slots {', '.join(map(str, sl))}: derive it from {cls} "
                               f"(`class {self.t.vtname.get(v, 'X')} : public {cls}`)")
                    this_cls.append(cls)
        for p, n, _, _ in decl:
            out.append(f"- **already declared**: {p}:{n}")
            self.note_header(f"{p}:{n}", va)
            enc = self.idx.enclosing(p, n)
            if enc:
                this_cls.append(enc)
        if va in self.idx.fn_defs:
            d = self.idx.fn_defs[va]
            out.append(f"- **already defined**: {d[0]}:{d[1]} {d[2][:160]}")
        try:
            import tryfn
            best = tryfn.best_attempt(va)
        except Exception:   # (no attempt log; ctxpack works without it)
            best = None
        if best:
            n_att = len(tryfn.read_log(va))
            out.append(f"- **best earlier attempt**: score {best[0]} (attempt {best[1]['n']} of {n_att}, {best[1]['time']}): "
                       f"`python tools/tryfn.py --best {va:#x}`; start from it if the src copy scores worse")
        out += self.lookalike_lines(va)
        for h in self.tg.frame_hints(va):
            if not (hint and h.startswith("callee-pop")):
                out.append(f"- hint: {h}")
        # callers
        cs = self.t.callers.get(va, [])
        seen_callers, shown = set(), 0
        arg_types = {}   # entry register -> struct type, from callers loading a typed global into it
        for caller, site in cs[:8]:
            for reg, addr in self.tg.setup_consts(caller, site).items():
                ty = self.global_type(addr)
                if ty:
                    arg_types.setdefault(reg + "@entry", ty)
        if cs:
            out.append(f"- **callers** ({len(cs)} sites): " + ", ".join(f"{s:#x}" for _, s in cs[:6])
                       + (" ..." if len(cs) > 6 else ""))
            for caller, site in cs:
                if caller in seen_callers or shown >= self.max_sites:
                    continue
                seen_callers.add(caller)
                setup = self.tg.call_setup(caller, site)
                if setup:
                    txt = self.name_addrs("; ".join(setup))
                    out.append(f"  - site {site:#x} in {caller:#x}{(' ' + self.t.name(caller)) if self.t.name(caller) else ''}: `" + txt + "`")
                    shown += 1
        elif not vs:
            out.append("- **callers**: none direct (virtual/callback? pin it with PIN_FUNC/PIN_METHOD in the driver)")
        # disassembly + collect refs
        regs = self.tg.conv_regs(va)
        callees, vcalls, data, offs = [], [], collections.OrderedDict(), collections.defaultdict(set)
        lines = []
        for k, (i, lab) in enumerate(self.tg.entry_labels(va, regs)):
            t = self.tg.fmt_op(i)
            note = []
            bt = self.tg.branch_target(i)
            if bt is not None and not (va <= bt < va + size):
                if bt not in callees:
                    callees.append(bt)
                note.append(self.t.name(bt) or (self.idx.fn_defs[bt][3].split("(")[0] if bt in self.idx.fn_defs else ""))
            else:
                for a in self.tg.refs(i):
                    if va <= a < va + size:
                        continue
                    if a not in data:
                        data[a] = t
                    note.append(self.data_name(a)[0])
            sl = self.tg.vcall_slot(i)
            if sl is not None:
                vcalls.append(sl)
                note.append(f"vcall slot {sl}")
            for b, d in self.tg.mem_offsets(i):
                if any(i.address + q in self.t.relocs for q in range(i.size)) and d > 0x10000:
                    continue
                offs[lab.get(b, "other")].add(d)
            note = [n for n in note if n]
            if t in ("nop", "int3", "mov edi,edi", "lea ecx,[ecx]", "lea esp,[esp]") or t.startswith("lea esi,[esi"):
                continue   # alignment padding
            if k < self.max_insns:
                lines.append(f"{i.address:x}: {t}" + (f"  ; {', '.join(note)}" if note else ""))
        if len(ins) > self.max_insns:
            lines.append(f"... {len(ins) - self.max_insns} more (python tools/xbedis.py orig/default.xbe {va:#x} {len(ins)})")
        out += ["", "```asm"] + lines + ["```"]
        # pseudo-C
        c = self.tg.pseudo_c(tu, va, self.max_c) if self.max_c else None
        if c:
            out += ["", "```c", c, "```"]
        # callees
        if callees or vcalls:
            out += ["", "**Callees**"]
            out += [self.callee_line(c_, va) for c_ in callees]
            if vcalls:
                out.append(f"- virtual calls through slots {sorted(set(vcalls))} (vtable slot = offset/4)")
        # data
        if data:
            out += ["", "**Globals / data**"]
            for a, t in data.items():
                nm_, ty, decl_ = self.data_name(a)
                if a in self.seen_data:
                    out.append(f"- `{a:#x}` {nm_} (see above)")
                    continue
                self.seen_data.add(a)
                kind = self.tg.section(a)
                bits = [f"`{a:#x}` {nm_ or '?'}"]
                if kind == ".text":
                    bits.append("code address (function pointer/callback: its address is taken, so it keeps its declared convention)")
                else:
                    bits.append(self.value_preview(a, t))
                if ty:
                    bits.append(ty)
                bits.append(f"decl {decl_}" if decl_ else "no decl")
                self.note_header(decl_, va)
                ms = [f"{p}:{n}" for p, n in self.idx.mentions(a, "harness/", 1)]
                if ms:
                    bits.append("harness " + ", ".join(ms))
                out.append("- " + "; ".join(bits))
        # field offsets
        if offs:
            out += ["", "**Field offsets** (by entry register; `other` = derived pointers)"]
            for lab_, s in sorted(offs.items(), key=lambda x: (x[0] == "other", x[0])):
                out.append(f"- {lab_}: " + " ".join(f"+{o:#x}" for o in sorted(s)[:24]) + (" ..." if len(s) > 24 else ""))
            cands = []   # (struct, entry label it applies to or None = all offsets)
            cls = nm.rpartition("::")[0] if "::" in (nm or "") else ""
            for c_ in [cls] + this_cls + [self.t.vtname.get(v, "") for v, _ in (vs or [])] \
                    + [os.path.splitext(os.path.basename(tu))[0]]:
                if c_ and self.idx.struct_fields(c_) and c_ not in [c for c, _ in cands]:
                    cands.append((c_, None))
            for lab_, ty in arg_types.items():
                if lab_ in offs and self.idx.struct_fields(ty):
                    cands = [(ty, lab_)] + [c for c in cands if c[0] != ty]
            main = max((s for l_, s in offs.items() if l_ != "other"), key=len, default=set())
            allo_all = set().union(*offs.values())
            named = any(o in self.idx.struct_fields(c_) for c_, l_ in cands for o in (offs[l_] if l_ else allo_all))
            if not named:   # guess only when no own/this/caller-passed type explains any offset
                for c_ in self.best_structs(main, self.tu_structs(tu)):
                    if c_ not in [c for c, _ in cands]:
                        cands.append((c_, "guess"))
            for c_, lab_ in cands[:3]:
                f = self.idx.struct_fields(c_)
                allo = offs[lab_] if lab_ and lab_ != "guess" else (main if lab_ == "guess" else allo_all)
                hit = sorted(o for o in allo if o in f)
                if not hit:
                    continue
                ext = self.idx.extent(c_) or ("?", 0, 0)
                self.note_header(ext[0], va)
                self.want_class(c_, 0 if lab_ != "guess" else 1, offs=allo)
                desc = ", ".join(f"+{o:#x} `{f[o][0]}`" for o in hit[:10])
                why = (f" ({lab_}: callers pass a {c_})" if lab_ and lab_ != "guess"
                       else " (guess: a struct this TU already uses)" if lab_ == "guess" else "")
                out.append(f"- struct **{c_}**{why} ({ext[0]}:{ext[1]}): {len(hit)}/{len(allo)} offsets named" + (f": {desc}" if desc else ""))
        for c_ in [cls for cls in ([nm.rpartition("::")[0]] if "::" in (nm or "") else []) + this_cls]:
            self.want_class(c_, 0, offs=set().union(*offs.values()) if offs else (), vas=(va,))
        out.append("")
        return out

    _lookalike = None   # tools/lookalike.Index, shared by the packs of every level

    def lookalike_lines(self, va):
        """Functions whose instruction shapes are most like this one's (tools/lookalike.py), and the source of the
        best MATCHing one when it is at least 85% alike: copy-pasted code or the same inline expanded elsewhere,
        so its source is the best starting point."""
        if Pack._lookalike is None:
            try:
                import lookalike
                Pack._lookalike = lookalike.Index()
            except Exception as e:   # (no build/progress.json yet, or no original): the pack works without it
                print(f"ctxpack: no look-alikes ({type(e).__name__}: {e})", file=sys.stderr)
                Pack._lookalike = False
        if not Pack._lookalike:
            return []
        hits = [h for h in Pack._lookalike.rank(va, top=3, floor=0.75) if h[0] not in self.batch_vas]
        if not hits:
            return []
        where = lambda w: f", {self.idx.fn_defs[w][0]}:{self.idx.fn_defs[w][1]}" if w in self.idx.fn_defs else ""
        out = ["- **look-alikes** (instruction shapes, tools/lookalike.py): "
               + ", ".join(f"{w:#x} {s:.0%} {st}{where(w)}" for w, s, st in hits)]
        best = next((h for h in hits if h[2] == "MATCH" and h[1] >= 0.85 and h[0] in self.idx.fn_defs), None)
        if best and self.sib_cap:
            import lookalike
            path, line = self.idx.fn_defs[best[0]][:2]
            body = lookalike.source_block((path, line - 1, self.idx.lines[path]), cap=self.sib_cap)
            out += [f"  matching source of {best[0]:#x} (start from it; diff the two disassemblies for what changes):",
                    "```cpp"] + body + ["```"]
        return out

    # ---- per TU ----
    def tu_matching(self, path):
        """(matching, annotated) functions of a src file: build/progress.json if present, else annotations."""
        res = self.t.progress.get(path)
        if res:
            return sum(1 for v in res.values() if v == "MATCH"), len(res)
        ds = [d for d in self.idx.fn_defs.values() if d[0] == path]
        return sum(1 for d in ds if "NONMATCHING" not in d[2]), len(ds)

    def sibling(self, tu):
        """Nearest src file in the same directory with a driver, preferring one that fully matches."""
        d = os.path.dirname(tu)
        rng = self.t.tu_range(tu) or (0, 0)
        starts = {p: a for a, b, p in self.t.tus}
        best = None
        for p in self.idx.lines:
            if not p.startswith("src/") or not p.endswith(".cpp") or os.path.dirname(p) != d or p == tu:
                continue
            drv = f"harness/{p[4:].rsplit('.', 1)[0]}.drv.cpp"
            if drv not in self.idx.lines:
                continue
            ok, n = self.tu_matching(p)
            if not ok:
                continue
            key = (0 if ok == n else 1, abs(starts.get(p, 1 << 30) - rng[0]))
            if best is None or key < best[0]:
                best = (key, p, drv, ok, n)
        return best[1:] if best else None

    def trim_src(self, path, cap):
        ls = self.idx.lines[path]
        out = [l for l in ls if self.idx.INCLUDE_RE.match(l)][:8]
        blocks = self.idx.func_blocks(path)
        blocks = sorted(blocks, key=lambda b: ("NONMATCHING" in b[2], b[1] - b[0]))
        chosen = []
        room = cap - len(out)
        for a, b, _ in blocks:
            body = [ls[a]] + [l for l in ls[a + 1:b + 1] if l.strip() and not l.strip().startswith("//")]
            if len(body) <= room:
                chosen.append((a, body))
                room -= len(body) + 1
            if room < 5:
                break
        for _, body in sorted(chosen):
            out.append("")
            out += body
        return out

    def trim_drv(self, path, cap):
        ls = [l.rstrip() for l in self.idx.lines[path]]
        keep, entry, depth = [], [], 0
        in_entry = False
        for l in ls:
            if not l.strip() or l.strip().startswith("//"):
                continue
            if "HarnessEntry" in l and "(" in l:
                in_entry = True
            if in_entry:
                entry.append(l)
                depth += l.count("{") - l.count("}")
                if "{" in "".join(entry) and depth <= 0:
                    in_entry = False
                continue
            keep.append(l)
        entry = entry[:24]
        room = max(cap - len(entry), 8)
        if len(keep) > room:
            keep = keep[:room - 1] + ["// ..."]
        return keep + entry

    def tu_section(self, tu, fns):
        base = tu[4:].rsplit(".", 1)[0] if tu.startswith("src/") else tu
        drv = f"harness/{base}.drv.cpp"
        stand = sorted(rel(p) for p in glob.glob(os.path.join(ROOT, "harness", base + ".*"))
                       if not p.endswith(".drv.cpp"))
        rng = self.t.tu_range(tu)
        out = [f"## TU {tu}" + (f" ({rng[0]:#x}-{rng[1]:#x})" if rng else ""), ""]
        src_ok = os.path.exists(os.path.join(ROOT, tu))
        ok, n_ann = self.tu_matching(tu) if src_ok else (0, 0)
        out.append(f"- src: {f'exists, {n_ann} annotated functions ({ok} matching)' if src_ok else 'MISSING (create it)'}"
                   + (f"; includes: {', '.join(self.idx.includes(tu))}" if src_ok else ""))
        if os.path.exists(os.path.join(ROOT, drv)):
            out.append(f"- driver: {drv}; includes: {', '.join(self.idx.includes(drv)) or '-'}")
        else:
            out.append(f"- driver: MISSING (create {drv})")
        if stand:
            out.append("- stand-in files (progress.py links all of them; check before adding one): " + ", ".join(stand))
        out.append(f"- run: `{self.tg.harness_cmd(tu, drv, [s for s in stand if s.endswith('.cpp')])}` "
                   f"(append any harness/{base}.<name>.cpp you add)")
        cls = os.path.splitext(os.path.basename(tu))[0]
        own = [p for p in self.idx.lines if p.startswith("include/") and os.path.basename(p) == cls + ".h"]
        if own:
            out.append(f"- class header: {', '.join(own)}")
        rel_h = collections.Counter()
        for p, fs in self.header_fns.items():
            n = len(fs & fns)
            if n:
                rel_h[p] = n * 10 + self.header_hits[p]
        if rel_h:
            out.append("- relevant headers (by references from this TU's batch functions): "
                       + ", ".join(f"{p} ({len(self.header_fns[p] & fns)} fn)" for p, _ in rel_h.most_common(6)))
        # template to copy: a matching sibling, when this TU has nothing matching yet
        if not ok and self.sib_cap:
            sib = self.sibling(tu)
            if sib:
                s_src, s_drv, s_ok, s_n = sib
                out += ["", f"**Template: {s_src}** ({s_ok}/{s_n} matching; trimmed, blank/comment lines dropped) "
                        f"and its driver {s_drv}", "", "```cpp"] + self.trim_src(s_src, self.sib_cap) + ["```", "", "```cpp"] \
                    + self.trim_drv(s_drv, self.sib_cap) + ["```"]
        # declaration blocks of the this types and callee classes
        cl = [(p, c) for c, p in self.tu_classes.get(tu, {}).items() if c not in self.seen_class]
        cl.sort(key=lambda x: x[0])
        blocks = []
        for prio, c in cl[:8]:
            cap = self.class_cap if prio == 0 else max(12, self.class_cap // 2)
            b = self.idx.class_block(c, self.class_offs.get(c, ()), self.class_vas.get(c, ()) | fns, cap)
            if not b:
                continue
            self.seen_class.add(c)
            path, a, z, ls, cut = b
            blocks += ["", f"`{c}` ({path}:{a}-{z}" + (f"; {cut} lines cut, touched fields kept" if cut else "") + ")",
                       "```cpp"] + ls + ["```"]
        if blocks:
            out += ["", "**Types** (declaration blocks of the `this` types and callee classes; blank/comment lines dropped)"] + blocks
        out.append("")
        return out

    def build(self, name):
        by_tu = collections.OrderedDict()
        for r in self.batch:
            by_tu.setdefault(r["tu"], []).append(r)
        fn_parts = collections.OrderedDict()
        for tu, rs in by_tu.items():
            fn_parts[tu] = [self.function(r) for r in rs]
        out = [f"# Context pack: batch {name}", "",
               "Generated by tools/ctxpack.py. Conventions are read off the original by convprobe "
               "(`regs[...]` registers read before written (`first reads eax@<addr>` = the evidence), `esi(fwd 0x..)` = only left for that callee; "
               "`stack[+4,...]` stack slots; `ret N` callee-pop). "
               "`decl`/`stand-in` are greps of include/ and harness/ by address and name; \"no decl\" means none found. "
               "Struct matches are limited to the function's own/this/caller-passed types and structs the TU already uses. "
               "Rules: docs/RULES.md.", ""]
        for tu, parts in fn_parts.items():
            fns = {int(r["va"], 16) for r in by_tu[tu]}
            out += self.tu_section(tu, fns)
            for p in parts:
                out += p
        return "\n".join(out) + "\n"


def make_pack(idx, tables, target, batch, name, max_insns, max_c, budget_chars):
    """Build at the richest level that fits the budget (characters ~ 4 per token)."""
    text = ""
    for lv in range(len(Pack.LEVELS)):
        text = Pack(idx, tables, target, batch, max_insns, max_c, lv).build(name)
        if os.environ.get("CTXPACK_LEVELS"):
            print(f"  level {lv}: {len(text)} chars")
        if len(text) <= budget_chars:
            return text, lv
    return text, len(Pack.LEVELS) - 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("batch")
    ap.add_argument("--out")
    ap.add_argument("--max-insns", type=int, default=140)
    ap.add_argument("--max-c-lines", type=int, default=60)
    ap.add_argument("--tokens-per-fn", type=int, default=1000, help="budget: tokens per batch function (4 chars each)")
    ap.add_argument("--as-new", action="store_true",
                    help="hide existing definitions of the batch functions (regenerate an old batch's pack for comparison)")
    a = ap.parse_args()
    t0 = time.time()
    batch = json.load(open(os.path.join(ROOT, "build", f"batch_{a.batch}.json")))
    tables = Tables()
    target = XboxMsvcTarget(tables)
    idx = RepoIndex(*target.IMAGE)
    if a.as_new:
        for r in batch:
            idx.fn_defs.pop(int(r["va"], 16), None)
    text, lv = make_pack(idx, tables, target, batch, a.batch, a.max_insns, a.max_c_lines,
                         a.tokens_per_fn * max(len(batch), 4) * 4)
    out = a.out or os.path.join(ROOT, "build", f"ctxpack_{a.batch}.md")
    with open(out, "w", encoding="utf-8") as f:
        f.write(text)
    print(f"{rel(out)}: {len(batch)} functions, {len(text)} chars (~{len(text) // 4} tokens), level {lv}, {time.time() - t0:.1f}s")


if __name__ == "__main__":
    main()
