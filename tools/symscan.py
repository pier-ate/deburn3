"""symscan.py 0x<va> .. | --open [--exclude S ..] | --sib [--steps 8] [--fine] [--at end|start] [--jobs 3] [--time 200] [--show 0x<va> N]

(t1x) Does the order of the operands in `[a+b]` / `[b+a]`, `lea`, `add` or an integer / float product depend on the NUMBER of symbols of the function?
VC 7.1 sorts the operands of every commutative node (C2.Dll 0x1076a2f3 with the comparison 0x1076a394, called from 0x1075cc68 for the
opcodes 0x278 add, 0x27a mul, 0x27d-0x27f, 0x289, 0x28a) by a 32-bit key, larger first, stable: (tree height, tree size, 16-bit hash).
For a plain variable the hash is its symbol number N times 32 (named local) or 64 (compiler temporary), modulo 65536, so for two
temporaries only N modulo 1024 counts, and the first operand becomes the base register of the address. The optimiser's temporaries are
numbered behind all names, inlined parameters and expression temporaries of the function, in chunks of 32 (0x107603db). So a function
with 64 symbols more or fewer can have other bases with the same source statements.

The tool adds N dead locals to the function in a scratch copy (build/symscan/, src/ untouched) and scores the TU: --steps values of N over
one cycle of 1024 numbers, --fine all 32 chunk positions. A score that falls says: the statements are right, the NUMBER of locals / inlined
helpers is not. Find the real difference (a named local the original did not have, helpers, a loop written out); the dead locals
themselves are a measuring device, not a source form. --sib: the open functions whose last harness build has crossed base / index rows.
-> build/reports/symscan.tsv (tests: tools/test_symscan.py)"""
import json, os, re, sys, time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from constname import body_span, FLAGS  # noqa: E402

PER = 2.9                               # symbols one dead local costs (its name, its sum and product; measured: 100 -> 0x120)


def pad(t, va, n, at="end"):
    """text with n dead locals in the function: in front of its closing brace or its last `return`, or behind its opening brace"""
    sp = body_span(t, va)
    if not sp:
        return None
    if not n:
        return t
    a, b, e = sp
    s = "    { int zz0;" + "".join(" int zz%d = zz%d * 3 + zz0;" % (k, k - 1) for k in range(1, n + 1)) + " }\n"
    body = t[b:e]
    if at == "start":
        i = 1
        s = "\n" + s
    else:
        m = re.search(r"\n    return\b[^;{}]*;\s*\}$", body)
        i = m.start() + 1 if m else len(body) - 1
    return t[:b] + body[:i] + s + body[i:] + t[e:]


def crossed(rows):
    """number of rows that differ only in the order of base and index: rows = (game text, our text)"""
    n = 0
    for g, o in rows:
        m, q = (re.search(r"\[(e\w\w) \+ (e\w\w)\b([^\]]*)\]", x) for x in (g, o))
        if m and q and m.group(1) == q.group(2) and m.group(2) == q.group(1) and m.group(3) == q.group(3):
            n += 1
    return n


def builder(tu, w):
    """(source text, score(text, tag) -> {va: score}, dir of the tag)"""
    import harness, tsweep, tuscore
    src = tsweep.find_tu(tu)
    rel, cases = tsweep.tu_cases(src)
    rd = lambda f: open(f, encoding="utf-8", errors="replace").read().replace("\r\n", "\n")
    os.makedirs(w, exist_ok=True)

    def comp(i, c, o):
        return harness.compile_obj(c, FLAGS.replace("/GL", "") if ".nogl." in os.path.basename(cases[i]) else FLAGS, o,
                                   extra_includes=(os.path.dirname(cases[i]),))
    objs = [f"{w}/c{i}.obj" for i in range(len(cases))]
    for i in range(1, len(cases)):
        comp(i, cases[i], objs[i])
    sup = harness.build_support(w)
    lf = harness.link_flags(cases)
    first = any("// HARNESS-ORDER: drv-first" in rd(c) for c in cases[1:])

    def score(t, tag):
        d = f"{w}/{tag}"
        os.makedirs(d, exist_ok=True)
        c = f"{d}/{os.path.basename(cases[0])}"
        open(c, "w", encoding="utf-8").write(t)
        o = [comp(0, c, f"{d}/c0.obj")] + objs[1:]
        if first:
            o = [o[1], o[0]] + o[2:]
        harness.link_dll(o, sup, FLAGS, d, lf)
        return {va: x for va, x, _ in tuscore.scores(tu, d)}
    return rd(src), score


def run_tu(tu, vas, ns, at, deadline):
    import harness
    w = os.path.join(ROOT, "build", "symscan", re.sub(r"\W", "_", tu)).replace("\\", "/")
    text, score = builder(tu, w)
    base = score(text, "base")
    rows = []
    for va in vas:
        res = {}
        for n in ns:
            if time.time() > deadline:
                break
            nt = pad(text, va, n, at)
            if nt is None:
                break
            try:
                s = score(nt, "%x" % va)
            except harness.BuildError as e:
                res[n] = "ERR"
                open(f"{w}/{va:x}.err", "w").write(str(e))
                break
            res[n] = s.get(va)
            if res[n] == 0 and "--all-steps" not in sys.argv:
                break
        rows.append((va, tu, base.get(va), res))
    return rows


