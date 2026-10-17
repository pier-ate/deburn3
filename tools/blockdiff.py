"""Block-level diff of one function: which basic blocks already match the original, and which differ.

usage: python tools/blockdiff.py <va> [--src FILE] [--rows N] [--all]
       python tools/blockdiff.py --scan [OUT.tsv]     (every NONMATCHING function in build/reports/scores.tsv,
                                                       one build per TU -> build/reports/blockscan.tsv, plus
                                                       blockscan_clusters.{txt,tsv} and blockscan_shapes.json)
       python tools/blockdiff.py --clusters-only      (redo only the cluster report from blockscan_shapes.json of the
                                                       last --scan; re-reads build/progress.json for MATCH status)

Cluster report: a differing block shape in 3+ functions, with its game-wide copy count (every block of every game
function in the original, cached in blockscan_gameshapes.json) and how many copies sit in MATCHing functions
(build/progress.json). Each site (differing block of one function) is also classified by HOW it differs from our
paired block, instruction by instruction: frame (only [esp+N]/[ebp-N] displacements differ), reg (only register
choices, plus frame offsets), code (mnemonic, other operands, order or count differ, or no paired block). Verdict:
frame-only (every site frame; esc181), regalloc (every site frame or reg), else by copies: shared-cause? (>= 60% of
copies in non-MATCHing functions), already-right (most in MATCHing ones: the inline is right, the difference is per
function; esc177), mixed. Order: shared-cause? (most code sites first), mixed, already-right, regalloc, frame-only.
The per-site class needs a --scan made after 2026-10-17 (blockscan_shapes.json entries carry it; an older file
gives the copies-only verdict, sites marked [?]).

A big NONMATCHING function's instruction diff runs to hundreds of rows, and a short session fixes the first
mismatch and runs out of turns (2026-10-16: 812 of 1392 NONMATCHING functions differ in instruction count). This
splits the original and our build into basic blocks (leaders: the entry, every in-function branch target, the
instruction after a branch/ret), pairs our blocks with the original's in order by their instruction shapes
(difflib over the mnemonic sequences), and scores each pair with harness.py's weights (3 per different mnemonic or
size, 1 per operand, 4 per missing/extra instruction; in-function branch targets are masked, since block offsets
shift). It prints one line per original block (= same, ~ close, x different, - missing in ours) and ours that pair
with none (+ extra), then the instructions of the first --rows differing blocks side by side. The harness build is
the same as tryfn's (src file, harness/<tu>.drv.cpp and harness/<tu>.*.cpp, the project flags).
"""
import bisect
import collections
import difflib
import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
import capstone  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
import tryfn  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
GAME = (0x11000, 0x1CF05E)   # game code range, as tools/progress.py
OPERAND, MNEMONIC, INDEL = harness.SCORE_OPERAND, harness.SCORE_MNEMONIC, harness.SCORE_INDEL


def is_branch(i):
    return i.mnemonic.startswith("j") or i.mnemonic.startswith("ret")


def blocks(ins):
    """[(start index, end index)] basic blocks of an instruction list."""
    if not ins:
        return []
    lo, hi = ins[0].address, ins[-1].address + ins[-1].size
    addr = {x.address: k for k, x in enumerate(ins)}
    leaders = {0}
    for k, x in enumerate(ins):
        if is_branch(x):
            if k + 1 < len(ins):
                leaders.add(k + 1)
            if x.operands and x.operands[0].type == capstone.x86.X86_OP_IMM and lo <= x.operands[0].imm < hi:
                if x.operands[0].imm in addr:
                    leaders.add(addr[x.operands[0].imm])
    ls = sorted(leaders)
    out = []
    for a, b in zip(ls, ls[1:] + [len(ins)]):
        # a long straight-line block is split after its calls, so it pairs piece by piece (esc106: one 70-instruction
        # block hid where 0x162D70 and 0x1CA350 differ)
        if b - a > LONG:
            s = a
            for k in range(a, b - 1):
                if ins[k].mnemonic == "call" and k + 1 - s >= 4:
                    out.append((s, k + 1))
                    s = k + 1
            out.append((s, b))
        else:
            out.append((a, b))
    return out


