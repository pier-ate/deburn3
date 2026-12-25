"""(m56x) The stack-alignment pass of C2.Dll 13.10.3077 (rule R7b) on a real call graph: which functions realign (`and esp`), pad, or trust their
callers, compared with the game's own frames, and what would have to change.

    python tools/alignpass.py --dump LINKDIR [--sym NAME]    # the compiler's own graph of a link -> build/alignpass/<LINKDIR's name>.json (1-2 min)
    python tools/alignpass.py --check [--graph F.json]       # the model below against the flags the compiler set (exit 1 if they differ)
    python tools/alignpass.py 0x<va> .. [--graph F.json]     # one function: weight, callees with weights, callers, our kind, the game's frame, and which
                                                             # single changes give the game's kind
    python tools/alignpass.py --scan [--tu S ..] [--all] [--graph F.json]   # the open functions: our kind, the game's frame, and how many matching
                                                             # functions pair the two in the same way (0 = no match looks like it) -> build/reports/alignpass.tsv
LINKDIR = a finished ltcgfull / relink folder (link.rsp + ltcgfull.json), or any folder with link.rsp and game.dll / game.map.

How the pass works (read from C2.Dll, base 0x10700000; docs/research/ltcg-conventions.md R7b). It runs on the call graph AS WRITTEN: an inline helper
is a node of its own, two calls through one helper are one call site.
 1. 0x1070CE22, callees first: weight = sum over the callees of (call sites x weight of the callee), callees that anything outside can reach (symbol
    +20h & 2040h: exported, address taken) left out; +2 with an aligned object of its own (symbol +69h & 4000h: a CVec2 or `double` local, also a dead
    one), else -1; held between 0 and 7.
 2. 0x1070CD82, from the roots, for a function reached from an UNALIGNED caller (first visit only): PROVIDER (600h: realigns itself, pads its calls) if
    the weight is 7 and it has an aligned object or two callees with weight > 0 (and symbol +20h & 1100h = 0, +69h & 200h = 0); its callees then go by 3.
 3. 0x1070CF03, for a function reached from an ALIGNED caller, also after 2 has seen it: weight >= 1 = ALIGNED ENTRY (800h), its callees by 3; it PADS
    (400h) if one of them is an aligned entry and no provider. Weight 0: its callees by 2.
The game's graph is not known (its inline helpers are gone), so a disagreement is a statement about OUR source: an aligned object (CVec2, double) too many
or too few in the function or a callee, a helper written out or not, a call path that does not exist."""
import argparse
import collections
import csv
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, "build", "alignpass")
NODES, ROOTS, DONE = 0x1087F4C8, 0x1087F4B4, 0x1070CD7F
OUTSIDE, NOREALIGN, OWN, NOREALIGN2 = 0x2040, 0x1100, 0x4000, 0x200
PROVIDER, PADS, ENTRY = 0x200, 0x400, 0x800


# ---------------------------------------------------------------- the compiler's graph
def dump(folder, limit=230):
    """{'nodes': [[name, symbol +20h, symbol +69h, weight, flags, [[callee, call sites, back edge], ..]], ..], 'roots': [node, ..]}, read from the
    running compiler when the pass is done"""
    import c2dbg
    import linktrace
    import xdk
    cmd = linktrace.link_cmd(folder, "build/linktrace_align")
    got = {}

    def start(self, entry, bps):                         # a whole-program link needs its own heap: linktrace's plain start
        def plain(d, _):
            self.delbp(entry)
            for v, f in bps.items():
                self.addbp(v, f)
        return plain

    def grab(d, x):
        at, order, n = {}, [], d.g32(NODES)
        while n and n not in at:
            at[n] = len(order)
            order.append(n)
            n = d.u32(n)
        nodes = []
        for n in order:
            s = d.u32(n + 4)
            edges, e = [], d.u32(n + 0x0C)
            while e:
                sites, c = 0, d.u32(e + 8)
                while c and sites < 4096:
                    sites, c = sites + 1, d.u32(c)
                if d.u32(e + 4) in at:
                    edges.append([at[d.u32(e + 4)], sites, d.u32(e + 0x0C) & 1])
                e = d.u32(e)
            nodes.append([d.cstr(d.u32(s + 4), 400), d.u32(s + 0x20), d.u32(s + 0x69), d.u32(n + 0x1C), d.u32(n + 0x50) & 0xFFFF, edges])
        roots, r = [], d.g32(ROOTS)
        while r:
            if d.u32(r + 4) in at:
                roots.append(at[d.u32(r + 4)])
            r = d.u32(r)
        got.update(nodes=nodes, roots=roots)
        c2dbg.k.TerminateProcess(d.h, 0)

    keep = c2dbg.Debugger._start
    c2dbg.Debugger._start = start
    try:
        c2dbg.Debugger(cmd, xdk.env(), limit=limit).run({DONE: grab})
    finally:
        c2dbg.Debugger._start = keep
    if not got:
        raise SystemExit("alignpass: the link ended before the pass (no graph)")
    return got


