"""Why this register, why this load? One function of a RenderWare file, read from the running back end of CL (C2.Dll 13.10.3077) in a plain compile (rw3d).

usage: python tools/rwtrace.py <file> [0x<va>|<name>] [--choice "0 1 2"] [--flags ".."] [what to print] [changes]
<file>: part of a path under src/renderware/, a .c file, or a template of tools/rwbatch.py (--choice picks the alternatives; those left out are 0).
A run takes about 3 s. src/ is never written. Line numbers are the file's; those of a template count from the function's `{` as 1.

  --colour          the values in the order in which they get registers: name/number:rank (regorder.py's KEY) -> register, the registers that
                    were free, the costs. `drop` = stays in memory. Whenever a value is split, a new round starts with new ranks.
  --shares a,b      what the rank of the named values is made of, block by block: N*u = values named in the block * use there, -n = passes through
  --ranks           ALL values as they stand before the first register is given, highest rank first, also those that --colour never shows because they
                    are split or stay in memory: rank, saving, pos (equal ranks: the larger pos first), register if the whole value got one, lines
                    written / read, shares. A read that has no instruction in the game (a test that was deleted later) shows as one missing here
  --slots           the stack objects and stack parameters: references, which of them live together (`lives with`: only then never one slot), slots
  --numbers         every internal number with its value, and the numbers given back. Loads that are put at one spot stand in ascending number,
                    and a split value takes the number given back last.
  --code N          the intermediate code at the start of round N (26a load of a split value, 2c3 label, f conditional jump, 10 jump)
  --operands        why this operand of a sum or product first: the keys the compiler sorts them by, largest first, with the number t#N or v#N
                    behind each (tools/opsort.py has the key's make-up). --full: every sort, not only the last of a pair
  --sched           the order of the instructions: every region with rows that differ from the game (--full: all, --region N: one), in the order
                    made, with cycle, place in the code before (seq), height, successors, priority and who waited for what; --edges: the
                    dependencies too; --pair A B: why row A stands before row B; --what "swap A B, up A 3, prio A 1024, cut A B, dep A B,
                    lat A B 2": the order after a change (tools/schedorder.py explains the scheduler and these changes)
  --show, --full    the code against the game's (without any of these: one line, and the tests that had equal instructions moved in front of them)

Changes inside the running compiler. They show WHICH decision is wrong; they are no source and prove nothing about it:
  --keys "header+30,format/48@4-10"   raise or lower ranks: name[/number][@round]+points
  --nohoist 12,14 | all               leave out the moving of equal instructions in front of a test (numbers as listed without it)

Rules: docs/research/renderware-matching.md "Rules from two files that hung on one function each (rw3d)". How ranks and registers are made:
tools/regorder.py; numbers: tools/reloadorder.py. Code compiled with /GL: use those two, this tool never links.
"""
import argparse
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rwbatch  # noqa: E402
import rwmatch as R  # noqa: E402

# C2.Dll at its base 0x10700000
START, CURSYM = 0x107765BC, 0x108819BC                      # a function begins; its symbol
ROUND, KEY, FIRST = 0x10782473, 0x10783A59, 0x10782680      # a round begins; a value's rank has a share more; the first use is counted
HOIST, HOISTED, NOHOIST = 0x107B20B5, 0x107B20BB, 0x107B20C3
NUM, FREE, RESET, NAMED = 0x1077C14C, 0x10784DA6, 0x1077C421, 0x107855AF
MADE = {0x1077E252: "constant", 0x1077FD0C: "variable", 0x1078B499: "split"}
GIVEN_BACK = {0x1078F7DB: "merged with another", 0x10783CC4: "too few uses"}


def parse_keys(text):
    """[(name, number or None, round or None, points)]"""
    out = []
    for k in filter(None, (s.strip() for s in text.split(","))):
        m = re.fullmatch(r"(.+?)(?:/(\d+))?(?:@(\d+))?([+-]\d+)", k)
        if not m:
            sys.exit(f"--keys: {k}: name[/number][@round]+points")
        out.append((m.group(1).lstrip("_"), int(m.group(2)) if m.group(2) else None, int(m.group(3)) if m.group(3) else None, int(m.group(4))))
    return out