LONG = 16


def norm(x, lo, hi):
    if (x.mnemonic == "call" or x.mnemonic.startswith("j")) and x.operands and \
            x.operands[0].type == capstone.x86.X86_OP_IMM:
        t = x.operands[0].imm
        return f"{x.mnemonic} " + ("<local>" if lo <= t < hi else f"ext {t:#x}")
    return f"{x.mnemonic} {x.op_str}"


def block_score(a, b, ao, bo, oimg, nimg):
    """Weighted edit distance between two blocks of (text, mnemonic, size)."""
    def sub(x, y):
        if x[1] != y[1] or x[2] != y[2]:
            return MNEMONIC
        return 0 if x[0] == y[0] or harness.same(x[0], y[0], oimg, nimg, []) else OPERAND
    d = [[j * INDEL for j in range(len(b) + 1)]]
    for i in range(1, len(a) + 1):
        row = [i * INDEL]
        for j in range(1, len(b) + 1):
            row.append(min(d[i - 1][j] + INDEL, row[j - 1] + INDEL, d[i - 1][j - 1] + sub(a[i - 1], b[j - 1])))
        d.append(row)
    return d[-1][-1]


def scan(out_path, jobs=4):
    """--scan: one summary line per NONMATCHING function in build/reports/scores.tsv (each TU built once), sorted
    by the share of identical blocks: va, score, size, blocks identical/total, mapping-only flag, TU."""
    import collections
    from concurrent.futures import ThreadPoolExecutor
    by_tu = collections.defaultdict(list)
    for l in open(os.path.join(ROOT, "build", "reports", "scores.tsv"), encoding="utf-8"):
        p = l.rstrip("\n").split("\t")
        if p and p[0].isdigit():
            by_tu[p[3].replace("\\", "/")].append((int(p[1], 16), int(p[0]), int(p[2])))
    orig = Xbe(repo_paths.orig("default.xbe"))
    ostarts = harness.original_function_starts()
    shapes = {}   # differing block shape -> [(function va, block va, tu)]

    def one(tu):
        src = os.path.join(ROOT, "src", tu)
        rows = []
        try:
            ctx = build_ctx(src)
        except Exception as e:   # (a TU that does not build)
            return [f"{va:#010x}\t{sc}\t{size}\t?\t?\tbuild failed: {str(e)[:60]}\t{tu}" for va, sc, size in by_tu[tu]]
        for va, sc, size in by_tu[tu]:
            r = analyze(va, ctx, orig, ostarts)
            if r is None:
                rows.append(f"{va:#010x}\t{sc}\t{size}\t?\t?\tnot found\t{tu}")
                continue
            if r["score"] == 0:
                continue   # matches now (scores.tsv is older than the tree)
            nsame, nb_o, nb_n = r["same"], r["ob"], r["nb"]
            for sh, addr, c in r["diff_shapes"]:
                shapes.setdefault(sh, []).append((va, addr, tu, c))
            flag = "mapping-only" if nsame == nb_o == nb_n else ""
            if r.get("tail_lost"):
                flag = (flag + " " if flag else "") + f"tail-call-lost:{r['tail_lost']}"
            rows.append(f"{va:#010x}\t{r['score']}\t{size}\t{nsame}\t{nb_o}\t{flag}\t{tu}")
        return rows

    with ThreadPoolExecutor(jobs) as ex:
        lines = [l for rs in ex.map(one, sorted(by_tu)) for l in rs]
    def key(l):
        p = l.split("\t")
        return -(int(p[3]) / int(p[4])) if p[3].isdigit() and p[4].isdigit() and int(p[4]) else 1
    lines.sort(key=key)
    with open(out_path, "w") as f:
        f.write("va\tscore\tsize\tblocks_same\tblocks\tflag\ttu\n" + "\n".join(lines) + "\n")
    print(f"{sum('tail-call-lost' in l for l in lines)} with a tail call the game makes and ours doesn't")
    # clusters: a differing block shape (>= 5 instructions) in 3+ functions = one inlined helper or idiom that
    # differs the same way everywhere; one fix may close them all
    with open(os.path.splitext(out_path)[0] + "_shapes.json", "w") as f:
        json.dump([[list(sh), v] for sh, v in shapes.items()], f)
    report_clusters(shapes, out_path)
    mo = sum("mapping-only" in l for l in lines)
    half = sum(1 for l in lines if key(l) <= -0.5)
    print(f"{len(lines)} functions: {mo} mapping-only (every block identical), {half} with at least half their blocks "
          f"identical -> {os.path.relpath(out_path, ROOT)}")


