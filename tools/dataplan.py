"""(q29x) What the source needs so that LTCG itself puts our data where the game has it, object by object: the work list for a final link without
tools/placerun.py.

usage: python tools/dataplan.py DIR [--check] [--block K] [--tu S ..] [--out F.tsv]        no compile, no link; about 1.5 minutes
           DIR = a finished link of tools/finallink.py --own-data (default.unplaced.exe, default.map, redirect.pickle); it is only read
           --check   the rules below against DIR's own map and the source it was made from ($B3_SRC_ROOT = that tree): what LTCG did with our files
           --block / --tu   print the rows of one block / of files

The rules (docs/research/final-link.md "q29x", proven with random programs and with --check on the whole game). Every block runs through all files in
link order; inside a file

  K A B E F   order of definition in the file: name, type, size, `static` and an earlier `extern` do not matter
  C           an aggregate with a brace list (`T x[] = { .. }`) of which start-up code fills a part, the part in front of that not 0: a block of its own
              behind B (0x4182A0 in the game), ordered as G
  L           `static` inside a function, with a value: the last written first. A block of its own behind C (0x41A4A4 in the game)
  S           vtables first (their order comes from the front end's memory: not steerable by names), then string literals and `static const` inside a
              function, the last written first; a literal stands in the first file of the link order that has it, also in a function the linker drops
  D           rising bucket(name) (bss-order.md: 10 bits of a hash of the identifier), equal ones: the last declared first
  G           falling min(bucket(name), bucket("$S<n>")), n = the number of the start-up function
  P H         order of code generation: nothing in the source to set, it follows from the functions and the file order (H: `static` inside a function,
              without a value)

So for the game's order each object of K A B L E F S has to be defined between its two neighbours, and each object of C, D and G needs the right file
and a name with the right bucket. The largest set of objects that can stay as they are (the longest rising run) is `stay`; `move` have to go elsewhere,
`form`: the definition's form puts it into another block (the note says which form the game's block has), `rename`: right file, wrong bucket.
Each row says between which two staying objects the game has it, and in which file that is (`?` = one of several). File statics have no name in the
linker's map and are not listed.

-> build/reports/dataplan.tsv: block, state, game address, size, name, file now, file wanted, behind, in front of, note"""
import argparse
import bisect
import collections
import os
import re
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datalayout  # noqa: E402
import repo_paths  # noqa: E402

OUT = os.path.join(repo_paths.ROOT, "build", "reports", "dataplan.tsv")
BLOCKS = [("K", 0x3830E8, 0x3A8304), ("S", 0x3A8304, 0x3B1684), ("P", 0x3B1684, 0x3B2354), ("A", 0x3C7F70, 0x3F7CA0), ("B", 0x3F7CA0, 0x4182A0),
          ("C", 0x4182A0, 0x41A4A4), ("L", 0x41A4A4, 0x41A7AC), ("D", 0x420AD8, 0x4A1C70), ("E", 0x4A1C70, 0x4A1F70), ("F", 0x4A1F70, 0x4A4390), ("G", 0x4A4390, 0x754798),
          ("H", 0x754798, 0x754C80)]
BY_NAME, BY_CODE = "CDG", "PH"
FORMS = {"K": "const, at file level", "A": "a value, no constructor, not const", "B": "a constructor with constant arguments, not all 0",
         "C": "a brace list with a part from start-up code behind one that is not 0",
         "L": "`static` inside a function, with a value", "D": "no value and no constructor", "E": "`= 0`", "F": "a constructor with zeros",
         "G": "a value from start-up code, or a constructor LTCG cannot run", "H": "`static` inside a function, without a value",
         "P": "a literal", "S": "a string, or `static const` inside a function"}
Obj = collections.namedtuple("Obj", "ours game size name file")


def file_name(o):
    """core__objdata.obj -> core/objdata"""
    return re.sub(r"\.obj$", "", o.split(":")[-1]).replace("__", "/")


def plain(name):
    """the identifier in a decorated name"""
    m = re.match(r"\?(\w+)@", name)
    return m.group(1) if m else name[1:] if name.startswith("_") else name


def lis(seq, equal=False):
    """the indices of one longest rising run; equal: also equal neighbours"""
    best, tails, prev, find = [], [], [None] * len(seq), bisect.bisect_right if equal else bisect.bisect_left
    keys = []
    for i, v in enumerate(seq):
        k = find(keys, v)
        prev[i] = tails[k - 1] if k else None
        tails[k:k + 1], keys[k:k + 1] = [i], [v]
    i = tails[-1] if tails else None
    while i is not None:
        best.append(i)
        i = prev[i]
    return best[::-1]


