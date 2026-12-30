"""(q35x) Every global of ours: its declared size against how far the game's code really reads and writes from it. No compile of ours, no link.

usage: python tools/objextent.py [LINKDIR] [--class TOO-SMALL ..] [--name S ..] [--room N] [--classes] [--all] [--reuse] [--jobs 3] [--out F]
           LINKDIR   a finished relink / ltcgfull folder: its map tells which names are objects in the program (else every declaration counts), and
                     build/reports/dataaddr.tsv (tools/dataaddr.py LINKDIR), when it is there, gives addresses no comment names
           --room N  also ROOM rows: at least N bytes between our object's end and the next object the game has a name for, nothing known to be read there
           --classes class sizes instead of objects (below)
           --reuse   the declarations of the last run (build/objextent/decls.json; reading the sources takes about a minute)

Why: the harness and the whole-program comparison mask addresses. An object declared too small, or two objects for one of the game's, "match" in every
function and write over their neighbours in the running game (final-link.md "q34x": every contact of two hulls did).

Ours: every variable at file level, every static of a class and every static inside a function of src/ and the headers it includes, with the size
clang-cl gives its type (the layout is Visual C++'s; tools/layoutub.py reads the sources the same way). Address: the comment at the declaration, the
tables tools/datacheck.py uses, the number in the name, tools/dataaddr.py.

The game's: evidence from its code, from the address A it takes to the last byte it touches through it
  copy    rep stos / rep movs / memcpy / memset with a constant size
  field   [reg + d] where reg holds A, also in a callee (or its callees, four deep) that gets A as an argument
  loop    a pointer that starts at A is compared with a constant address: `cmp esi, end`
  count   [A + i * scale] with `cmp i, N` behind it in the same function
  abs     an operand [A] is wider than what is left of the object
Classes (-> build/reports/objextent.tsv: class, address, size, need, name, file:line, room, evidence)
  TOO-SMALL  evidence reaches behind our object's end, into nothing of ours
  SPANS      evidence reaches over the start of another object of ours: the two are parts of one object (or the reach is wrong, see below)
  INSIDE     the address of one object of ours lies inside another one's declared extent: two pieces of memory for one of the game's
  UNEVEN     two declarations of one name (or of one address) with different sizes; the biggest one is right more often than not
  TWICE      two names with one address, both objects in the link (LINKDIR only)
  PLACE      `#define x IN_OBJECT(object, offset, T *)` that ends behind the object as it is declared
  APART      (LINKDIR with an ltcgfull.json) a matching function's operand lies in an object of ours in the game and somewhere else in our program (`ours`:
             the nearest symbol of our map in front of it): a second piece of memory, a static or an old name. Harmless where both hold the same constant
             from start-up code; wrong where the game writes the object
  UNDEF      (LINKDIR with a link.log) a variable no object file defines under that spelling (`struct` against `class` counts: U and V in the mangled name).
             /FORCE gives it the image's base: the program reads its own header there
  ROOM       see --room: no proof, but a list worth reading for tables and pools

--classes: UNEVEN-CLASS  one class name with two sizes in two files. NEW-SMALL  `new T` / a pool of T where the game asks for more bytes is not judged
           here: `python tools/objextent.py --classes --name T` prints T's size and every file that has its own T.

False rows, all of them seen:
  - a pointer to the last element or to a record in front of the table (`cmp esi, end` where esi started at a field inside the first record): `need`
    is then up to one field offset too big. The tool takes the smallest record that explains it only when the object is an array.
  - `field` through a callee that gets the address of ONE member and steps to the container (this - 0x1C): the reach is the container's.
  - a base register that carries a neighbour's address: the compiler reaches a second global through the first one's register ([ecx + 0x24] for the
    object behind it) when both are arrays of one loop. The evidence then names a loop over two tables; both have their own size.
  - a type that is a view of the front part of an object on purpose: the comment at the declaration says so, and the storage is somewhere else.
  - header groups of constants (`kr..`): not listed.
  - an address that only bounds a loop or bases an index lies in the object in front of the one it means, or behind it (`cmp esi, end`; `table[i - 5]`): APART
    leaves `cmp` operands and a neighbour within 0x200 bytes out.
  - names in config/inobject_keep.txt: a second extern for a member of a big object, kept because the member's own expression costs a match. A relink gives
    each its own memory; the final link puts them where the game has them.
Exit code 1 while a TOO-SMALL, SPANS, INSIDE, PLACE, APART or UNDEF row is left that config/objextent_ignore.txt does not explain (`CLASS 0xADDRESS # reason`).
Tests: tools/test_objextent.py."""
import argparse
import bisect
import collections
import concurrent.futures
import csv
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
WORK = os.path.join(ROOT, "build", "objextent")
OUT = os.path.join(ROOT, "build", "reports", "objextent.tsv")
IGNORE = os.path.join(ROOT, "config", "objextent_ignore.txt")
LO, HI = 0x3830E0, 0x764000
ADDR = re.compile(r"//.*?\b0x0*([0-9A-Fa-f]{6})\b")
VERSION = 4