def template(text, choice):
    """(plain C, address, name) of one combination of a rwbatch template, or None"""
    m = re.search(r"(?m)^//@\s*(0x[0-9A-Fa-f]+)\s+(\w+).*$", text)
    if not m:
        return None
    head, body = text[:m.start()], text[m.end():]
    for _ in range(9):
        for d in re.finditer(r"(?m)^//#\s*(\w+)\s*=\s*(.*)$", head):
            body = body.replace(f"${d.group(1)}$", d.group(2))
    it = iter(choice)
    return head + "\n" + rwbatch.expand(rwbatch.parse(body)[0], lambda n: min(next(it, 0), n - 1), [], {}), int(m.group(1), 16), m.group(2)


class Job:
    """what is compiled, and with what"""

    def __init__(self, file, func="", choice=(), flags=None):
        if not os.path.exists(file):
            found = R.sources([file])
            if len(found) != 1:
                sys.exit(f"{file}: {len(found)} files: {' '.join(os.path.basename(x) for x in found[:8])}")
            file = found[0]
        text = open(file, encoding="utf-8", errors="replace").read()
        os.makedirs(R.OUT, exist_ok=True)
        self.base = os.path.join(R.OUT, f"trace_{os.getpid()}")
        self.obj, self.src = self.base + ".obj", os.path.abspath(file)
        self.names = R.Names([file])
        t = template(text, choice)
        if t:
            self.src, self.va, self.name, self.line0 = self.base + ".c", t[1], t[2], 0
            with open(self.src, "w", encoding="utf-8") as h:
                h.write(t[0])
        else:
            ann = [a[1:4] for a in R.annotations(file) if a[0] == "FUNCTION"]
            hit = [a for a in ann if func and (func.lower().startswith("0x") and a[0] == int(func, 16) or a[1] == func)]
            hit = hit or [a for a in ann if func and func in (a[1] or "")]
            if len(hit) != 1:
                sys.exit(f"which function? {'none' if not hit else 'more than one'} is {func or 'named'}: " + " ".join(f"{a[0]:#x} {a[1]}" for a in hit or ann))
            self.va, self.name, line = hit[0]
            self.line0 = next((i for i, s in enumerate(text.splitlines()) if i >= line and s.startswith("{")), 0)
        for a in R.annotations(file):
            if a[0] == "GLOBAL" and a[2]:
                self.names.ours[a[2]] = a[1]                # a file's own statics win, as in rwmatch.File
        m = re.search(r"//\s*RWMATCH-FLAGS:\s*(.*)", text)
        audio = "/renderware/audio/" in os.path.abspath(file).replace("\\", "/")
        self.flags = flags or (m.group(1).strip() if m else R.AUDIO_FLAGS if audio else R.FLAGS)

    def command(self):
        import xdk
        return [xdk.TOOLS["cl"], "/nologo", "/c", "/TC", "/W3", "/I" + R.INC, *self.flags.split(), "/Fo" + self.obj, self.src]

    def run(self, bps, limit=100):
        """compile with the break points active while the function itself is compiled"""
        import c2dbg
        import xdk
        st = dict(on=False, seen=0)

        def start(d, x):
            q = d.g32(CURSYM)
            on = bool(q) and d.cstr(d.u32(q + 4), 200).lstrip("_") == self.name.lstrip("_")
            if on and not st["on"]:
                st["seen"] += 1
                for p, f in bps.items():
                    d.addbp(p, f)
            if st["on"] and not on:
                for p in bps:
                    d.delbp(p)
            st["on"] = on
        rc = c2dbg.Debugger(self.command(), xdk.env(), limit=limit).run({START: start})
        if rc or not st["seen"]:
            sys.exit(f"{self.name}: " + (f"cl ended with {rc}; compile the file with rwmatch.py to see why" if rc else "never compiled (static and not used?)"))

    def result(self):
        f = R.File.__new__(R.File)
        f.src, f.names, f.obj, f.implied, f.results = self.src, self.names, R.Obj(self.obj), {}, []
        return f.check(self.va, self.name, None), f

    def close(self):
        for x in {self.obj, self.base + ".c"}:
            if os.path.exists(x):
                os.remove(x)


