"""(q23x) The load-order ties of a whole-program link: what each one depends on, and the symbol pads that settle them all together.

    python tools/tiepads.py auto SNAP [--tries 3] [--max-pads 4] [--write]   # one bounded run on a finished ltcgfull / relink folder: trace, solve,
                                                          # relink with the setting, score everything; --write: config/ltcgfull_pad.txt
    python tools/tiepads.py learn [0xVA ..] [--force]     # the harness side: chain table and score at 64 pads per tie (build/tiepads/learn/)
    python tools/tiepads.py trace SNAP                    # chain tables of the ties in the link, and which object numbers each symbol (~90 s)
    python tools/tiepads.py solve SNAP [--max-pads 4]     # the settings the model finds, without a link
    python tools/tiepads.py link SNAP NAME --pads 6,14@frontend/online/online_002 [--full]   # one traced relink with these pads (build/relink/NAME)
    python tools/tiepads.py windows SNAP                  # per tie: how many symbols more in front of everything it bears

SNAP: a folder with link.rsp and game.dll / game.map. The ties are listed in config/ties.csv (va,symbol,note).
Pads: N = N data symbols behind the first object, N@OBJ = in front of that object; such an object takes N + 2 numbers (its own _TEXT and $$SYMBOLS).

The rule (docs/research/ltcg-matching.md "q23x", on top of "k2x"):
 1. LTCG numbers every symbol of every object in the order of the link line, once per object, static inline functions of headers included. A global named
    by several objects keeps one of these numbers, mostly the first (g_feFade, g_widgetMgr, g_screenMgr and g_soundMgr carry a later one), so the trace
    reads it from the running compiler. A constant of a function sits in chain (number & 63), an integer in (value & 63).
 2. The dropped constants of a function are walked chain 0..63 and their live-range numbers stacked; the variables pop them in symbol order. Two loads
    (or terms of a sum) of one priority come out in the order of these numbers. So a tie is the condition "piece a has a lower number than piece b".
 3. What moves a tie is therefore, per function, only WHERE its symbols are first named: a pad in front of that object moves them by its size, a pad
    behind it does not. Integers never move.
The condition is learnt from the harness: every conjunction of at most two such comparisons that gives the harness's good and bad pads exactly is kept
as an explanation, and every link traced so far takes explanations away (build/tiepads/facts.json). A setting counts as found only when all that are
left agree, and as proven only by the relink.

The pads are a tool, not a fact about the game: the same search on 60 programs whose ties were moved by random numbers of symbols found a setting every
time (one pad in 6, two in 30, three in 24), so that one exists says nothing about the original's count. Tests: tools/test_tiepads.py."""
import argparse
import bisect
import collections
import csv
import json
import os
import shlex
import shutil
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import repo_paths  # noqa: E402
import symbucket as S  # noqa: E402

ROOT = repo_paths.ROOT
TIES = os.path.join(ROOT, "config", "ties.csv")
WORK = os.path.join(ROOT, "build", "tiepads")
FACTS = os.path.join(WORK, "facts.json")
NUMBERS = 0x10893580                # 0x4000 chains of all numbered symbols: next, name, module .. number at +0x28, kind at +0x30


def ties(path=TIES, col="symbol"):
    """{va: part of the decorated name}"""
    with open(path, encoding="utf-8") as f:
        return {r["va"].lower(): r[col] for r in csv.DictReader(ln for ln in f if not ln.startswith("#"))}


def ruled(text, table):
    """the rule column (`1ec<1eb`, `3c<3d e0<e1`) as one explanation: pairs of piece indices; None when the table has no such variable"""
    at = {("%x" % p[0] if not p[1] else "%x.%d" % p[:2]): i for i, p in enumerate(pieces(table))}
    try:
        return tuple(tuple(at[x] for x in r.split("<")) for r in text.split()) or None
    except KeyError:
        return None


# ---------------------------------------------------------------- the model
def pieces(t):
    """[(symbol number inside the function, piece, name)] in the order in which the pieces get their numbers"""
    return [(v["sym"], i, v["name"]) for v in t["vars"] for i in range(v["pieces"])]


