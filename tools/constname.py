"""constname.py 0x<va> .. | --open [--exclude S ..] [--counts 1,2,4,8] [--jobs 3] [--time 200] [--show 0x<va> N]

(m20r, rule 196) Tests a function with its float literals turned into named `static const float`s: N of its distinct literals, in order
of first appearance, for several N. VC gives every named constant that a function reads a symbol in its constants chunk (C2.Dll
0x10760706) although the value is folded into the literal pool all the same. That moves the later symbols, so the numbers of the live
ranges, and with them the order of reloads behind a call and ties between registers (0x56300 6 -> 0). No other effect on the code.

Scratch builds only (build/constname/, src/ untouched). Every function of the TU is scored: a variant that costs another function its MATCH
shows it. Rows: va, score now, best score and its N, the scores per N, TU losses -> build/reports/constname.tsv.
--litpool (m31w) links harness/common/litpool.h with it: the common literals are then read before the function, as in the whole-program
link; the counts it gives are the link's (0x54D90 0 with 13+, without it 9). Put 0 into --counts "0,.." to see the pool's effect alone.
--show prints the text of the function for N names, to be given real names by hand. (tests: tools/test_constname.py)"""
import json, os, re, sys, time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
TOK = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|(?<![\w.])(?:\d+\.\d*|\.\d+|\d+(?=[eE]))(?:[eE][+-]?\d+)?[fF]\b', re.S)


