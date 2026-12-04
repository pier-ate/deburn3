"""(wb4) Source constructs whose result differs between the native build (MSVC x86) and the web build (clang for
WebAssembly), found in clang's AST of the web build's own copies of src/ (the no-asm transform + WEB_SUBST applied).

usage: python tools/webscan.py [--jobs 6] [--kinds order,f2u] [tu-substr ..]
  -> build/reports/webscan.tsv (kind, file:line:col, detail, the source line), deduplicated over TUs (headers once)

Kinds:
- ORDER-CALLS: a call (or constructor) with two or more arguments that each call a function that is not known to be
  pure. MSVC x86 evaluates arguments right to left, clang for WebAssembly left to right: two RNG draws
  `f(Rand(), Rand())` swap, two stream reads swap. Pure: math functions, SSE intrinsics, const member functions,
  maths.h / vec4.h helpers (PURE below).
- ORDER-WRITE: one argument writes a variable (++, --, =, op=) another argument reads or writes.
- ORDER-OBJ: a member call whose object expression calls an impure function while an argument does too (clang
  evaluates the object first, MSVC after the arguments).
- F2U: a float -> unsigned integer conversion (any width). Negative values are undefined in C; VS 2022 x86 converts
  narrow types through a 32-bit signed int (-31.0f -> (unsigned char)225) and unsigned int through a 64-bit one,
  WebAssembly saturates to 0 (pc-port-web.md "Race-state parity (wb4)": the packed throttle). `neg` in the detail =
  the operand has a negative literal or a unary minus.
- F2I: float -> signed 32-bit or narrower conversions are fine for in-range values; out of range x86 gives
  0x80000000 (narrow types: its low bits), clang's -mno-nontrapping-fptoint lowering gives the same for 32-bit
  (webbuild uses it). Listed only with --kinds f2i.

The AST is clang's -ast-dump=json of each TU (~100 MB): top-level declarations without a function body are skipped
unparsed, the rest walked; locations are delta-encoded in that format, so the walk follows the output order.
"""
import concurrent.futures
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import webbuild  # noqa: E402
import portbuild  # noqa: E402
import portnoasm  # noqa: E402

ROOT = webbuild.ROOT
REPORT = os.path.join(ROOT, "build", "reports", "webscan.tsv")
FIXES = os.path.join(ROOT, "port", "web", "f2u_fixes.json")
ROOT_FWD = ROOT.replace("\\", "/").lower()

# callees treated as free of side effects (names, unqualified)
PURE = {
    "sqrt", "sqrtf", "sin", "sinf", "cos", "cosf", "tan", "tanf", "atan2", "atan2f", "atan", "atanf", "asin", "acos",
    "acosf", "asinf", "pow", "powf", "exp", "expf", "log", "logf", "log10", "log10f", "floor", "floorf", "ceil",
    "ceilf", "fabs", "fabsf", "fmod", "fmodf", "abs", "labs", "memcmp", "strcmp", "strlen", "wcslen", "strncmp",
    "Sqrt", "Sin", "Cos", "Tan", "ATan2", "Abs", "AbsInt", "Min", "Max", "MinF", "MaxF", "Clamp", "ClampF", "Floor",
    "Dot", "Length", "LengthSq", "Vec4Add", "Vec4Sub", "Vec4Cross", "Vec4Mul", "Lerp", "LerpF", "Cross", "Dot3",
    "TransformPoint", "TransformDirection", "Rotation", "operator+", "operator-", "operator*", "operator/",
    "operator[]", "operator==", "operator!=", "operator<", "operator>", "GetPosition", "GetX", "GetY", "GetZ",
    "PortF2D", "PortD2F", "FloatToInt", "TruncSS", "MvpScale", "MvpAdd", "MvpDot3", "AbsOf",
    # field accessors of the decompiled code (a typed reference at an offset)
    "CarAt", "Field", "FAT", "At", "Ref", "Get", "operator=", "operator+=", "operator-=", "operator*=",
}
PURE_RE = re.compile(r"^(_mm_|__builtin_|wasm_|_m_|__f32x4|Port)")
CALL_KINDS = {"CallExpr", "CXXMemberCallExpr", "CXXOperatorCallExpr", "CXXConstructExpr", "CXXTemporaryObjectExpr"}
WRITE_OPS = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}
UNSIGNED_RE = re.compile(r"\bunsigned\b|^(BYTE|WORD|DWORD|UINT|u8|u16|u32|uint\d+_t|size_t|CgsID)$")
PROJECT_MARKERS = ("/src/", "/include/", "/build/web/", "/build/webscan/", "/build/port/xinc_noasm/",
                   "/build/port/xsrc")