# ---------------------------------------------------------------- the model
def weights(nodes, own=None):
    """step 1; `own` = {node: True/False} overrides"""
    own = own or {}
    w, seen = [0] * len(nodes), [False] * len(nodes)
    for start in range(len(nodes)):
        if seen[start]:
            continue
        seen[start] = True
        stack = [[start, 0, 0]]                          # node, next edge, sum so far
        while stack:
            top = stack[-1]
            n, i, total = top
            edges = nodes[n][5]
            if i < len(edges):
                c, sites, _back = edges[i]
                if nodes[c][1] & OUTSIDE:
                    top[1] += 1
                    continue
                if not seen[c]:
                    seen[c] = True
                    stack.append([c, 0, 0])
                    continue
                top[1] += 1
                top[2] = total + sites * w[c]
                continue
            has = own.get(n, bool(nodes[n][2] & OWN))
            w[n] = max(0, min(7, total + (2 if has else -1)))
            stack.pop()
    return w


def flags(graph, w, own=None, via=None):
    """steps 2 and 3 -> the flag word (600h, 800h, 400h) of every node; `via` = dict that gets the caller through which a node became an aligned entry"""
    own = own or {}
    nodes = graph["nodes"]
    f, seen2, seen3 = [0] * len(nodes), [False] * len(nodes), [False] * len(nodes)

    def provider(n):
        s20, s69, edges = nodes[n][1], nodes[n][2], nodes[n][5]
        if w[n] <= 6 or s20 & NOREALIGN or s69 & NOREALIGN2:
            return False
        return own.get(n, bool(s69 & OWN)) or sum(1 for c, _s, _b in edges if w[c] > 0) > 1

    for r in graph["roots"]:
        stack = [(r, False, 0, -1)]
        while stack:
            n, aligned, i, up = stack.pop()
            if i == 0:
                if aligned:
                    if seen3[n] or f[n] & ENTRY:
                        continue
                    seen3[n] = True
                    if w[n] >= 1:
                        f[n] |= ENTRY
                        if via is not None:
                            via[n] = up
                else:
                    if seen2[n] or seen3[n]:
                        continue
                    seen2[n] = True
                    if provider(n):
                        f[n] |= PROVIDER | PADS
            edges = nodes[n][5]
            down = bool(f[n] & ENTRY) if aligned else bool(f[n] & PROVIDER)
            if i < len(edges):
                stack.append((n, aligned, i + 1, up))
                stack.append((edges[i][0], down, 0, n))
            elif aligned and f[n] & ENTRY and any(f[c] & ENTRY and not f[c] & PROVIDER for c, _s, _b in edges):
                f[n] |= PADS
    return f


def kind(flag):
    """the frame a flag word gives. A function that is a provider for one caller AND an aligned entry for another gets the entry's frame (0xAA2F0)"""
    if flag & ENTRY:
        return "entry+pad" if flag & PADS else "entry"
    return "provider" if flag & PROVIDER else "-"


# ---------------------------------------------------------------- the game's side
def game_kind(va, entries=None):
    """(kind, description) of the game's frame: realign (8-byte `and esp`), entry / entry+pad (trusts an aligned caller), no pads (calls one of
    `entries`, the functions that trust their caller, with an unaligned stack), - (no trace), ? (unclear)"""
    import alignscan
    r = alignscan.analyse(va)
    if r is None:
        return "?", "not simulated"
    known = [c for c in r["calls"] if c[2] in "Am"]
    text = "%s args %d pad %s calls %s" % (r["kind"], r["args"], "yes" if r["pad"] else "no", r["mode"])
    if entries is not None and any(c[2] == "m" and c[1] in entries for c in known) and r["kind"] != "plain":
        return "no pads", text                  # calls an aligned entry with an unaligned stack: neither provider nor aligned entry itself
    if r["kind"] == "realign8":
        return "realign", text                  # a provider, or an aligned object of its own (after inlining) under an unaligned caller
    if r["kind"] == "realign16":
        return "?", text                        # a 16-byte object needs the `and esp` also in an aligned entry, and keeps the calls aligned by itself
    if r["kind"] == "ebp8":
        return "entry" if known else "?", text  # without calls: an __asm function's EBP frame
    if r["pad"] and r["mode"] == "ALIGNED":
        return "entry+pad", text
    return "-", text


