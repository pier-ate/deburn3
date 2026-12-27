"""(t4x) The ORDER OF THE INSTRUCTIONS as C2.Dll 13.10.3077's scheduler makes it: traced from the running compiler, plus a model.

    python tools/schedorder.py 0x17FB10                     # build the TU + its driver in build/schedorder/, trace the function
    python tools/schedorder.py 0x17FB10 --src build/x/copy.cpp    # a scratch copy in place of the TU
    python tools/schedorder.py --case build/x/toy.cpp --sym F000  # a one-file case (HarnessEntry exported)
      --game 0x..     mark the rows that differ from the game (default: the va)
      --all           every region (default with a game function: only the regions with differing rows)
      --region N      one region;   --edges  every dependency of a listed row
      --pair A B      why A stands before B (instruction numbers of the listing)
      --what "swap A B, up A 3, prio A 1024, cut A B, dep A B, lat A B 2"
                      the model's order after a change (swap = exchange the ORIGINAL places, up = N places earlier there)
      --save F.json keep the trace;  --load F.json print a saved one
    exit code 1 if the model disagrees with the compiler.

How the compiler does it (C2.Dll addresses for its base 0x10700000; docs/research/ltcg-matching.md "t4x"):
 1. ONE list scheduler, 0x1078734C, runs behind register allocation and frame layout, region by region. A region (0x107B4E2F) ends
    at a label, a jump / call / return, an __asm block, and after 81 instructions (THE CUT DEPENDS ON THE COUNT).
 2. The graph (0x107B3E88): one node per instruction, numbered in the order the code generator left them ("seq"). Edges: register
    flow 1, anti 2, output 4; memory flow 20, anti 40, output 80 (only if the two may alias); 2000 volatile; 80000 barrier.
 3. Priority (0x107B550A) = 1024 * (height + number of successors) + 32768 if the instruction READS MEMORY + 2^23 if it feeds the
    compare in front of the region's jump. height = 1 + the largest (height + latency) of its successors.
 4. Ready list (0x107B5309): priority high first; equal: the smaller seq first.
 5. Per cycle (0x107B4F08) up to 3 instructions: walk the ready list from its head, take the first one whose operands are ready in this
    cycle (earliest <= cycle) and whose unit is free and not used yet in this cycle; begin again at the head. The successors
    become ready at cycle + latency (0 for anti / output / memory edges).
 So a load is worth 32 levels of height: loads rise, stores sink to the place where nothing else is ready. Two instructions of one
 kind are exchanged by one more successor, one more level of height, or, with equal numbers, by their order in the source."""
import argparse
import collections
import difflib
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

KIND = {1: "flow", 2: "anti", 4: "out", 0x20: "mem", 0x40: "mem-anti", 0x80: "mem-out", 0x2000: "volatile", 0x80000: "barrier"}
LOAD, STORE, CRIT, FUSE, BAR = 4, 8, 1, 2, 0x20


def kind(k):
    return "+".join(n for b, n in KIND.items() if k & b) or "%x" % k


# ---------------------------------------------------------------- the model
def heights(r):
    """rule 3: from the last node backwards (edges always point forwards)"""
    n = len(r["nodes"])
    h = [0] * n
    succ = collections.defaultdict(list)
    for i, j, k, lat, weak in r["edges"]:
        succ[i].append((j, lat))
    for i in range(n - 2, -1, -1):
        h[i] = 1 + max([h[j] + lat for j, lat in succ[i]] or [0])
    return h, succ


def priority(fl, h, nsucc, x87=False):
    """0x107B5084 with the shifts of 0x108692B6 (/G6): 23, 10, 10, -1, -2, 15, 0"""
    return ((fl >> 1 & 1) << 23) + (h << 10) + (nsucc << 10) + ((fl >> 2 & 1) << 15) + ((fl >> 3 & 1) if x87 else 0)