def body_span(t, va):
    """(annotation start, body start, body end) of the function annotated with va"""
    m = re.search(r"//\s*FUNCTION:\s*0x0*%x\b" % va, t, re.I)
    if not m:
        return None
    i = m.start()
    # the definition: first `{` at the end of a line that starts in column 0 behind the comments
    d = re.compile(r"^\{", re.M).search(t, i)
    if not d:
        return None
    depth, k = 0, d.start()
    for x in re.finditer(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[{}]', t[k:], re.S):
        if x.group(0) == "{":
            depth += 1
        elif x.group(0) == "}":
            depth -= 1
            if not depth:
                return i, k, k + x.end()
    return None


def literals(body):
    """distinct float literals (by value) in order of first appearance"""
    out = []
    for m in TOK.finditer(body):
        s = m.group(0)
        if s[-1] in "fF" and s[0] not in "/\"'":
            v = float(s[:-1])
            if v not in out:
                out.append(v)
    return out


def rename(t, va, n):
    """text with the first n distinct literals of the function named; None if there are fewer"""
    sp = body_span(t, va)
    if not sp:
        return None
    a, b, e = sp
    vals = literals(t[b:e])
    extra = n - len(vals)           # more names than distinct values: later uses of a value get a second name
    decl, seen = [], set()

    def sub(m):
        nonlocal extra
        s = m.group(0)
        if s[-1] in "fF" and s[0] not in "/\"'":
            v = float(s[:-1])
            if v in vals[:n]:
                nm = "kNc%x_%d" % (va, vals.index(v))
                if v in seen and extra > 0:
                    extra -= 1
                    nm += "_%d" % len(decl)
                    decl.append((nm, s))
                elif v not in seen:
                    decl.append((nm, s))
                seen.add(v)
                return nm
        return s
    body = TOK.sub(sub, t[b:e])
    if extra > 0:
        return None
    return t[:a] + "".join("static const float %s = %s;\n" % q for q in decl) + t[a:b] + body + t[e:]


def counts(n, want):
    if want == [0]:                 # --counts 0: four steps only
        return sorted({c for c in (n // 4, n // 2, 3 * n // 4, n) if c})
    if want:
        return sorted(set(want))
    return sorted({c for c in (1, 2, 3, 4, 6, 8, 10, 13, 16, n) if 0 < c <= n})


def run_tu(tu, vas, want, deadline):
    import harness, tsweep, tuscore
    src = tsweep.find_tu(tu)
    rel, cases = tsweep.tu_cases(src)
    rd = lambda f: open(f, encoding="utf-8", errors="replace").read().replace("\r\n", "\n")
    w = os.path.join(ROOT, "build", "constname" if "--open" in sys.argv else "constname_part", re.sub(r"\W", "_", tu)).replace("\\", "/")
    os.makedirs(w, exist_ok=True)

    def comp(i, c, o):
        return harness.compile_obj(c, FLAGS.replace("/GL", "") if ".nogl." in os.path.basename(cases[i]) else FLAGS, o,
                                   extra_includes=(os.path.dirname(cases[i]),))
    objs = [f"{w}/c{i}.obj" for i in range(len(cases))]
    for i in range(1, len(cases)):
        comp(i, cases[i], objs[i])
    # (m31w) the literal pool filled before the function, as in the whole-program link; a driver may already include it
    if "--litpool" in sys.argv and not any("common/litpool.h" in rd(c) for c in cases[1:]):
        lp = f"{w}/litpool_case.cpp"
        open(lp, "w").write('#include "common/litpool.h"\n')
        objs.append(harness.compile_obj(lp, FLAGS, f"{w}/litpool.obj", extra_includes=(os.path.join(ROOT, "harness"),)))
    sup = harness.build_support(w)
    lf = harness.link_flags(cases)
    first = any("// HARNESS-ORDER: drv-first" in rd(c) for c in cases[1:])
    text = rd(src)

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
    rows = []
    base = score(text, "base")
    for va in vas:
        sp = body_span(text, va)
        k = len(literals(text[sp[1]:sp[2]])) if sp else 0
        res, lost = {}, {}
        for n in counts(k, want):
            if time.time() > deadline:
                break
            nt = rename(text, va, n)
            if nt is None:          # not that many literals
                break
            try:
                s = score(nt, "%x" % va)
            except harness.BuildError as e:
                res[n] = "ERR"
                continue
            res[n] = s.get(va)
            q = [hex(v) for v, x in s.items() if v != va and base.get(v) == 0 and x]
            if q:
                lost[n] = q
        rows.append((va, tu, base.get(va), k, res, lost))
    return rows


def main():
    a = sys.argv[1:]
    opt = lambda n, d: a[a.index(n) + 1] if n in a else d
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    where = {int(v, 16): (tu.replace("\\", "/"), s) for tu, d in prog.items() for v, s in d["results"].items()}
    if "--show" in a:
        i = a.index("--show")
        va, n = int(a[i + 1], 16), int(a[i + 2])
        import tsweep
        t = rename(open(tsweep.find_tu(where[va][0]), encoding="utf-8").read(), va, n)
        s = body_span(t, va)
        print(t[t.index("static const float kNc%x_0" % va):s[2]])
        return
    want = [int(x) for x in opt("--counts", "").split(",") if x]
    vas = [int(x, 16) for x in a if x.startswith("0x")]
    if "--open" in a:
        exc = [a[i + 1] for i, x in enumerate(a) if x == "--exclude"]
        low = os.path.join(ROOT, "build", "lowprio_tus.txt")
        exc += [l.strip() for l in open(low) if l.strip()] if os.path.exists(low) else []
        vas = [v for v, (tu, s) in where.items() if s != "MATCH" and not any(e in tu for e in exc)]
    tus = {}
    for v in vas:
        tus.setdefault(where[v][0], []).append(v)
    deadline = time.time() + float(opt("--time", "200"))
    out = []

    def job(k):
        if time.time() > deadline:
            return [(v, k, None, 0, "TIME", {}) for v in tus[k]]
        try:
            return run_tu(k, tus[k], want, deadline)
        except Exception as e:  # noqa: BLE001  (one TU that does not build must not stop the scan)
            return [(v, k, None, 0, "ERR %s" % str(e)[:80].replace("\n", " "), {}) for v in tus[k]]
    with ThreadPoolExecutor(int(opt("--jobs", "3"))) as ex:
        for r in ex.map(job, tus):
            for va, tu, b, k, res, lost in r:
                if not isinstance(res, dict):
                    print("%#x %-36s %s" % (va, tu, res), flush=True)
                    continue
                g = [(s, n) for n, s in res.items() if isinstance(s, int) and n not in lost]
                best = min(g) if g else (b, 0)
                tag = "MATCH" if best[0] == 0 else "BETTER" if b is not None and best[0] < b else "-"
                row = "%#x\t%s\t%s\t%s\t%s\tN=%s of %d\t%s\t%s" % (va, tu, tag, b, best[0], best[1], k,
                                                                    " ".join(f"{n}:{s}" for n, s in res.items()), lost or "")
                out.append(row)
                print(row, flush=True)
    os.makedirs(os.path.join(ROOT, "build", "reports"), exist_ok=True)
    f = "constname.tsv" if "--open" in a else "constname_part.tsv"
    open(os.path.join(ROOT, "build", "reports", f), "w").write("va\ttu\tclass\tscore\tbest\tnames\tscores\tlost\n" + "\n".join(out) + "\n")


if __name__ == "__main__":
    main()
