"""Try thousands of spellings of one RenderWare function: all variants go into ONE object, so a compile costs milliseconds each (rw2a).

usage: python tools/rwbatch.py <template.c> [--max 4000] [--time 200] [--chunk 150] [--jobs 8] [--seed 1] [--top 8] [--show]
                               [--near "0 1 2 .."] [--flags ".."]
Template (scratch, under build/): plain C (includes, macros, types), then a line

    //@ 0x<va> <function name>

and behind it the function, up to the end of the file. Everything behind that line is written again for every variant, with the function's name
made unique; helpers that vary are called <function name>_<something>, which is made unique with it. Alternatives are written {{one<|>two<|>three}} and may be nested (rwvary.py cannot nest). An alternative inside an alternative
that was not chosen does not multiply. `//# name = text` lines in front of the `//@` line define `$name$`, which is put in place before the
alternatives are read, so one choice text can be used in several places (each use chooses on its own; `{{1:a<|>b}}` with the same number
before the colon always takes the same choice).
More `//@ 0x<va> <name>` lines, each in front of its function, test one spelling on several functions at once (a macro they share: `#undef`
and `#define` it behind the first `//@` line): the score is the sum, the scores of each stand at the end of the row.
With at most --max combinations all are tried, else a random sample; then the best 40 are varied one choice at a time until nothing improves
or the time is up. src/ is never written.
--lead: a variant's score is the number of rows behind the first wrong one, not the number of wrong rows: for long runs of statements, where the
first statements must be right before the later ones mean anything.
"""
import argparse
import os
import random
import re
import sys
import time
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rwmatch as R  # noqa: E402


def parse(text, k=0, inner=False):
    """list of str | (tag or None, [alternatives]) up to the closing braces"""
    seq, alts, buf, tag = [], [], "", None
    if inner:
        m = re.compile(r"(\d+):").match(text, k)
        if m:
            tag, k = m.group(1), m.end()
    while k < len(text):
        if text.startswith("{{", k):
            if buf:
                seq.append(buf)
                buf = ""
            node, k = parse(text, k + 2, True)
            seq.append(node)
        elif inner and text.startswith("<|>", k):
            seq.append(buf)
            alts.append(seq)
            seq, buf, k = [], "", k + 3
        elif inner and text.startswith("}}", k) and len(re.compile(r"\}+").match(text, k).group()) % 2 == 0:    # of `}}}` the last two close
            seq.append(buf)
            alts.append(seq)
            return (tag, alts), k + 2
        else:
            buf += text[k]
            k += 1
    if inner:
        sys.exit("unclosed {{")
    seq.append(buf)
    return seq, k


def expand(seq, pick, used, tags):
    """text of a sequence; pick(number of alternatives) -> choice; used: the choices in order"""
    out = []
    for s in seq:
        if isinstance(s, str):
            out.append(s)
            continue
        tag, alts = s
        if tag is not None and tag in tags:
            c = tags[tag]
        else:
            c = pick(len(alts))
            used.append((c, len(alts)))
            if tag is not None:
                tags[tag] = c
        if c >= len(alts):
            sys.exit(f"choice {tag} has {len(alts)} alternatives here and more elsewhere: {alts}")
        out.append(expand(alts[c], pick, used, tags))
    return "".join(out)


def everything(seq, limit):
    """all choice lists in order, or None if there are more than limit"""
    out, prefix = [], []
    while True:
        it = iter(prefix)
        used = []
        expand(seq, lambda n: next(it, 0), used, {})
        out.append([c for c, _n in used])
        if len(out) > limit:
            return None
        while used and used[-1][0] == used[-1][1] - 1:
            used.pop()
        if not used:
            return out
        prefix = [c for c, _n in used[:-1]] + [used[-1][0] + 1]