class Walker:
    def __init__(self):
        self.file = ""
        self.line = 0
        self.hits = []
        self.fixes = []         # F2U sites on one line: (file, line, begin col, end col exclusive, type)

    def loc(self, d):
        if not isinstance(d, dict):
            return
        for key in ("spellingLoc", "expansionLoc"):
            if key in d:
                self.loc(d[key])
        if "file" in d:
            self.file = d["file"]
        if "line" in d:
            self.line = d["line"]

    def here(self, node):
        r = node.get("range", {}).get("begin", {})
        if "expansionLoc" in r:
            r = r["expansionLoc"]
        return self.file, r.get("line", self.line), r.get("col", 0)

    def project(self, f):
        f = f.replace("\\", "/")
        return f.lower().startswith(ROOT_FWD) and any(m in f for m in PROJECT_MARKERS) and "/port/web/" not in f

    # an expression's effects: (impure calls, written names, read names, has negative literal)
    def summary(self, node, acc):
        k = node.get("kind")
        if k in ("CallExpr", "CXXMemberCallExpr", "CXXOperatorCallExpr"):
            name = callee_name(node)
            # (a call returning a reference is a field accessor of the decompiled code: Raw<T>(off), CarAt, ..)
            if name and not (name in PURE or PURE_RE.match(name) or is_const_method(node)
                             or node.get("valueCategory") == "lvalue"):
                acc["calls"].add(name)
        if k == "UnaryOperator" and node.get("opcode") in ("++", "--"):
            acc["writes"] |= names_in(node.get("inner", [{}])[0])
        if k == "UnaryOperator" and node.get("opcode") == "-":
            acc["neg"] = True
        if k in ("BinaryOperator", "CompoundAssignOperator") and node.get("opcode") in WRITE_OPS:
            acc["writes"] |= names_in(node.get("inner", [{}])[0])
        if k == "DeclRefExpr":
            d = node.get("referencedDecl", {})
            if d.get("kind") in ("VarDecl", "ParmVarDecl"):
                acc["reads"].add(d.get("name", ""))
        if k == "MemberExpr":
            acc["reads"].add("." + node.get("name", ""))
        if k in ("FloatingLiteral", "IntegerLiteral") and str(node.get("value", "")).startswith("-"):
            acc["neg"] = True
        for c in node.get("inner", []) or []:
            if isinstance(c, dict):
                self.summary(c, acc)
        return acc

    def walk(self, node, kinds):
        if not isinstance(node, dict):
            return
        # the location keys come first in the output order
        self.loc(node.get("loc"))
        rng = node.get("range")
        end = None
        if isinstance(rng, dict):
            self.loc(rng.get("begin"))
            b = rng.get("begin", {})
            begin = (self.file, self.line, b.get("col", 0))
            self.loc(rng.get("end"))
            e = rng.get("end", {})
            if "spellingLoc" not in b and "spellingLoc" not in e and "col" in b and "col" in e:
                end = (self.line, e["col"] + e.get("tokLen", 0))     # (a macro site has no plain end)
        else:
            begin = (self.file, self.line, 0)
        k = node.get("kind")
        if self.project(begin[0]):
            if k in CALL_KINDS and ("order" in kinds):
                self.check_call(node, begin)
            if k in ("ImplicitCastExpr", "CStyleCastExpr", "CXXFunctionalCastExpr", "CXXStaticCastExpr") and \
                    node.get("castKind") == "FloatingToIntegral" and ("f2u" in kinds or "f2i" in kinds):
                t = node.get("type", {}).get("qualType", "")
                dt = node.get("type", {}).get("desugaredQualType", t)
                uns = bool(UNSIGNED_RE.search(dt) or UNSIGNED_RE.search(t)) or dt in ("bool", "_Bool")
                if uns and "f2u" in kinds:
                    acc = self.summary(node, {"calls": set(), "writes": set(), "reads": set(), "neg": False})
                    self.hits.append(("F2U", begin, f"{k} to {t}{' neg' if acc['neg'] else ''}"))
                    if end and end[0] == begin[1]:
                        self.fixes.append((begin[0], begin[1], begin[2], end[1], dt))
                elif not uns and "f2i" in kinds:
                    self.hits.append(("F2I", begin, f"{k} to {t}"))
        for key, v in node.items():
            if key in ("loc", "range"):
                continue
            if isinstance(v, list):
                for c in v:
                    if isinstance(c, dict):
                        self.walk(c, kinds)
            elif isinstance(v, dict) and key not in ("type", "referencedDecl", "decl", "foundReferencedDecl",
                                                     "referencedMemberDecl", "ctorType", "typeDetails"):
                self.walk(v, kinds)

    def check_call(self, node, begin):
        inner = [c for c in node.get("inner", []) or [] if isinstance(c, dict)]
        k = node.get("kind")
        if k in ("CallExpr", "CXXMemberCallExpr", "CXXOperatorCallExpr"):
            callee, args = (inner[0] if inner else {}), inner[1:]
        else:
            callee, args = None, inner
        args = [a for a in args if a.get("kind") != "CXXDefaultArgExpr"]
        name = callee_name(node) or (node.get("ctorType", {}).get("qualType", "") if k.startswith("CXXConstr")
                                     else "?")
        sums = [self.summary(a, {"calls": set(), "writes": set(), "reads": set(), "neg": False}) for a in args]
        impure = [i for i, s in enumerate(sums) if s["calls"]]
        if len(impure) >= 2:
            calls = " | ".join(",".join(sorted(sums[i]["calls"])) for i in impure)
            self.hits.append(("ORDER-CALLS", begin, f"{name}: args {impure}: {calls}"))
        for i, s in enumerate(sums):
            for j, t in enumerate(sums):
                if i != j and s["writes"] and (s["writes"] & (t["reads"] | t["writes"])):
                    self.hits.append(("ORDER-WRITE", begin, f"{name}: arg {i} writes {sorted(s['writes'])}"))
        if k == "CXXMemberCallExpr" and callee and impure:
            obj = callee.get("inner", [{}])[0] if callee.get("inner") else {}
            so = self.summary(obj, {"calls": set(), "writes": set(), "reads": set(), "neg": False})
            if so["calls"]:
                self.hits.append(("ORDER-OBJ", begin, f"{name}: object calls {sorted(so['calls'])}, args "
                                                      f"{sorted(set().union(*(sums[i]['calls'] for i in impure)))}"))