def label(p):
    return "#%x%s%s" % (p[0], ".%d" % p[1] if p[1] else "", " " + p[2][:20] if p[2] else "")


def moved(t, shift):
    """the constants of table t with more symbols in front: shift = a number for all, or {symbol: number}"""
    out = []
    for c in t["consts"]:
        k = 0 if c["kind"] == "int" else shift if isinstance(shift, int) else shift.get(base(c), 0)
        out.append(dict(c, chain=(c["chain"] - k) & 63) if k else c)
    return out


def base(c):
    return c["name"].split("+")[0]


def numbers(t, shift=0):
    return S.assign(moved(t, shift), sum(v["pieces"] for v in t["vars"]), t["fresh"])


def explain(table, row):
    """[((a, b), (c, d))]: conjunctions of at most two comparisons `piece a < piece b` that give the harness row (True = matches) at pads 0..63 exactly"""
    n = [numbers(table, k + 2 if k else 0) for k in range(64)]
    lim = min(len(n[0]), len(S.pops(table["consts"])) + 1)       # all pieces behind the free list get rising numbers: one of them stands for all
    pats = {}
    for a in range(lim):
        for b in range(lim):
            if a != b:
                p = tuple(n[k][a] < n[k][b] for k in range(64))
                if all(q or not g for q, g in zip(p, row)):       # necessary: holds wherever the harness matches
                    pats.setdefault(p, []).append((a, b))
    items, out = list(pats.items()), []
    for i, (p, v) in enumerate(items):
        if list(p) == list(row):
            out += [(x, x) for x in v]
        for q, w in items[i + 1:]:
            if [x and y for x, y in zip(p, q)] == list(row):
                out += [(x, y) for x in v for y in w]
    return out


def holds(num, e):
    return all(num[a] < num[b] for a, b in e)


def prune(expl, facts):
    """the explanations that agree with every fact (table, matches?) of this function"""
    for t, good in facts:
        num = numbers(t)
        left = [e for e in expl if holds(num, e) == good]
        if left:
            expl = left
        else:
            print("  a fact contradicts every explanation left (%d): ignored" % len(expl))
    return expl


class Tie:
    """one function in one link: which shifts of its symbols it bears"""
    def __init__(s, va, table, expl, pos):
        s.va, s.t, s.expl, s.pos, s.memo = va, table, expl, pos, {}
        s.syms = sorted({base(c) for c in table["consts"] if c["kind"] != "int"})

    def share(s, shifts):
        """fraction of the explanations that call it good; shifts: per symbol of s.syms"""
        key = tuple(shifts)
        if key not in s.memo:
            num = numbers(s.t, dict(zip(s.syms, key)))
            s.memo[key] = sum(holds(num, e) for e in s.expl) / len(s.expl) if s.expl else 0.0
        return s.memo[key]

    def under(s, pads):
        """pads: [(object index, symbols)]"""
        return s.share([sum(k for o, k in pads if o <= s.pos[n]) & 63 for n in s.syms])


def margin(ts, setting, need=1.0, most=9):
    """by how many symbols each pad of a setting may be wrong, either way, before a tie turns: a source change that adds or drops a few leaves it valid"""
    for d in range(1, most + 1):
        for i, (o, k) in enumerate(setting):
            for e in (k - d, k + d):
                if any(t.under(setting[:i] + [(o, e)] + setting[i + 1:]) < need for t in ts):
                    return d - 1
    return most