def schedule(r, prio, seq, width=3):
    """rules 4 and 5: 0x107B5338 / 0x107B4F08. Returns ([[node, ..] per cycle], [(node, better candidates and why they waited)])"""
    N = r["nodes"]
    succ, pred = collections.defaultdict(list), collections.defaultdict(list)
    for e in r["edges"]:
        succ[e[0]].append(list(e))
        pred[e[1]].append(e[0])
    rem = [0] * len(N)
    weak = [0] * len(N)
    for i, j, k, lat, w in r["edges"]:
        rem[j] += 1
        weak[j] += bool(w)
    early, done = [0] * len(N), set()
    busy = [0] * len(r["units"])
    ready = []

    def insert(i):
        for p, q in enumerate(ready):
            if prio[i] > prio[q] or prio[i] == prio[q] and seq[i] < seq[q]:
                ready.insert(p, i)
                return
        ready.append(i)

    def release(i, at):
        for e in succ[i]:
            j, lat, w = e[1], e[3], e[4]
            if j is None:
                continue
            early[j] = max(early[j], at + lat)
            was = rem[j] == weak[j]
            if w:
                weak[j] -= 1
            rem[j] -= 1
            if not was and rem[j] == weak[j]:
                insert(j)

    last = len(N) - 1
    done.add(0)
    for e in r["edges"]:                                    # the entry node counts nothing
        pass
    for e in succ[0]:
        rem[e[1]] -= 1
        weak[e[1]] -= bool(e[4])
        if rem[e[1]] == weak[e[1]]:
            insert(e[1])
    cycle, out, why = 0, [], []
    while ready and ready[0] != last and cycle < 5000:
        got, used = [], set()
        while len(got) < width:
            skipped, pick = [], None
            for i in ready:
                if i == last:
                    break
                u = N[i]["unit"]
                if u >= len(busy):
                    ok = all(b < c for b, c in zip(busy, r["caps"]))
                    u = 0
                else:
                    ok = u not in used and busy[u] < r["caps"][u]
                if not ok:
                    skipped.append((i, "unit"))
                    continue
                b = max(busy[u], 0)
                if early[i] > cycle + b:
                    skipped.append((i, "operands ready in cycle %d" % early[i]))
                    continue
                pick = i, u, b
                break
            if pick is None:
                break
            i, u, b = pick
            ready.remove(i)
            done.add(i)
            used.add(u)
            got.append((i, u))
            why.append((i, skipped, [q for q in ready if q not in [s[0] for s in skipped]][:1], cycle))
            for p in pred[i]:                               # weak edges from instructions that have not run yet are dissolved
                if p not in done:
                    for e in succ[p]:
                        if e[1] == i:
                            e[1] = None
            release(i, cycle + b)
        out.append([i for i, u in got])
        for i, u in got:
            busy[u] = max(busy[u], 0) + N[i]["occ"]
        busy = [b - 1 for b in busy]
        cycle += 1
    return out, why


def run(r):
    N = r["nodes"]
    return schedule(r, [n["prio"] for n in N], [n["seq"] for n in N], r["width"])


def check(t):
    """model against compiler: (regions with the same order, regions, priorities right, priorities)"""
    good = p = q = 0
    for r in t["regions"]:
        good += [i for c in run(r)[0] for i in c] == [i for c in r["picks"] for i in c]
        h, succ = heights(r)
        for i, n in enumerate(r["nodes"]):
            q += 1
            p += h[i] == n["h"] and priority(n["fl"], n["h"], n["succ"], n["cls"] == 4) == n["prio"]
    return good, len(t["regions"]), p, q


