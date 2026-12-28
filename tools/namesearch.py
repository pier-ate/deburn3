"""namesearch.py: search identifiers x declaration orders for the locals of one function (esc669/esc670).

Why: under /GL the stack slots of some locals follow their IDENTIFIERS, not their declaration order (the
optimiser lays those locals out in the order of the compiler's symbol-name hash; ltcg-matching.md "esc669",
"esc670"). The diff then shows stack-slot rows only, and the score moves with names. The right names cannot
be computed yet, so they are searched.

usage:
  python tools/namesearch.py <tu> <va> [--locals a,b,c] [options]     # automatic cut of src/<tu>.cpp
  python tools/namesearch.py --case FILE <va> --locals a,b,c [options] # a hand-made one-function harness case
  python tools/namesearch.py <tu> <va> --list                          # show the cut and the picked locals only

  <tu>        TU path under src/ without extension (vehicle/entitytable)
  <va>        the function's address (its `// FUNCTION:` annotation, or the case's `// TARGET`)
  --locals    the locals to rename. Default: auto-picked = class-typed locals of the body whose address is
              taken (`&x`) or that are passed bare as a call argument (candidates for a reference parameter).
  --case      FILE is a complete harness case (`// TARGET 0x<va> <name>` + HarnessEntry); the locals are
              renamed as whole words in the whole file (keep them unique in it). No cut, no driver.
  --src FILE  read the TU from FILE (a scratch copy under build/) instead of src/<tu>.cpp; the driver and
              stand-ins still come from harness/<tu>.*.cpp.
  --full-tu   do not cut: every build is the whole TU (slow, always faithful).
  --time S    wall-clock budget, default 600      --max-builds N   default 2000
  --jobs N    parallel builds, default 4, capped at 4 (below-normal priority)
  --seed N    random seed                         --orders-only    keep the names, search declaration orders
  --probe N   stop as INSENSITIVE when the first N builds all score the same (default 16, 0 = never): the cheap
              triage of a candidate, ~1 minute
  --names a=x,b=y   score one given mapping and stop (with --show: print the harness diff)
  --keep      keep build/namesearch/<key>/ (the cut, each worker's last case, log.tsv)

The automatic cut copies src/<tu>.cpp without the bodies of the other `// FUNCTION:` functions, except those
the target names (transitively), and builds it with the TU's own driver and stand-ins (harness/<tu>.*.cpp), so
the target keeps its callers and convention. Text between functions (types, statics, helpers) is kept. The
cut's score with the original names is compared with the full TU's; when they differ the tool says so and
falls back to --full-tu builds. At a find it also scores the full TU with the winning names.

Direct solve (first, unless --no-solve): the slot a searched local gets depends on its NAME only, so two
builds (the names as they are; the names rotated one local along) give, through the two slot maps game-vs-ours,
at most K assignments of the SAME names to the K locals that put every local on the game's slot
(solve_candidates). They are built; a score 0 ends the run: 3 to K + 2 builds instead of ~K! random ones.
Names that tie in the compiler's order make the round inconsistent: it is repeated with fresh random names (4
rounds). --slot N = the locals' slot size (16 for CVec4 in an aligned frame, 4 for scalars); --solve-only stops
after it.

Random search (the fallback): random names per local (affix schemes on the original name, a word pool, short letter names) and a
random declaration order of every `Type a, b, c;` statement that declares two or more of the locals; half of
the builds mutate the best set so far (one or two names, or the order). Stops at score 0, prints the winning
mapping and declaration lines. It never writes src/: apply the names by hand and mark them load-bearing in a
comment at the declaration.

Output: build/namesearch/<key>/log.tsv (`score<TAB>mapping<TAB>orders`), best first on stdout.
Tests: tools/test_namesearch.py.
"""
import argparse
import glob
import itertools
import os
import random
import re
import shutil
import subprocess
import sys
import threading
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
ANN_RE = re.compile(r"^[ \t]*//[ \t]*FUNCTION:[ \t]*(0x[0-9a-fA-F]+)[^\n]*\n", re.M)
IDENT = r"[A-Za-z_]\w*"
KEYWORDS = set("""if else for while do switch case default break continue return goto sizeof new delete const static
volatile register unsigned signed int char short long float double bool void struct class union enum typedef
this true false inline extern operator""".split())
SCALAR = set("int char short long float double bool unsigned signed void f32 u8 u16 u32 s8 s16 s32 BOOL".split())
AFFIX = ["%s", "%s0", "%s1", "%s2", "%sa", "%sb", "v%s", "p%s", "%sv", "%s_", "t%s", "%sT", "%sLo", "%sHi",
         "%sMin", "%sMax", "new%s", "%sNew", "l%s", "%sl", "%sh", "%sn", "%sp", "my%s", "%sTmp", "tmp%s"]