def solve(ts, max_pads=4, need=1.0, want=300, sizes=range(3, 64), limit=60):
    """the settings [[(object index, symbols), ..]] with the fewest pads under which every tie holds, at most `want` of them, the least sensitive first.
    A pad is only tried in front of an object that first names a symbol of a tie: it stands for all places since the last such object. The objects are gone
    through in the order of the line; a tie is decided at the last one it names something in, so a wrong start is given up early. limit: seconds for each
    number of pads."""
    ts = [t for t in ts if t.pos]
    spots = sorted({p for t in ts for p in t.pos.values()})
    ends = {o: [t for t in ts if max(t.pos.values()) == o] for o in spots}
    for most in range(max_pads + 1):
        found, stop = [], time.time() + limit

        def walk(j, pads):
            if len(found) >= want or time.time() > stop:
                return
            if len(pads) == most:
                if all(t.under(pads) >= need for o in spots[j:] for t in ends[o]):
                    found.append(list(pads))
                return
            if j == len(spots):
                return                                            # fewer pads than this round's number were tried before
            o = spots[j]
            for here in [[]] + [[(o, k)] for k in sizes]:
                if all(t.under(pads + here) >= need for t in ends[o]):
                    walk(j + 1, pads + here)
        walk(0, [])
        if found:
            return sorted(found, key=lambda s: (-margin(ts, s, need), sum(k for _, k in s)))
    return []


def runs(ks):
    out, s = [], sorted(ks)
    while s:
        a = b = s.pop(0)
        while s and s[0] == b + 1:
            b = s.pop(0)
        out.append("%d-%d" % (a, b) if a != b else str(a))
    return " ".join(out) or "none"


# ---------------------------------------------------------------- the harness side
def learn(vas, jobs=3, force=False):
    """build/tiepads/learn/<va>.json: {va, tu, table (pad 0), row (64 scores)}; both from the same link, the source first on the line"""
    from concurrent.futures import ThreadPoolExecutor
    import contextlib
    import io
    import escprune
    import harness
    import linkpad
    import tsweep
    import xdk
    os.makedirs(os.path.join(WORK, "learn"), exist_ok=True)
    todo, names = collections.OrderedDict(), ties()
    for va in vas:
        if force or not os.path.exists(learnt(va)):
            todo.setdefault(tsweep.find_tu(va), []).append(va)
    for tu, group in todo.items():
        t0 = time.time()
        _rel, cases = tsweep.tu_cases(tu)
        d = os.path.join(WORK, "h_%d" % os.getpid())
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
        try:
            objs = tsweep.compile_all(cases, os.path.join(d, "obj"))
            sup, lf = harness.build_support(d), tsweep.link_extra(cases, "drv", 20, [])
            cmd = [xdk.TOOLS["link"], "/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:REF", "/LTCG", "/MAP:%s/t.map" % d, "/OUT:%s/t.dll" % d, *lf, *objs, sup]
            tab = S.run(cmd, [names[v] for v in group], 170)
            targets, sc = [x for x in harness.find_targets([tu]) if int(x[0], 16) in [int(v, 16) for v in group]], tsweep.Scorer()

            def one(n):
                p = os.path.join(d, "p%d" % n)
                os.makedirs(p)
                pad = [linkpad.build(p, n, shlex.split(escprune.FLAGS), xdk.run)] if n else []
                r = sc.score_dll(*harness.link_dll(pad + objs, sup, escprune.FLAGS, p, lf), targets)
                shutil.rmtree(p, ignore_errors=True)
                return r
            with contextlib.redirect_stdout(io.StringIO()), ThreadPoolExecutor(jobs) as ex:
                per = list(ex.map(one, range(64)))
        finally:
            shutil.rmtree(d, ignore_errors=True)
        for v in group:
            row = [next(s for w, s in score_items(r) if w == int(v, 16)) for r in per]
            t = tab.get(names[v])
            if not t:
                print("%s: not seen in the harness link" % v)
                continue
            json.dump(dict(va=v, tu=os.path.relpath(tu, ROOT).replace("\\", "/"), table=t, row=row), open(learnt(v), "w"))
            n = len(explain(t, [x == 0 for x in row]))
            print("%-9s %-40s matches at %s of 64 pads (%s), %d explanations, %.0f s" % (
                v, os.path.basename(tu), sum(x == 0 for x in row), runs([k for k in range(64) if row[k] == 0]), n, time.time() - t0), flush=True)


