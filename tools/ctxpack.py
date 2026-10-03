"""ctxpack: a per-batch context pack, so a decompilation agent doesn't spend its first 30 calls on orientation.

usage: python tools/ctxpack.py <batch-name> [--out FILE] [--max-insns N] [--max-c-lines N]

Reads build/batch_<name>.json (a list of {tu, va, size, name}) and writes build/ctxpack_<name>.md with,
per function: address range, compact disassembly (call targets and data addresses named), the Ghidra
pseudo-C, its own calling convention, callees (name, convention, where declared / defined / stood in),
globals and data (name, type, declaring header, value), the field offsets it touches matched against
struct definitions, and how two original call sites set up the call. Per TU: which source, driver and
stand-in files exist, their includes, and the most relevant headers.

Layout of this file, so it can be ported to another platform/compiler:
  * RepoIndex       generic: scans the repo's C/C++ sources and headers (annotations, address comments,
                    extern globals, struct field-offset comments, includes). No platform knowledge.
  * Tables          generic: the project's CSV tables (symbols, TU split, vtables, call graph, relocs).
  * XboxMsvcTarget  platform adapter: XBE image, x86 disassembly (capstone), MSVC 7.1 LTCG conventions
                    (tools/convprobe.py), Ghidra pseudo-C layout. Replace this class for another target.
  * Pack            generic: assembles the markdown from the two layers above.
The repo conventions it relies on: `// FUNCTION: 0x<va>` above definitions in src/, `// 0x<va>` comments on
declarations in include/, `// +0x<off>` comments on struct fields, harness/<tu>.drv.cpp and
harness/<tu>.<name>.cpp next to src/<tu>.cpp.
"""
import argparse
import bisect
import collections
import csv
import glob
import json
import os
import re
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
HEX = re.compile(r"0x([0-9A-Fa-f]{5,8})\b")


def rel(p):
    return os.path.relpath(p, ROOT).replace("\\", "/")


