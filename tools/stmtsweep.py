"""Statement-position sweep for one function (w9a): move each simple statement of a run to every other position.

usage: python tools/stmtsweep.py <va> [--src FILE [--tu audio/trackaudio]] [--list] [--run N ..] [--min-run 3] [--jobs 4] [--time 1800]
                                 [--alias text|strict|loose] [--top 10] [--apply]
       python tools/stmtsweep.py --near [--max-score 12]      (candidate NONMATCHING functions, closest first)

Why (w8b, docs/research/batches/w8b.md): the SOURCE position of an independent store steers which constants the
scheduler hoists at entry, and which value is loaded early, even when the emitted order does not change.
0x14B3D0 went 2 -> MATCH by moving `Fld<float>(this, 0x53C) = 15.0f` three statements; tools/permuter.py only
swaps neighbours and missed it.

What it does:
  1. finds the function (the src file annotated `// FUNCTION: <va>`, as tools/tryfn.py does) and cuts its body into
     RUNS: consecutive simple statements (assignments / calls ending in `;`, a multi-line one counts once, comment
     lines directly above a statement travel with it) at one nesting level, with no declaration, control flow,
     brace, label or preprocessor line inside. Any of those ends a run.
  2. for each statement of a run and each other position of that run builds a variant (the statement removed and
     inserted there), skipping moves that cross a statement it depends on (see below). One variant = one scratch
     copy of the TU under build/stmtsweep/ (src/ is never touched), built and scored by tools/harness.py exactly as
     tools/tryfn.py --variants does (same flags, driver and stand-ins), `--jobs` at a time, until `--time` seconds
     are used (new variants stop being started; the unmodified function is scored first as the baseline).
  3. prints the variants that beat or equal the baseline, best first (`--top N`), and writes every result to
     build/stmtsweep/0x<va>/results.tsv and the best body to best.cpp there.
  --apply writes the best variant into src/ only when its score is 0 (MATCH); nothing else is ever written to src/.

Dependency check (conservative, text based; the user must still read the moved diff against the game's order):
  two statements may not swap when one writes an identifier the other reads or writes (`x = ..`, `x += ..`, `x++`,
  `v.f = ..` writes v, a call may write every identifier whose address `&x` the function takes); when both touch
  memory and at least one stores, their memory keys must not alias: `Fld<T>(p, off)` (type dropped), `p->a.b`,
  `a[i]`, `*p`. `--alias text` (default) compares keys as text: same root with different constant offsets or field
  paths do not alias, different roots are assumed distinct (the original source compiled that way too, but p->x
  and q->x may be one object at run time: check the report row); `--alias strict`: every store conflicts with every
  other memory access. A call is a barrier for all memory, other calls and address-taken locals.
  Names like CVec2(..) / casts / sizeof / Fld are not calls.
  `--alias loose`: memory keys conflict only when equal or prefix-related, and calls do not order against memory
  (more variants, e.g. a store moved across a call: a result that matches there must be read by hand: the call may
  read or write what the store touches).
  Not modelled: aliasing between a global and a pointer deref, volatile, evaluation order inside one statement.
"""
import csv
import glob
import hashlib
import itertools
import os
import re
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
OUT = os.path.join(ROOT, "build", "stmtsweep")

KEYWORDS = {"if", "else", "for", "while", "do", "switch", "case", "default", "return", "break", "continue", "goto",
            "try", "catch", "throw", "delete", "new", "typedef", "struct", "class", "enum", "union", "using",
            "namespace", "asm", "__asm"}
QUALS = {"static", "const", "volatile", "register", "unsigned", "signed", "struct", "class", "extern"}
NOT_CALLS = {"Fld", "sizeof", "static_cast", "reinterpret_cast", "const_cast", "dynamic_cast", "float", "int",
             "unsigned", "short", "char", "bool", "double", "long", "u8", "u16", "u32", "s8", "s16", "s32",
             "__int64", "BYTE", "WORD", "DWORD", "this"}
CTOR_RE = re.compile(r"^C[A-Z][A-Za-z0-9]*$")
ASSIGN_RE = re.compile(r"(<<=|>>=|[-+*/%&|^]=|=)")


# ---------------------------------------------------------------------------------------------- scanning