def value(d, web):
    """name of a value, as --colour prints it"""
    s = d.u32(web)
    n = d.cstr(d.u32(d.u32(s) + 4))[:60].lstrip("_") if s and d.u32(s) else ""
    return n or ("t#%x" % d.u32(s + 0x1C) if s else "?")


# ---- colour, shares -------------------------------------------------------------------------------------------------
def label(w):
    n = w.get("const", w.get("name", ""))
    return (n.lstrip("_") if n else "t#%x" % w["sym"]) + "/%d" % w["no"]


def colour(t, wanted=None, line0=0):
    """lines of --colour, or of --shares for the wanted names, from a regorder.trace()"""
    import regorder as G
    out = []
    for i, r in enumerate(G.walk(t)):
        if not wanted:
            out.append(f"round {i + 1}")
        for e in r["pick"]:
            if e[0] == "take":
                w = e[1]
                if wanted is None:
                    out.append("  %-34s" % ("%s:%d" % (label(w), w["key"])))
                elif label(w).split("/")[0] in wanted:
                    lines = lambda k: " ".join(str(v[7] + line0) for v in e[2] if v[0] == k)  # noqa: E731
                    out.append("round %d  %s rank %d, saves %d; written in line %s; used in %s" % (i + 1, label(w), w["key"], w["saving"], lines("def"), lines("use")))
                    out.append("     " + "  ".join("%d*%d" % (b[3], b[2]) if b[0] == "blk" else "-%d" % b[3] for b in e[3]))
            elif wanted is None and e[0] == "pick":
                cost = " ".join("%s:%d" % (G.rname(e[2], int(k)), v) for k, v in e[5].items())
                out[-1] += "-> %-5s free %s%s" % (G.rname(e[2], e[7]), ",".join(G.rname(e[2], k) for k in e[4]), "   cost " + cost if cost else "")
            elif wanted is None and e[0] in ("drop", "split"):
                out[-1] += e[0]
    return out


def all_ranks(t, line0=0):
    """lines of --ranks from a regorder.trace(): the list the compiler sorts in round 1, with what became of each value there or later"""
    import regorder as G
    out, rounds = [], G.digest(t)
    got = {e[1]: G.rname(e[2], e[7]) for r in rounds for e in r["pick"] if e[0] == "pick"}
    r = next((r for r in rounds if r["lst"]), dict(lst=[], refs={}, blk={}))
    for w in r["lst"]:
        n = w["no"]
        lines = lambda k: " ".join(str(v[7] + line0) for v in r["refs"].get(n, ()) if v[0] == k)  # noqa: E731
        out.append("%-24s rank %4d saving %3d pos %3d  %-5s written %-10s read %-20s %s" % (
            label(w), w["key"], w["saving"], w["pos"], got.get(n, "-"), lines("def"), lines("use"),
            "  ".join("%d*%d" % (b[3], b[2]) if b[0] == "blk" else "-%d" % b[3] for b in r["blk"].get(n, ()))))
    return out