def callee_name(node):
    """The called function's name from a call node (through implicit casts / member expressions)."""
    inner = node.get("inner") or []
    if not inner:
        return None
    c = inner[0]
    for _ in range(6):
        if not isinstance(c, dict):
            return None
        if c.get("kind") == "MemberExpr":
            return c.get("name")
        if c.get("kind") == "DeclRefExpr":
            return c.get("referencedDecl", {}).get("name")
        nxt = c.get("inner") or []
        if not nxt:
            return None
        c = nxt[0]
    return None


def is_const_method(node):
    inner = node.get("inner") or []
    if node.get("kind") == "CXXMemberCallExpr" and inner:
        t = inner[0].get("type", {}).get("qualType", "")
        return t.rstrip().endswith("const")
    return False


def names_in(node):
    out = set()
    if not isinstance(node, dict):
        return out
    if node.get("kind") == "DeclRefExpr":
        out.add(node.get("referencedDecl", {}).get("name", ""))
    if node.get("kind") == "MemberExpr":
        out.add("." + node.get("name", ""))
    for c in node.get("inner", []) or []:
        out |= names_in(c)
    return out


FILE_RE = re.compile(r'"file": "((?:[^"\\]|\\.)*)"')
INCL_RE = re.compile(r'"includedFrom": \{[^{}]*\}')
LINE_RE = re.compile(r'"line": (\d+)')


def scan_tu(rel, kinds):
    path, _name, extra = webbuild.src_unit(rel)
    cmd = [webbuild.clang(), *webbuild.base_cflags(), *webbuild.COMMON, "-O0", *webbuild.SRC_FLAGS,
           *webbuild.include_flags(False), *extra, "-fsyntax-only", "-Xclang", "-ast-dump=json", path]
    r = subprocess.run(cmd, env=webbuild.emenv(), capture_output=True, timeout=900)
    text = r.stdout.decode("utf-8", errors="replace")
    # the top-level declarations: lines "    {" .. "    }" inside the TranslationUnitDecl's inner list
    starts = [m.start() + 1 for m in re.finditer(r"\n    \{\n", text)]
    w = Walker()
    for k, s in enumerate(starts):
        e = starts[k + 1] - 1 if k + 1 < len(starts) else text.rfind("\n    }") + 6
        chunk = text[s:e].rstrip().rstrip(",")
        if '"CompoundStmt"' not in chunk:
            for m in FILE_RE.finditer(INCL_RE.sub("", chunk)):
                w.file = json.loads('"' + m.group(1) + '"')
            ls = LINE_RE.findall(chunk)
            if ls:
                w.line = int(ls[-1])
            continue
        try:
            node = json.loads(chunk)
        except ValueError:
            continue
        w.walk(node, kinds)
    return rel, w.hits, w.fixes