# ---------------------------------------------------------------- our declarations
def parse_decls(lines, start, keep, sizeof):
    """[(name, file, line, size or 0, type, flags)] of the variables with static storage in a clang syntax tree; flags: d definition, e extern,
    s static, f inside a function, m member of a class"""
    import layoutub
    file, line, out, scope, plain = "", 0, [], [], {}

    def size(typ, deep=0):
        """sizeof, with the typedefs and enums of the tree (an array of a typedef is printed without its real type)"""
        z = sizeof(typ)
        b = re.match(r"^((?:const |volatile |struct |enum )*)([A-Za-z_][\w:]*)((?:\[\d+\])*)$", typ)
        if z or not b or b.group(2) not in plain or deep > 6:
            return z
        t2 = plain[b.group(2)]
        d = re.match(r"^(.*?)((?:\[\d+\])*)$", t2)
        return size(d.group(1) + b.group(3) + d.group(2), deep + 1)

    for t in lines[start:]:
        m = layoutub.NODE_RE.match(t)
        if not m:
            continue
        depth, kind, pos = len(m.group(1)) // 2, m.group(2), m.end()
        first = None
        h = layoutub.HEAD_RE.match(t, pos) if "<" in t else None
        if h:
            pos = h.end()
            for g in h.groups():
                if not g or g.startswith(("col:", "<invalid")):
                    continue
                if g.startswith("line:"):
                    line = int(g.split(":")[1])
                else:
                    file, ln, _ = g.rsplit(":", 2)
                    line = int(ln)
                first = first or (file, line)
        while scope and scope[-1][0] >= depth:
            scope.pop()
        if kind in layoutub.FUNCS or kind == "BlockDecl":
            scope.append((depth, "f"))
        elif kind == "CXXRecordDecl":
            scope.append((depth, "m"))
        elif kind == "TypedefDecl" and (n := re.search(r"([A-Za-z_]\w*) '([^']*)'(?::'([^']*)')?", t[pos:])):
            plain[n.group(1)] = "void *" if "(" in (n.group(3) or n.group(2)) else n.group(3) or n.group(2)
        elif kind == "EnumDecl" and (n := re.search(r"([A-Za-z_]\w*)\s*(?:'[^']*')?\s*$", t[pos:])):
            plain[n.group(1)] = "int"
        if kind != "VarDecl":
            continue
        n = re.search(r"([A-Za-z_]\w*) '([^']*)'(?::'([^']*)')?(.*)$", t[pos:])
        if not n:
            continue
        words = n.group(4).split()
        infunc, member = any(s == "f" for _d, s in scope), any(s == "m" for _d, s in scope)
        if infunc and "static" not in words:
            continue
        at = (file, line)
        if not keep(at[0]):
            continue
        typ = n.group(3) or n.group(2)
        ext = "extern" in words and "cinit" not in words and "callinit" not in words
        flags = ("e" if ext or member else "d") + ("s" if "static" in words else "") + ("f" if infunc else "") + ("m" if member else "")
        out.append((n.group(1), at[0], at[1], 0 if typ.endswith("&") else size(typ) or 0, typ, flags))
    return out