def by_va(graph, tus=None):
    """{va: (node, tu, name)} through the annotations of src/"""
    import callsiteaudit as ca
    import progress
    import tuscore
    at = {n[0]: i for i, n in enumerate(graph["nodes"])}
    tail = collections.defaultdict(dict)
    for s in at:
        tail[s.split("@@")[0]][s] = 1
    out = {}
    for tu in (tus or progress_tus(progress)):
        for va, deco, name, _nm in ca.annotated(tu):
            parts = name.split("::")
            key = deco.split("@@")[0] if deco else "?" + "@".join([parts[-1]] + list(reversed(parts[:-1])))
            c = tuscore.candidates(tail.get(key, {}), deco, name) or ([s for s in ("_" + name,) if s in at])
            if len(c) == 1:
                out[va] = (at[c[0]], tu, name)
    return out


def progress_tus(_progress):
    src = os.path.join(ROOT, "src")
    r = []
    for d, _s, fs in os.walk(src):
        r += [os.path.relpath(os.path.join(d, f), src).replace(os.sep, "/") for f in fs if f.endswith(".cpp") and not f.startswith("_variant_")]
    return sorted(r)


def agree(ours, game, holds=True):
    """`-` in the game says little: a leaf or a function with an even frame shows no trace of an aligned entry. `holds`: an aligned object in the
    function or in a helper it expands (helpers = callees without an annotation)"""
    if game in ("?",):
        return True
    if game == "-":
        return ours != "provider"
    if game == "realign":
        return ours == "provider" or holds and ours == "-"
    if game == "no pads":
        return ours in ("-", "entry")
    if game == "entry":
        return ours in ("entry", "entry+pad")
    return ours == game


def holders(nodes, known):
    """nodes with an aligned object of their own or in a helper they call (a node without an annotation), any depth"""
    has = {i for i, n in enumerate(nodes) if n[2] & OWN}
    up = collections.defaultdict(list)
    for i, n in enumerate(nodes):
        for c, _s, _b in n[5]:
            up[c].append(i)
    todo = [i for i in has if i not in known]
    while todo:
        c = todo.pop()
        for u in up[c]:
            if u not in has:
                has.add(u)
                if u not in known:
                    todo.append(u)
    return has


def changes(graph, node, want, w, f):
    """single changes of the own-aligned bit, in the function, its callees (2 levels) and its callers, that give `want`"""
    nodes = graph["nodes"]
    up = collections.defaultdict(list)
    for i, n in enumerate(nodes):
        for c, _s, _b in n[5]:
            up[c].append(i)
    near, seen = [node], {node}
    for level in (nodes[node][5], [e for c in nodes[node][5] for e in nodes[c[0]][5]]):
        for c, _s, _b in level:
            if c not in seen:
                seen.add(c)
                near.append(c)
    near += [u for u in up[node] if u not in seen]
    out = []
    for t in near[:60]:
        has = bool(nodes[t][2] & OWN)
        own = {t: not has}
        w2 = weights(nodes, own)
        f2 = flags(graph, w2, own)
        if agree(kind(f2[node]), want, True) and kind(f2[node]) != kind(f[node]):
            moved = sum(1 for a, b in zip(f, f2) if kind(a) != kind(b))
            out.append((moved, nodes[t][0], "without" if has else "with"))
    return sorted(out)


def newest():
    have = sorted((os.path.join(OUT, x) for x in os.listdir(OUT) if x.endswith(".json")), key=os.path.getmtime) if os.path.isdir(OUT) else []
    if not have:
        raise SystemExit("alignpass: no graph; run --dump LINKDIR first")
    return have[-1]


def load(path):
    path = path or newest()
    print("graph " + os.path.relpath(path, ROOT))
    return json.load(open(path))


def check(graph):
    """(weights that differ, flags that differ) between the model and the compiler"""
    nodes = graph["nodes"]
    w = weights(nodes)
    f = flags(graph, w)
    mask = PROVIDER | PADS | ENTRY
    return [i for i, n in enumerate(nodes) if n[3] != w[i]], [i for i, n in enumerate(nodes) if n[4] & mask != f[i]], w, f


def entries(f, where):
    """game addresses of the functions that trust their caller's stack in our link and in the game's frame"""
    return {va for va, (i, _tu, _name) in where.items() if f[i] & ENTRY and game_kind(va)[0] in ("entry", "entry+pad")}