def score_items(r):
    """[(va, score)] of a Scorer result"""
    it = r.items() if isinstance(r, dict) else r
    return [(k if isinstance(k, int) else int(k, 16), v[0] if isinstance(v, (list, tuple)) else v) for k, v in it]


def learnt(va):
    return os.path.join(WORK, "learn", va.lower() + ".json")


# ---------------------------------------------------------------- the link side
def walk_numbers(D):
    """[(number, module, kind, name pointer)] of every numbered symbol alive, first number first"""
    import struct
    import c2dbg
    heads, out = D.rd(NUMBERS - c2dbg.BASE + D.c2, 0x10000), []
    for (p,) in struct.iter_unpack("<I", heads):
        while p:
            b = D.rd(p, 0x34)
            if len(b) < 0x34:
                break
            n = struct.unpack_from("<i", b, 0x28)[0]
            out.append((n, struct.unpack_from("<I", b, 8)[0], b[0x30], struct.unpack_from("<I", b, 4)[0]))
            p = struct.unpack_from("<I", b)[0]
    out.sort(reverse=True)
    return out


def traced_link(rsp, out, names, limit=235, finish=True):
    """One link under the debugger: dict(tables={va: table}, starts=[first number of each object], rc). finish: let it write game.dll / game.map into out."""
    import c2dbg
    import xdk

    class Plain(c2dbg.Debugger):                                  # without the bump allocator: a whole program does not fit in it
        def _start(self, entry, bps):
            def plain(d, _):
                self.delbp(entry)
                for v, f in bps.items():
                    self.addbp(v, f)
            return plain
    os.makedirs(out, exist_ok=True)
    icf = ["/OPT:ICF"] if os.environ.get("B3_LTCGFULL_ICF") != "0" else []
    cmd = [xdk.TOOLS["link"], "/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:NOREF", *icf, "/LTCG", *shlex.split(os.environ.get("B3_LTCGFULL_LINKFLAGS", "")),
           "/FORCE:UNRESOLVED", "/FORCE:MULTIPLE", "/MAP:" + os.path.join(out, "game.map"), "/OUT:" + os.path.join(out, "game.dll"), "@" + os.path.abspath(rsp)]
    got, starts, left = {}, [], set(names)

    def drop(D, x):
        if not starts:
            # an object's numbers begin with its own sections _TEXT and $$SYMBOLS (kind 9); a global's module is the one that defines it
            first = {}
            for n, m, k, p in walk_numbers(D):
                if k == 9 and m not in first and D.cstr(p, 12) in ("_TEXT", "$$SYMBOLS"):
                    first[m] = n
            starts.extend(sorted(first.values(), reverse=True))
        nm = D.cstr(D.u32(D.u32(x.Esi) + 4), 120)
        for k in list(left):
            if names[k] in nm:
                got[k] = S.table(D, x)
                left.discard(k)
        if not left:
            D.delbp(S.DROP)
            if not finish:
                c2dbg.k.TerminateProcess(D.h, 0)
    rc = Plain(cmd, xdk.env(), limit=limit).run({S.DROP: drop})
    return dict(tables=got, starts=starts, rc=rc)


def objects(lines):
    import relink as R
    return [R.obj_key(R.line_base(x)) for x in lines if R.is_obj_line(x)]


def read_rsp(folder):
    import relink as R
    return [R.rebase_line(x, folder) for x in open(os.path.join(folder, "link.rsp")).read().splitlines()]


def positions(tr, va):
    """{symbol: index of the object whose number the constant carries}"""
    st = [-x for x in tr["starts"]]
    out = {}
    for c in tr["tables"][va]["consts"]:
        if c["kind"] != "int":
            out[base(c)] = bisect.bisect_right(st, -signed(c["gnum"])) - 1
    return out


def states(folder, vas):
    """{va: score} from a folder with game.dll / game.map"""
    import contextlib
    import io
    import dllcmp
    names, out = ties(), {}
    for va in vas:
        with contextlib.redirect_stdout(io.StringIO()):
            try:
                out[va] = dllcmp.score_of(int(va, 16), names[va], folder)
            except LookupError:
                out[va] = None
    return out