def strip_code(line):
    """The line with string/char literals reduced to "" / '' and the // comment removed (braces in literals gone)."""
    out, i, n = [], 0, len(line)
    while i < n:
        c = line[i]
        if c in "\"'":
            j = i + 1
            while j < n and line[j] != c:
                j += 2 if line[j] == "\\" else 1
            out.append(c + c)
            i = j + 1
        elif line.startswith("//", i):
            break
        else:
            out.append(c)
            i += 1
    return "".join(out)


def is_decl(code):
    s = code.strip()
    words = s.split()
    while words and words[0] in QUALS:
        s = s[len(words[0]):].lstrip()
        words = s.split()
    return bool(re.match(r"^[A-Za-z_][\w:]*(<[^>]*>)?[\s*&]+[A-Za-z_]\w*\s*(=|;|\[|\(|,)", s))


def paren_balance(code):
    return sum(code.count(c) for c in "([") - sum(code.count(c) for c in ")]")


class Item:
    def __init__(self, start, end, text):
        self.start, self.end, self.text = start, end, text   # line range [start, end) in the body; code text


def find_runs(lines, min_run=2):
    """Runs of simple statements in `lines` (the function text): list of lists of Item (consecutive, same level)."""
    runs, cur = [], []
    i, n = 0, len(lines)
    # skip to the line after the one that opens the function body
    depth = 0
    while i < n:
        c = strip_code(lines[i])
        depth += c.count("{") - c.count("}")
        i += 1
        if "{" in c:
            break

    def close():
        nonlocal cur
        if len(cur) >= min_run:
            runs.append(cur)
        cur = []

    cmt = None     # first line of the comment lines directly above the next statement
    while i < n:
        raw, c = lines[i], strip_code(lines[i])
        cs = c.strip()
        if not cs:
            cmt = i if (raw.strip().startswith("//") and cmt is None) else (cmt if raw.strip().startswith("//") else None)
            i += 1
            continue
        first = re.match(r"[A-Za-z_]\w*", cs)
        if ("{" in cs or "}" in cs or cs.startswith("#") or (first and first.group(0) in KEYWORDS)
                or re.match(r"^[A-Za-z_]\w*\s*:(?!:)", cs) or is_decl(cs)):
            close()
            cmt = None
            i += 1
            continue
        # a statement: ends at a `;` with balanced parens, may span lines
        j, text = i, c
        while paren_balance(text) > 0 and j + 1 < n and not text.rstrip().endswith(";"):
            j += 1
            text += "\n" + strip_code(lines[j])
            if "{" in lines[j] or "}" in lines[j]:
                break
        if not text.rstrip().endswith(";") or paren_balance(text) != 0 or "{" in text or "}" in text:
            close()
            cmt = None
            i = j + 1
            continue
        cur.append(Item(cmt if cmt is not None else i, j + 1, text))
        cmt = None
        i = j + 1
    close()
    return runs


# ---------------------------------------------------------------------------------------------- dependencies

def split_top(text, seps):
    """Split text at top-level (outside ()[]{}) characters in seps."""
    parts, depth, cur = [], 0, []
    for ch in text:
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        if depth == 0 and ch in seps:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    parts.append("".join(cur))
    return parts


def find_assign(text):
    """(lhs, op, rhs) for the first top-level assignment operator, else None."""
    depth = 0
    i, n = 0, len(text)
    while i < n:
        ch = text[i]
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif depth == 0 and ch == "=":
            prev, nxt = text[i - 1] if i else "", text[i + 1] if i + 1 < n else ""
            if nxt == "=" or prev in "=!":
                i += 2 if nxt == "=" else 1
                continue
            if prev in "<>" and not (i >= 2 and text[i - 2] == prev):   # <= / >=
                i += 1
                continue
            op_start = i
            if prev in "+-*/%&|^":
                op_start = i - 1
            elif prev in "<>" and i >= 2 and text[i - 2] == prev:
                op_start = i - 2
            return text[:op_start], text[op_start:i + 1], text[i + 1:]
        i += 1
    return None


IDENT_RE = re.compile(r"(?<![\w.])(?<!->)[A-Za-z_]\w*")


def norm(s):
    return re.sub(r"\s+", "", s).replace("this->", "")


def balanced_end(text, i, open_ch, close_ch):
    d = 0
    for k in range(i, len(text)):
        if text[k] == open_ch:
            d += 1
        elif text[k] == close_ch:
            d -= 1
            if d == 0:
                return k + 1
    return len(text)