def read_tu(job):
    rel, env, clang, defines = job
    import layoutub
    import portbuild as pb
    src = os.path.join(ROOT, "src", rel)
    cmd = [clang, "-m32", "-fms-compatibility", "-fms-extensions", *[f for f in pb.FLAGS if f != "/W0"], "-Wno-everything", *defines, "-fsyntax-only",
           "-Xclang", "-fdump-record-layouts-complete", "-Xclang", "-ast-dump", "-fno-color-diagnostics", "-ferror-limit=0", src]
    try:
        r = subprocess.run(cmd, env=env, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=200)
    except subprocess.TimeoutExpired:
        return rel, [], {}, "timeout"
    lines = r.stdout.splitlines()
    recs, start = layoutub.layouts(lines)
    base = os.path.normcase(ROOT)

    def keep(f):
        f = os.path.normcase(os.path.abspath(f)) if f else ""
        return f.startswith(base) and os.sep + "sdk" + os.sep not in f and os.sep + "port" + os.sep not in f

    rows = [(n, os.path.relpath(f, ROOT).replace("\\", "/"), ln, z, t, fl)
            for n, f, ln, z, t, fl in parse_decls(lines, start, keep, lambda t: layoutub.sizeof(t, recs))]
    err = sum(": error:" in x or " error: " in x for x in r.stderr.splitlines())
    recs = {k: v for k, v in recs.items() if "::" not in k and not k.startswith(("_", "std"))}
    return rel, rows, recs, "%d errors" % err if err else ""


def read_sources(jobs, filters=()):
    import portbuild as pb
    env, _cl, clang = pb.find_vs()
    todo = [(rel, env, clang, pb.SRC_DEFINES) for rel in pb.tus(list(filters))]
    decls, recs = {}, collections.defaultdict(lambda: collections.defaultdict(list))
    with concurrent.futures.ProcessPoolExecutor(max(1, jobs)) as ex:
        for rel, rows, rc, err in ex.map(read_tu, todo):
            if err:
                print("%s: %s" % (rel, err), file=sys.stderr)
            for n, f, ln, z, t, fl in rows:
                k = (n, f, ln)
                if k not in decls or z > decls[k][0]:
                    decls[k] = (z, t, fl)
            for k, v in rc.items():
                recs[k][v].append(rel)
    return dict(decls=[list(k) + list(v) for k, v in sorted(decls.items())], recs={k: {str(z): f for z, f in v.items()} for k, v in recs.items()})