def facts():
    return json.load(open(FACTS)) if os.path.exists(FACTS) else []


def add_facts(link, tr, st):
    os.makedirs(WORK, exist_ok=True)
    f = [x for x in facts() if x["link"] != link]
    f += [dict(link=link, va=va, table=t, good=st[va] == 0) for va, t in tr["tables"].items() if st.get(va) is not None]
    json.dump(f, open(FACTS, "w"))


def same_form(a, b):
    """two tables of one function whose pieces are the same variables: what was learnt from one holds for the other"""
    return [p[:2] for p in pieces(a)] == [p[:2] for p in pieces(b)]


def by_rule(va, table, row, t, known):
    """the rule of config/ties.csv for link table t, or None: it has to give the harness row at all 64 pads and every link state known"""
    text = ties(col="rule").get(va, "")
    h, ln = ruled(text, table), ruled(text, t)
    if not h or not ln:
        return None
    if [holds(numbers(table, k + 2 if k else 0), h) for k in range(64)] != row:
        print("%-9s rule %s no longer gives the harness row" % (va, text))
        return None
    bad = [f["link"] for f in known if holds(numbers(f["table"]), ruled(text, f["table"]) or ((0, 0),)) != f["good"]]
    if bad:
        print("%-9s rule %s is contradicted by %s" % (va, text, " ".join(bad)))
        return None
    return ln


def load_ties(tr, quiet=False):
    """[Tie] of a traced link, with its rule or with the explanations every fact leaves"""
    out, F = [], facts()
    for va, t in sorted(tr["tables"].items(), key=lambda q: int(q[0], 16)):
        if not os.path.exists(learnt(va)):
            print("%-9s nothing learnt" % va)
            continue
        h = json.load(open(learnt(va)))
        row = [x == 0 for x in h["row"]]
        if all(row):
            if not quiet:
                print("%-9s matches at every pad of the harness: no tie" % va)
            continue
        known = [f for f in F if f["va"] == va and len(pieces(f["table"])) == len(pieces(t))]
        r = by_rule(va, h["table"], row, t, known)
        if r:
            out.append(Tie(va, t, [r], positions(tr, va)))
            if not quiet:
                print("%-9s rule %s: gives all 64 harness pads and %d link states" % (va, ties(col="rule")[va], len(known)))
            continue
        ex = explain(h["table"], row)
        if len(pieces(h["table"])) != len(pieces(t)):
            print("%-9s has %d pieces in the harness and %d in the link: the learnt pairs may name others" % (va, len(pieces(h["table"])), len(pieces(t))))
        n = len(ex)
        ex = prune(ex, [(f["table"], f["good"]) for f in known]) if ex else ex
        if not ex:
            print("%-9s nothing explains its harness row: left out of the search, only the relink can tell" % va)
            continue
        out.append(Tie(va, t, ex, positions(tr, va)))
        if not quiet:
            print("%-9s %d explanations of the harness row, %d agree with the links seen" % (va, n, len(ex)))
    return out


# ---------------------------------------------------------------- commands
def trace_file(snap):
    return os.path.join(WORK, os.path.basename(os.path.normpath(snap)) + ".trace.json")


def do_trace(snap, limit):
    import relink as R
    R.follow_icf(snap)
    os.makedirs(WORK, exist_ok=True)
    rsp = os.path.join(WORK, "trace.rsp")
    lines = read_rsp(snap)
    open(rsp, "w").write("\n".join(lines) + "\n")
    t0, tr = time.time(), None
    tr = traced_link(rsp, os.path.join(WORK, "out"), ties(), limit, finish=False)
    shutil.rmtree(os.path.join(WORK, "out"), ignore_errors=True)
    tr["objects"] = objects(lines)
    json.dump(tr, open(trace_file(snap), "w"))
    st = states(snap, tr["tables"])
    add_facts(os.path.basename(os.path.normpath(snap)), tr, st)
    print("traced %d of %d ties, %d objects with numbers of %d, %.0f s; differ: %s" % (
        len(tr["tables"]), len(ties()), len(tr["starts"]), len(tr["objects"]), time.time() - t0, " ".join(v for v, s in st.items() if s) or "none"), flush=True)
    return tr