def mem_keys(text):
    """Memory access keys in text: `Fld(root,off)`, postfix chains containing -> or [], and '*' for a deref."""
    keys = []
    for m in re.finditer(r"\bFld\s*<[^>]*>\s*\(", text):
        e = balanced_end(text, m.end() - 1, "(", ")")
        keys.append("Fld" + norm(text[m.end() - 1:e]))
    for m in re.finditer(r"(?<![\w.])(?<!->)[A-Za-z_]\w*", text):
        if m.group(0) == "Fld":
            continue
        e = m.end()
        chain = m.group(0)
        deref = False
        while True:
            if text.startswith("->", e):
                k = re.match(r"->\s*[A-Za-z_]\w*", text[e:])
                if not k:
                    break
                chain += norm(k.group(0))
                e += k.end()
                deref = True
            elif text.startswith(".", e) and re.match(r"\.\s*[A-Za-z_]", text[e:]):
                k = re.match(r"\.\s*[A-Za-z_]\w*", text[e:])
                chain += norm(k.group(0))
                e += k.end()
            elif text.startswith("[", e):
                e2 = balanced_end(text, e, "[", "]")
                chain += norm(text[e:e2])
                e = e2
                deref = True
            else:
                break
        if deref:
            keys.append(norm(chain))
        elif "." in chain:                     # a field of a value-type local / member: `v:` keys
            keys.append("v:" + norm(chain))
    for m in re.finditer(r"\*", text):
        k = m.start()
        before = text[:k].rstrip()
        if not before or before[-1] in "(,=+-*/&|?:!<>{;":
            p = re.match(r"\s*([A-Za-z_]\w*)(?!\s*(->|\.|\[|\())", text[k + 1:])
            keys.append("*" + p.group(1) if p else "*")
    return keys


def key_root(key):
    if key.startswith("Fld("):
        return key[4:].split(",")[0]
    m = re.match(r"(?:v:|\*)?([A-Za-z_]\w*)", key)
    return m.group(1) if m else key


def key_nonconst(key):
    if key.startswith("Fld("):
        args = split_top(key[4:-1], ",")
        return len(args) < 2 or not re.fullmatch(r"(0x[0-9a-fA-F]+|\d+)", args[1])
    return any(not re.fullmatch(r"(0x[0-9a-fA-F]+|\d+)", b) for b in re.findall(r"\[([^\]]*)\]", key))


def key_alias(a, b):
    if a == "*" or b == "*":
        return True
    if a.startswith("v:") != b.startswith("v:"):
        return False                      # a value-type local never aliases memory (address-taken: see conflict())
    if a.startswith(b) or b.startswith(a):
        return True
    if key_root(a) == key_root(b):
        if a.startswith("v:"):
            return False                  # other fields of one local
        if a.startswith("*") or b.startswith("*"):
            return True
        if a.startswith("Fld(") != b.startswith("Fld("):
            return True
        return key_nonconst(a) or key_nonconst(b)
    return False


class Stmt:
    def __init__(self):
        self.reads, self.writes = set(), set()
        self.mstores, self.mreads = [], []
        self.call = False


def idents(text):
    out = set()
    for m in IDENT_RE.finditer(text):
        w = m.group(0)
        if w in KEYWORDS or w in NOT_CALLS:
            continue
        # `v.f` alone is a field access of a local: tracked by its `v:` key, not as a use of the whole of v
        if re.match(r"(?:\s*\.\s*[A-Za-z_]\w*)+(?!\s*[\[(.\w]|\s*->)", text[m.end():]):
            continue
        out.add(w)
    return out


def has_call(text):
    for m in re.finditer(r"(?<![\w.])(?<!->)([A-Za-z_]\w*)\s*(<[^<>()]*>)?\s*\(", text):
        w = m.group(1)
        if w in NOT_CALLS or CTOR_RE.match(w) or w in KEYWORDS:
            continue
        if text[:m.start()].rstrip().endswith(("->", ".")):
            return True
        return True
    # a call through a member: a->f(..)
    return bool(re.search(r"(->|\.)\s*[A-Za-z_]\w*\s*\(", text))