_LINES = {}


def copy_lines(f):
    """(lines, header): a scanned file's lines as clang numbers them (physical lines) and 1 when it is a build copy
    whose first line is a `#line 1 "<src>"` header (its src/ line numbers are one less)."""
    if f not in _LINES:
        try:
            lines = open(f, encoding="utf-8", errors="replace").read().split("\n")
        except OSError:
            lines = []
        _LINES[f] = (lines, 1 if lines and lines[0].startswith("#line 1 ") else 0)
    return _LINES[f]


def subst_rel(f):
    """The path web_subst() sees for a scanned file (portnoasm's rel: the original src/ or include/ file)."""
    rp = os.path.relpath(f, ROOT).replace("\\", "/")
    for copy, orig in (("build/webscan/xsrc/", "src/"), ("build/port/xinc_noasm/", "include/"),
                       ("build/webscan/xinc/", "include/"), ("build/web/xsrc/", "src/"), ("build/web/xinc/", "include/")):
        if rp.startswith(copy):
            rp = orig + rp[len(copy):]
    if rp.endswith(".orig.cpp"):
        rp = rp[:-len(".orig.cpp")] + ".cpp"
    elif rp.endswith(".native.cpp"):
        rp = "port/" + rp[:-len(".native.cpp")] + ".cpp"
    elif rp.startswith("src/"):
        # a TU compiled from its port override: the copy of port/src/<path>
        p = os.path.join(ROOT, "port", rp)
        if os.path.exists(p):
            rp = "port/" + rp
    return rp


WARN_FLAGS = ["-Wdangling", "-Wdangling-gsl", "-Wreturn-stack-address", "-Wdangling-field",
              "-Wdangling-initializer-list", "-Wuninitialized", "-Wsometimes-uninitialized",
              # (wb10) `const CMatrix *t = &CMatrix::Rotation(..);` (MSVC extension): the temporary dies at the
              # end of the full-expression; MSVC leaves its slot alone, clang does not (the AI's NaN matrix)
              "-Waddress-of-temporary"]
WARN_RE = re.compile(r"^(.*?):(\d+):(\d+): warning: (.*?) \[(-W[\w-]+)\]$")


def warn_tu(rel):
    """clang's own diagnostics for lifetime and uninitialised-use bugs in one TU (the web build's copy)."""
    path, _name, extra = webbuild.src_unit(rel)
    common = [f for f in webbuild.COMMON if f != "-w"]
    cmd = [webbuild.clang(), *webbuild.base_cflags(), *common, "-O0", *webbuild.SRC_FLAGS,
           *webbuild.include_flags(False), *extra, "-fsyntax-only", "-Wno-everything", *WARN_FLAGS, path]
    r = subprocess.run(cmd, env=webbuild.emenv(), capture_output=True, text=True, timeout=900)
    out = []
    for line in (r.stdout + r.stderr).splitlines():
        m = WARN_RE.match(line.strip())
        if m and ROOT_FWD in m.group(1).replace("\\", "/").lower() and "/port/web/" not in \
                m.group(1).replace("\\", "/"):
            out.append((m.group(5), m.group(1), int(m.group(2)), int(m.group(3)), m.group(4)))
    return out