# ---- slots ----------------------------------------------------------------------------------------------------------
def slots(job):
    """lines of --slots. The rules are slotorder.py's; its trace needs a frame that is sorted, these break points are passed by every one"""
    import slotorder as S
    sym, refs, got = {}, [], {}

    def ref(d, x):
        s = x.Edx
        if got or d.u32(s) and d.u32(s) == d.g32(0x108A9220) or d.rd(s + 6, 1)[0] & 0x40:
            return
        n = d.cstr(d.u32(d.u32(s) + 4))[:30].lstrip("_") if d.u32(s) else ""
        sym[s] = (n or "t#%x" % d.u32(s + 0x1C), d.i32(s + 0x20), d.rd(s + 4, 1)[0] == 5)
        refs.append((s, d.u32(x.Edi + 0x14) & 0xFFFF))

    def lives(d, x):
        n, tab, cf = d.g32(0x108A78A0), d.g32(0x108A7898), d.g32(0x108A7894)
        ids = [d.u32(tab + 4 * i) for i in range(n)]
        both = {(ids[i], ids[j]) for i in range(n) for j in S.bits(d, d.u32(cf + 4 * i)) if j < n and i != j}
        got["with"] = both | {(b, a) for a, b in both}

    def end(d, x):
        a, n, tab = d.g32(0x108A7890), d.g32(0x108A788C), d.g32(0x108A7898)
        got["slots"] = [([d.u32(tab + 4 * j) for j in sorted(S.bits(d, d.u32(a + 0x1C * i)))], d.i32(a + 0x1C * i + 8)) for i in range(n)]
    job.run({0x10788642: ref, 0x10791426: lives, 0x10790F31: end})
    out = ["%-20s %4d bytes%s  lines %-30s lives with %s" % (
        n, size, " parameter" if par else "", " ".join(str(line + job.line0) for q, line in refs if q == s),
        " ".join(sorted(sym[b][0] for a, b in got.get("with", ()) if a == s and b in sym))) for s, (n, size, par) in sym.items()]
    return out + ["slot of %d bytes: %s" % (size, " ".join(sym[s][0] for s in ids if s in sym)) for ids, size in got.get("slots", ())]


# ---- numbers --------------------------------------------------------------------------------------------------------
def numbers(job):
    """lines of --numbers: the numbers are given out before the function's name is known to the pass, so all functions are read"""
    import c2dbg
    import xdk
    ev, got = [], []

    def describe(d, s):
        if not s:
            return "?"
        w = [d.u32(s + 4 * i) for i in range(12)]
        if w[1] & 0xFF == 0xD and w[10]:
            kind, v = d.rd(w[10] + 8, 1)[0], d.u32(w[10] + 0x18)
            if kind == 3:
                q = d.u32(v)
                return "address of " + (d.cstr(d.u32(q + 4))[:40] if q else "symbol #%x" % d.u32(v + 0x1C))
            return "%x" % v
        return (d.cstr(d.u32(w[0] + 4))[:40].lstrip("_") if w[0] else "") or "t#%x" % w[7]

    def num(d, x):
        made = next((MADE[a] for a in d.trace(x, 6) if a in MADE), "piece")
        ev.append("%4d  %-9s %s" % (d.u32(x.Esi + 0x1C), made, describe(d, x.Edi)))

    def free(d, x):
        by = d.trace(x, 3)
        ev.append("%4d  given back%s" % (x.Edx, next((": " + GIVEN_BACK[a] for a in by if a in GIVEN_BACK), "")))

    def named(d, x):
        if not got and d.cstr(d.u32(d.u32(x.Eax) + 4)).lstrip("_") == job.name.lstrip("_"):
            got.append(list(ev))
        ev.clear()
    c2dbg.Debugger(job.command(), xdk.env(), limit=100).run({RESET: lambda d, x: ev.clear(), NUM: num, FREE: free, NAMED: named,
                                                             ROUND: lambda d, x: ev.append("round")})
    return got[0] if got else []