def objects(step):
    """{block: [Obj]} in the game's order: every name of our map in a block of the game, with the place tools/placerun.py found for it"""
    from placerun import FREE
    out, end = {b: [] for b, _lo, _hi in BLOCKS}, {}
    for a, b in step.areas.values():
        for k in range(bisect.bisect_left(step.starts, a), bisect.bisect_left(step.starts, b)):
            end[step.starts[k]] = min(b, step.starts[k + 1]) if k + 1 < len(step.starts) else b
    seen = set()
    for a, n, o in step.names:
        if a not in end or a in seen or "standin_end" in n or n.startswith("_d_"):
            continue
        dist = step.cover.at(a)
        if dist == FREE:
            continue
        b = next((q for q, lo, hi in BLOCKS if lo <= a + dist < hi), None)
        if b:
            seen.add(a)
            size = next((k for k in range(1, end[a] - a) if step.cover.at(a + k) != dist), end[a] - a)
            out[b].append(Obj(a, a + dist, size, n, file_name(o)))
    for b in out:
        out[b].sort(key=lambda q: (q.game, q.ours))
    return out


FALL = 100      # a step back in the link order inside one of our blocks counts more than the objects of one file (38 in core/vecdata), less than a block


def own_blocks(objs, rdata, rank=None):
    """{our address: block} - the block each object has in OUR image, which its definition's form decides. Our blocks have the same order, so this is
    the division of our image into blocks, one behind the other, that leaves the most objects in the game's block. rdata = our .rdata (start, end).
    rank = {file: place in the link order}: a block runs through the files once, so a new block begins where the order starts again (without this the
    38 vectors of core/vecdata, plain values of ours at the end of A, counted as B because the game has them there)"""
    out, every = {}, [(o.ours, b, (rank or {}).get(o.file)) for b in objs for o in objs[b]]
    for part, (lo, hi) in (("KSP", rdata), ("ABCLDEFGH", (rdata[1], 1 << 40))):
        l = sorted((q for q in every if lo <= q[0] < hi), key=lambda q: q[0])
        best = [(0, ())] * len(part)                     # for each block: (objects right, starts of the blocks up to it), the last object being in it
        for i, (_a, b, r) in enumerate(l):
            back = FALL if i and None not in (r, l[i - 1][2]) and r < l[i - 1][2] else 0
            new, before = [], (-1 << 30, ())             # before = the best one with the last object in a block in front of this one
            for k, q in enumerate(part):
                top = max(before, (best[k][0] - back, best[k][1]), key=lambda t: t[0])      # the block begins at this object (i), or it goes on
                new.append((top[0] + (q == b), top[1] + (i,) * (k + 1 - len(top[1]))))
                before = max(before, best[k], key=lambda t: t[0])
            best = new
        cuts = max(best, key=lambda t: t[0])[1] if l else ()
        for k in range(len(cuts)):
            for i in range(cuts[k], cuts[k + 1] if k + 1 < len(cuts) else len(l)):
                out[l[i][0]] = part[k]
    return out


def plan(objs, block, rank, own):
    """[(state, object, file wanted, behind, in front of, note)] of one block in the game's order"""
    if not objs:
        return []
    right = [i for i, o in enumerate(objs) if own.get(o.ours) == block]
    if block in BY_NAME:
        keep = lis([rank.get(objs[i].file, -1) for i in right], True)   # the order in the file is the names' matter
    else:
        keep = lis([objs[i].ours for i in right])
    fixed = [right[k] for k in keep]
    keep = set(fixed)
    rows = []
    for i, o in enumerate(objs):
        if i in keep:
            rows.append(["stay", o, o.file, "", "", ""])
            continue
        k = bisect.bisect_left(fixed, i)
        lo, hi = objs[fixed[k - 1]] if k else None, objs[fixed[k]] if k < len(fixed) else None
        fl, fh = lo and lo.file, hi and hi.file
        a, b = rank.get(fl, -1), rank.get(fh, 1 << 30)
        want = fl if fl and fl == fh else o.file if a <= rank.get(o.file, -1) <= b else "?%s..%s" % (fl or "", fh or "")
        form, note = own.get(o.ours) != block, ""
        if form:
            literal = o.name.startswith(("__real@", "??_C@"))
            needs = "a named constant" + (", `static const` inside a function" if block == "S" else "") if literal and own.get(o.ours) == "P" else FORMS[block]
            note = "needs: %s; ours is in block %s" % (needs, own.get(o.ours, "?"))
        rows.append(["form" if form else "move", o, want, lo.name if lo else "", hi.name if hi else "", note])
    if block == "D":
        names(rows)
    return rows