def sib_candidates(where):
    """open functions with crossed base / index rows in their last harness build"""
    import harness, tsweep
    sc = tsweep.Scorer()
    out = []
    for va, (tu, s) in where.items():
        if s == "MATCH":
            continue
        d = os.path.join(ROOT, "build", "harness", "src__" + tu.replace("src/", "").replace(".cpp", "").replace("/", "__"))
        try:
            nm = [n for v, n in harness.find_targets([tsweep.find_tu(tu)]) if int(v, 16) == va][0]
            base, tva, text = harness.pe_text(d + "/case.dll")
            syms = harness.map_symbols(d + "/case.map")
            q = [x for x in syms if nm in x][0]
            st = sorted(set(syms.values()))
            n = harness.func_insns(text[syms[q] - tva:], syms[q], next((x for x in st if x > syms[q]), None))
            o = sc.orig_ins(va)
        except Exception:  # noqa: BLE001  (no build of this TU, or no unique symbol)
            continue
        t = lambda L: ["%s %s" % (i.mnemonic, i.op_str) for i in L]
        import difflib
        mask = lambda x: re.sub(r"\[(e\w\w) \+ (e\w\w)\b", lambda m: "[%s + %s" % tuple(sorted(m.groups())), re.sub(r"0x[0-9a-f]{5,}", "G", x))
        A, B = t(o), t(n)
        rows = []
        for tag, a, b, c, e in difflib.SequenceMatcher(None, [mask(x) for x in A], [mask(x) for x in B], False).get_opcodes():
            if tag == "equal":
                rows += [(A[a + k], B[c + k]) for k in range(b - a)]
        k = crossed(rows)
        if k:
            out.append((va, k))
    return out


def main():
    a = sys.argv[1:]
    opt = lambda n, d: a[a.index(n) + 1] if n in a else d
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    where = {int(v, 16): (tu.replace("\\", "/"), s) for tu, d in prog.items() for v, s in d["results"].items()}
    at = opt("--at", "end")
    if "--show" in a:
        import tsweep
        va, n = int(a[a.index("--show") + 1], 16), int(a[a.index("--show") + 2])
        t = pad(open(tsweep.find_tu(where[va][0]), encoding="utf-8").read(), va, n, at)
        s = body_span(t, va)
        print(t[s[1]:s[2]])
        return
    vas = [int(x, 16) for x in a if x.startswith("0x")]
    if "--open" in a or "--sib" in a:
        exc = [a[i + 1] for i, x in enumerate(a) if x == "--exclude"]
        low = os.path.join(ROOT, "build", "lowprio_tus.txt")
        exc += [l.strip() for l in open(low) if l.strip()] if os.path.exists(low) else []
        op = {v: q for v, q in where.items() if q[1] != "MATCH" and not any(e in q[0] for e in exc)}
        if "--sib" in a:
            c = sib_candidates(op)
            for v, k in c:
                print("%#x %-40s %d crossed rows" % (v, op[v][0], k))
            if "--list" in a:
                return
            vas = [v for v, k in c]
        else:
            vas = list(op)
    if "--n" in a:
        ns = [int(x) for x in opt("--n", "").split(",")]
    else:
        k = 32 if "--fine" in a else int(opt("--steps", "8"))
        ns = [round(1024 * i / k / PER) for i in range(1, k)]
    tus = {}
    for v in vas:
        tus.setdefault(where[v][0], []).append(v)
    deadline = time.time() + float(opt("--time", "200"))
    out = []

    def job(k):
        try:
            return run_tu(k, tus[k], ns, at, deadline) if time.time() < deadline else [(v, k, None, "TIME") for v in tus[k]]
        except Exception as e:  # noqa: BLE001  (one TU that does not build must not stop the scan)
            return [(v, k, None, "ERR %s" % str(e)[:80].replace("\n", " ")) for v in tus[k]]
    os.makedirs(os.path.join(ROOT, "build", "reports"), exist_ok=True)
    with ThreadPoolExecutor(int(opt("--jobs", "3"))) as ex:
        for r in ex.map(job, tus):
            for va, tu, b, res in r:
                if not isinstance(res, dict):
                    row = "%#x\t%s\t%s" % (va, tu, res)
                else:
                    g = [(s, n) for n, s in res.items() if isinstance(s, int)]
                    best = min(g) if g else (b, 0)
                    tag = "MATCH" if best[0] == 0 else "BETTER" if b is not None and best[0] < b else "-"
                    row = "%#x\t%s\t%s\t%s\t%s\tN=%s\t%s" % (va, tu, tag, b, best[0], best[1], " ".join(f"{n}:{s}" for n, s in res.items()))
                out.append(row)
                print(row, flush=True)
    open(os.path.join(ROOT, "build", "reports", "symscan.tsv"), "a", encoding="utf-8").write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