WORDS = """a b c d e f g h i j k l m n o p q r s t u v w x y z lo hi min max pos dir vel acc tmp temp res out in
src dst from to start end p0 p1 p2 p3 v0 v1 v2 v3 va vb vc vd pa pb pc pd delta diff sum prod scale offset off
centre center extent size half normal up right front at eye axis corner point vec vecA vecB local world rel
near far left top bottom low high lower upper minx maxx miny maxy minz maxz za zb xa xb ya yb t0 t1 d0 d1 r0 r1
col colour len dist proj cross edge e0 e1 e2 n0 n1 q0 q1 mid avg cur prev next last first base tip tail head""".split()


def func_span(src, va):
    """(start, body_open, end) of the function annotated `// FUNCTION: <va>`: start = the annotation line,
    body_open = offset of the `{` line that opens the body, end = just after the closing column-0 `}` line."""
    m = re.search(r"^[ \t]*//[ \t]*FUNCTION:[ \t]*0x0*%x\b[^\n]*\n" % va, src, re.M | re.I)
    if not m:
        return None
    o = re.compile(r"^\{[ \t]*(?://[^\n]*)?$", re.M).search(src, m.end())
    nxt = ANN_RE.search(src, m.end())
    if not o or (nxt and o.start() > nxt.start()):
        return None
    c = re.compile(r"^\}[^\n]*\n?", re.M).search(src, o.end())
    if not c:
        return None
    return m.start(), o.start(), c.end()


def func_name(src, span):
    """The identifier in front of the first `(` of the signature (CFoo::Bar -> Bar)."""
    sig = re.sub(r"//[^\n]*", "", src[span[0]:span[1]])
    m = re.search(r"(%s)\s*\(" % IDENT, sig)
    return m.group(1) if m else None


def all_functions(src):
    """[(va, name, span)] of every annotated function with a body."""
    out = []
    for m in ANN_RE.finditer(src):
        va = int(m.group(1), 16)
        sp = func_span(src, va)
        if sp and sp[0] == m.start():
            out.append((va, func_name(src, sp), sp))
    return out


def cut_tu(src, va):
    """src without the definitions of the annotated functions the target does not name (transitively).
    Returns (cut text, kept VAs, dropped VAs). The annotation of a dropped function goes with its body, so
    harness.py no longer sees it as a target."""
    funcs = all_functions(src)
    by_va = {v: (n, sp) for v, n, sp in funcs}
    if va not in by_va:
        raise ValueError("no `// FUNCTION: %#x` with a body" % va)
    keep, todo = {va}, [va]
    while todo:
        n, sp = by_va[todo.pop()]
        words = set(re.findall(IDENT, src[sp[0]:sp[2]]))
        for v, (n2, _) in by_va.items():
            if v not in keep and n2 and n2 in words:
                keep.add(v)
                todo.append(v)
    out, pos = [], 0
    for v, n, sp in sorted(funcs, key=lambda f: f[2][0]):
        if v in keep:
            continue
        out.append(src[pos:sp[0]])
        pos = sp[2]
    out.append(src[pos:])
    return "".join(out), sorted(keep), sorted(set(by_va) - keep)


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)
    return re.sub(r"//[^\n]*", lambda m: " " * len(m.group(0)), text)


DECL_RE = re.compile(r"^([ \t]*)((?:const[ \t]+)?%s(?:::%s)*)[ \t]+((?:%s[ \t]*,[ \t]*)*%s)[ \t]*;[ \t]*(//[^\n]*)?$"
                     % (IDENT, IDENT, IDENT, IDENT), re.M)
DECL1_RE = re.compile(r"^[ \t]*(?:const[ \t]+)?(%s(?:::%s)*)[ \t]+(%s)[ \t]*(?:[;=(,])" % (IDENT, IDENT, IDENT), re.M)


