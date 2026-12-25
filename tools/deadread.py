"""(m38x) Dead reads against crossed operand orders (ltcg-matching.md "t1x: operand order", rule 232).

VC 7.1 sorts the operands of every + and * by their symbol numbers, and a named variable gets its number at its FIRST APPEARANCE in the function,
dead or not. `{ float z = s.x; }` far enough in front, never used, makes the OTHER operand of `s.x op y` come first and leaves no instruction
(0xEDDC0 9 -> 0, 0xB53F0 11 -> 0). This tool tries such reads in a scratch copy of the TU under build/deadread/ (src/ is never written).

    python tools/deadread.py --list [0x<va> ..]             the wrong operand-order rows of the open functions (last harness builds, no compile)
    python tools/deadread.py 0x<va> "s.x@120" "x@118+int:i@118" ..      one build per argument
        EXPR@LINE        `{ float z = EXPR; }` in front of line LINE of the source file; `top` = behind the function's opening brace
        TYPE:EXPR@LINE   another type for the read (int:, void*:, ..)
        A@L+B@M          several reads in one build
        ='TEXT'@LINE     TEXT as it stands instead of a read
Printed per build: score, order rows left, and every other function of the TU whose score changed.

Kinds of rows: SIB = [a+b] against [b+a]; ROLE = one side loads [m] and adds / multiplies the register, the other copies the register and uses [m];
DEST = `op a,b` against `op b,a`; MEM = `load P; op Q` against `load Q; op P` (stack slots and fields only, absolute addresses are masked).
A read of a value that is not set yet needs `#if defined(_M_IX86) && _MSC_VER < 1400` in src/. Links one at a time, with 1.8 GB free.
tests: tools/test_deadread.py"""
import ctypes
import difflib
import json
import os
import re
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

COMM = ("addss", "mulss", "addps", "mulps", "add", "imul", "and", "or", "xor")
SIB = re.compile(r"\[(e\w\w) \+ (e\w\w)\b")
ABS = re.compile(r"(?<![+\-] )(?<![+\-])0x[0-9a-f]{5,8}\b")


def plain(t):
    return ABS.sub("G", t.replace("dword ptr ", "").replace("xmmword ptr ", ""))


def parts(t):
    """(mnemonic, [operands]) of an instruction text"""
    m, _, r = t.partition(" ")
    return m, [x.strip() for x in r.split(",")] if r else []


def load_op(rows, k):
    """rows[k] = a load or copy into X, and within 3 rows `op X, B`: (op, X, first operand, B); else None"""
    m, o = parts(rows[k])
    if m not in ("movss", "movaps", "mov") or len(o) != 2 or o[0].startswith("["):
        return None
    for j in range(k + 1, min(k + 4, len(rows))):
        n, p = parts(rows[j])
        if p and p[0] == o[0]:
            return (n, o[0], o[1], p[1]) if n in COMM and len(p) == 2 and p[1] != o[0] else None
    return None


def order_rows(game, ours):
    """[(kind, game row, game text, our text)]: rows of two instruction lists that differ only in the order of a commutative operation"""
    A, B = [plain(x) for x in game], [plain(x) for x in ours]
    key = lambda t: re.sub(r"^j\w+ .*", lambda m: m.group(0).split()[0], SIB.sub(lambda m: "[%s + %s" % tuple(sorted(m.groups())), t))
    out = []
    for tag, a, b, c, e in difflib.SequenceMatcher(None, [key(x) for x in A], [key(x) for x in B], False).get_opcodes():
        if tag == "equal":
            out += [("SIB", a + k, A[a + k], B[c + k]) for k in range(b - a) if A[a + k] != B[c + k] and SIB.search(A[a + k])]
            continue
        if tag != "replace":
            continue
        used = set()
        for i in range(a, b):
            g, gl = parts(A[i]), load_op(A, i)
            for j in range(c, e):
                if j in used:
                    continue
                o, ol = parts(B[j]), load_op(B, j)
                kind = None
                if g[0] == o[0] and g[0] in COMM and len(g[1]) == 2 and g[1] == o[1][::-1] and g[1][0] != g[1][1]:
                    kind = "DEST"
                elif gl and ol and gl[0] == ol[0]:
                    gm, om = [x.startswith("[") for x in gl[2:]], [x.startswith("[") for x in ol[2:]]
                    if gm != om and sorted(gm) == sorted(om) == [False, True]:
                        kind = "ROLE"
                    elif all(gm) and all(om) and gl[2:] == ol[2:][::-1] and gl[2] != gl[3]:
                        kind = "MEM"
                if kind:
                    used.add(j)
                    out.append((kind, i, A[i], B[j]))
                    break
    return out