def main(argv=None):
    ap = argparse.ArgumentParser(usage=__doc__)
    ap.add_argument("file")
    ap.add_argument("--max", type=int, default=4000)
    ap.add_argument("--time", type=float, default=200)
    ap.add_argument("--chunk", type=int, default=150)
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--top", type=int, default=8)
    ap.add_argument("--show", action="store_true")
    ap.add_argument("--near", action="append", default=[])
    ap.add_argument("--lead", action="store_true")
    ap.add_argument("--all", action="store_true", help="do not stop at a match: list the choices of every match (small templates)")
    ap.add_argument("--flags", help="else those of a `// RWMATCH-FLAGS:` line in the template, else rwmatch.py's")
    a = ap.parse_args(argv)
    text = open(a.file, encoding="utf-8").read()
    fl = re.search(r"//\s*RWMATCH-FLAGS:\s*(.*)", text)
    a.flags = a.flags or (fl.group(1).strip() if fl else R.FLAGS)
    marks = list(re.finditer(r"(?m)^//@\s*(0x[0-9A-Fa-f]+)\s+(\w+).*$", text))
    m, funcs = marks[0], [(int(x.group(1), 16), x.group(2)) for x in marks]
    head, body, name = text[:m.start()], text[m.end():], "|".join(n for _va, n in funcs)
    for _ in range(9):
        for d in re.finditer(r"(?m)^//#\s*(\w+)\s*=\s*(.*)$", head):
            body = body.replace(f"${d.group(1)}$", d.group(2))
    seq, _k = parse(body)
    names = R.Names([a.file])
    os.makedirs(R.OUT, exist_ok=True)
    rnd, t0 = random.Random(a.seed), time.time()
    seen, results, count = {}, [], [0]

    def text_of(choice):
        it = iter(choice)
        used = []
        t = expand(seq, lambda n: min(next(it, 0), n - 1), used, {})
        return t, tuple(c for c, _n in used), used

    def run(job):
        n, items = job
        base = os.path.join(R.OUT, f"batch_{os.getpid()}_{n}")
        with open(base + ".c", "w", encoding="utf-8") as h:
            h.write(head + "\n" + "\n".join(re.sub(rf"\b({name})(?=\b|_)", rf"\g<1>__{i}", t) for i, (t, _c) in enumerate(items)))
        obj, log = R.compile_file(base + ".c", a.flags, base + ".obj")
        out = []
        if obj is None:
            errs = {}
            lines = (head + "\n" + "\n".join(t for t, _c in items)).splitlines()
            for e in re.findall(r"\((\d+)\) : (error[^\n]*)", log)[:3]:
                errs[int(e[0])] = e[1]
            if len(items) == 1:
                return [(9999, items[0][1], None, None, "; ".join(f"{v} <{lines[k - 1].strip()[:60]}>" for k, v in errs.items() if k <= len(lines)))]
            h = len(items) // 2
            os.remove(base + ".c")
            return run((f"{n}a", items[:h])) + run((f"{n}b", items[h:]))
        f = R.File.__new__(R.File)
        f.src, f.names, f.obj, f.implied, f.results = base + ".c", names, obj, {}, []
        cache = {}

        def score(va, n, i):
            y = f.symbol(f"{n}__{i}")
            if y is None:
                return 9998, None
            b, rel = obj.part(y)
            kk = (n, b, tuple((o, s["name"]) for o, (s, _ty) in sorted(rel.items())))
            if kk not in cache:
                f.implied = {}
                r = f.check(va, f"{n}__{i}", None)
                rows, bad = R.diff(r, f)
                if a.lead:
                    bad = len(rows) - next((i for i, x in enumerate(rows) if x[0] == "!"), len(rows))
                cache[kk] = (0 if r["ok"] else max(bad, 1), r)
            return cache[kk]
        for i, (_t, c) in enumerate(items):
            got = [score(va, n, i) for va, n in funcs]
            s, r = max(got, key=lambda t: t[0])                 # shown: the function that is furthest away
            if r is None:
                out.append((9998, c, None, None, "not in the object"))
                continue
            each = " ".join("0" if not g[0] else str(g[0]) for g in got) if len(funcs) > 1 else ""
            out.append((sum(g[0] for g in got), c, dict(r, code=b"".join(g[1]["body"] for g in got)), f, each))
        for x in (".c", ".obj"):
            if os.path.exists(base + x):
                os.remove(base + x)
        return out

    def batch(choices):
        items = []
        for c in choices:
            t, key, _u = text_of(c)
            if key not in seen:
                seen[key] = 1
                items.append((t, key))
        jobs = []
        for k in range(0, len(items), a.chunk):
            count[0] += 1
            jobs.append((count[0], items[k:k + a.chunk]))
        with ThreadPoolExecutor(a.jobs) as pool:
            for r in pool.map(run, jobs):
                results.extend(r)
        results.sort(key=lambda t: (t[0], len(t[1]), t[1]))
        return len(items)

    every = everything(seq, a.max)
    if every is not None and not a.near:
        for k in range(0, len(every), a.chunk * a.jobs):
            batch(every[k:k + a.chunk * a.jobs])
            if results[0][0] == 0 and not a.all or time.time() - t0 > a.time:
                break
    else:
        first = [[int(x) for x in n.replace(",", " ").split()] for n in a.near]
        if not first:
            for _ in range(min(a.max, a.chunk * a.jobs * 2)):
                used = []
                expand(seq, rnd.randrange, used, {})
                first.append([c for c, _n in used])
        batch(first)
        best, stale = None, 0
        while results[0][0] and time.time() - t0 < a.time:
            todo, forms = [], set()
            for s, c, r, *_ in results:
                if r is None or r["code"] in forms and rnd.random() < .7:
                    continue
                forms.add(r["code"])
                _t, _key, used = text_of(c)
                for k, (_c, n) in enumerate(used):
                    todo += [list(c[:k]) + [v] + list(c[k + 1:]) for v in range(n) if v != c[k]]
                for _ in range(20):                         # two or three choices at once
                    d = list(c)
                    for k in rnd.sample(range(len(used)), min(len(used), rnd.choice((2, 3)))):
                        d[k] = rnd.randrange(used[k][1])
                    todo.append(d)
                if len(forms) >= 40:
                    break
            rnd.shuffle(todo)
            n = batch(todo[:a.chunk * a.jobs])
            top = sum(r[0] for r in results[:20])
            stale = stale + 1 if top == best else 0
            best = top
            if not n or stale > 12:
                break
    shown = set()
    if a.all:
        print("matches: " + "; ".join(" ".join(map(str, c)) for s, c, *_ in results if s == 0))
    for s, c, r, f, log in results:
        if r is not None and r["code"] in shown or r is None and sum(isinstance(x, str) for x in shown) > 1:
            continue
        shown.add(r["code"] if r is not None else f"{c}")
        print(f"{'MATCH' if s == 0 else s:>5}  {' '.join(map(str, c))}  {r['size'] if r else ''} {log[:300]}")
        if len(shown) >= a.top:
            break
    bad = sum(r[2] is None for r in results)
    print(f"{len(results)} variants" + ("" if every is None else f" of {len(every)}") + f", {len({r[2]['code'] for r in results if r[2]})} different codes, "
          f"{bad} not compiled, {time.time() - t0:.0f} s")
    if results and results[0][2]:
        if a.show or results[0][0] == 0:
            print(re.sub(r"\n\s*\n+", "\n", text_of(results[0][1])[0]).strip())
        if a.show and results[0][0]:
            R.show(results[0][2], results[0][3])
    return 0 if results and results[0][0] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