# ---- code -----------------------------------------------------------------------------------------------------------
def code(job, want):
    """the intermediate code when round `want` starts"""
    import opsort
    ptr = lambda a: 0x01000000 <= a < 0x7F000000 and a % 4 == 0  # noqa: E731
    out, st = [], dict(r=0)

    def text(d, t):
        w = opsort.words(d, t, 14)
        try:
            src, dst = ([opsort.operand(d, o, 2)[1] for o in opsort.chain(d, a)] if ptr(a) else [] for a in (w[10], w[11]))
        except struct.error:                                # an operand kind the printer does not know
            src, dst = ["?"], ["?"]
        line = w[5] & 0xFFFF
        return "%-10s op %-4x %-30s <- %s" % ("line %d" % (line + job.line0) if line else "", w[1], ", ".join(dst) or "-", " | ".join(src))

    def first(d, x):
        if st["r"] != want or out:
            return
        t = x.Ebp
        while ptr(d.u32(t + 0x10)):
            t = d.u32(t + 0x10)
        while ptr(t) and len(out) < 20000:
            out.append(text(d, t))
            t = d.u32(t)

    def rnd(d, x):
        st["r"] += 1
    keep, opsort.ptr = opsort.ptr, ptr
    try:
        job.run({ROUND: rnd, FIRST: first})
    finally:
        opsort.ptr = keep
    return out or [f"there are {st['r']} rounds"]


# ---- the order of operands ------------------------------------------------------------------------------------------
def operands(job, everything=False):
    """lines of --operands: the last sort of every sum and product (all sorts with everything), the operand that is computed first in front"""
    import opsort
    ev = []
    job.run({opsort.SORTED: opsort.recorder(ev)})
    name = {0x278: "+", 0x27A: "*"}
    return ["line %-5d %-4s %s" % (line + job.line0, name.get(op, "%x" % op), "  >  ".join("%08x %s" % (k, t) for k, t, _n in r))
            for line, op, r in (ev if everything else opsort.last_sorts(ev))]


# ---- the order of the instructions ----------------------------------------------------------------------------------
def sched(job):
    """tools/schedorder.py's trace of the function in this plain compile: regions, our instruction texts, and what the game has at the rows that differ"""
    import difflib
    import json

    import schedorder as S
    t = S.trace(job.command(), "_" + job.name, limit=100)
    if not t:
        sys.exit(f"{job.name}: never compiled (static and not used?)")
    r, f = job.result()
    ours, game = R.rows_ours(r, f), R.rows_game(job.va, R.game_size(job.va, r["size"]), f)
    sizes, em = [x[0].size for x in ours], [e for e in t.pop("emit") if e[1]]
    no = {}
    for a, b, n in difflib.SequenceMatcher(None, [e[1] for e in em], sizes, autojunk=False).get_matching_blocks():
        no.update({str(em[a + k][0]): b + k for k in range(n)})
    diff = {}
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, [R.key(x) for x in game], [R.key(x) for x in ours], False).get_opcodes():
        for k in range(max(i2 - i1, j2 - j1) if tag != "equal" else 0):
            j = str(min(j1 + k, max(j2 - 1, j1)))
            diff[j] = (diff[j] + " / " if j in diff else "") + (game[i1 + k][1] if i1 + k < i2 else "-")
    t.update(no=no, text=[x[1] for x in ours], game=diff, line=job.line0)
    return json.loads(json.dumps(t))


# ---- changes --------------------------------------------------------------------------------------------------------
def changed(job, keys=(), skip=()):
    """compile with some decisions changed; ([changed ranks], [tests with something moved in front])"""
    st, ranks, moved = dict(r=0, n=0, line=0, done=set()), [], []

    def rnd(d, x):
        st["r"] += 1

    def key(d, x):
        if (st["r"], x.Eax) in st["done"]:
            return
        n, no = value(d, x.Eax), d.u32(x.Eax + 0x1C)
        for kn, kno, kr, add in keys:
            if kn == n and kno in (None, no) and kr in (None, st["r"]):
                st["done"].add((st["r"], x.Eax))
                d.wr(x.Eax + 0xC, struct.pack("<i", d.i32(x.Eax + 0xC) + add))
                ranks.append("round %d %s/%d %+d" % (st["r"], n, no, add))

    def hoist(d, x):
        st["n"] += 1
        st["line"] = d.u32(x.Ebx + 0x14) & 0xFFFF
        if skip == "all" or st["n"] in skip:
            x.Eip = x.Eip + NOHOIST - HOIST
            d.setctx(d.tid, x)

    def hoisted(d, x):
        if x.Eax:
            moved.append((st["n"], st["line"] + job.line0))
    bps = {HOIST: hoist, HOISTED: hoisted}
    if keys:
        bps.update({ROUND: rnd, KEY: key})
    job.run(bps)
    return ranks, moved