def declared_locals(body):
    """{name: type} of the plain (non-pointer, non-array) local declarations of a body."""
    out = {}
    clean = strip_comments(body)
    for m in DECL_RE.finditer(clean):
        if m.group(2).split()[-1] in KEYWORDS:
            continue
        for n in re.findall(IDENT, m.group(3)):
            out.setdefault(n, m.group(2))
    for m in DECL1_RE.finditer(clean):
        if m.group(1) not in KEYWORDS and m.group(2) not in KEYWORDS:
            out.setdefault(m.group(2), m.group(1))
    return out


def pick_locals(body):
    """Class-typed locals whose address is taken or that are passed bare as a call argument."""
    clean = DECL_RE.sub("", strip_comments(body))     # `CVec4 a, b, c;` is not a use
    picked = []
    for name, typ in declared_locals(body).items():
        if typ.replace("const", "").strip() in SCALAR or typ.startswith("__m128"):
            continue
        addr = re.search(r"&[ \t]*%s\b(?![ \t]*[.\[]|[ \t]*->)" % re.escape(name), clean)
        arg = re.search(r"[(,][ \t]*%s[ \t]*[,)]" % re.escape(name), clean)
        if addr or arg:
            picked.append(name)
    return picked


def decl_groups(body, locs):
    """[(match span, indent, type, [names], trailing comment)] of the `Type a, b, c;` statements that declare two
    or more names, at least one of them a searched local (the whole statement is permuted)."""
    out = []
    clean = strip_comments(body)
    for m in DECL_RE.finditer(clean):
        names = re.findall(IDENT, m.group(3))
        if len(names) >= 2 and m.group(2).split()[-1] not in KEYWORDS and any(n in locs for n in names):
            out.append((m.span(), m.group(1), m.group(2), names))
    return out


def render(text, span, mapping, orders):
    """text with the function region span=(a, b) rewritten: declaration statements reordered (orders: one name
    list per decl_groups entry, old names), then the locals renamed as whole words."""
    a, b = span
    body = text[a:b]
    groups = decl_groups(body, set(mapping))
    for (gs, ind, typ, names), order in sorted(zip(groups, orders), key=lambda p: -p[0][0][0]):
        line_end = body.find("\n", gs[0])
        line_end = len(body) if line_end < 0 else line_end
        tail = body[gs[1]:line_end] if gs[1] <= line_end else ""
        body = body[:gs[0]] + "%s%s %s;" % (ind, typ, ", ".join(order)) + tail + body[max(gs[1], line_end):]
    if mapping:
        # whole words that are not member names (`.x`, `->x`)
        pat = re.compile(r"(?<![\w.])(?<!->)(?:%s)\b" % "|".join(map(re.escape, mapping)))
        body = pat.sub(lambda m: mapping[m.group(0)], body)
    return text[:a] + body + text[b:]


def random_name(base, rng):
    r = rng.random()
    if r < 0.35:
        return rng.choice(AFFIX) % base
    if r < 0.8:
        w = rng.choice(WORDS)
        return w + (rng.choice(["", "", "0", "1", "2", "A", "B", "_"]))
    return "".join(rng.choice("abcdefghijklmnopqrstuvwxyz") for _ in range(rng.randint(1, 3)))


def valid(name, taken):
    return re.fullmatch(IDENT, name) and name not in KEYWORDS and name not in taken