# ---------------------------------------------------------------- the game's code
def walk(ins, lo, hi, starts=None):
    """[(from, to, kind, place)] of one function: loop and count evidence, operands [A] (kind abs) and [A + i] (kind idx, to = first element's end)"""
    from capstone import x86
    import objcensus
    full, out = objcensus.FULL, []
    start, idx, uses = {}, {}, collections.defaultdict(list)            # reg -> address it began at; reg -> bound; reg -> [(A, scale, size)]
    steps = {}                                                          # reg -> what each round adds to it
    for i in ins:
        mn, ops = i.mnemonic, i.operands
        for o in ops:
            if o.type == x86.X86_OP_MEM and o.size == 8 and mn[0] == "p":           # pcmpgtd mm0, [A]: eight bytes read for a number of four
                continue
            if o.type == x86.X86_OP_MEM and lo <= (o.mem.disp & 0xFFFFFFFF) < hi and mn != "lea":
                a = o.mem.disp & 0xFFFFFFFF
                if not o.mem.base and not o.mem.index:
                    out.append((a, a + o.size, "abs", i.address))
                else:
                    out.append((a, a + o.size, "idx", i.address))
                    r, s = (o.mem.index, o.mem.scale) if o.mem.index else (o.mem.base, 1)
                    if not (o.mem.base and o.mem.index):
                        uses[full.get(i.reg_name(r))].append((a, s, o.size, i.address))
        if mn in ("cmp", "test") and len(ops) == 2 and mn == "cmp" and ops[1].type == x86.X86_OP_IMM and ops[0].type == x86.X86_OP_REG:
            r, v = full.get(i.reg_name(ops[0].reg)), ops[1].imm & 0xFFFFFFFF
            if lo <= v <= hi and r in start and start[r] < v:
                out.append((start[r], v, "loop", i.address))
            elif 1 < v < 0x4000 and r in idx:
                idx[r] = (v, i)
            continue
        if mn[0] == "j" and idx:
            for r, b in list(idx.items()):
                if b:
                    n = b[0] + 1 if mn in ("jle", "jbe") else b[0] if mn in ("jl", "jb", "jne") else 0
                    back = ops and ops[0].type == x86.X86_OP_IMM and ops[0].imm < i.address         # the end of a loop, not a guard in it
                    for a, s, z, at in uses[r] if n and back and ops[0].imm <= max(u[3] for u in uses[r] or [(0, 0, 0, 0)]) else ():
                        out.append((a, a + (n - 1) // steps.get(r, 1) * steps.get(r, 1) * s + z, "count", at))
                    idx[r] = None
            continue
        if ops and ops[0].type == x86.X86_OP_REG and mn not in ("push", "call"):
            r = full.get(i.reg_name(ops[0].reg))
            if r is None:
                continue
            if mn == "mov" and ops[1].type == x86.X86_OP_IMM and lo <= (ops[1].imm & 0xFFFFFFFF) < hi:
                start[r] = ops[1].imm & 0xFFFFFFFF
                idx.pop(r, None)
                uses.pop(r, None)
            elif mn == "xor" and ops[1].type == x86.X86_OP_REG and ops[1].reg == ops[0].reg or mn == "mov" and ops[1].type == x86.X86_OP_IMM and ops[1].imm == 0:
                start.pop(r, None)
                idx[r] = None
                uses[r] = []
                steps.pop(r, None)
            elif mn in ("inc", "dec", "add", "sub"):
                if mn == "add" and ops[1].type == x86.X86_OP_IMM and ops[1].imm > 0:
                    steps[r] = ops[1].imm
            else:
                start.pop(r, None)
                idx.pop(r, None)
                uses.pop(r, None)
        if mn == "call":
            for r in ("eax", "ecx", "edx"):
                start.pop(r, None)
                idx.pop(r, None)
                uses.pop(r, None)
    return out


def evidence():
    """[(from, to, kind, text)] over the game's code, cached in build/objextent/evidence.json"""
    xbe = repo_paths.orig("default.xbe")
    key = "%d:%d:%d" % (VERSION, os.path.getsize(xbe), int(os.path.getmtime(os.path.join(ROOT, "tools", "objcensus.py"))))
    p = os.path.join(WORK, "evidence.json")
    if os.path.exists(p):
        c = json.load(open(p))
        if c["key"] == key:
            return [tuple(e) for e in c["ev"]]
    import convprobe
    import harness
    import objcensus
    objcensus.LO = LO
    img, ev = convprobe.xbe_image(), set()
    for lo, hi, f, at, copy, step, to in objcensus.extents(img):
        if hi - lo < 0x200000:
            ev.add((lo, hi, "copy" if copy else "field", "%#x%s at %#x%s" % (f, " -> %#x" % to if to else "", at, " stepped" if step else "")))
    for v in harness.original_function_starts():
        if v < 0x2CC200:
            for lo, hi, kind, at in walk(img.func(v) or [], LO, HI):
                ev.add((lo, hi, kind, "%#x at %#x" % (v, at)))
    ev = sorted(ev)
    os.makedirs(WORK, exist_ok=True)
    json.dump(dict(key=key, ev=ev), open(p, "w"))
    return ev


# ---------------------------------------------------------------- the comparison
class Obj:
    __slots__ = ("a", "name", "size", "decls", "how", "live")

    def __init__(self, a, name, how):
        self.a, self.name, self.size, self.decls, self.how, self.live = a, name, 0, [], how, False


def comment_address(cache, f, line, name):
    """the address in the comment on the line of a declaration; a line with two names tells nothing about the second one"""
    if f not in cache:
        try:
            cache[f] = open(os.path.join(ROOT, f), encoding="utf-8", errors="replace").read().split("\n")
        except OSError:
            cache[f] = []
    s = cache[f][line - 1] if 0 < line <= len(cache[f]) else ""
    code, _, note = s.partition("//")
    m = None if re.search(r"\bguard\b", note) else ADDR.search(s)       # `// guard 0x754B20`: the compiler's own word, not the variable
    if not m or not re.search(r"\b%s\b" % re.escape(name), code):
        return None
    several = re.findall(r"([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*(?=[,;])", re.sub(r"\([^()]*\)|=[^,;]*", "", code))
    v = int(m.group(1), 16)
    if len(several) > 1 and name != several[0]:
        each = re.findall(r"\b(?:0x)?0*([0-9A-Fa-f]{6})\b", note)
        v = int(each[several.index(name)], 16) if len(each) == len(several) and name in several else 0
    return v if LO <= v < HI else None


def objects(decls, known, linked=None, fromlink=None):
    """[Obj] in the order of their addresses. One Obj per (name, address); statics of a file are their own. known: {name: address}; linked: names in the
    program's map; fromlink: {name: address} from the code"""
    import dataaddr
    cache, out = {}, {}
    for n, f, ln, z, t, fl in decls:
        if n.startswith(("kr", "g_linkEscape")) or f.startswith("src/eaonline") or "/consts/" in f:     # g_linkEscape..: ours alone, dropped by the linker
            continue
        a, how = comment_address(cache, f, ln, n), "comment"
        if a is None and "s" not in fl:
            a, how = known.get(n), "table"
        if a is None:
            a, how = dataaddr.name_address(n), "name"
        if a is None and fromlink and "s" not in fl:
            a, how = fromlink.get(n), "code"
        if a is None or not LO <= a < HI:
            continue
        k = (a, n)
        o = out.setdefault(k, Obj(a, n, how))
        o.decls.append((f, ln, z, t, fl))
        o.size = max(o.size, z)
        o.live = o.live or linked is None or n in linked or "s" in fl and "e" not in fl
    return sorted(out.values(), key=lambda o: (o.a, -o.size, o.name))


def judge(objs, ev, extra=(), room=0, linked=None):
    """rows (class, address, size, need, name, place, room, text). extra: addresses with a name but no declaration of ours; linked: {name: place in our
    program}: two names of one piece of memory (/alternatename) are no pair"""
    rows, live = [], [o for o in objs if o.live and o.size]
    by = collections.defaultdict(list)
    for o in live:
        by[o.a].append(o)
    mine, top, inner = sorted(by), 0, set()
    for a in sorted(set(mine) | set(extra)):                # names inside an object of ours bound nothing
        if a < top:
            inner.add(a)
        top = max([top] + [a + o.size for o in by.get(a, ())])
    starts = sorted(set(mine) | set(extra) - inner)

    def one_memory(p, q):
        return bool(linked) and p.name in linked and q.name in linked and linked[q.name] - linked[p.name] == q.a - p.a

    def place(o):
        d = [x for x in o.decls if "d" in x[4]] or o.decls
        return "%s:%d" % (d[0][0], d[0][1])

    def upto(a):
        i = bisect.bisect_right(starts, a)
        return (starts[i] if i < len(starts) else HI) - a

    for o in objs:                                          # UNEVEN
        z = sorted({x[2] for x in o.decls if x[2]})
        if len(z) > 1:
            rows.append(("UNEVEN", o.a, min(z), max(z), o.name, place(o), upto(o.a), "; ".join("%d %s %s:%d" % (x[2], x[3], x[0], x[1]) for x in o.decls)))
    end, own = 0, None
    for a in mine:                                          # INSIDE, TWICE
        big = max(by[a], key=lambda o: o.size)
        if not all(one_memory(big, o) or o.name == big.name for o in by[a]):
            rows.append(("TWICE", a, min(o.size for o in by[a]), big.size, " / ".join(sorted({o.name for o in by[a]})), place(big), upto(a),
                         "; ".join("%s %s" % (o.name, place(o)) for o in by[a])))
        if a < end and not one_memory(own, big):
            rows.append(("INSIDE", a, big.size, a + big.size - own.a, big.name, place(big), upto(a), "in %s (%06X, %d bytes, %s) +0x%X" % (
                own.name, own.a, own.size, place(own), a - own.a)))
        if a + big.size > end:
            end, own = a + big.size, big
    need = collections.defaultdict(dict)
    for lo, hi, kind, text in ev:                           # which object the evidence starts in
        i = bisect.bisect_right(mine, lo) - 1
        if i < 0:
            continue
        o = max(by[mine[i]], key=lambda q: q.size)
        if lo >= o.a + o.size or hi <= o.a + o.size:
            continue
        if kind == "loop" and lo > o.a and hi - (lo - o.a) <= o.a + o.size:       # the pointer began at a field of the first record
            continue
        j = bisect.bisect_right(starts, o.a)
        nxt = starts[j] if j < len(starts) else HI
        need[o][(kind, hi)] = (hi, kind, text, nxt)
    for o, d in need.items():
        best = max(d.values())
        cls = "SPANS" if best[0] > best[3] else "TOO-SMALL"
        good = [e for e in sorted(d.values(), reverse=True)]
        rows.append((cls, o.a, o.size, best[0] - o.a, o.name, place(o), upto(o.a), " | ".join("+0x%X %s %s" % (e[0] - o.a, e[1], e[2]) for e in good[:4])))
    if room:
        hit = {r[1] for r in rows if r[0] in ("TOO-SMALL", "SPANS")}
        for a in mine:
            z = max(o.size for o in by[a])
            if upto(a) - z >= room and a not in hit and a + z > end - 0x7FFFFFFF:
                o = max(by[a], key=lambda q: q.size)
                rows.append(("ROOM", a, z, upto(a), o.name, place(o), upto(a), o.decls[0][3]))
    order = {c: i for i, c in enumerate(("TOO-SMALL", "SPANS", "INSIDE", "TWICE", "UNEVEN", "ROOM"))}
    return sorted(rows, key=lambda r: (order[r[0]], r[1]))


def compare_operands(ops, objs, linked, readonly=0x3C7DC0):
    """APART rows from operand pairs [(function, place, game address, our address, size, our name)] of matching functions of one link"""
    several = {n for n, c in collections.Counter(o.name for o in objs).items() if c > 1}                     # a constant of that name in several files
    live = {o.a: o for o in sorted(objs, key=lambda o: o.size) if o.live and o.size and o.name in linked and o.name not in several
            and not any("s" in d[4] for d in o.decls)}
    starts, rows = sorted(live), {}
    for f, at, p, q, z, us in ops:
        i = bisect.bisect_right(starts, p)
        near = [live[a] for a in starts[max(0, i - 6):i] if p < a + live[a].size][::-1]
        behind = [live[a] for a in starts[i:i + 4] if a - p <= 0x200]               # `table[i - 5]`: an operand in front of the table it means
        if near and p >= readonly and not any(q - linked[o.name] == p - o.a for o in near + behind):
            rows.setdefault(near[0], []).append((p - near[0].a + z, f, at, us))
    out = []
    for o, l in rows.items():
        l.sort(reverse=True)
        d = [x for x in o.decls if "d" in x[4]] or o.decls
        out.append(("APART", o.a, o.size, l[0][0], o.name, "%s:%d" % (d[0][0], d[0][1]), 0, " | ".join("+0x%X %#x at %#x ours %s" % x for x in l[:6]) +
                    (" .. %d" % len(l) if len(l) > 6 else "")))
    return sorted(out)


def operand_pairs(d):
    import addrcheck
    ln, out = addrcheck.Link(d), []
    for va, (_tu, _n, _q, st) in sorted(ln.funcs.items()):
        ops = ln.operands(va) if st == "MATCH" else ()
        bounds = {i.address for i in ln.pair(va)[0] if i.mnemonic == "cmp"} if ops else ()
        for o in ops:
            if not o.mem and o.place in bounds:             # `cmp esi, end`: an address behind some table, not the object that lies there
                continue
            s, k = ln.ours(o.ours)
            out.append((o.va, o.place, o.game, o.ours, o.size, "%s+0x%X" % (addrcheck.datacheck.ident(s) or s, k)))
    return out


PLACE = re.compile(r"^\s*#\s*define\s+(\w+)\s+IN_OBJECT\(\s*(\w+)\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*,\s*([^()]*?(?:\([^()]*\)[^()]*)*)\*\s*\)")


def places(sizes, recs, root=ROOT):
    """PLACE rows: a `#define x IN_OBJECT(object, offset, T *)` (core/inobject.h) that ends behind the object as we declare it"""
    import layoutub
    out = []
    for top in ("include", "src"):
        for d, _s, fs in os.walk(os.path.join(root, top)):
            for f in fs:
                p = os.path.join(d, f)
                for k, l in enumerate(open(p, encoding="utf-8", errors="replace"), 1) if f.endswith((".h", ".cpp")) else ():
                    m = PLACE.match(l)
                    if m and sizes.get(m.group(2)):
                        a, z = sizes[m.group(2)]
                        need = int(m.group(3), 0) + (layoutub.sizeof(m.group(4), recs) or 1)
                        if need > z:
                            out.append(("PLACE", a + int(m.group(3), 0), z, need, m.group(1), "%s:%d" % (os.path.relpath(p, root).replace("\\", "/"), k), 0,
                                        "in %s (%06X)" % (m.group(2), a)))
    return sorted(out)


def ignored():
    out = set()
    if os.path.exists(IGNORE):
        for l in open(IGNORE, encoding="utf-8"):
            m = re.match(r"([A-Z-]+)\s+0x([0-9A-Fa-f]+)\s+#", l)
            if m:
                out.add((m.group(1), int(m.group(2), 16)))
    return out


def map_names(d, unique=False):
    """{identifier: our address} of the symbols in a link's map; unique: only the names the map has once"""
    import datacheck
    many = set()
    p = next((os.path.join(d, n) for n in ("game.map", "default.map") if os.path.exists(os.path.join(d, n))), None)
    out = {}
    for l in open(p, encoding="utf-8", errors="replace"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s", l)
        if m:
            n, at = datacheck.ident(m.group(1)) or m.group(1).lstrip("_"), int(m.group(2), 16)
            if unique and out.get(n, at) != at:                 # `const CVec2 kPanelAnchor` in ten files
                many.add(n)
            out.setdefault(n, at)
    return {k: v for k, v in out.items() if k not in many}


def undefined(lines):
    """{data name: [object files]} of a link log's unresolved C++ variables. A name for the compiler alone (`..__opaque`) and the .exp file do not count;
    LTCG's own second round names no file."""
    out = collections.defaultdict(list)
    for l in lines:
        m = re.match(r"\s*(\S+)\.obj : error LNK2001: unresolved external symbol .*\(\?(\w+)@@3\S+\)", l)
        if m and not m.group(2).endswith("__opaque"):
            out[m.group(2)].append(m.group(1))
    return dict(out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir", nargs="?")
    ap.add_argument("--class", dest="cls", nargs="*", default=[])
    ap.add_argument("--name", nargs="*", default=[])
    ap.add_argument("--room", type=int, default=0)
    ap.add_argument("--classes", action="store_true")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--reuse", action="store_true")
    ap.add_argument("--jobs", type=int, default=3)
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args(argv)
    os.makedirs(WORK, exist_ok=True)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    p = os.path.join(WORK, "decls.json")
    if a.reuse and os.path.exists(p):
        src = json.load(open(p))
    else:
        src = read_sources(a.jobs)
        json.dump(src, open(p, "w"))
    if a.classes:
        n = 0
        for k, v in sorted(src["recs"].items()):
            if a.name and k not in a.name or not a.name and len(v) < 2:
                continue
            n += 1
            print("%-32s %s" % (k, "; ".join("%s: %s" % (z, " ".join(f[:6]) + (" .. %d files" % len(f) if len(f) > 6 else "")) for z, f in sorted(v.items(), key=lambda x: int(x[0])))))
        print("%d class name(s)" % n)
        return 0
    import datacheck
    known, link = datacheck.expected_addresses(), None
    fromlink = {}
    if a.dir:
        link = map_names(a.dir)
        t = os.path.join(ROOT, "build", "reports", "dataaddr.tsv")
        for r in csv.DictReader(open(t, encoding="utf-8"), delimiter="\t", quoting=csv.QUOTE_NONE) if os.path.exists(t) else ():
            if r["game"] and r["how"].split()[0] in ("code", "pointer"):
                fromlink[datacheck.ident(r["symbol"])] = int(r["game"], 16)
    objs = objects(src["decls"], known, link, fromlink)
    extra = {int(r[0], 16) for r in csv.reader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8")) if len(r) > 2 and r[2] == "data" and r[0].startswith("0x")}
    rows, skip = judge(objs, evidence(), {x for x in extra if LO <= x < HI}, a.room, link), ignored()
    whole = collections.defaultdict(int)                        # one address, two names (/alternatename): the size of the bigger one
    for o in objs:
        whole[o.a] = max(whole[o.a], o.size)
    rows = places({o.name: (o.a, whole[o.a]) for o in objs if whole[o.a]}, {k: max(map(int, v)) for k, v in src["recs"].items()}) + rows
    if a.dir and os.path.exists(os.path.join(a.dir, "ltcgfull.json")):
        rows = compare_operands(operand_pairs(a.dir), objs, map_names(a.dir, True)) + rows
    p = os.path.join(a.dir, "link.log") if a.dir else ""
    if os.path.exists(p):
        named = {o.name: o.a for o in objects(src["decls"], known, None, fromlink)}
        for n, files in undefined(open(p, encoding="utf-8", errors="replace")).items():
            rows.insert(0, ("UNDEF", named.get(n, known.get(n)) or 0, 0, 0, n, files[0], 0, "%d file(s) read %s; the link gives it no memory" % (len(files), n)))
    cnt, left = collections.Counter(), 0
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("class\taddress\tsize\tneed\tname\tplace\troom\tevidence\n")
        for r in rows:
            if (r[0], r[1]) in skip and not a.all:
                cnt["explained"] += 1
                continue
            cnt[r[0]] += 1
            left += r[0] in ("TOO-SMALL", "SPANS", "INSIDE", "PLACE", "APART", "UNDEF")
            f.write("%s\t0x%06X\t%d\t%d\t%s\t%s\t%d\t%s\n" % r)
            if (not a.cls or r[0] in a.cls) and (not a.name or any(n in r[4] for n in a.name)) and (a.cls or a.name or r[0] not in ("ROOM", "UNEVEN")):
                print("%-9s %06X size %6d need %6d room %6d  %-30s %-44s %s" % (r[0], r[1], r[2], r[3], r[6], r[4][:60], r[5], r[7][:260]))
    print("%d objects; " % len(objs) + ", ".join("%s %d" % x for x in cnt.most_common()) + " -> " + os.path.relpath(a.out, ROOT))
    return 1 if left else 0


if __name__ == "__main__":
    sys.exit(main())