# ---------------------------------------------------------------------------------------------------------
# Generic: repository index (C/C++ sources and headers)
# ---------------------------------------------------------------------------------------------------------
class RepoIndex:
    """Everything the agent would otherwise grep for. Address range filters out small constants."""

    STRUCT_RE = re.compile(r"^\s*(?:typedef\s+)?(?:struct|class|union)\s+(?:__declspec\([^)]*\)\s*)?(\w+)\b([^;]*)$")
    FIELD_RE = re.compile(r";\s*//\s*\+?0x([0-9A-Fa-f]{1,6})\b")
    EXTERN_RE = re.compile(r"^\s*extern\s+(?:\"C\"\s+)?(.+?)\s*\b(\w+)\s*(\[[^\]]*\])?\s*;\s*//.*?0x([0-9A-Fa-f]{5,8})\b")
    FUNC_RE = re.compile(r"//\s*FUNCTION:\s*0x([0-9A-Fa-f]+)([^\n]*)")
    NAMED_OFF_RE = re.compile(r"\bm_[a-z]{0,3}([0-9A-Fa-f]{2,6})\s*(?:\[[^\]]*\])?\s*;")
    INCLUDE_RE = re.compile(r"^\s*#\s*include\s*[<\"]([^>\"]+)[>\"]")

    def __init__(self, lo, hi):
        self.lines = {}                                  # path -> [lines]
        self.va_mentions = collections.defaultdict(list)  # va -> [(path, lineno)]  (include/ and harness/)
        self.fn_defs = {}                                # va -> (path, lineno, annotation tail, definition line)
        self.externs = {}                                # va -> (type, name, path, lineno)
        self.fields = collections.defaultdict(dict)      # struct -> {off: (decl, path, lineno)}
        self.extents = collections.defaultdict(list)     # struct -> [(path, first, last)]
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
                self.externs.setdefault(int(m.group(4), 16), (m.group(1).strip(), m.group(2), path, i + 1, bool(m.group(3))))

    def _scan_structs(self, path, ls):
        stack, pending = [], None   # stack of (name or None, first line)
        for i, l in enumerate(ls):
            code = l.split("//", 1)[0]
            m = self.STRUCT_RE.match(code)
            if m and not code.rstrip().endswith(";"):
                pending = m.group(1)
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
                    stack.append((pending, i + 1))
                    pending = None
                elif ch == "}" and stack:
                    n, first = stack.pop()
                    if n:
                        self.extents[n].append((path, first, i + 1))

    # ---- queries ----
    def mentions(self, va, top=None, limit=4):
        out = [(p, n) for p, n in self.va_mentions.get(va, []) if top is None or p.startswith(top)]
        return out[:limit]

    def find_decl(self, name, va):
        """Where a function is declared: an include/ line with its address, else its (qualified) name."""
        hits = [f"{p}:{n}" for p, n in self.mentions(va, "include/", 2)]
        if hits or not name:
            return hits
        cls, _, meth = name.rpartition("::")
        pat = re.compile(r"\b" + re.escape(meth) + r"\s*\(")
        for path, ls in self.lines.items():
            if not path.startswith("include/"):
                continue
            ranges = [(a, b) for p, a, b in self.extents.get(cls, []) if p == path] if cls else None
            if cls and not ranges:
                continue
            for i, l in enumerate(ls):
                if pat.search(l.split("//", 1)[0]) and (not ranges or any(a <= i + 1 <= b for a, b in ranges)):
                    hits.append(f"{path}:{i + 1}")
                    break
            if len(hits) >= 2:
                break
        return hits

    def find_standin(self, name, va):
        """Harness files mentioning the address, or defining the name (a line with `name(` not ending in ;)."""
        hits = [f"{p}:{n}" for p, n in self.mentions(va, "harness/", 3)]
        if name and not hits:
            meth = name.rpartition("::")[2]
            pat = re.compile(r"\b" + re.escape(name if "::" in name else meth) + r"\s*\(")
            for path, ls in self.lines.items():
                if path.startswith("harness/"):
                    for i, l in enumerate(ls):
                        c = l.split("//", 1)[0].rstrip()
                        if pat.search(c) and not c.endswith(";"):
                            hits.append(f"{path}:{i + 1}")
                            break
                if len(hits) >= 3:
                    break
        return hits

    def includes(self, path):
        return [m.group(1) for l in self.lines.get(path, []) for m in [self.INCLUDE_RE.match(l)] if m]

    def struct_fields(self, name):
        return self.fields.get(name, {})

    def best_structs(self, offsets, limit=2):
        """Structs whose commented field offsets cover the most of `offsets` (best effort)."""
        offs = set(offsets)
        if len(offs) < 3:
            return []
        scored = []
        for s, f in self.fields.items():
            hit = len(offs & f.keys())
            if hit >= 2 and hit >= 0.6 * len(offs):
                scored.append((hit, -len(f), s))
        scored.sort(reverse=True)
        return [s for _, _, s in scored[:limit]]


# ---------------------------------------------------------------------------------------------------------
# Generic: project tables (CSV)
# ---------------------------------------------------------------------------------------------------------
def read_csv(path):
    p = os.path.join(ROOT, path)
    if not os.path.exists(p):
        return []
    with open(p, encoding="utf-8", errors="replace", newline="") as f:
        return list(csv.DictReader(f))


class Tables:
    def __init__(self):
        self.sym = {int(r["address"], 16): r for r in read_csv("config/symbols.csv") if r.get("address", "").startswith("0x")}
        self.tus = sorted((int(r["start_va"], 16), int(r["end_va"], 16), r["provisional_path"])
                          for r in read_csv("config/tu_split.csv"))
        self.tu_starts = [t[0] for t in self.tus]
        self.vslots = collections.defaultdict(list)
        for r in read_csv("config/vtable_slots.csv"):
            self.vslots[int(r["func_va"], 16)].append((int(r["vtable_va"], 16), int(r["slot"])))
        self.vtname = {int(r["vtable_va"], 16): r["placeholder_name"] for r in read_csv("config/vtables.csv")}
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