def analyze(text, addr_taken=()):
    st = Stmt()
    for sub in split_top(text.strip().rstrip(";"), ";"):
        sub = sub.strip()
        if not sub:
            continue
        a = find_assign(sub)
        if a:
            lhs, op, rhs = a
            lhs = lhs.strip()
            compound = op != "="
        else:
            lhs, rhs, compound = None, sub, False
            m = re.fullmatch(r"(\+\+|--)\s*(.+)|(.+?)\s*(\+\+|--)", sub)
            if m:
                lhs, rhs, compound = (m.group(2) or m.group(3)).strip(), "", True
        if lhs is not None:
            nl = norm(lhs)
            root = re.match(r"[A-Za-z_]\w*", nl)
            if re.fullmatch(r"[A-Za-z_]\w*", nl):                            # local / member variable
                st.writes.add(root.group(0))
                if compound:
                    st.reads.add(root.group(0))
            elif re.fullmatch(r"[A-Za-z_]\w*(\.[A-Za-z_]\w*)+", nl):         # field of a local: v:v.f
                st.mstores.append("v:" + nl)
                if compound:
                    st.mreads.append("v:" + nl)
            else:
                keys = mem_keys(lhs)
                if re.fullmatch(r"\*[A-Za-z_]\w*", nl):
                    keys = [nl]
                elif nl.startswith("*") or not keys or (keys[0].startswith("Fld(") and
                                                        not re.sub(r"Fld<[^>]*>", "Fld", nl) == keys[0]):
                    keys = ["*"] + keys       # computed deref store: aliases everything
                st.mstores.append(keys[0])    # the whole lhs (the chain / Fld starts at the lhs start)
                st.reads |= idents(lhs)
                if compound:
                    st.mreads.append(keys[0])
                st.mreads += [k for k in keys[1:] if k != keys[0]]
        st.reads |= idents(rhs)
        st.mreads += mem_keys(rhs)
        if has_call(sub):
            st.call = True
    if st.call:
        st.reads |= set(addr_taken)
        st.writes |= set(addr_taken)
    return st


def addr_taken_names(lines):
    names = set()
    for ln in lines:
        c = strip_code(ln)
        for m in re.finditer(r"(?<![&\w)\]])&\s*([A-Za-z_]\w*)", c):
            names.add(m.group(1))
    return names


def real_mem(keys):
    return [k for k in keys if not k.startswith("v:")]


def has_mem(st):
    return bool(real_mem(st.mstores) or real_mem(st.mreads))


def vroots(st):
    return {key_root(k) for k in st.mstores + st.mreads if k.startswith("v:")}


def conflict(a, b, addr=(), alias="text"):
    """True when statements a and b (analyze() results) must keep their order."""
    if a.writes & (b.reads | b.writes) or b.writes & a.reads:
        return True
    # whole-variable use against a field store / read of the same local (`v = w` against `v.x = 1`)
    ar, br = vroots(a), vroots(b)
    if (a.writes & br) or (b.writes & ar):
        return True
    if (a.reads & {key_root(k) for k in b.mstores if k.startswith("v:")}) or \
            (b.reads & {key_root(k) for k in a.mstores if k.startswith("v:")}):
        return True
    ad = set(addr)
    if a.call and b.call:
        return True
    if alias == "loose":
        # only identical / prefix-related memory keys and address-taken locals vs calls are ordered
        for ka in a.mstores:
            for kb in b.mstores + b.mreads:
                if ka == kb or ka.startswith(kb) or kb.startswith(ka):
                    return True
        for kb in b.mstores:
            for ka in a.mreads:
                if ka == kb or ka.startswith(kb) or kb.startswith(ka):
                    return True
        return bool((a.call and (b.reads | b.writes | br) & ad) or (b.call and (a.reads | a.writes | ar) & ad))
    if a.call and (has_mem(b) or (b.reads | b.writes | br) & ad):
        return True
    if b.call and (has_mem(a) or (a.reads | a.writes | ar) & ad):
        return True
    if ((a.writes | ar) & ad and has_mem(b)) or ((b.writes | br) & ad and has_mem(a)):
        return True
    if alias == "strict":
        return bool((a.mstores and (has_mem(b) or vroots(b))) or (b.mstores and (has_mem(a) or vroots(a))))
    for ka in a.mstores:
        for kb in b.mstores + b.mreads:
            if key_alias(ka, kb):
                return True
    for kb in b.mstores:
        for ka in a.mreads:
            if key_alias(ka, kb):
                return True
    return False