def game_shapes(orig, ostarts):
    """Every block of >= 5 instructions of every game function in the ORIGINAL, as {shape: [function va, ...]}
    (one entry per copy; shape = harness-free mnemonic:operand-type sequence, formed exactly as in analyze()).
    Cached in build/reports/blockscan_gameshapes.json (keyed on the XBE size, the function list and LONG)."""
    import csv
    nf = set()
    nfp = os.path.join(ROOT, "config", "not_functions.txt")
    if os.path.exists(nfp):
        nf = {int(l.split()[0], 16) for l in open(nfp, encoding="utf-8") if l.strip() and not l.startswith("#")}
    funcs = sorted(int(r["va"], 16) for r in csv.DictReader(open(repo_paths.build_map("functions.csv"))))
    funcs = [v for v in funcs if GAME[0] <= v < GAME[1] and v not in nf]
    cache = os.path.join(ROOT, "build", "reports", "blockscan_gameshapes.json")
    key = [len(funcs), funcs[0], funcs[-1], len(ostarts), LONG, os.path.getsize(repo_paths.orig("default.xbe"))]
    try:
        c = json.load(open(cache))
        if c["key"] == key:
            return c["shapes"], set(funcs)
    except (OSError, ValueError, KeyError):
        pass
    shapes = {}
    for va in funcs:
        o_end = next((f for f in ostarts[bisect.bisect_right(ostarts, va):][:1]), None)
        o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
        if not o:
            continue
        for a, b in blocks(o):
            if b - a >= 5:
                shapes.setdefault(block_shape_key(block_shape(o[a:b])), []).append(va)
    with open(cache, "w") as f:
        json.dump(dict(key=key, shapes=shapes), f)
    return shapes, set(funcs)


_FRAME = re.compile(r"(\[(?:esp|ebp)(?: \+ (?!0x)\w+(?:\*\d)?)?)(?: [+-] 0x[0-9a-f]+)?\]")
_REG = re.compile(r"\b(?:e?[abcd]x|e?[sd]i|e?[sb]p|[abcd][lh]|xmm\d|st\d?)\b")


def diff_class(a, b, oimg, nimg):
    """How a paired block (lists of (text, mnemonic, size) as in analyze()) differs: 'frame' when only [esp+N]/[ebp-N]
    displacements differ, 'reg' when only register choices (and frame displacements) differ, else 'code' (mnemonic,
    other operands, instruction count or order)."""
    if len(a) != len(b):
        return "code"
    worst = 0   # 0 frame, 1 reg
    for x, y in zip(a, b):
        if x[1] != y[1]:
            return "code"
        if x[0] == y[0] or harness.same(x[0], y[0], oimg, nimg, []):
            continue
        fx, fy = _FRAME.sub(r"\1]", x[0]), _FRAME.sub(r"\1]", y[0])
        if fx == fy or harness.same(fx, fy, oimg, nimg, []):
            continue
        rx, ry = _REG.sub("R", fx), _REG.sub("R", fy)
        if rx == ry or harness.same(rx, ry, oimg, nimg, []):
            worst = 1
            continue
        return "code"
    return "reg" if worst else "frame"


def block_shape(ins):
    return tuple(f"{x.mnemonic}:{','.join(str(op.type) for op in x.operands)}" for x in ins)