def get_trace(snap, limit=235):
    p = trace_file(snap)
    if os.path.exists(p) and os.path.getmtime(p) > os.path.getmtime(os.path.join(snap, "game.dll")):
        return json.load(open(p))
    return do_trace(snap, limit)


def signed(n):
    return n - (1 << 32) if n >= 1 << 31 else n


def unpad(tr):
    """-> (the trace as it would be without the link's own pad objects, those pads as a setting [(object index without pads, numbers)]). What is found on
    top of it is therefore always the whole setting, and do_link() may take the old pads off the line."""
    import linkpad
    st, objs = tr["starts"], tr["objects"]
    pads = [i for i, o in enumerate(objs[:len(st) - 1]) if linkpad.IS_PAD.search(o + ".obj")]
    size = {i: st[i] - st[i + 1] for i in pads}
    if not pads:
        return tr, []

    def front(i):
        return sum(size[p] for p in pads if p < i)
    out = dict(tr, objects=[o for i, o in enumerate(objs) if i not in size], starts=[s + front(i) for i, s in enumerate(st) if i not in size], tables={})
    for va, t in tr["tables"].items():
        pos = positions(tr, va)
        consts = []
        for c in t["consts"]:
            k = 0 if c["kind"] == "int" else front(pos[base(c)])
            consts.append(dict(c, chain=(c["chain"] + k) & 63, gnum=signed(c["gnum"]) + k) if k else c)
        out["tables"][va] = dict(t, consts=consts)
    return out, [(i - sum(p < i for p in pads), size[i]) for i in pads]


def say(setting, objs):
    """a setting as linkpad.py writes it: `N@OBJ`, N = data symbols"""
    return ",".join("%d@%s" % (k - 2, objs[o].replace("__", "/")) for o, k in setting) or "none"


def do_link(snap, name, pads, limit, full):
    """a traced relink of SNAP with pads -> (trace, states, lost or None)"""
    import linkpad
    import relink as R
    import ltcgfull
    import xdk
    R.follow_icf(snap)
    out = os.path.join(R.RELINK_DIR, name)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(os.path.join(out, "obj"))
    lines = linkpad.apply_pads(read_rsp(snap), linkpad.build_all(os.path.join(out, "obj"), linkpad.parse(pads), shlex.split(ltcgfull.FLAGS), xdk.run))
    rsp = os.path.join(out, "link.rsp")
    open(rsp, "w").write("\n".join(lines) + "\n")
    t0 = time.time()
    tr = traced_link(rsp, out, ties(), limit)
    tr["objects"] = objects(lines)
    os.makedirs(WORK, exist_ok=True)
    json.dump(tr, open(trace_file(out), "w"))                     # so that a later run on this folder needs no trace of its own
    if tr["rc"] or not os.path.exists(os.path.join(out, "game.map")):
        sys.exit("the relink failed (%s), see %s" % (tr["rc"], out))
    st = states(out, tr["tables"])
    add_facts(name, tr, st)
    print("relink %s [%s] %.0f s: %s" % (name, pads, time.time() - t0, "  ".join("%s %s" % x for x in sorted(st.items()))), flush=True)
    lost = None
    if full:
        R.score(ltcgfull, snap, out, [], os.path.join(snap, "ltcgfull.json"))
        a, b = (matched(os.path.join(x, "ltcgfull.json")) for x in (snap, out))
        lost = sorted(a - b)
        print("gained %s\nlost   %s" % (" ".join(sorted(b - a)) or "none", " ".join(lost) or "none"), flush=True)
    return tr, st, lost


def matched(path):
    out = set()
    for f, v in json.load(open(path))["files"].items():
        for x in (v if isinstance(v, list) else v.get("functions", [])):
            va, s = (x.get("va"), str(x)) if isinstance(x, dict) else (x[0], str(x[1]))
            if s == "MATCH" or isinstance(x, dict) and "MATCH" in s and "NON" not in s:
                out.add("0x%X" % int(str(va), 16))
    return out