# ---------------------------------------------------------------- the trace
def trace(cmd, want, limit=170):
    import struct
    import c2dbg
    import xdk
    st = dict(on=False)
    got = {}

    def name(d, x):
        n = d.cstr(d.u32(d.u32(x.Eax) + 4))
        st["on"] = c2dbg.same_name(want, n) and "regions" not in got
        if st["on"]:
            got.update(name=n, line=d.u32(x.Eax + 0x38), regions=[], emit=[])

    def reset(d, x):
        st["on"] = False

    def start(d, x):
        if not st["on"]:
            return
        g = x.Eax
        a, end, raw = d.u32(g), d.u32(g + 4), []
        while a and len(raw) < 400:
            raw.append((a, struct.unpack("<16I", d.rd(a, 64))))
            if a == end:
                break
            a = raw[-1][1][0]
        no = {a: i for i, (a, w) in enumerate(raw)}
        tab = d.g32(0x108A7DB8)
        nodes, edges = [], []
        for a, w in raw:
            t = w[7]
            op = d.u32(t + 4) if t else 0
            nodes.append(dict(t=t, op=op, line=d.u32(t + 0x14) & 0xFFFF if t else 0, seq=w[13] >> 16, h=w[13] & 0xFFFF, succ=w[8] >> 16, prio=w[11],
                              fl=w[15] & 0xFF, unit=w[14] >> 16, cls=(d.u32(t + 8) >> 28) if t else 0,
                              occ=d.u32(tab + 12 * op + 4) if 0 < op < 0x249 else 0))
            e = w[3]
            while e:
                q = struct.unpack("<6I", d.rd(e, 24))
                edges.append([no[a], no[q[3]], q[4], q[5] & 0xFFFF, q[5] >> 16 & 0x1F])
                e = q[0]
        n = d.g32(0x108A7D78) & 0xFFFF
        lay = [struct.unpack("<h", d.rd(0x108A7D88 - c2dbg.BASE + d.c2 + 12 * i, 2))[0] for i in range(n)]
        got["regions"].append(dict(nodes=nodes, edges=edges, picks=[], caps=lay, units=list(range(n)), width=d.g32(0x108A7D80) & 0xFFFF))
        got["regions"][-1]["_no"] = no

    def pick(d, x):
        if st["on"]:
            r = got["regions"][-1]
            b = 0x108A802C - c2dbg.BASE + d.c2
            r["picks"].append([r["_no"][d.u32(b + 4 * i)] for i in range(x.Ebx)])

    def emit(d, x):
        if st["on"]:
            got["emit"].append([x.Ebx, 0])

    def done(d, x):
        if st["on"] and got["emit"]:
            got["emit"][-1][1] = x.Eax

    dbg = c2dbg.Debugger(cmd, xdk.env(), limit=limit)
    dbg.run({0x107855AF: name, 0x1077C421: reset, 0x107B5338: start, 0x107B5494: pick, 0x107B1490: emit, 0x107B1495: done})
    for r in got.get("regions", []):
        del r["_no"]
    return got


def listing(d, name, t):
    """instruction texts of our build, and per tuple its instruction number"""
    import harness
    import dllcmp
    dll, mapf = (d + "/case.dll", d + "/case.map") if os.path.exists(d + "/case.dll") else (d + "/t.dll", d + "/t.map")
    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    v = syms[t["name"]] if t["name"] in syms else syms[[s for s in syms if name in s][0]]
    ends = sorted(s for s in set(syms.values()) if s > v)
    ins = harness.func_insns(text[v - tva:], v, ends[0] if ends else None)
    em = [e for e in t["emit"] if e[1]]
    no = {}
    if len(em) == len(ins) or [e[1] for e in em[:len(ins)]] == [i.size for i in ins]:
        no = {e[0]: i for i, e in enumerate(em)}
    else:                                                   # other counts (jump tables, padding): follow the lengths
        s = difflib.SequenceMatcher(None, [e[1] for e in em], [i.size for i in ins], autojunk=False)
        for a, b, n in s.get_matching_blocks():
            for k in range(n):
                no[em[a + k][0]] = b + k
    return dllcmp.texts(ins), no, ins


def against_game(va, ins):
    """our instruction number -> game text (or None) for the rows that differ"""
    import dllcmp
    o, img = dllcmp.game_insns(va)
    a, b = ([re.sub(r"(?<=[+] )0x[0-9a-f]{5,8}\b", "ADDR", s) for s in dllcmp.mask(dllcmp.texts(q))] for q in (o, ins))
    out = {}
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag == "equal":
            continue
        for k in range(max(i2 - i1, j2 - j1)):
            j = min(j1 + k, max(j2 - 1, j1))
            g = a[i1 + k] if i1 + k < i2 else "-"
            out[j] = (out[j] + " / " if j in out else "") + g
    return out