def report_clusters(shapes, out_path):
    """Cluster report: differing block shapes (>= 5 instructions) in 3+ NONMATCHING functions, each with its
    game-wide copy count and how many copies sit in MATCHing functions (esc177: a block with 113 copies, ~70 in
    MATCHing functions, is an inline that is already right; the differences are per function). Verdict:
    shared-cause? (>= 60% of the copies in functions that do not match), already-right (most copies in MATCHing
    functions), mixed. Writes <out>_clusters.txt and <out>_clusters.tsv, shared-cause? first."""
    orig = Xbe(repo_paths.orig("default.xbe"))
    gs, funcs = game_shapes(orig, harness.original_function_starts())
    matched = set()
    try:
        for e in json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"].values():
            matched |= {int(k, 16) for k, v in e["results"].items() if v == "MATCH"}
    except (OSError, ValueError, KeyError):
        pass
    rows = []
    for sh, v in shapes.items():
        nfn = len({x[0] for x in v})
        if nfn < 3:
            continue
        sh = tuple(sh)
        copies = gs.get(block_shape_key(sh), [])
        # the cluster's own sites are copies too, even if the cache is older than the tree
        total = max(len(copies), len(v))
        m = sum(1 for c in copies if c in matched)
        nm = total - m
        share = nm / total if total else 1.0
        verdict = "shared-cause?" if share >= 0.6 else "already-right" if m > nm else "mixed"
        cc = collections.Counter(x[3] if len(x) > 3 else "?" for x in v)
        if "?" not in cc:   # per-site classes known (scan from 2026-10-17 on)
            if cc["code"] == 0 and cc["reg"] == 0:
                verdict = "frame-only"
            elif cc["code"] == 0:
                verdict = "regalloc"
        rows.append((verdict, sh, v, nfn, total, m, nm, cc))
    order = {"shared-cause?": 0, "mixed": 1, "already-right": 2, "regalloc": 3, "frame-only": 4}
    # shared-cause? with code differences first (most code sites), then by function count
    rows.sort(key=lambda r: (order[r[0]], -r[7]["code"], -r[3], -r[4]))
    base = os.path.splitext(out_path)[0]
    cpath = base + "_clusters.txt"
    with open(cpath, "w") as f, open(base + "_clusters.tsv", "w") as t:
        t.write("verdict\tfunctions\tinsns\tgame_copies\tin_matching\tin_nonmatching\tframe_sites\treg_sites\tcode_sites"
                "\tshape\tsites\n")
        for verdict, sh, v, nfn, total, m, nm, cc in rows:
            words = " ".join(s.split(":")[0] for s in sh)
            f.write(f"[{verdict}] {nfn} functions, {len(sh)} insns: {words}\n"
                    f"    game-wide {total} copies: {m} in MATCHing functions, {nm} in NONMATCHING/unharnessed; "
                    f"sites: {cc['frame']} frame, {cc['reg']} reg, {cc['code']} code\n")
            for x in v:
                f.write(f"    {x[0]:#010x} block {x[1]:#x}  [{x[3] if len(x) > 3 else '?'}]  {x[2]}\n")
            t.write(f"{verdict}\t{nfn}\t{len(sh)}\t{total}\t{m}\t{nm}\t{cc['frame']}\t{cc['reg']}\t{cc['code']}\t{words}\t"
                    + " ".join(f"{x[0]:#x}@{x[1]:#x}:{x[3] if len(x) > 3 else '?'}" for x in v) + "\n")
    n = collections.Counter(r[0] for r in rows)
    print(f"{len(rows)} differing block shapes shared by 3+ functions ({n['shared-cause?']} shared-cause?, "
          f"{n['mixed']} mixed, {n['already-right']} already-right, {n['regalloc']} regalloc, "
          f"{n['frame-only']} frame-only) -> {os.path.relpath(cpath, ROOT)} (+ .tsv)")


def block_shape_key(sh):
    return "\x1f".join(sh)


def build_ctx(src):
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    base = os.path.join(ROOT, "harness", os.path.splitext(rel)[0])
    cases = [src, base + ".drv.cpp"] + sorted(glob.glob(base + ".*.cpp"))
    cases = [c for i, c in enumerate(cases) if os.path.exists(c) and c not in cases[:i]]
    relc = os.path.relpath(os.path.abspath(cases[0]), ROOT)
    outdir = os.path.join(ROOT, "build", "harness", os.path.splitext(relc)[0].replace(os.sep, "__").replace("/", "__"))
    dll, mapf = harness.build(cases, tryfn.FLAGS, outdir)
    pbase, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    return dict(targets=harness.find_targets(cases), pbase=pbase, tva=tva, text=text, syms=syms,
                nstarts=sorted(set(syms.values())))