def our_rows(va, name_of, d):
    """order rows of the function at va in build directory d"""
    import dllcmp
    import harness
    import tuscore
    tu, deco, name = name_of
    dll, mapf = dllcmp.locate(d)
    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    c = tuscore.candidates(syms, deco, name)
    if len(c) != 1:
        return None
    v = syms[c[0]]
    st = sorted(set(syms.values()))
    ins = harness.func_insns(text[v - tva:], v, next((s for s in st if s > v), None))
    return order_rows(dllcmp.texts(dllcmp.game_insns(va)[0]), dllcmp.texts(ins))


def name_of(tu, va):
    import tuscore
    for v, deco, name, _ in tuscore.ca.annotated(tu):
        if v == va:
            return tu, deco, name
    return None


def do_list(vas):
    import tuscore
    files = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    out = []
    for f, r in files.items():
        tu = f.replace("\\", "/").replace("src/", "", 1)
        o = [int(v, 16) for v, s in r["results"].items() if s != "MATCH"]
        o = [v for v in o if v in vas] if vas else ([] if tu.startswith("eaonline") else o)
        if not o:
            continue
        try:
            sc = {v: s for v, s, _ in tuscore.scores(tu)}
        except (OSError, LookupError):
            continue
        for v in o:
            n = name_of(tu, v)
            rows = our_rows(v, n, tuscore.default_dir(tu)) if n else None
            out.append((v, tu, sc.get(v), rows))
    for v, tu, s, rows in sorted(out, key=lambda x: -(len(x[3] or []) / max(x[2] or 1, 1))):
        print("0x%X  score %s  %s order rows  %s" % (v, s, "?" if rows is None else len(rows), tu))
        if vas:
            for k, i, a, b in rows or []:
                print("    %-4s %4d  %-44s | %s" % (k, i, a, b))


def insert(text, va, spec):
    """text with the reads of one argument put in"""
    from constname import body_span
    lines, todo, one = text.split("\n"), [], spec
    for p in re.split(r"(?<=@top)\+|(?<=\d)\+(?=[^@]*@)", one):
        e, _, at = p.rpartition("@")
        if at == "top":
            n = text[:body_span(text, va)[1]].count("\n") + 2
        else:
            n = int(at)
        if e.startswith("="):
            s = e[1:].strip("'")
        else:
            m = re.match(r"([\w ]+\*?):(?!:)(.*)", e)
            s = "{ %s z = %s; }" % (m.groups() if m else ("float", e))
        todo.append((n, "    " + s))
    for n, s in sorted(todo, reverse=True):
        k = n - 2
        while k > 0 and (not lines[k].strip() or lines[k].lstrip().startswith("//")):
            k -= 1
        p = re.sub(r"\s*(//.*|/\*.*\*/)$", "", lines[k]).rstrip()
        if not p.endswith((";", "{", "}", ":", "*/")):
            sys.exit("line %d stands inside a statement (behind %r)" % (n, p.strip()[-60:]))
        lines.insert(n - 1, s)
    return "\n".join(lines)


def free_gb():
    class MS(ctypes.Structure):
        _fields_ = [("l", ctypes.c_ulong), ("load", ctypes.c_ulong)] + [(n, ctypes.c_ulonglong) for n in "tp ap tpf apf tv av aev".split()]
    m = MS()
    m.l = ctypes.sizeof(m)
    ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m))
    return m.ap / 2 ** 30


def wait_mem():
    for _ in range(40):
        if free_gb() >= 1.8:
            return
        time.sleep(5)
    sys.exit("less than 1.8 GB free")


def main():
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    if a[0] == "--list":
        return do_list({int(x, 16) for x in a[1:]})
    import harness
    import symscan
    import tsweep
    va = int(a[0], 16)
    src = tsweep.find_tu(a[0]).replace("\\", "/")
    tu = src.split("src/")[-1]
    w = os.path.join(ROOT, "build", "deadread", re.sub(r"\W", "_", tu)).replace("\\", "/")
    text, score = symscan.builder(tu, w)
    n = name_of(tu, va)
    base = None
    for k, spec in enumerate(["base"] + a[1:]):
        t = text if spec == "base" else insert(text, va, spec)
        wait_mem()
        try:
            s = score(t, "v%d" % k)
        except harness.BuildError as e:
            print("%-40s FAIL %s" % (spec, " ".join(x for x in str(e).splitlines() if "error" in x)[-300:]), flush=True)
            continue
        base = base or s
        rows = our_rows(va, n, "%s/v%d" % (w, k))
        oth = " ".join("%X:%s>%s" % (v, base.get(v), x) for v, x in s.items() if v != va and x != base.get(v))
        print("%-40s %s  order rows %s  %s" % (spec, s.get(va), "?" if rows is None else len(rows), oth), flush=True)


if __name__ == "__main__":
    main()