def names(rows):
    """block D: which names of a file's objects have to go, and the buckets that fit"""
    groups = collections.defaultdict(list)
    for r in rows:
        if not r[2].startswith("?"):
            groups[r[2]].append(r)
    for g in groups.values():
        b = [datalayout.bucket(plain(r[1].name)) for r in g]
        here = [i for i, r in enumerate(g) if r[0] == "stay"]
        keep = [here[k] for k in lis([b[i] for i in here], True)]
        for i in sorted(set(range(len(g))) - set(keep), key=lambda i: (g[i][0] != "stay", i)):      # what comes from elsewhere fits in last
            k = bisect.bisect_left(keep, i)
            lo, hi = b[keep[k - 1]] if k else 0, b[keep[k]] if k < len(keep) else 1023
            if g[i][0] != "stay" and lo <= b[i] <= hi:
                keep.insert(k, i)
                continue
            g[i][5] += "%sname: bucket %d, needs %d..%d" % ("; " if g[i][5] else "", b[i], lo, hi)
            if g[i][0] == "stay":
                g[i][0] = "rename"


def check(step, objs_by_file, d, order):
    """(rule, objects compared, objects that break it, [examples]) for the order LTCG gave OUR files: definition order for K A B E F, the names' buckets
    for D, the literals' places in the source for S"""
    res = []
    lines = {}

    def defs(tu):
        if tu not in lines:
            lines[tu] = {}
            if os.path.exists(os.path.join(datalayout.ROOT, "src", tu + ".cpp")):
                for x in datalayout.definitions(tu):
                    lines[tu].setdefault(x.name, x.line)
        return lines[tu]
    for block in "KABEFD":
        n, bad, ex = 0, 0, []
        for tu, l in objs_by_file[block].items():
            l = sorted(l)
            if block == "D":
                key = [datalayout.bucket(plain(o.name)) for o in l]
            else:
                l = [o for o in l if plain(o.name) in defs(tu)]
                key = [defs(tu)[plain(o.name)] for o in l]
            good = set(lis(key, True))
            n += len(l)
            bad += len(l) - len(good)
            ex += ["%s %s" % (tu, l[i].name) for i in range(len(l)) if i not in good]
        res.append((block, n, bad, ex))
    n, bad, ex = 0, 0, []
    for tu, l in objs_by_file["S"].items():
        p = os.path.join(datalayout.ROOT, "src", tu + ".cpp")
        if not os.path.exists(p):
            continue
        src = open(p, encoding="utf-8", errors="replace").read()
        src = re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: " " * len(m.group(0)), src, flags=re.S)
        macros = dict(re.findall(r'^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+("(?:\\.|[^"\\\n])*")[ \t]*$', src, re.M))         # a literal stands at its use
        src = re.sub(r"^[ \t]*#[ \t]*define\b.*?(?<!\\)$", "", src, flags=re.M | re.S)
        if macros:
            src = re.sub(r"\b(?:%s)\b" % "|".join(macros), lambda m: macros[m.group(0)], src)
        at = {}
        for m in re.finditer(r'L?"((?:\\.|[^"\\\n])*)"', src):
            at.setdefault((m.group(0)[0] == "L", m.group(1)), m.start())
        key, l2 = [], []
        for o in sorted(l):
            if not o.name.startswith("??_C@"):
                continue
            wide = o.name.startswith("??_C@_1")
            raw = step.exe.d[step.section_at(o.ours)[4] + o.ours - step.exe.base - step.section_at(o.ours)[2]:][:4096]
            if wide:
                k = next((k for k in range(0, len(raw) - 1, 2) if raw[k:k + 2] == b"\0\0"), 0)
                t = raw[:k].decode("utf-16le", "replace")
            else:
                t = raw.split(b"\0")[0].decode("latin-1")
            if (wide, t) in at:
                key.append(-at[wide, t])
                l2.append(o)
        good = set(lis(key))
        n += len(l2)
        bad += len(l2) - len(good)
        ex += ["%s %s" % (tu, l2[i].name) for i in range(len(l2)) if i not in good]
    res.append(("S", n, bad, ex))
    # files in link order in every block
    for block in "KSABCDEFG":
        l = sorted(o for f in objs_by_file[block].values() for o in f if o.file in order)
        good = set(lis([order[o.file] for o in l], True))
        res.append(("files of " + block, len(l), len(l) - len(good), ["%s %s" % (o.file, o.name) for i, o in enumerate(l) if i not in good]))
    return res