def moves(stmts, addr=(), alias="text"):
    """Valid (i, j) moves of statement i to position j within a run of analyzed statements; deduplicated."""
    n = len(stmts)
    seen, out = set(), []
    for i in range(n):
        for j in range(n):
            if i == j:
                continue
            crossed = range(i + 1, j + 1) if j > i else range(j, i)
            if any(conflict(stmts[i], stmts[k], addr, alias) for k in crossed):
                continue
            order = [k for k in range(n) if k != i]
            order.insert(j, i)
            if tuple(order) in seen:
                continue
            seen.add(tuple(order))
            out.append((i, j, tuple(order)))
    return out


def build_variant(lines, run, order):
    """Function lines with the run's items put in `order` (the gaps between slots stay where they are)."""
    first, last = run[0].start, run[-1].end
    pieces = []
    for p, k in enumerate(order):
        it = run[k]
        pieces += lines[it.start:it.end]
        if p + 1 < len(run):
            pieces += lines[run[p].end:run[p + 1].start]
    return lines[:first] + pieces + lines[last:]


# ---------------------------------------------------------------------------------------------- scoring

def score_variant(tag, text_full, body, new_body, src, cases, va, deadline):
    import tryfn
    if time.time() > deadline:
        return None, ["(time budget)"]
    d = os.path.join(OUT, f"run_{os.getpid()}", tag)
    os.makedirs(d, exist_ok=True)
    copy = os.path.join(d, os.path.basename(src))
    with open(copy, "w", encoding="utf-8", newline="\n") as f:
        f.write(text_full.replace(body, new_body, 1))
    cmd = [sys.executable, os.path.join(ROOT, "tools", "harness.py"), copy, *cases[1:], "--flags", FLAGS, "--show",
           "--only", f"{va:#x}"]
    import srcsets
    if srcsets.is_nogl_src(src):     # ea3e: the copy under build/ lost the src/eaonline/ path srcsets.py keys on
        cmd.append("--nogl-tu")
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT, timeout=600)
        out = (r.stdout + r.stderr).splitlines()
    except subprocess.TimeoutExpired:
        out = ["timeout"]
    finally:
        rel = os.path.relpath(copy, ROOT)
        shutil.rmtree(os.path.join(ROOT, "build", "harness",
                                   os.path.splitext(rel)[0].replace(os.sep, "__").replace("/", "__")),
                      ignore_errors=True)
        shutil.rmtree(d, ignore_errors=True)
    return tryfn.parse_scores(out).get(va), out


def near(max_score):
    low = set()
    p = os.path.join(ROOT, "build", "lowprio_tus.txt")
    if os.path.exists(p):
        low = {l.strip().replace("\\", "/") for l in open(p) if l.strip()}
    rows = []
    for r in csv.DictReader(open(os.path.join(ROOT, "build", "reports", "scores.tsv")), delimiter="\t"):
        if 0 < int(r["score"]) <= max_score and "src/" + r["tu"] not in low:
            rows.append((int(r["score"]), r["va"], int(r["size"]), r["tu"]))
    for s, va, size, tu in sorted(rows, key=lambda x: (x[0], x[2])):
        print(f"{s:4} {va:>10} {size:5} {tu}")