class FastBuild:
    """harness.py's build and score, in process, with the driver / stand-in objects compiled once: a variant
    costs one compile of the case plus one LTCG link (the same objects, order and flags as harness.build)."""

    def __init__(self, extra, objdir):
        sys.path.insert(0, os.path.join(ROOT, "tools"))
        import harness
        self.h = harness
        self.extra = extra
        os.makedirs(objdir, exist_ok=True)
        self.objs = []
        for i, c in enumerate(extra):
            fl = FLAGS.replace("/GL", "") if ".nogl." in os.path.basename(c) else FLAGS
            self.objs.append(harness.compile_obj(c, fl, os.path.join(objdir, "case%d.obj" % (i + 1))))
        self.support = harness.build_support(objdir)
        self.orig = harness.Xbe(harness.repo_paths.orig("default.xbe"))
        self.starts = harness.original_function_starts()
        self.orig_img = (self.orig.base, self.orig.base + self.orig.hdr["size_image"])
        self.orig_ins = {}
        self.force_dirs = set()     # worker directory names whose case is a cut (linked /FORCE:UNRESOLVED)
        self.lock = threading.Lock()

    def compile(self, src, obj, cwd):
        """harness.compile_obj's command line, run with cwd = the worker's directory: cl.exe keeps its
        vc70.pdb in the working directory, and parallel compiles in one directory wait on each other."""
        import shlex
        h = self.h
        r = h.xdk.run("cl", ["/nologo", "/c", *shlex.split(FLAGS), "/D_XBOX", "/DNDEBUG",
                             "/I" + os.path.join(ROOT, "include"), "/I" + os.path.join(ROOT, "harness"),
                             src, "/Fo" + obj], capture_output=True, text=True, cwd=cwd)
        if r.returncode:
            raise h.BuildError(r.stdout + r.stderr)
        return obj

    def score(self, path, outdir, va):
        return self.build(path, outdir, va)[0]

    def build(self, path, outdir, va, slot=0):
        """(score or None, slot map or None). The slot map (slot > 0) is slot_map() of the aligned listing."""
        h = self.h
        try:
            obj = self.compile(path, os.path.join(outdir, "case.obj"), outdir)
            lf = h.link_flags([path] + self.extra)
            if os.path.basename(outdir) in self.force_dirs and not any(f.upper().startswith("/FORCE") for f in lf):
                lf = lf + ["/FORCE:UNRESOLVED"]      # a cut: the driver still names the dropped functions
            dll, mapf = h.link_dll([obj] + self.objs, self.support, FLAGS, outdir, lf)
        except h.BuildError as e:
            with open(os.path.join(outdir, "build_error.txt"), "w", encoding="utf-8") as f:
                f.write(str(e))
            return None, None
        name = next((n for v, n in h.find_targets([path]) if int(v, 16) == va), None)
        base, tva, text = h.pe_text(dll)
        syms = h.map_symbols(mapf)
        cand = [s for s in syms if name and name in s]
        if len(cand) > 1 and name in syms:
            cand = [name]
        if len(cand) != 1:
            return None, None
        sva = syms[cand[0]]
        new_starts = sorted(set(syms.values()))
        with self.lock:
            if va not in self.orig_ins:
                o_end = next((f for f in self.starts if f > va), None)
                self.orig_ins[va] = h.func_insns(h.orig_code(self.orig, va, o_end), va, o_end)
            n = h.func_insns(text[sva - tva:], sva, next((v for v in new_starts if v > sva), None))
            o = self.orig_ins[va]
            return (h.score(o, n, self.orig_img, (base, base + 0x1000000)),
                    slot_map([(i.mnemonic, i.op_str) for i in o], [(i.mnemonic, i.op_str) for i in n], slot)
                    if slot else None)


STACK_RE = re.compile(r"\[esp(?: \+ (0x[0-9a-f]+|\d+))?\]")


def slot_map(orig, ours, slot=16):
    """{our stack slot: game stack slot} from two instruction lists [(mnemonic, operands)], aligned on mnemonics:
    every pair of instructions that agree once their `[esp + X]` displacement is masked votes for
    (our X -> game X), both rounded down to a multiple of `slot`; the majority wins. Offsets are raw: an
    access between an argument push and its call votes for a shifted slot, and loses the vote when the slot
    is mostly accessed outside call set-ups. A map that is the identity means the stack layout agrees."""
    import collections
    from difflib import SequenceMatcher
    votes = collections.defaultdict(collections.Counter)
    depth_at = [0] * len(ours)
    sm =SequenceMatcher(None, [m for m, _ in orig], [m for m, _ in ours], autojunk=False)
    for op, a0, a1, b0, b1 in sm.get_opcodes():
        if op != "equal":
            continue
        for i, j in zip(range(a0, a1), range(b0, b1)):
            x, y = STACK_RE.search(orig[i][1]), STACK_RE.search(ours[j][1])
            if not x or not y or STACK_RE.sub("[S]", orig[i][1]) != STACK_RE.sub("[S]", ours[j][1]):
                continue
            gx, oy = int(x.group(1) or "0", 0) - depth_at[j], int(y.group(1) or "0", 0) - depth_at[j]
            if gx < 0 or oy < 0:
                continue
            votes[oy - oy % slot][gx - gx % slot] += 1
    return {o: c.most_common(1)[0][0] for o, c in votes.items()}