def analyze(va, ctx, orig, ostarts):
    """Block pairing and scores for one function in a built TU, or None if it is not there."""
    name = next((nm for v, nm in ctx["targets"] if int(v, 16) == va), None)
    syms = ctx["syms"]
    cand = [s for s in syms if name and name in s]
    if len(cand) > 1 and name in syms:
        cand = [name]
    if len(cand) != 1:
        return None
    sva = syms[cand[0]]
    o_end = next((f for f in ostarts if f > va), None)
    o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
    n = harness.func_insns(ctx["text"][sva - ctx["tva"]:], sva, next((v for v in ctx["nstarts"] if v > sva), None))
    if not o or not n:
        return None
    oimg, nimg = (orig.base, orig.base + orig.hdr["size_image"]), (ctx["pbase"], ctx["pbase"] + 0x1000000)
    olo, ohi = o[0].address, o[-1].address + o[-1].size
    nlo, nhi = n[0].address, n[-1].address + n[-1].size
    oa = [(norm(x, olo, ohi), x.mnemonic, x.size) for x in o]
    na = [(norm(x, nlo, nhi), x.mnemonic, x.size) for x in n]
    total = harness.score(o, n, oimg, nimg)   # the current status: scores.tsv may be stale (esc106)
    if total == 0:
        return dict(same=0, ob=0, nb=0, name=cand[0], score=0)
    # tail calls the game makes and ours doesn't (a `jmp` to another function where ours has call + ret): esc109
    # found a stand-in that made a frame pointer look captured, which blocks the tail call
    ext_jmp = lambda ins, lo, hi: sum(1 for x in ins if x.mnemonic == "jmp" and x.operands
                                     and x.operands[0].type == capstone.x86.X86_OP_IMM
                                     and not lo <= x.operands[0].imm < hi)
    ob, nb = blocks(o), blocks(n)
    sig = lambda xs, bl: tuple(x[1] for x in xs[bl[0]:bl[1]])
    sm = difflib.SequenceMatcher(None, [sig(oa, b) for b in ob], [sig(na, b) for b in nb], autojunk=False)
    same, differing = 0, []
    paired = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        for i, j in zip(range(i1, i2), range(j1, j2)):
            paired[i] = j
            if block_score(oa[ob[i][0]:ob[i][1]], na[nb[j][0]:nb[j][1]], o, n, oimg, nimg) == 0:
                same += 1
            else:
                differing.append(i)
    differing += [i for i in range(len(ob)) if i not in paired]
    # how the paired block differs (frame / reg / code); an unpaired block is a code difference
    # (a block the pairing put against an unrelated one is re-paired with any block of ours with the same mnemonic
    # sequence, best class wins: esc181's 0x4B4D0)
    def cls(i):
        a = oa[ob[i][0]:ob[i][1]]
        cands = [paired[i]] if i in paired else []
        cands += [j for j in range(len(nb)) if j not in cands and sig(na, nb[j]) == sig(oa, ob[i])]
        rank = {"frame": 0, "reg": 1, "code": 2}
        return min((diff_class(a, na[nb[j][0]:nb[j][1]], oimg, nimg) for j in cands), key=rank.get, default="code")
    # the original's differing blocks by instruction shape (mnemonics + operand kinds): the same inlined helper
    # differs the same way in many functions (esc112's fader block: ~10), and --clusters groups them
    shape = lambda i: tuple(f"{x.mnemonic}:{','.join(str(op.type) for op in x.operands)}" for x in o[ob[i][0]:ob[i][1]])
    return dict(same=same, ob=len(ob), nb=len(nb), name=cand[0], score=total,
                tail_lost=max(0, ext_jmp(o, olo, ohi) - ext_jmp(n, nlo, nhi)),
                diff_shapes=[(shape(i), o[ob[i][0]].address, cls(i)) for i in differing if ob[i][1] - ob[i][0] >= 5])