# ---------------------------------------------------------------------------------------------------------
# Platform adapter: original Xbox XBE, x86 (capstone), MSVC 7.1 /GL + /LTCG, Ghidra pseudo-C in build/decomp
# ---------------------------------------------------------------------------------------------------------
class XboxMsvcTarget:
    IMAGE = (0x11000, 0x780000)
    FLOAT_OPS = re.compile(r"^(movss|addss|subss|mulss|divss|comiss|ucomiss|maxss|minss|sqrtss|cvtss2si|cvttss2si|"
                           r"cvtss2sd|rcpss|rsqrtss|fld|fmul|fadd|fsub|fdiv|fcom|fcomp|fsubr|fdivr)$")
    SAVED = {"ebx", "esi", "edi", "ebp"}

    def __init__(self, tables):
        sys.path.insert(0, os.path.join(ROOT, "tools"))
        import convprobe  # noqa: E402  (imports harness, xbe, capstone)
        from xbe import Xbe  # noqa: E402
        import harness  # noqa: E402
        self.cp, self.tables = convprobe, tables
        self.xbe = Xbe(os.path.join(ROOT, "orig", "default.xbe"))
        self.img = convprobe.xbe_image()
        self.ltcg = harness.LTCG_REGIONS
        self.starts = set(self.img.starts)
        self._decomp_index = None

    # ---- code ----
    def insns(self, va):
        return self.img.func(va)

    def size(self, va):
        ins = self.insns(va)
        return ins[-1].address + ins[-1].size - va if ins else 0

    def convention(self, va):
        try:
            c = self.cp.analyse(self.img, va)
        except Exception:  # analysis is best effort
            return "(unknown)"
        return re.sub(r"\s+\(0x[0-9a-f]+ bytes\)$", "", self.cp.fmt_conv(c))

    def conv_regs(self, va):
        try:
            c = self.cp.analyse(self.img, va)
        except Exception:
            return []
        return (c or {}).get("reg_in", [])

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
            # esp bookkeeping (linear approximation of convprobe's)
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
                for r in ("eax", "ecx", "edx"):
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
            h.append(f"callee-pop `ret {rets[0].operands[0].imm:#x}`: member function or __stdcall (RULES: R5)")
        if ins and ins[-1].mnemonic == "jmp" and self.branch_target(ins[-1]) is not None:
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
        return f'python tools/harness.py {src} {drv} {" ".join(standins)} --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --show'.replace("  ", " ")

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

    @staticmethod
    def _trim(block, max_lines):
        ls = [l.rstrip() for l in block.splitlines() if l.strip() and l.strip() != "{" or l.strip() == "{"]
        ls = [l for l in ls if l.strip()]
        # drop Ghidra's local-variable declarations block noise beyond 12 lines
        if len(ls) > max_lines:
            ls = ls[:max_lines] + [f"  ... ({len(ls) - max_lines} more lines in the decomp file)"]
        return "\n".join(ls)