def solve_candidates(names, pi0, pi1):
    """The name assignments that can make the layout agree, from two builds (see Search.solve).

    names[i] is local i's name in build 0; in build 1 local i carried names[(i + 1) % K]. pi0 / pi1 are the
    slot maps (our slot -> game slot) of the two builds. With rho(name) = the slot a name gets (it depends on
    the names only), local i needs the game slot D(i) = pi0[rho(names[i])] = pi1[rho(names[i + 1])], so
    rho(names[i + 1]) = h(rho(names[i])) with h = pi1^-1 o pi0: rho is fixed by rho(names[0]), which lies on
    a K-cycle of h. Returns [[name for local 0, name for local 1, ..]], one per consistent start slot."""
    K = len(names)
    inv1 = {}
    for o, g in pi1.items():
        if g in inv1:
            return []          # pi1 is not one-to-one: the listings did not align
        inv1[g] = o
    out = []
    for s in sorted(pi0):
        rho, cur, ok = [], s, True
        for _ in range(K):
            rho.append(cur)
            g = pi0.get(cur)
            if g is None or g not in inv1:
                ok = False
                break
            cur = inv1[g]
        if not ok or cur != s or len(set(rho)) != K:
            continue
        at = {slot: names[i] for i, slot in enumerate(rho)}        # the name that lands on each of our slots
        want = [pi0[rho[i]] for i in range(K)]                      # D(i)
        if any(w not in at for w in want):
            continue
        cand = [at[w] for w in want]
        if cand not in out:
            out.append(cand)
    return out


def below_normal_priority():
    """This process and the compilers it starts run at below-normal priority (Windows only)."""
    try:
        import ctypes
        k = ctypes.windll.kernel32
        k.SetPriorityClass(k.GetCurrentProcess(), 0x4000)
    except Exception:  # noqa: BLE001 - an optimisation only
        pass