def main():
    if "--clusters-only" in sys.argv:
        out = os.path.join(ROOT, "build", "reports", "blockscan.tsv")
        shp = json.load(open(os.path.splitext(out)[0] + "_shapes.json"))
        return report_clusters({tuple(sh): [tuple(x) for x in v] for sh, v in shp}, out)
    if "--scan" in sys.argv:
        nxt = sys.argv[sys.argv.index("--scan") + 1:sys.argv.index("--scan") + 2]
        out = nxt[0] if nxt and not nxt[0].startswith("--") else os.path.join(ROOT, "build", "reports", "blockscan.tsv")
        return scan(out, int(sys.argv[sys.argv.index("--jobs") + 1]) if "--jobs" in sys.argv else 4)
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    src = sys.argv[sys.argv.index("--src") + 1] if "--src" in sys.argv else None
    if src:
        args.remove(src)
    rows = int(sys.argv[sys.argv.index("--rows") + 1]) if "--rows" in sys.argv else 6
    if "--rows" in sys.argv:
        args.remove(str(rows))
    if not args:
        sys.exit(__doc__)
    va = int(args[0], 16)
    src = os.path.abspath(src) if src else tryfn.find_src(va)
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    base = os.path.join(ROOT, "harness", os.path.splitext(rel)[0])
    cases = [src, base + ".drv.cpp"] + sorted(glob.glob(base + ".*.cpp"))
    cases = [c for i, c in enumerate(cases) if os.path.exists(c) and c not in cases[:i]]
    targets = harness.find_targets(cases)
    name = next((n for v, n in targets if int(v, 16) == va), None)
    if name is None:
        sys.exit(f"{va:#x}: not a harness target in {rel}")
    relc = os.path.relpath(os.path.abspath(cases[0]), ROOT)
    outdir = os.path.join(ROOT, "build", "harness", os.path.splitext(relc)[0].replace(os.sep, "__").replace("/", "__"))
    dll, mapf = harness.build(cases, tryfn.FLAGS, outdir)
    pbase, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    cand = [s for s in syms if name in s]
    if len(cand) > 1 and name in syms:
        cand = [name]
    if len(cand) != 1:
        sys.exit(f"{va:#x} {name}: symbol {'not found' if not cand else 'ambiguous'}")
    orig = Xbe(repo_paths.orig("default.xbe"))
    ostarts = harness.original_function_starts()
    nstarts = sorted(set(syms.values()))
    sva = syms[cand[0]]
    o_end = next((f for f in ostarts if f > va), None)
    o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
    n = harness.func_insns(text[sva - tva:], sva, next((v for v in nstarts if v > sva), None))
    oimg, nimg = (orig.base, orig.base + orig.hdr["size_image"]), (pbase, pbase + 0x1000000)
    olo, ohi = o[0].address, o[-1].address + o[-1].size
    nlo, nhi = n[0].address, n[-1].address + n[-1].size
    oa = [(norm(x, olo, ohi), x.mnemonic, x.size) for x in o]
    na = [(norm(x, nlo, nhi), x.mnemonic, x.size) for x in n]
    ob, nb = blocks(o), blocks(n)
    sig = lambda xs, bl: tuple(x[1] for x in xs[bl[0]:bl[1]])
    sm = difflib.SequenceMatcher(None, [sig(oa, b) for b in ob], [sig(na, b) for b in nb], autojunk=False)
    pairs = []   # (orig block index or None, ours or None)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal" or (tag == "replace" and i2 - i1 == j2 - j1):
            pairs += list(zip(range(i1, i2), range(j1, j2)))
        else:   # pair the overlap in order, the rest is missing/extra
            k = min(i2 - i1, j2 - j1)
            pairs += list(zip(range(i1, i1 + k), range(j1, j1 + k)))
            pairs += [(i, None) for i in range(i1 + k, i2)] + [(None, j) for j in range(j1 + k, j2)]
    total = harness.score(o, n, oimg, nimg)
    if total == 0:
        print(f"{va:#x} {cand[0]}: MATCH (score 0)")
        return
    # a block the original has at one place and ours at another: an unpaired original block whose instructions
    # equal an unpaired block of ours is "moved", not missing + extra (esc106: mostly epilogue placement)
    lone_o = [i for i, j in pairs if j is None]
    lone_n = [j for i, j in pairs if i is None]
    moved = {}
    for i in lone_o:
        for j in lone_n:
            if j not in moved.values() and block_score(oa[ob[i][0]:ob[i][1]], na[nb[j][0]:nb[j][1]], o, n, oimg, nimg) == 0:
                moved[i] = j
                break
    pairs = [(i, j) for i, j in pairs if not (i is None and j in moved.values()) and not (j is None and i in moved)]
    out, nsame, bad = [], 0, []
    for i, j in moved.items():
        out.append(f"  > B{i:<3} +{o[ob[i][0]].address - va:<5x} {ob[i][1] - ob[i][0]:3} insns  MOVED: ours has it at "
                   f"+{n[nb[j][0]].address - sva:x} (block order; often epilogue placement: RULES esc106)")
    for i, j in pairs:
        if i is not None and j is not None:
            a, b = oa[ob[i][0]:ob[i][1]], na[nb[j][0]:nb[j][1]]
            s = block_score(a, b, o, n, oimg, nimg)
            mark = "=" if s == 0 else "~" if s <= 4 else "x"
            nsame += s == 0
            out.append(f"  {mark} B{i:<3} +{o[ob[i][0]].address - va:<5x} {len(a):3} insns  ours +{n[nb[j][0]].address - sva:<5x}"
                       f" {len(b):3}  score {s}")
            if s:
                bad.append((s, i, j))
        elif i is not None:
            out.append(f"  - B{i:<3} +{o[ob[i][0]].address - va:<5x} {ob[i][1] - ob[i][0]:3} insns  (no block of ours)")
            bad.append((INDEL * (ob[i][1] - ob[i][0]), i, None))
        else:
            out.append(f"  +       ours +{n[nb[j][0]].address - sva:<5x} {nb[j][1] - nb[j][0]:3} insns  (extra, no original block)")
            bad.append((INDEL * (nb[j][1] - nb[j][0]), None, j))
    out.sort(key=lambda l: int(re.search(r"\+([0-9a-f]+)", l).group(1), 16) if re.search(r"\+([0-9a-f]+)", l) else 0)
    print(f"{va:#x} {cand[0]}: score {total}; {len(o)} vs {len(n)} instructions, {len(ob)} vs {len(nb)} blocks; "
          f"{nsame} of {len(ob)} original blocks identical (address-masked), {len(moved)} moved")
    if nsame == len(ob) and len(ob) == len(nb):
        print("  every block is identical: what differs is the address mapping (two globals or callees swapped, or one "
              "of ours standing for two of the game's); `python tools/tryfn.py 0x%x` prints the inconsistent pairs" % va)
    if "--all" in sys.argv or len(out) <= 60:
        print("\n".join(out))
    else:
        print("\n".join(l for l in out if not l.startswith("  =")))
        print(f"  ({nsame} identical blocks not listed; --all lists them)")
    for s, i, j in sorted(bad, key=lambda t: t[1] if t[1] is not None else 1e9)[:rows]:
        print(f"\n  -- B{i if i is not None else '?'} (score {s}) original | ours")
        a = o[ob[i][0]:ob[i][1]] if i is not None else []
        b = n[nb[j][0]:nb[j][1]] if j is not None else []
        for k in range(max(len(a), len(b))):
            x = f"{a[k].mnemonic} {a[k].op_str}" if k < len(a) else ""
            y = f"{b[k].mnemonic} {b[k].op_str}" if k < len(b) else ""
            eq = k < len(a) and k < len(b) and a[k].mnemonic == b[k].mnemonic and a[k].size == b[k].size and (
                norm(a[k], olo, ohi) == norm(b[k], nlo, nhi)
                or harness.same(norm(a[k], olo, ohi), norm(b[k], nlo, nhi), oimg, nimg, []))
            print(f"    {'  ' if eq else '! '}{x[:44]:44} | {y[:44]}")


if __name__ == "__main__":
    main()