# ---------------------------------------------------------------------------------------------------------
# Generic: pack assembly
# ---------------------------------------------------------------------------------------------------------
class Pack:
    def __init__(self, idx, tables, target, batch, max_insns, max_c):
        self.idx, self.t, self.tg, self.batch = idx, tables, target, batch
        self.max_insns, self.max_c = max_insns, max_c
        self.batch_vas = {int(r["va"], 16) for r in batch}
        self.seen_callee, self.seen_data = set(), set()
        self.header_hits = collections.Counter()
        self.header_fns = collections.defaultdict(set)
        self.extern_vas = sorted(idx.externs)

    # ---- naming helpers ----
    SCALARS = {"bool", "char", "short", "int", "long", "float", "double", "unsigned", "signed", "__int64",
               "BYTE", "WORD", "DWORD", "BOOL", "UINT", "INT"}

    def data_name(self, va):
        """(display name, type/notes, declaring header) for a data address."""
        if va in self.idx.externs:
            ty, nm, p, n = self.idx.externs[va][:4]
            return nm, ty, f"{p}:{n}"
        if va in self.t.sym:
            r = self.t.sym[va]
            return r["name"], r.get("notes", ""), ""
        if va in self.t.strings:
            return '"' + self.t.strings[va][:60] + '"', "string literal", ""
        # containment in a declared global of a known struct type: an exact field hit wins, else the most
        # specific (closest) container
        # rank: 0 exact field, 1 inside the known fields (nearest field below), 2 just past them / scalar or
        # unknown-layout object; lower rank wins, then the closest container
        found = []
        evs = self.extern_vas
        i = bisect.bisect_right(evs, va) - 1
        while i >= 0 and va - evs[i] < 0x80000:
            base = evs[i]
            i -= 1
            ty, nm, p, n = self.idx.externs[base][:4]
            arr = self.idx.externs[base][4] if len(self.idx.externs[base]) > 4 else False
            off = va - base
            words = re.sub(r"\W", " ", ty).split() if ty else []
            tyn = words[-1] if words else ""
            f = {} if "*" in ty else self.idx.struct_fields(tyn)
            if f:
                top = max(f)
                if off in f:
                    rank, fld = 0, f[off]
                elif off < top:
                    o = max(x for x in f if x < off) if any(x < off for x in f) else None
                    rank = 1
                    fld = (f[o][0] + f" @+{o:#x}, +{off - o:#x} inside", f[o][1], f[o][2]) if o is not None else None
                    if fld:  # one level down: the embedded member's own field
                        mt = re.match(r"\s*(?:const\s+)?(\w+)\s+\w+", f[o][0])
                        inner = self.idx.struct_fields(mt.group(1)) if mt else {}
                        if off - o in inner:
                            fld = (fld[0] + f" = {mt.group(1)} `{inner[off - o][0]}`", fld[1], fld[2])
                elif off < top + 8 or arr:
                    rank, fld = 2, (f[top][0] + f" @+{top:#x}, +{off - top:#x} past", f[top][1], f[top][2])
                else:
                    continue
            else:
                scalar = "*" in ty or tyn in self.SCALARS
                lim = 0x1000 if arr else (8 if scalar else 0x40)
                if off >= lim:
                    continue
                rank, fld = 2, None
            found.append((rank, off, (f"{nm}+{off:#x}", f"{tyn}" + (f" field `{fld[0]}` ({fld[1]}:{fld[2]})" if fld else ""), f"{p}:{n}")))
            if rank == 0:
                break
        best = min(found, key=lambda x: (x[0], x[1]))[2] if found else None
        j = bisect.bisect_right(self.t.data_vas, va) - 1
        if not best and j >= 0 and va - self.t.data_vas[j] < 0x100:
            best = (f"{self.t.data_names[j]}+{va - self.t.data_vas[j]:#x}", "", "")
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
        import struct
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

    # ---- callees ----
    def callee_line(self, va, fn):
        nm = self.t.name(va)
        if va in self.idx.fn_defs and not nm:
            nm = self.idx.fn_defs[va][3].split("(")[0].split()[-1] if self.idx.fn_defs[va][3] else ""
        if va in self.seen_callee:
            return f"- `{va:#x}` {nm} (see above)"
        self.seen_callee.add(va)
        parts = [f"- `{va:#x}` **{nm or '?'}**: {self.tg.convention(va)}"]
        kind = self.tg.link_kind(va)
        if kind != "LTCG":
            lib = self.t.lib.get(va)
            parts.append(f"{kind}" + (f" [{lib[1]}]" if lib else "") + ": stub must let pointers escape, write out-buffers, clobber EAX/ECX/EDX")
        vs = self.t.vslots.get(va)
        if vs:
            parts.append("virtual: " + ", ".join(f"slot {s} of {self.t.vtname.get(v, hex(v))}" for v, s in vs[:3]))
        tu = self.t.tu_of(va)
        if va in self.batch_vas:
            parts.append("in this batch")
        elif tu and tu == self.cur_tu:
            parts.append("same TU" + ("" if va in self.idx.fn_defs else ", not yet decompiled (decompile bottom-up if small)"))
        elif tu:
            parts.append(f"TU {tu}")
        d = self.idx.fn_defs.get(va)
        if d:
            st = "NONMATCHING" if "NONMATCHING" in d[2] else "matching"
            parts.append(f"defined {d[0]}:{d[1]} ({st}; can be included as the real callee)")
        decl = self.idx.find_decl(nm, va)
        parts.append("decl " + ", ".join(decl) if decl else "no decl")
        for x in decl:
            self.note_header(x, fn)
        si = self.idx.find_standin(nm, va)
        parts.append("stand-in " + ", ".join(si) if si else "no stand-in")
        return "; ".join(parts)

    # ---- one function ----
    def function(self, r):
        va = int(r["va"], 16)
        tu = self.cur_tu = r["tu"]
        ins = self.tg.insns(va)
        size = self.tg.size(va)
        nm = r.get("name") or self.t.name(va)
        out = [f"### `{va:#x}` {nm or ''} ({size:#x} bytes, {va:#x}-{va + size:#x})", ""]
        conv = self.tg.convention(va)
        out.append(f"- **convention**: {conv}")
        vs = self.t.vslots.get(va)
        if vs:
            out.append("- **virtual**: " + ", ".join(f"slot {s} of {self.t.vtname.get(v, hex(v))}" for v, s in vs[:4])
                       + " (virtual: keeps its declared thiscall, this=ECX)")
        for x in self.idx.find_decl(nm, va):
            out.append(f"- **already declared**: {x}")
            self.note_header(x, va)
        if va in self.idx.fn_defs:
            d = self.idx.fn_defs[va]
            out.append(f"- **already defined**: {d[0]}:{d[1]} {d[2]}")
        for h in self.tg.frame_hints(va):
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
                if caller in seen_callers or shown >= 2:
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
            if k < self.max_insns:
                lines.append(f"{i.address:x}: {t}" + (f"  ; {', '.join(note)}" if note else ""))
        if len(ins) > self.max_insns:
            lines.append(f"... {len(ins) - self.max_insns} more (python tools/xbedis.py orig/default.xbe {va:#x} {len(ins)})")
        out += ["", "```asm"] + lines + ["```"]
        # pseudo-C
        c = self.tg.pseudo_c(tu, va, self.max_c)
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
                nm_, ty, decl = self.data_name(a)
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
                bits.append(f"decl {decl}" if decl else "no decl")
                self.note_header(decl, va)
                ms = [f"{p}:{n}" for p, n in self.idx.mentions(a, "harness/", 2)]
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
            for c_ in [cls] + [self.t.vtname.get(v, "") for v, _ in (vs or [])] + [os.path.splitext(os.path.basename(tu))[0]]:
                if c_ and self.idx.struct_fields(c_) and c_ not in [c for c, _ in cands]:
                    cands.append((c_, None))
            for lab_, ty in arg_types.items():
                if lab_ in offs and self.idx.struct_fields(ty):
                    cands = [(ty, lab_)] + [c for c in cands if c[0] != ty]
            main = max((s for l_, s in offs.items() if l_ != "other"), key=len, default=set())
            for c_ in self.idx.best_structs(main):
                if c_ not in [c for c, _ in cands]:
                    cands.append((c_, None))
            for c_, lab_ in cands[:3]:
                f = self.idx.struct_fields(c_)
                allo = offs[lab_] if lab_ else set().union(*offs.values())
                hit = sorted(o for o in allo if o in f)
                ext = self.idx.extents.get(c_, [("?", 0, 0)])[0]
                self.note_header(ext[0], va)
                desc = ", ".join(f"+{o:#x} `{f[o][0]}`" for o in hit[:12])
                why = f" ({lab_}: callers pass a {c_})" if lab_ else ""
                out.append(f"- struct **{c_}**{why} ({ext[0]}:{ext[1]}): {len(hit)}/{len(allo)} offsets named" + (f": {desc}" if desc else ""))
        out.append("")
        return out

    # ---- per TU ----
    def tu_section(self, tu, fns):
        base = tu[4:].rsplit(".", 1)[0] if tu.startswith("src/") else tu
        drv = f"harness/{base}.drv.cpp"
        stand = sorted(rel(p) for p in glob.glob(os.path.join(ROOT, "harness", base + ".*"))
                       if not p.endswith(".drv.cpp"))
        rng = self.t.tu_range(tu)
        out = [f"## TU {tu}" + (f" ({rng[0]:#x}-{rng[1]:#x})" if rng else ""), ""]
        src_ok = os.path.exists(os.path.join(ROOT, tu))
        n_ann = sum(1 for d in self.idx.fn_defs.values() if d[0] == tu)
        out.append(f"- src: {'exists, ' + str(n_ann) + ' annotated functions' if src_ok else 'MISSING (create it)'}"
                   + (f"; includes: {', '.join(self.idx.includes(tu))}" if src_ok else ""))
        if os.path.exists(os.path.join(ROOT, drv)):
            out.append(f"- driver: {drv}; includes: {', '.join(self.idx.includes(drv)) or '-'}")
        else:
            out.append(f"- driver: MISSING (create {drv})")
        if stand:
            out.append("- stand-in files (progress.py links all of them; check before adding one): " + ", ".join(stand))
        out.append(f"- run: `{self.tg.harness_cmd(tu, drv, [s for s in stand if s.endswith('.cpp')])}`")
        if not src_ok or not os.path.exists(os.path.join(ROOT, drv)):
            sib = self.sibling(tu)
            if sib:
                s_src, s_drv = sib
                out.append(f"- nearest existing sibling: {s_src} (includes: {', '.join(self.idx.includes(s_src)) or '-'}); "
                           f"driver {s_drv} (includes: {', '.join(self.idx.includes(s_drv)) or '-'})")
        cls = os.path.splitext(os.path.basename(tu))[0]
        own = [p for p in self.idx.lines if p.startswith("include/") and os.path.basename(p) == cls + ".h"]
        if own:
            out.append(f"- class header: {', '.join(own)}")
        if cls in self.idx.extents:
            out.append(f"- struct {cls} defined at " + ", ".join(f"{p}:{a}" for p, a, _ in self.idx.extents[cls][:2]))
        rel_h = collections.Counter()
        for p, fs in self.header_fns.items():
            n = len(fs & fns)
            if n:
                rel_h[p] = n * 10 + self.header_hits[p]
        if rel_h:
            out.append("- relevant headers (by references from this TU's batch functions): "
                       + ", ".join(f"{p} ({len(self.header_fns[p] & fns)} fn)" for p, _ in rel_h.most_common(6)))
        out.append("")
        return out

    def sibling(self, tu):
        """Closest TU in the same directory with both a source file and a driver (template to copy)."""
        d = os.path.dirname(tu)
        rng = self.t.tu_range(tu) or (0, 0)
        best = None
        for a, b, p in self.t.tus:
            if os.path.dirname(p) != d or p == tu or not p.startswith("src/"):
                continue
            drv = f"harness/{p[4:].rsplit('.', 1)[0]}.drv.cpp"
            if os.path.exists(os.path.join(ROOT, p)) and os.path.exists(os.path.join(ROOT, drv)):
                dist = abs(a - rng[0])
                if best is None or dist < best[0]:
                    best = (dist, p, drv)
        return best[1:] if best else None

    def build(self, name):
        by_tu = collections.OrderedDict()
        for r in self.batch:
            by_tu.setdefault(r["tu"], []).append(r)
        fn_parts = collections.OrderedDict()
        for tu, rs in by_tu.items():
            fn_parts[tu] = [self.function(r) for r in rs]
        out = [f"# Context pack: batch {name}", "",
               "Generated by tools/ctxpack.py. Conventions are read off the original by convprobe "
               "(`regs[...]` argument registers, `stack[+4,...]` stack slots, `ret N` callee-pop). "
               "`decl`/`stand-in` are greps of include/ and harness/ by address and name; \"no decl\" means none found. "
               "Rules: docs/RULES.md.", ""]
        shared = [(p, fs) for p, fs in self.header_fns.items() if len(fs) >= 2]
        if shared:
            out += ["## Shared headers (referenced by several batch functions)", ""]
            for p, fs in sorted(shared, key=lambda x: -len(x[1])):
                out.append(f"- {p}: {len(fs)} functions ({', '.join(f'{v:#x}' for v in sorted(fs)[:6])})")
            out.append("")
        for tu, parts in fn_parts.items():
            fns = {int(r["va"], 16) for r in by_tu[tu]}
            out += self.tu_section(tu, fns)
            for p in parts:
                out += p
        return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("batch")
    ap.add_argument("--out")
    ap.add_argument("--max-insns", type=int, default=140)
    ap.add_argument("--max-c-lines", type=int, default=60)
    a = ap.parse_args()
    t0 = time.time()
    batch = json.load(open(os.path.join(ROOT, "build", f"batch_{a.batch}.json")))
    tables = Tables()
    target = XboxMsvcTarget(tables)
    idx = RepoIndex(*target.IMAGE)
    text = Pack(idx, tables, target, batch, a.max_insns, a.max_c_lines).build(a.batch)
    out = a.out or os.path.join(ROOT, "build", f"ctxpack_{a.batch}.md")
    with open(out, "w", encoding="utf-8") as f:
        f.write(text)
    print(f"{rel(out)}: {len(batch)} functions, {len(text)} chars (~{len(text) // 4} tokens), {time.time() - t0:.1f}s")


if __name__ == "__main__":
    main()