class Search:
    def __init__(self, text, span, locs, va, cases_after, workdir, basename, rng, orders_only=False, fast=None):
        self._fast = fast          # built on first use: --list compiles nothing
        self.text, self.span, self.locs, self.va = text, span, locs, va
        self.extra, self.workdir, self.basename, self.rng = cases_after, workdir, basename, rng
        self.orders_only = orders_only
        body = strip_comments(text[span[0]:span[1]])
        self.other = set(re.findall(IDENT, strip_comments(text))) - set(locs)
        self.groups = [g[3] for g in decl_groups(body, set(locs))]
        self.lock = threading.Lock()
        self.seen = set()
        self.best = None        # (score, mapping, orders)
        self.found = None
        self.builds = 0
        self.errors = 0
        self.scores = set()
        self.probe = 0
        self.insensitive = False
        self.verbose = False
        self.log = open(os.path.join(workdir, "log.tsv"), "a", encoding="utf-8")

    @property
    def fast(self):
        if self._fast is None:
            self._fast = FastBuild(self.extra, os.path.join(self.workdir, "objs"))
        return self._fast

    def identity(self):
        return {n: n for n in self.locs}, [list(g) for g in self.groups]

    def propose(self):
        with self.lock:
            for _ in range(200):
                if self.best and self.best[0] is not None and self.rng.random() < 0.5:
                    mapping, orders = dict(self.best[1]), [list(o) for o in self.best[2]]
                    what = self.rng.random()
                    if (what < 0.3 or self.orders_only) and orders:
                        self.rng.shuffle(self.rng.choice(orders))
                    else:
                        for n in self.rng.sample(self.locs, min(len(self.locs), self.rng.choice([1, 1, 2]))):
                            mapping[n] = n + "?"
                            mapping[n] = self._fresh(n, mapping)
                else:
                    mapping = {}
                    orders = [list(g) for g in self.groups]
                    for o in orders:
                        self.rng.shuffle(o)
                    for n in self.locs:
                        mapping[n] = n if self.orders_only else self._fresh(n, mapping)
                key = (tuple(sorted(mapping.items())), tuple(map(tuple, orders)))
                if key not in self.seen:
                    self.seen.add(key)
                    return mapping, orders
        return None

    def _fresh(self, n, mapping):
        taken = self.other | {v for k, v in mapping.items() if k != n}
        for _ in range(100):
            c = random_name(n, self.rng)
            if valid(c, taken):
                return c
        return n

    def case_path(self, wid):
        d = os.path.join(self.workdir, "w%d" % wid)
        os.makedirs(d, exist_ok=True)
        return os.path.join(d, self.basename)

    def solve(self, jobs, slot, rounds=4):
        """The direct solve (esc670). The slot a searched local gets depends on its name only, so two builds
        give the answer up to K candidates: build 0 with the names as they are, build 1 with the names rotated
        one local along; solve_candidates() turns the two slot maps into the assignments of the SAME names to
        the locals that would put every local on the game's slot. The candidates are built; a score 0 is the
        find. Names that tie in the compiler's order (the declaration order then takes part) give no
        consistent candidate: the round is repeated with fresh random names."""
        mapping, orders = self.identity()
        for rnd in range(rounds):
            names = [mapping[n] for n in self.locs]
            K = len(names)
            rot = {self.locs[i]: names[(i + 1) % K] for i in range(K)}
            base_map = dict(mapping)

            def keep_order(m2):
                # the declaration statements keep their NAME sequence of build 0 (ties in the compiler's
                # order are broken by declaration order, so the names must not move in the statement)
                inv = {v: k for k, v in m2.items()}
                out = []
                for o in orders:
                    seq = [base_map.get(n, n) for n in o]
                    new = [inv.get(nm, nm) for nm in seq]
                    # only when the statement still declares the same locals (the names moved inside it)
                    out.append(new if sorted(new) == sorted(o) else list(o))
                return out
            res = self._batch([(mapping, orders), (rot, keep_order(rot))], slot, jobs)
            if self.found:
                return
            cands = []
            if res[0][1] and res[0] == res[1] and (rnd or res[0][0] == self.best[0]) and len(self.scores) == 1:
                if rnd:                       # two name sets and their rotations: nothing moved
                    self.insensitive = True
                    return
            if all(r[1] for r in res):
                cands = solve_candidates(names, res[0][1], res[1][1])
                moved = sorted(o for o, g in res[0][1].items() if o != g)
                print("  solve round %d: %d slot(s) differ (%s), %d candidate assignment(s)" % (
                    rnd + 1, len(moved), " ".join("%#x" % o for o in moved), len(cands)), flush=True)
                if self.verbose:
                    for tag, r in zip(("names as given", "names rotated"), res):
                        print("    %s: ours->game %s" % (tag, " ".join("%x>%x" % p for p in sorted(r[1].items()))))
            if cands:
                cm = [dict(zip(self.locs, c)) for c in cands]
                self._batch([(m, keep_order(m)) for m in cm], slot, jobs)
                if self.found:
                    return
            mapping = {}
            for n in self.locs:
                mapping[n] = self._fresh(n, mapping)

    def _batch(self, mappings, slot, jobs):
        """Build the (mapping, orders) pairs, at most `jobs` at a time; returns [(score, slot map)] in order."""
        res = [None] * len(mappings)

        def run(wid, idx):
            for k in idx:
                if self.found:
                    return
                res[k] = self.score(wid, mappings[k][0], mappings[k][1], slot=slot)
                self.record(res[k][0], mappings[k][0], mappings[k][1])
        ths = [threading.Thread(target=run, args=(w, range(w, len(mappings), jobs)), daemon=True)
               for w in range(min(jobs, len(mappings)))]
        for t in ths:
            t.start()
        for t in ths:
            t.join()
        return [r or (None, None) for r in res]

    def score(self, wid, mapping, orders, show=False, slot=0):
        """Build one variant; returns an int score, or None on a build error (with --show: the harness text)."""
        path = self.case_path(wid)
        with open(path, "w", encoding="utf-8") as f:
            f.write(render(self.text, self.span, mapping, orders))
        if slot:
            return self.fast.build(path, os.path.dirname(path), self.va, slot)
        if not show:
            return self.fast.score(path, os.path.dirname(path), self.va)
        cmd = [sys.executable, os.path.join(ROOT, "tools", "harness.py"), path, *self.extra, "--flags", FLAGS,
               "--show", "--only", "%#x" % self.va, "--no-conv"]
        try:
            r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT, timeout=900,
                               env=dict(os.environ, MSYS_NO_PATHCONV="1"))
        except subprocess.TimeoutExpired:
            return None
        return r.stdout + r.stderr

    def record(self, s, mapping, orders):
        with self.lock:
            self.builds += 1
            if s is None:
                self.errors += 1
            else:
                self.scores.add(s)
            self.log.write("%s\t%s\t%s\n" % ("ERR" if s is None else s, fmt_map(mapping, self.locs),
                                             " | ".join(",".join(mapping[n] if n in mapping else n for n in o)
                                                        for o in orders)))
            self.log.flush()
            if s is not None and (self.best is None or self.best[0] is None or s < self.best[0]):
                self.best = (s, dict(mapping), [list(o) for o in orders])
                print("  build %d: score %d  %s" % (self.builds, s, fmt_map(mapping, self.locs)), flush=True)
            if s == 0 and self.found is None:
                self.found = (dict(mapping), [list(o) for o in orders])

    def worker(self, wid, deadline, max_builds):
        while time.time() < deadline and self.found is None and self.builds < max_builds:
            if self.probe and self.builds - self.errors > self.probe and len(self.scores) == 1:
                self.insensitive = True      # names and orders do not move the score
                return
            p = self.propose()
            if p is None:
                return
            self.record(self.score(wid, *p), *p)

    def cleanup_harness(self, jobs):
        for wid in range(jobs + 2):
            rel = os.path.relpath(self.case_path(wid), ROOT)
            shutil.rmtree(os.path.join(ROOT, "build", "harness", os.path.splitext(rel)[0].replace(os.sep, "__")),
                          ignore_errors=True)