def show(graph, va, w, f, where):
    nodes = graph["nodes"]
    if va not in where:
        print("0x%X: no node of that name in the graph" % va)
        return
    i, tu, name = where[va]
    n = nodes[i]
    back = {v[0]: k for k, v in where.items()}
    trust = entries(f, where)
    g, text = game_kind(va, trust)
    ok = agree(kind(f[i]), g, i in holders(nodes, back))
    print("0x%X %s (%s)\n  ours %s, weight %d, %s aligned object%s\n  game %s (%s)  %s" % (
        va, name, tu, kind(f[i]), w[i], "own" if n[2] & OWN else "no", ", reachable from outside" if n[1] & OUTSIDE else "", g, text,
        "agree" if ok else "DISAGREE"))

    def tag(c):
        va2 = back.get(c)
        return "%s%s %s w%d%s" % ("0x%X " % va2 if va2 else "", nodes[c][0][:60], kind(f[c]), w[c], " own" if nodes[c][2] & OWN else "") + (
            " (game %s)" % game_kind(va2, trust)[0] if va2 else "")
    for c, sites, back_edge in n[5]:
        if w[c] or back.get(c):
            print("    calls %dx %s%s%s" % (sites, tag(c), " left out (outside)" if nodes[c][1] & OUTSIDE else "", " back edge" if back_edge else ""))
    for u, m in enumerate(nodes):
        if any(c == i for c, _s, _b in m[5]):
            print("    called by %s" % tag(u))
    via = {}
    flags(graph, w, None, via)
    c = i
    while c in via and via[c] >= 0:                      # up to the provider that starts the aligned region
        c = via[c]
        print("    aligned through %s" % tag(c))
    if not ok:
        for moved, sym, how in changes(graph, i, g, w, f)[:12]:
            print("    gives the game's kind: %s aligned object in %s (%d functions change kind)" % (how, sym[:80], moved))


def states(path):
    """{va: state} of the link the graph comes from (build/<name>/ltcgfull.json or build/relink/<name>/), else of the harness"""
    name = os.path.splitext(os.path.basename(path or newest()))[0]
    for d in (os.path.join(ROOT, "build", name), os.path.join(ROOT, "build", "relink", name)):
        p = os.path.join(d, "ltcgfull.json")
        if os.path.exists(p):
            return {int(v, 16): s for r in json.load(open(p))["files"].values() for v, s in r.items()}
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    return {int(v, 16): s for r in prog["files"].values() for v, s in (r.get("results") or {}).items()}


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("va", nargs="*")
    a.add_argument("--dump")
    a.add_argument("--graph")
    a.add_argument("--check", action="store_true")
    a.add_argument("--scan", action="store_true")
    a.add_argument("--tu", action="append")
    a.add_argument("--all", action="store_true", help="--scan: also the functions that match")
    a.add_argument("--limit", type=int, default=230)
    o = a.parse_args()
    if o.dump:
        g = dump(o.dump, o.limit)
        os.makedirs(OUT, exist_ok=True)
        p = os.path.join(OUT, os.path.basename(os.path.normpath(o.dump)) + ".json")
        json.dump(g, open(p, "w"))
        print("%d functions, %d roots -> %s" % (len(g["nodes"]), len(g["roots"]), os.path.relpath(p, ROOT)))
        o.graph = p
    if not (o.va or o.check or o.scan):
        if not o.dump:
            a.print_help()
        return 0
    graph = load(o.graph)
    bw, bf, w, f = check(graph)
    rc = 0
    if o.check:
        print("model against compiler: %d functions, %d weights differ, %d flags differ" % (len(graph["nodes"]), len(bw), len(bf)))
        for i in (bw or bf)[:20]:
            n = graph["nodes"][i]
            print("   %-70s weight %d model %d   flags %03x model %03x" % (n[0][:70], n[3], w[i], n[4] & 0xE00, f[i]))
        rc = 1 if bw or bf else 0
    if o.va or o.scan:
        where = by_va(graph)
        for v in o.va:
            show(graph, int(v, 16), w, f, where)
        if o.scan:
            state, trust = states(o.graph), entries(f, where)
            rows, seen = [], collections.Counter()
            for va, (i, tu, name) in sorted(where.items()):
                g, text = game_kind(va, trust)
                own = "own" if graph["nodes"][i][2] & OWN else ""
                sig = (kind(f[i]), own, g, text.split()[0])
                ok = state.get(va) in ("match", "MATCH")
                seen[sig] += ok
                if (o.all or not ok) and (not o.tu or any(t in tu for t in o.tu)):
                    rows.append([sig, ["0x%X" % va, tu, name, "match" if ok else "open", kind(f[i]), w[i], own, g, text]])
            os.makedirs(os.path.join(ROOT, "build", "reports"), exist_ok=True)
            rows = [r + [seen[sig]] for sig, r in sorted(rows, key=lambda x: seen[x[0]])]
            with open(os.path.join(ROOT, "build", "reports", "alignpass.tsv"), "w", newline="") as h:
                t = csv.writer(h, delimiter="\t")
                t.writerow(["va", "tu", "name", "state", "ours", "weight", "own", "game", "frame", "matches_like_it"])
                t.writerows(rows)
            for r in rows:
                print("  ".join(str(x) for x in r))
            print("%d functions; the last number: how many functions that match in the link pair the same kind with the same frame (0 or a few = look "
                  "there first) -> build/reports/alignpass.tsv" % len(rows))
    return rc


if __name__ == "__main__":
    sys.exit(main())