def main(argv=None):
    ap = argparse.ArgumentParser(usage=__doc__)
    ap.add_argument("file")
    ap.add_argument("function", nargs="?", default="")
    ap.add_argument("--choice", default="")
    ap.add_argument("--flags")
    ap.add_argument("--colour", action="store_true")
    ap.add_argument("--shares", default="")
    ap.add_argument("--ranks", action="store_true")
    ap.add_argument("--slots", action="store_true")
    ap.add_argument("--numbers", action="store_true")
    ap.add_argument("--code", type=int, default=0)
    ap.add_argument("--keys", default="")
    ap.add_argument("--nohoist", default="")
    ap.add_argument("--show", action="store_true")
    ap.add_argument("--full", action="store_true")
    ap.add_argument("--operands", action="store_true")
    ap.add_argument("--sched", action="store_true")
    ap.add_argument("--region", type=int)
    ap.add_argument("--edges", action="store_true")
    ap.add_argument("--pair", nargs=2, type=int, action="append", default=[])
    ap.add_argument("--what", action="append", default=[])
    a = ap.parse_args(argv)
    a.sched = a.sched or a.pair or a.what
    keys = parse_keys(a.keys)
    skip = "all" if a.nohoist == "all" else {int(x) for x in a.nohoist.replace(",", " ").split()}
    job = Job(a.file, a.function, [int(x) for x in a.choice.replace(",", " ").split()], a.flags)
    try:
        if a.colour or a.shares or a.ranks:
            import regorder
            t = regorder.trace(job.command(), "_" + job.name, limit=100)
            if not t:
                sys.exit(f"{job.name}: never compiled (static and not used?)")
            if a.colour:
                print("\n".join(colour(t)))
            if a.shares:
                print("\n".join(colour(t, {x.strip().lstrip("_") for x in a.shares.split(",")}, job.line0)))
            if a.ranks:
                print("\n".join(all_ranks(t, job.line0)))
        if a.slots:
            print("\n".join(slots(job)))
        if a.numbers:
            print("\n".join(numbers(job)))
        if a.code:
            print("\n".join(code(job, a.code)))
        if a.operands:
            print("\n".join(operands(job, a.full)))
        if a.sched:
            import schedorder
            t = sched(job)
            print("%d regions, %d instructions, %d rows differ from the game" % (len(t["regions"]), len(t["text"]), len(t["game"])))
            for p in a.pair:
                schedorder.pair(t, *p)
            for w in a.what:
                schedorder.what(t, w)
            if not a.pair and not a.what:
                schedorder.show(t, a.full or not t["game"], a.region, a.edges)
            print("model: order %d of %d regions, priorities %d of %d" % schedorder.check(t))
        elif a.show or a.full and not a.operands or keys or skip or not (a.colour or a.shares or a.ranks or a.slots or a.numbers or a.code or a.operands):
            ranks, moved = changed(job, keys, skip)
            r, f = job.result()
            if a.show or a.full:
                R.show(r, f, a.full)
            for x in ranks:
                print("  changed:", x)
            for n, line in moved:
                print(f"  equal instructions moved in front of test {n} (line {line})")
            print(f"{job.va:#x} {job.name}{' with the changes above' if ranks or skip else ''}: {r['size']} bytes, "
                  + ("the same as the game's" if r["ok"] else f"{R.diff(r, f)[1]} rows differ"))
    finally:
        job.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