def main():
    argv = sys.argv[1:]
    if not argv or argv[0] in ("-h", "--help"):
        sys.exit(__doc__)

    def opt(name, default=None):
        return argv[argv.index(name) + 1] if name in argv else default

    if "--near" in argv:
        near(int(opt("--max-score", 12)))
        return
    import tryfn
    va = int(next((a for a in argv if re.fullmatch(r"0[xX][0-9a-fA-F]+", a)), None) or sys.exit("give the function's 0x<va>"), 16)
    src = os.path.abspath(opt("--src")) if opt("--src") else tryfn.find_src(va)
    rel = (opt("--tu") or os.path.relpath(src, os.path.join(ROOT, "src"))).replace("\\", "/")   # --tu: harness name of a --src copy
    base =os.path.join(ROOT, "harness", os.path.splitext(rel)[0])
    cases = [src, base + ".drv.cpp"] + sorted(glob.glob(base + ".*.cpp"))
    cases = [os.path.normpath(c) for c in cases]
    cases = [c for i, c in enumerate(cases) if os.path.exists(c) and c not in cases[:i]]
    body, _, _ = tryfn.function_body(src, va)
    if not body:
        sys.exit(f"{va:#x}: no definition in {src}")
    lines = body.split("\n")
    alias = opt("--alias", "text")
    addr = addr_taken_names(lines)
    runs = find_runs(lines, int(opt("--min-run", 2)))
    want = {int(x) for x in argv[argv.index("--run") + 1:] if x.isdigit()} if "--run" in argv else None
    plan = []   # (run index, i, j, order)
    for ri, run in enumerate(runs):
        if want is not None and ri not in want:
            continue
        stmts = [analyze(it.text, addr) for it in run]
        mv = moves(stmts, addr, alias)
        plan += [(ri, i, j, order) for i, j, order in mv]
        if "--list" in argv:
            print(f"run {ri}: lines {run[0].start + 1}-{run[-1].end} of the function, {len(run)} statements, "
                  f"{len(mv)} valid moves")
            for k, it in enumerate(run):
                print(f"   [{k}] {' '.join(it.text.split())[:110]}")
    if "--list" in argv:
        print(f"{len(plan)} variants")
        return
    if not plan:
        sys.exit("no runs / no valid moves")
    text_full = open(src, encoding="utf-8", errors="replace").read()
    jobs, budget = int(opt("--jobs", 4)), float(opt("--time", 1800))
    deadline = time.time() + budget
    os.makedirs(OUT, exist_ok=True)
    t0 = time.time()
    base_score, base_out = score_variant("base", text_full, body, body, src, cases, va, deadline + 600)
    print(f"{va:#x} baseline score {base_score} ({time.time() - t0:.0f} s); {len(plan)} variants in "
          f"{len(runs)} run(s), jobs {jobs}, budget {budget:.0f} s", flush=True)
    if base_score is None:
        sys.exit("baseline did not build:\n" + "\n".join(base_out[-8:]))
    seen_text, todo = {body}, []
    for ri, i, j, order in plan:
        nb = "\n".join(build_variant(lines, runs[ri], order))
        if nb in seen_text:
            continue
        seen_text.add(nb)
        todo.append((ri, i, j, nb))
    results = []

    def one(k):
        ri, i, j, nb = todo[k]
        s, out = score_variant(str(k), text_full, body, nb, src, cases, va, deadline)
        return k, s

    done = 0
    with ThreadPoolExecutor(jobs) as ex:
        for k, s in ex.map(one, range(len(todo))):
            done += 1
            if s is not None:
                results.append((s, k))
                if s < base_score or s == 0:
                    ri, i, j, _ = todo[k]
                    print(f"  better: run {ri} stmt {i} -> pos {j}: score {s}", flush=True)
    skipped = len(todo) - len(results)
    results.sort()
    od = os.path.join(OUT, f"{va:#x}")
    os.makedirs(od, exist_ok=True)
    with open(os.path.join(od, "results.tsv"), "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["score", "run", "stmt", "to", "statement"])
        for s, k in results:
            ri, i, j, _ = todo[k]
            w.writerow([s, ri, i, j, " ".join(runs[ri][i].text.split())[:100]])
    print(f"{len(results)} scored, {skipped} not run (time budget / build failure); baseline {base_score}")
    top = int(opt("--top", 10))
    for s, k in results[:top]:
        ri, i, j, _ = todo[k]
        tag = "MATCH" if s == 0 else ("better" if s < base_score else ("same" if s == base_score else "worse"))
        print(f"{s:4} {tag:6} run {ri}: move [{i}] to position {j}: {' '.join(runs[ri][i].text.split())[:90]}")
    if results and results[0][0] <= base_score:
        s, k = results[0]
        nb = todo[k][3]
        with open(os.path.join(od, "best.cpp"), "w", encoding="utf-8") as f:
            f.write(nb + "\n")
        print(f"best body: build/stmtsweep/{va:#x}/best.cpp (score {s})")
        if "--apply" in argv:
            if s != 0:
                print("not applied: the best variant is not a MATCH")
            else:
                raw = open(src, encoding="utf-8", errors="replace", newline="").read()
                nl = "\r\n" if "\r\n" in raw else "\n"
                old, new = body.replace("\n", nl), nb.replace("\n", nl)
                if old not in raw:
                    print("not applied: the definition changed while the sweep ran")
                else:
                    with open(src, "w", encoding="utf-8", newline="") as f:
                        f.write(raw.replace(old, new, 1))
                    print(f"applied to {os.path.relpath(src, ROOT)}")
        try:
            tryfn.record(va, s, nb, tryfn.context_hash(cases, src, va))
        except Exception:
            pass
    shutil.rmtree(os.path.join(OUT, f"run_{os.getpid()}"), ignore_errors=True)


if __name__ == "__main__":
    main()