def auto(a):
    import linkpad
    tr = get_trace(a.snap, a.limit)
    bad = [v for v, s in states(a.snap, tr["tables"]).items() if s]
    tr, had = unpad(tr)
    print("pads of the snapshot: " + say(had, tr["objects"]))
    if not bad:
        print("every tie holds in the snapshot as it stands")
        if a.write:
            linkpad.write(say(had, tr["objects"]) if had else "")
        return 0
    learn(sorted(tr["tables"]), a.jobs)
    for n in range(a.tries):
        ts = load_ties(tr, quiet=n > 0)
        for need in (1.0, 0.75, 0.5):
            cand = solve(ts, a.max_pads, need)
            if cand:
                break
        if not cand:
            print("no setting with at most %d pads: some of these exclude each other, or a tie depends on something else" % a.max_pads)
            return 1
        s = say(cand[0], tr["objects"])
        print("setting %d: %s (%.0f%% of the explanations agree; each pad may be off by %d; %d settings in all)" % (
            n + 1, s, need * 100, margin(ts, cand[0], need), len(cand)), flush=True)
        _t, st, lost = do_link(a.snap, a.name or "tiepads", "" if s == "none" else s, a.limit, True)
        if all(v == 0 for v in st.values()) and not lost:
            print("PROVEN by the relink: %s" % s)
            if a.write:
                linkpad.write("" if s == "none" else s)
            return 0
        print("not it: %s" % " ".join(v for v, x in st.items() if x))
    return 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("cmd", choices=("auto", "learn", "trace", "solve", "link", "windows"))
    ap.add_argument("args", nargs="*")
    ap.add_argument("--pads", default="")
    ap.add_argument("--name")
    ap.add_argument("--max-pads", type=int, default=4)
    ap.add_argument("--tries", type=int, default=3)
    ap.add_argument("--jobs", type=int, default=3)
    ap.add_argument("--limit", type=int, default=600, help="seconds for one link")
    ap.add_argument("--need", type=float, default=1.0, help="solve: the share of the explanations that must agree")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--full", action="store_true", help="link: score every function against the snapshot")
    ap.add_argument("--write", action="store_true", help="auto: write a proven setting to config/ltcgfull_pad.txt")
    a = ap.parse_args(argv)
    if a.cmd == "learn":
        learn([v.lower() for v in a.args] or sorted(ties()), a.jobs, a.force)
        return 0
    if not a.args:
        ap.error("which snapshot?")
    a.snap = os.path.abspath(a.args[0])
    os.environ["B3_LTCGFULL_OUT"] = a.snap                        # ltcgfull / dllcmp read it at import
    if a.cmd == "trace":
        do_trace(a.snap, a.limit)
    elif a.cmd == "link":
        do_link(a.snap, a.args[1], a.pads, a.limit, a.full)
    elif a.cmd == "auto":
        return auto(a)
    else:
        tr, had = unpad(get_trace(a.snap, a.limit))
        print("pads of the snapshot, taken off for what follows: " + say(had, tr["objects"]))
        ts = load_ties(tr)
        if a.cmd == "windows":
            for t in ts:
                sh = [t.share([k] * len(t.syms)) for k in range(64)]
                print("%-9s sure %s | possible %s" % (t.va, runs([k for k in range(64) if sh[k] == 1]), runs([k for k in range(64) if 0 < sh[k] < 1])))
                print("          named first in: " + ", ".join("%s: %s" % (n[:28], tr["objects"][o]) for n, o in sorted(t.pos.items(), key=lambda q: q[1])))
        else:
            found = solve(ts, a.max_pads, a.need)
            for s in found[:12]:
                print("%-90s each pad may be off by %d" % (say(s, tr["objects"]), margin(ts, s, a.need)))
            print("%d settings" % len(found))
    return 0


if __name__ == "__main__":
    sys.exit(main())