def fmt_map(mapping, locs):
    return " ".join("%s=%s" % (n, mapping[n]) for n in locs)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("tu", nargs="?")
    ap.add_argument("va")
    ap.add_argument("--case")
    ap.add_argument("--src", help="read the TU from this file (a scratch copy) instead of src/<tu>.cpp")
    ap.add_argument("--locals", default="")
    ap.add_argument("--full-tu", action="store_true")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--time", type=float, default=600)
    ap.add_argument("--max-builds", type=int, default=2000)
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--seed", type=int, default=None)
    ap.add_argument("--orders-only", action="store_true")
    ap.add_argument("-v", "--verbose", action="store_true", help="print the slot maps of the direct solve")
    ap.add_argument("--no-solve", action="store_true", help="skip the direct solve, random search only")
    ap.add_argument("--solve-only", action="store_true", help="the direct solve only, no random search")
    ap.add_argument("--slot", type=int, default=16,
                    help="stack slot size of the searched locals for the direct solve (16 = CVec4, 4 = scalars)")
    ap.add_argument("--probe", type=int, default=16,
                    help="stop when the first N builds all score the same (default 16; 0 = never)")
    ap.add_argument("--names", default="")
    ap.add_argument("--show", action="store_true")
    ap.add_argument("--keep", action="store_true")
    args = ap.parse_args()
    if args.case and args.tu and not args.va:
        args.va = args.tu
    va = int(args.va, 16)
    jobs = max(1, min(4, args.jobs))
    below_normal_priority()
    rng = random.Random(args.seed)
    extra, full_text, full_span = [], None, None
    if args.case:
        text = open(args.case, encoding="utf-8").read()
        span = (0, len(text))
        key = "case_%s_%x" % (re.sub(r"\W", "_", os.path.splitext(os.path.basename(args.case))[0]), va)
        basename = "case.cpp"
        body = text
    else:
        if not args.tu:
            ap.error("give <tu> <va>, or --case FILE <va>")
        tu = args.tu.replace("\\", "/").removesuffix(".cpp").removeprefix("src/")
        full_text = open(args.src or os.path.join(ROOT, "src", tu + ".cpp"), encoding="utf-8").read()
        full_span = func_span(full_text, va)
        if not full_span:
            sys.exit("src/%s.cpp: no `// FUNCTION: %#x` with a column-0 `{` .. `}` body" % (tu, va))
        hbase = os.path.join(ROOT, "harness", tu)
        drv = hbase + ".drv.cpp"
        extra = ([drv] if os.path.exists(drv) else []) + sorted(
            f for f in glob.glob(hbase + ".*.cpp") if not f.endswith(".drv.cpp"))
        key = "%s_%x" % (tu.replace("/", "__"), va)
        basename = os.path.basename(tu) + ".cpp"
        if args.full_tu:
            text, span = full_text, full_span
        else:
            text, kept, dropped = cut_tu(full_text, va)
            span = func_span(text, va)
            print("cut: kept %d function(s) (%s), dropped %d" % (len(kept), " ".join("%#x" % v for v in kept),
                                                                  len(dropped)))
        span, full_span = span[1:], full_span[1:]      # the body region: `{` .. `}`
        body = text[span[0]:span[1]]
    locs =[x for x in args.locals.split(",") if x] or pick_locals(body)
    if not locs:
        sys.exit("no locals to rename: give --locals a,b,c")
    declared = declared_locals(body)
    print("locals: %s" % " ".join("%s(%s)" % (n, declared.get(n, "?")) for n in locs))
    workdir = os.path.join(ROOT, "build", "namesearch", key)
    os.makedirs(workdir, exist_ok=True)
    S = Search(text, span, locs, va, extra, workdir, basename, rng, args.orders_only)
    for g in S.groups:
        print("declaration statement: %s" % ", ".join(g))
    if args.list:
        with open(os.path.join(workdir, "cut.cpp"), "w", encoding="utf-8") as f:
            f.write(text)
        print("cut written to %s" % os.path.relpath(os.path.join(workdir, "cut.cpp"), ROOT))
        return 0
    rc = 1
    try:
        ident = S.identity()
        if args.names:
            mapping = dict(ident[0])
            for kv in args.names.split(","):
                k, _, v = kv.partition("=")
                if k not in mapping:
                    sys.exit("--names: %s is not a searched local" % k)
                mapping[k] = v
            r = S.score(0, mapping, ident[1], show=args.show)
            print(r if args.show else "score %s  %s" % (r, fmt_map(mapping, locs)))
            return 0 if r == 0 else 1
        t0 = time.time()
        if full_text is not None and not args.full_tu:
            S.fast.force_dirs = {"w%d" % i for i in range(jobs + 1)}     # w<jobs+1> builds the full TU
        base = S.score(0, *ident)
        print("baseline (original names): score %s  (%.1f s per build)" % (base, time.time() - t0), flush=True)
        if base is None:
            err = os.path.join(os.path.dirname(S.case_path(0)), "build_error.txt")
            why = open(err, encoding="utf-8").read().strip().splitlines()[-3:] if os.path.exists(err) else [
                "the target's symbol was not found in the link map"]
            print("  " + "\n  ".join(w[:200] for w in why))
            if full_text is None or args.full_tu:
                sys.exit("the baseline case does not build")
        if full_text is not None and not args.full_tu:
            F = Search(full_text, full_span, locs, va, extra, workdir, basename, rng, fast=S.fast)
            fb = F.score(jobs + 1, *F.identity())
            print("full TU baseline: score %s" % fb, flush=True)
            if fb != base:
                print("the cut is not faithful (cut %s, full TU %s): searching on the full TU" % (base, fb))
                S.log.close()
                S, base = F, fb
                S.fast.force_dirs = set()
                ident = S.identity()
            else:
                F.log.close()
        if base is None:
            sys.exit("the full TU does not build")
        S.record(base, *ident)
        S.probe, S.verbose = args.probe, args.verbose
        if S.found is None and not args.no_solve and not args.orders_only and len(locs) >= 2:
            S.solve(jobs, args.slot)
            if S.found is None and len(S.scores) > 1:
                print("  no direct solution: random search", flush=True)
        if S.found is None and not args.solve_only:
            deadline = time.time() + args.time
            ths = [threading.Thread(target=S.worker, args=(i, deadline, args.max_builds), daemon=True)
                   for i in range(jobs)]
            for t in ths:
                t.start()
            for t in ths:
                t.join()
        print("%d builds (%d did not build), %.0f s" % (S.builds, S.errors, time.time() - t0))
        if S.errors:
            for f in glob.glob(os.path.join(workdir, "w*", "build_error.txt"))[:1]:
                lines = [ln for ln in open(f, encoding="utf-8").read().splitlines() if "error" in ln]
                print("  a build error (a rename that collides?): %s" % " / ".join(ln[-160:] for ln in lines[:2]))
        if S.insensitive:
            print("INSENSITIVE: %d builds all scored %s; names and declaration orders of these locals do not move "
                  "the layout (not an identifier-slot case, or the wrong locals)" % (S.builds - S.errors, base))
        res = S.found or (S.best[1], S.best[2])
        print("%s: score %s" % ("FOUND" if S.found else "best", 0 if S.found else S.best[0]))
        print("  names: %s" % fmt_map(res[0], locs))
        for o in res[1]:
            print("  declaration order: %s" % ", ".join(res[0].get(n, n) for n in o))
        if S.found and full_text is not None and S.text is not full_text:
            F = Search(full_text, full_span, locs, va, extra, workdir, basename, rng, fast=S.fast)
            print("full TU with these names: score %s" % F.score(jobs + 1, *S.found))
            F.log.close()
        rc = 0 if S.found else 1
    finally:
        S.log.close()
        S.cleanup_harness(jobs)
        if not args.keep:
            for d in glob.glob(os.path.join(workdir, "w*")) + [os.path.join(workdir, "objs")]:
                shutil.rmtree(d, ignore_errors=True)
    return rc


if __name__ == "__main__":
    sys.exit(main())