# ---------------------------------------------------------------- output
def label(t, r, i, how="number"):
    n = r["nodes"][i]
    if not n["t"]:
        return "(end)" if i else "(entry)"
    k = t.get("no", {}).get(str(n["t"]))
    return "%s %s" % (k if k is not None else "?", t["text"][k][:34] if k is not None else "op %x" % n["op"])


def show(t, everything=False, only=None, edges=False):
    base = t.get("line", 0)
    for k, r in enumerate(t["regions"]):
        rows = [t["no"].get(str(n["t"])) for n in r["nodes"]]
        hit = [x for x in rows if x is not None and str(x) in t.get("game", {})]
        if only is not None and k != only or only is None and not everything and t.get("game") is not None and not hit:
            continue
        N = r["nodes"]
        order, why = run(r)
        real = [i for c in r["picks"] for i in c]
        print("---- region %d: %d instructions%s" % (k, len(N) - 2, "" if [i for c in order for i in c] == real else "   MODEL DISAGREES"))
        print("  row cyc  seq  height succ  priority       line  instruction")
        w = {i: (s, nx, c) for i, s, nx, c in why}
        for c, cyc in enumerate(r["picks"]):
            for i in cyc:
                n = N[i]
                row = t["no"].get(str(n["t"]))
                s, nx, _ = w.get(i, ([], [], 0))
                note = "; ".join("%s waits: %s" % (t["no"].get(str(N[q]["t"]), "?"), x) for q, x in s if N[q]["prio"] > n["prio"] or True)
                if nx:
                    q = nx[0]
                    d = n["prio"] - N[q]["prio"]
                    note += ("; " if note else "") + "next best %s (%s)" % (t["no"].get(str(N[q]["t"]), "end"), "%+d" % -(d // 1024) if d else "EQUAL, seq")
                print("%5s %3d  %3d  %5d %4d  %8.2f%s  %5d  %-44s %s%s" % (
                    "?" if row is None else row, c, n["seq"], n["h"], n["succ"], (n["prio"] & 0x7FFFFF) / 1024, " L" if n["fl"] & LOAD else " S" if n["fl"] & STORE else "  ",
                    n["line"] + base, t["text"][row][:44] if row is not None else "op %x" % n["op"], note,
                    "   <<< game: " + t["game"][str(row)] if row is not None and str(row) in t.get("game", {}) else ""))
                if edges:
                    print("            after  " + ", ".join("%s (%s%s%s)" % (label(t, r, e[0]), kind(e[2]), "+%d" % e[3] if e[3] else "", " weak" if e[4] else "") for e in r["edges"] if e[1] == i))
                    print("            before " + ", ".join("%s (%s%s%s)" % (label(t, r, e[1]), kind(e[2]), "+%d" % e[3] if e[3] else "", " weak" if e[4] else "") for e in r["edges"] if e[0] == i))


def find(t, row):
    for r in t["regions"]:
        for i, n in enumerate(r["nodes"]):
            if t["no"].get(str(n["t"])) == row:
                return r, i
    sys.exit("instruction %d is in no scheduled region" % row)


def path(r, a, b):
    """a dependency path a -> b (list of nodes) or None"""
    prev, todo = {a: None}, [a]
    while todo:
        x = todo.pop(0)
        if x == b:
            out = [b]
            while prev[out[-1]] is not None:
                out.append(prev[out[-1]])
            return out[::-1]
        for e in r["edges"]:
            if e[0] == x and e[1] not in prev and not e[4]:
                prev[e[1]] = x
                todo.append(e[1])
    return None


def pair(t, a, b):
    r, i = find(t, a)
    q, j = find(t, b)
    if r is not q:
        print("%d and %d stand in different regions: the scheduler never exchanges them" % (a, b))
        return
    p = path(r, i, j) or path(r, j, i)
    if p:
        print("bound by dependencies: " + "  ->  ".join(label(t, r, x) for x in p))
        return
    why = {w[0]: w for w in run(r)[1]}
    for x in (i, j):
        n = r["nodes"][x]
        print("%-40s seq %d priority %.2f = height %d + successors %d%s, cycle %d" % (
            label(t, r, x), n["seq"], n["prio"] / 1024, n["h"], n["succ"], " + 32 (load)" if n["fl"] & LOAD else "", why[x][3]))
        for e in r["edges"]:
            if e[1] == x:
                print("      after  %-40s %s, latency %d" % (label(t, r, e[0]), kind(e[2]), e[3]))
        for e in r["edges"]:
            if e[0] == x:
                print("      before %-40s %s, latency %d" % (label(t, r, e[1]), kind(e[2]), e[3]))


def what(t, spec):
    """model's order after changes; prints the regions that change"""
    changed = []
    R = {}
    for s in spec.split(","):
        p = s.split()
        r, i = find(t, int(p[1]))
        key = t["regions"].index(r)
        if key not in R:
            R[key] = json.loads(json.dumps(r))
        c = R[key]
        N = c["nodes"]
        j = find(t, int(p[2]))[1] if p[0] in ("swap", "cut", "dep", "lat") else None
        if p[0] == "swap":
            N[i]["seq"], N[j]["seq"] = N[j]["seq"], N[i]["seq"]
        elif p[0] == "up":
            N[i]["seq"] -= int(p[2]) + 0.5
        elif p[0] == "prio":
            N[i]["prio"] += int(p[2])
        elif p[0] == "cut":
            c["edges"] = [e for e in c["edges"] if (e[0], e[1]) != (i, j)]
        elif p[0] == "dep":
            c["edges"].append([i, j, 1, 0, 0])
        elif p[0] == "lat":
            for e in c["edges"]:
                if (e[0], e[1]) == (i, j):
                    e[3] = int(p[3])
        if p[0] in ("cut", "dep", "lat"):
            h, succ = heights(c)
            for q, n in enumerate(N):
                n["h"], n["succ"] = h[q], len(succ[q])
                n["prio"] = priority(n["fl"], h[q], len(succ[q]), n["cls"] == 4)
    for key, c in R.items():
        a = [i for k in run(t["regions"][key])[0] for i in k]
        b = [i for k in run(c)[0] for i in k]
        la, lb = [label(t, c, i) for i in a], [label(t, c, i) for i in b]
        print("region %d with %s: %s" % (key, spec, "no change" if a == b else ""))
        for x in difflib.unified_diff(la, lb, "now", "then", n=1, lineterm=""):
            print("   " + x)
        changed.append((key, b))
    return changed


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("va", nargs="?")
    for o in ("--src", "--case", "--sym", "--save", "--load", "--what", "--game"):
        ap.add_argument(o)
    ap.add_argument("--region", type=int)
    ap.add_argument("--pair", nargs=2, type=int)
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--edges", action="store_true")
    a = ap.parse_args(argv)
    if a.load:
        t = json.load(open(a.load))
    else:
        import slotorder
        cmd, name, d = slotorder.build(int(a.va, 16) if a.va else None, a.src, a.case, out="build/schedorder")
        name = a.sym or name
        if "::" in name:
            name = "@".join(reversed(name.split("::")))
        name = "?" + name + "@" if "@" not in name and "?" not in name and name[0] != "_" else name
        t = trace(cmd, name)
        if not t:
            sys.exit(f"{name}: the function never reached the scheduler")
        t["text"], no, ins = listing(d, name, t)
        t["no"] = {str(k): v for k, v in no.items()}
        g = a.game or a.va
        if g:
            t["game"] = {str(k): v for k, v in against_game(int(g, 16), ins).items()}
        del t["emit"]
        t = json.loads(json.dumps(t))
    if a.save:
        json.dump(t, open(a.save, "w"))
    print("%s: %d regions, %d instructions, %s rows differ from the game" % (t["name"][:90], len(t["regions"]), len(t["text"]), len(t["game"]) if "game" in t else "?"))
    if a.pair:
        pair(t, *a.pair)
    elif a.what:
        what(t, a.what)
    else:
        show(t, a.all or "game" not in t, a.region, a.edges)
    g, n, p, q = check(t)
    print("model: order %d of %d regions, priorities %d of %d" % (g, n, p, q))
    return 0 if g == n and p == q else 1


if __name__ == "__main__":
    sys.exit(main())