def warn_main(jobs, filters):
    """--warn: WARN_FLAGS over every src/ TU -> build/reports/webscan_warn.tsv (each site once)."""
    portbuild.set_noasm()
    webbuild.XSRC = os.path.join(ROOT, "build", "webscan", "xsrc")
    webbuild.XINC = os.path.join(ROOT, "build", "webscan", "xinc")
    portbuild.XSRC = webbuild.XSRC
    portnoasm.write_headers()
    webbuild.install_transforms()
    tus = portbuild.tus(filters)
    seen = set()
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for res in ex.map(warn_tu, tus):
            seen.update(res)
    path = os.path.join(ROOT, "build", "reports", "webscan_warn.tsv")
    counts = {}
    with open(path, "w", encoding="utf-8") as out:
        out.write("warning\tlocation\tmessage\tsource\n")
        for w, f, line, col, msg in sorted(seen):
            lines, header = copy_lines(f)
            src = lines[line - 1].strip()[:160] if 0 < line <= len(lines) else ""
            out.write(f"{w}\t{subst_rel(f)}:{line - header}:{col}\t{msg}\t{src}\n")
            counts[w] = counts.get(w, 0) + 1
    print(f"{len(tus)} TUs: " + ", ".join(f"{k} {n}" for k, n in sorted(counts.items())) + f" -> {path}")


def main():
    args = sys.argv[1:]
    if "--warn" in args:
        args.remove("--warn")
        jobs = 8
        if "--jobs" in args:
            k = args.index("--jobs")
            jobs = int(args[k + 1])
            del args[k:k + 2]
        return warn_main(jobs, args)
    jobs, kinds, filters = 6, {"order", "f2u"}, []
    write_fixes = False
    i = 0
    while i < len(args):
        if args[i] == "--write-fixes":
            write_fixes = True; i += 1
        elif args[i] == "--jobs":
            jobs = int(args[i + 1]); i += 2
        elif args[i] == "--kinds":
            kinds = set(args[i + 1].split(",")); i += 2
        else:
            filters.append(args[i]); i += 1
    if write_fixes:
        webbuild.F2U_FIXES = False      # scan the copies as they are without the fixes
    # own build copies (the web build's stay as they are)
    webbuild.XSRC = os.path.join(ROOT, "build", "webscan", "xsrc")
    webbuild.XINC = os.path.join(ROOT, "build", "webscan", "xinc")
    portbuild.set_noasm()
    portbuild.XSRC = webbuild.XSRC
    portnoasm.write_headers()
    webbuild.install_transforms()
    tus = portbuild.tus(filters)
    seen = {}
    fixes = {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for rel, hits, tfix in ex.map(lambda t: scan_tu(t, kinds), tus):
            for kind, (f, line, col), detail in hits:
                key = (kind, f, line, col, detail)
                seen.setdefault(key, rel)
            for f, line, c0, c1, typ in tfix:
                fixes[(f, line, c0)] = (c1, typ)
    rows = sorted(seen)

    def src_line(f, n):
        lines, _ = copy_lines(f)
        return lines[n - 1].strip()[:200] if 0 < n <= len(lines) else ""

    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    with open(REPORT, "w", encoding="utf-8") as out:
        out.write("kind\tlocation\tdetail\tsource\n")
        for kind, f, line, col, detail in rows:
            rp = subst_rel(f) if f else "?"
            out.write(f"{kind}\t{rp}:{line - copy_lines(f)[1]}:{col}\t{detail}\t{src_line(f, line)}\n")
    counts = {}
    for r in rows:
        counts[r[0]] = counts.get(r[0], 0) + 1
    print(f"{len(tus)} TUs: " + ", ".join(f"{k} {n}" for k, n in sorted(counts.items())) + f" -> {REPORT}")
    if write_fixes:
        out = {}
        for (f, line, c0), (c1, typ) in sorted(fixes.items()):
            lines, header = copy_lines(f)
            if not 0 < line <= len(lines) or c1 <= c0:
                continue
            text = lines[line - 1]
            expr = text[c0 - 1:c1 - 1]
            narrow = not re.search(r"\b(int|long|DWORD|UINT|u32|uint32_t|size_t|CgsID)\b", typ) or \
                re.search(r"\b(char|short)\b", typ)
            out.setdefault(subst_rel(f), []).append(
                {"line": line - header, "col": c0, "expr": expr, "cast": "int" if narrow else "long long",
                 "type": typ})
        out["_generated"] = "tools/webscan.py --write-fixes: float -> unsigned conversions, applied by tools/webbuild.py"
        with open(FIXES, "w", encoding="utf-8", newline="\n") as fp:
            json.dump(out, fp, indent=1, sort_keys=True)
            fp.write("\n")
        print(f"{sum(len(v) for k, v in out.items() if not k.startswith('_'))} F2U fixes in {len(out) - 1} files "
              f"-> {FIXES}")


if __name__ == "__main__":
    sys.exit(main())