def link_order(d, step):
    """{file: its place in the link order}: the order of the files' first functions or data in our image (LTCG keeps the order of the command line)"""
    rsp = next((os.path.join(d, n) for n in ("link_folded.rsp", "link_pass1.rsp") if os.path.exists(os.path.join(d, n))), None)
    out = {}
    if rsp:
        with open(rsp, errors="replace") as f:
            lines = f.readlines()
        for line in lines:
            p = line.strip().strip('"')
            m = re.search(r"([\w.\[\]-]+)\.obj$", p)
            if m:
                gl = True                       # an object without /GL: all of its data stands in front of LTCG's, in load order
                if os.path.exists(p):
                    with open(p, "rb") as f:
                        gl = f.read(4) == b"\0\0\xff\xff"
                out.setdefault(file_name(m.group(1) + ".obj"), len(out) + (1000000 if gl else 0))
        return out
    for _a, _n, _f, o in sorted(step.syms):
        out.setdefault(file_name(o), len(out))
    return out


def link_files(d, t):
    """what the data step reads of the finished link d, into the folder t: the image as the linker left it is default.unplaced.exe there, and the step
    writes its lists beside the image"""
    import finaldata
    shutil.copyfile(os.path.join(d, finaldata.UNPLACED), os.path.join(t, "default.exe"))
    for n in ("default.map", "order.txt", "src_va.csv", "startup_pairs.csv", "summary.json"):
        if os.path.exists(os.path.join(d, n)):
            shutil.copyfile(os.path.join(d, n), os.path.join(t, n))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--block", default="")
    ap.add_argument("--tu", nargs="*", default=[])
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--rsp", help="the link's response file, when it does not lie in DIR")
    a = ap.parse_args(argv)
    import pickle
    import finaldata
    import placerun
    from xbe import Xbe
    d = os.path.abspath(a.dir)
    with open(os.path.join(d, finaldata.ARGS), "rb") as f:
        args = pickle.load(f)
    with tempfile.TemporaryDirectory() as t:
        link_files(d, t)
        step = placerun.Step(t, Xbe(repo_paths.orig("default.xbe")), args, finaldata.Regions(args.pop("regions")))
    rank = link_order(os.path.dirname(os.path.abspath(a.rsp)), step) if a.rsp and os.path.basename(a.rsp) == "link_folded.rsp" else link_order(d, step)
    objs = objects(step)
    own = own_blocks(objs, step.areas[".rdata"], rank)
    if a.check:                                # OUR files in OUR image: by our own blocks
        by = {b: collections.defaultdict(list) for b, _lo, _hi in BLOCKS}
        for l in objs.values():
            for o in l:
                by[own[o.ours]][o.file].append(o)
        for rule, n, bad, ex in check(step, by, d, rank):
            print("%-10s %5d objects, %4d against the rule  %s" % (rule, n, bad, "; ".join(ex[:6])))
        return 0
    print("%-6s %8s %8s %8s %8s %8s %8s  %s" % ("block", "objects", "stay", "form", "move", "rename", "files", "files with nothing to do"))
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("block\tstate\tgame\tsize\tname\tfile\twanted\tbehind\tin_front_of\tnote\n")
        for b, _lo, _hi in BLOCKS:
            rows = plan(objs[b], b, rank, own)
            if b in BY_CODE:
                rows = [["code" if r[0] == "move" else r[0], *r[1:]] for r in rows]
            c = collections.Counter(r[0] for r in rows)
            files = {r[1].file for r in rows}
            busy = {q for r in rows if r[0] != "stay" for q in (r[1].file, r[2])}
            print("%-6s %8d %8d %8d %8d %8d %8d  %d" % (b, len(rows), c["stay"], c["form"], c["move"] + c["code"], c["rename"], len(files), len(files - busy)))
            for st, o, want, lo, hi, note in rows:
                line = "\t".join([b, st, "0x%06X" % o.game, str(o.size), o.name, o.file, want, lo, hi, note])
                f.write(line + "\n")
                if b == a.block or any(t in o.file or t in want for t in a.tu):
                    print("  " + line)
    print("->", a.out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
