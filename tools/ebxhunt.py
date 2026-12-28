"""Find the aligned ancestor that takes a register parameter away from a function in the final link (esc65/esc66).

Rule (esc57, esc65; docs/research/final-link.md): an 8/16-aligned object (CVec2/CVec4, any __declspec(align) type,
even one optimised away) in a function's body takes EBX (and EDX) away as a parameter register from every function
below it in the call graph. A harness-MATCH function that loses EBX/EDX only in the final link therefore has an
aligned ancestor in another TU, usually a NONMATCHING draft. The fix is an esc44 `static __forceinline` wrapper
(no aligned object in it) on that ancestor's direct call into the path, or removing the aligned object.

The tool LTCG-links subsets of the final link's src objects into a DLL (about 15 s each, like ltcgfull) and reads
conventions with convprobe. Workspace: build/ebxhunt/ (snap/ = object snapshot, sub/ = scratch links).

usage:
  python tools/ebxhunt.py snap [--dir build/finallink] [--objs DIR]
        copy DIR/obj (default <dir>/obj, i.e. finallink's objects compiled with -DB3_FINAL_DRAFTS) into the
        snapshot and link the full sublink 'all' (other agents can keep compiling into the original directory)
  python tools/ebxhunt.py snap --ltcgfull
        the same on tools/ltcgfull.py's objects (esc570): writes build/ebxhunt/ltcgfull/finaldiff.json
        (tools/fullgap.py), copies only link.rsp's objects; pass --ltcgfull to cc/conv/hunt/path/show as well
        (cc then compiles without -DB3_FINAL_DRAFTS, as ltcgfull does)
  python tools/ebxhunt.py cc src/a/b.cpp ...
        recompile edited TUs the finallink way into the snapshot and relink 'all'

  Object order of 'all' (t2/g9): LTCG walks functions in reverse link order, so 'all' links the objects in
  ltcgfull's own order (link.rsp's, recorded in build/ebxhunt/snap_order.txt by `snap --ltcgfull`; with --ltcgfull
  and no record the current $B3_LTCGFULL_OUT/link.rsp). It used to sort them by name, which moved walk-order
  results (CMusicStream::Stop 0x155C00); --sort-objs gives that old order back, and a finallink snapshot (no
  link.rsp) is still name-sorted. Sublinks of a few objects (`sub`, `hunt`) keep the order they are given. For a
  faithful experiment with replaced or added objects use tools/relink.py (relinks ltcgfull's link.rsp itself).
  python tools/ebxhunt.py conv [--dir D] [--differs] [--out FILE]
        every harness-MATCH function whose register parameters differ between the original and 'all'
        (`--differs`: only those whose final-link state is differs); lines `0x<va> orig=... ours=... lost=REG name`.
        Most "ecx->eax" rows are virtuals whose vtable is only in the data blob: an artefact of the DLL sublink.
  python tools/ebxhunt.py hunt VA[:REG] ... | --losers | --from FILE  [--dir D] [--jobs 3] [--depth 8]
        for each function (REG default: the first of ebx, edx, esi, edi, ecx it has in the original but not in
        'all'), bisect the objects of its original-call-graph ancestors (depth 8) for the ones that make it lose REG
        together with its own object, then print the path (as `path` does). --losers = every EBX/EDX loser of
        `conv --differs`. About 2 minutes per function; run --losers in the background. --with OBJ|TU,...: link
        these next to the own object in every trial (a loser that already loses with its own object alone: find
        with `sub` the objects whose callers keep its param, esc577). --ltcgfull sublinks carry ltcgfull's
        /EXPORTs (address-taken functions keep their standard convention; --no-exports for the old sublinks).
  python tools/ebxhunt.py show VA ... [--dir D]
        register params of these functions, original vs 'all' (check a fix after `cc`)
  python tools/ebxhunt.py sub [--ltcgfull] [--name N] OBJ|TU ... [--cc SRC[=OBJ] ...] --va VA ... [--aligned]
        (esc575/esc577) a fast sublink of a few objects only (seconds, where `cc` relinks the whole program):
        OBJ = a snapshot object basename (vehicle__entitytable.obj) or a TU (src/vehicle/entitytable.cpp,
        vehicle/entitytable); --cc compiles SRC (the real file or a scratch copy; give =OBJ, the object it stands in
        for, for a copy outside src/) the snapshot's way into build/ebxhunt/subobj/ and links it instead of OBJ
        (the snapshot is untouched); prints `VA orig=... sub=... [ALIGNED] name` per --va, and with --aligned every
        function of the sublink that aligns the stack. Exit 1 if a --va differs from the original.
  python tools/ebxhunt.py path VA OBJ [--dir D]
        the ancestors of VA in OBJ: whether each aligns the stack in 'all' (A) and in the original (oA), its
        harness state and its call path down to VA; `WRAP` marks the aligned function nearest to VA on each path and
        the direct call to put the wrapper on.

Workflow (esc66): snap; hunt; put the wrapper on the WRAP edge in the source; `cc` the file; `show` the loser; if it
still differs, hunt it again: the bisection finds one culprit set at a time, and hubs (WStrFormat 0x1B2FF0, 366
ancestors) have several. Check `show` on the wrapped callee too: if the original passes one of its params on the
stack *because* of the aligned caller, the wrapper gives it a register param; pin it with CONV_STACK in the callee
(CRacer::Retire 0x18E050). An ancestor marked `A` here but `o-` (the original does not realign) has an aligned
object the game does not have: remove it instead of wrapping (CVec2 locals in COnlineScreen3ABE74 0xA9590/0xAA2F0).

--dir is a finallink output directory with finaldiff.json (python tools/finaldiff.py --dir D); the original call graph
comes from tools/finalclass.py (build/finalclass_cg.json). Results print to stdout (and with hunt, to
build/ebxhunt/hunt.log).
"""
import argparse
import collections
import concurrent.futures
import itertools
import json
import os
import re
import shutil
import sys
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone  # noqa: E402
import convprobe as cp  # noqa: E402
import finalclass  # noqa: E402
import ltcgfull  # noqa: E402
import relink  # noqa: E402
import xdk  # noqa: E402

ROOT = xdk.ROOT
WORK = os.path.abspath(os.environ.get("B3_EBXHUNT_WORK") or os.path.join(ROOT, "build", "ebxhunt"))   # esc593
SNAP = os.path.join(WORK, "snap")
ORDER_FILE = os.path.join(WORK, "snap_order.txt")   # ltcgfull's object order at `snap --ltcgfull` time (t2)
SUB = os.path.join(WORK, "sub")
LF_OUT = os.path.abspath(os.environ.get("B3_LTCGFULL_OUT") or os.path.join(ROOT, "build", "ltcgfull"))   # esc593
SUPPORT = os.path.join(LF_OUT, "support.lib")
LTCGFULL_DIR = os.path.join(WORK, "ltcgfull")   # finaldiff.json written by `snap --ltcgfull` (tools/fullgap.py)
REGS = ("ebx", "edx", "esi", "edi", "ecx")
MAP_RE = re.compile(r"[0-9a-f]{4}:[0-9a-f]{8}")
_LOCK = threading.Lock()
_MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


# ---------------------------------------------------------------- linking
EXPORTS = []    # /EXPORT lines added to every sublink (--ltcgfull: ltcgfull's address-taken exports, esc577)
ALL_OBJS = []   # hunt --all-objs: non-empty = bisect over the whole snapshot


def ltcgfull_exports():
    """The /EXPORT lines of ltcgfull's link.rsp: address-taken functions (vtable slots, callbacks) and escaping data
    keep their standard convention there; a sublink without them gives a virtual like CPlayerCar::Func_104A90 a
    register convention the whole-program link does not (esc577)."""
    rsp = os.path.join(LF_OUT, "link.rsp")
    if not os.path.exists(rsp):
        return []
    return [x.strip() for x in open(rsp) if x.startswith("/EXPORT:")]


def link(name, objs):
    """LTCG-link objs (basenames in SNAP, or paths) + support.lib into SUB/name/x.dll; returns the directory."""
    out = os.path.join(SUB, name)
    os.makedirs(out, exist_ok=True)
    dll, mapf = os.path.join(out, "x.dll"), os.path.join(out, "x.map")
    for f in (dll, mapf):
        if os.path.exists(f):
            os.remove(f)
    rsp = os.path.join(out, "link.rsp")
    exports = list(EXPORTS)
    for _try in range(3):
        with open(rsp, "w") as f:
            f.write("\n".join(f'"{o if os.path.isabs(o) else os.path.join(SNAP, o)}"' for o in objs)
                    + f'\n"{SUPPORT}"\n')
            f.write("".join(e + "\n" for e in exports))
        r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:NOREF", "/LTCG",
                             "/FORCE:UNRESOLVED", "/FORCE:MULTIPLE", f"/MAP:{mapf}", f"/OUT:{dll}", f"@{rsp}"],
                    capture_output=True, text=True)
        with open(os.path.join(out, "link.log"), "w") as f:
            f.write(r.stdout + r.stderr)
        # /FORCE does not cover an /EXPORT of an undecorated name nothing defines (LNK1141): drop those, relink
        bad = set(re.findall(r"LNK2001: unresolved external symbol (\S+)", r.stdout + r.stderr))
        if os.path.exists(dll) or not exports or "LNK1141" not in r.stdout + r.stderr or not bad:
            break
        exports = [e for e in exports if e.split(":", 1)[1].split(",")[0] not in bad]
    if not os.path.exists(dll):
        raise RuntimeError(f"sublink {name} failed: " + (r.stdout + r.stderr)[-1500:])
    return out


def load(out):
    """(image, syms, objof, addr) of a sublink directory."""
    img, syms = cp.dll_image(os.path.join(out, "x.dll"), os.path.join(out, "x.map"))
    objof, addr = {}, {}
    for line in open(os.path.join(out, "x.map"), errors="replace"):
        p = line.split()
        if len(p) >= 4 and MAP_RE.match(p[0]) and p[-1].endswith(".obj"):
            objof[p[1]] = p[-1].split(":")[-1]
            addr[p[1]] = int(p[2], 16)
    return img, syms, objof, addr


def conv(img, va):
    """Convention dict; convprobe caches by id(img), so analyse under the lock with fresh caches."""
    with _LOCK:
        cp._CONV.clear()
        cp._CLOB.clear()
        return cp.analyse(img, va)


def regs_in(img, va):
    c = conv(img, va)
    return list(c["reg_in"]) if c else None


def aligns(img, va, n=40):
    """True if the function's prologue has `and esp, -8/-16/...`."""
    try:
        code = img.read(va, 160)
    except Exception:
        return None
    for i, ins in enumerate(_MD.disasm(bytes(code), va)):
        if i >= n:
            break
        if ins.mnemonic == "and" and ins.op_str.startswith("esp, 0xfffffff"):
            return True
        if ins.mnemonic in ("ret", "jmp") and i > 2:
            break
    return False


# ---------------------------------------------------------------- shared state
class Ctx:
    def __init__(self, d):
        self.dir = d
        self.rows = {int(r["va"], 16): r for r in json.load(open(os.path.join(d, "finaldiff.json")))["rows"]}
        self.cg = finalclass.callgraph(False)
        self.callers = collections.defaultdict(set)
        for s, o in self.cg.items():
            for t in o:
                self.callers[t].add(s)
        allsub = os.path.join(SUB, "all")
        if not os.path.exists(os.path.join(allsub, "x.dll")):
            sys.exit("no full sublink: run `python tools/ebxhunt.py snap` first")
        self.img, self.syms, self.objof, self.addr = load(allsub)
        self._orig = None

    @property
    def orig(self):
        if self._orig is None:
            self._orig = cp.xbe_image()
        return self._orig

    def name(self, va):
        return self.rows.get(va, {}).get("name")

    def ancestors(self, va, depth):
        """{ancestor: next hop toward va} over the original call graph (BFS, shortest path)."""
        nxt, frontier = {}, [va]
        seen = {va}
        for _ in range(depth):
            new = []
            for f in frontier:
                for c in sorted(self.callers[f]):
                    if c not in seen:
                        seen.add(c)
                        nxt[c] = f
                        new.append(c)
            frontier = new
        return nxt


# ---------------------------------------------------------------- conv
def conv_rows(ctx, differs_only):
    out = []
    for va, r in sorted(ctx.rows.items()):
        if r["harness"] != "MATCH" or r["kind"] != "src" or r["name"] not in ctx.syms:
            continue
        if differs_only and r["state"] != "differs":
            continue
        try:
            a = regs_in(ctx.orig, va)
            b = regs_in(ctx.img, ctx.syms[r["name"]])
        except Exception:
            continue
        if a is None or b is None or a == b:
            continue
        lost = next((g for g in REGS if g in a and g not in b), "-")
        out.append((va, a, b, lost, r["name"]))
    return out


# ---------------------------------------------------------------- hunt
_N = itertools.count()


def lost_with(ctx, sym, reg, objs):
    """Does sym lose reg when only objs are linked? (False if sym is not emitted)."""
    out = link(f"h{next(_N)}", objs)
    try:
        img, syms, _o, _a = load(out)
        if sym not in syms:
            return False
        r = regs_in(img, syms[sym])
        return r is not None and reg not in r
    finally:
        shutil.rmtree(out, ignore_errors=True)


def bisect_objs(ctx, sym, reg, fixed, cand, count):
    """Minimal-ish set of cand objects that, with fixed, make sym lose reg (classic delta search)."""
    if len(cand) <= 1:
        return list(cand)
    h = len(cand) // 2
    a, b = cand[:h], cand[h:]
    count[0] += 1
    if lost_with(ctx, sym, reg, fixed + a):
        return bisect_objs(ctx, sym, reg, fixed, a, count)
    count[0] += 1
    if lost_with(ctx, sym, reg, fixed + b):
        return bisect_objs(ctx, sym, reg, fixed, b, count)
    na = bisect_objs(ctx, sym, reg, fixed + b, a, count)
    return na + bisect_objs(ctx, sym, reg, fixed + na, b, count)


def path_report(ctx, va, cobj, depth=8):
    """Lines describing VA's ancestors that live in cobj, with alignment and path; WRAP marks the edge to wrap."""
    nxt = ctx.ancestors(va, depth)
    lines, wraps = [], set()
    for a in sorted(nxt):
        n = ctx.name(a)
        if not n or ctx.objof.get(n) != cobj:
            continue
        path, x = [a], a
        while x != va:
            x = nxt[x]
            path.append(x)
        al = aligns(ctx.img, ctx.syms[n]) if n in ctx.syms else None
        oal = aligns(ctx.orig, a)
        # an ancestor that aligns in our link: every direct callee (original call graph) that leads to VA is an
        # edge to wrap (not only the BFS path's next hop: OpenCarShow 0x717B0 reaches 0x1574A0 three ways)
        if al:
            for c in sorted(ctx.cg.get(a, ())):
                if c == va or c in nxt:
                    wraps.add((a, c))
        st = "A" if al else "-" if al is not None else "?(not emitted)"
        lines.append(f"   {a:#x} {st:3s} o{'A' if oal else '-'} {ctx.rows[a]['harness'][:11]:11s} {n[:56]}\n"
                     f"        path {' -> '.join(f'{p:#x}' for p in path)}")
    for w in sorted(wraps):
        lines.append(f"   WRAP {w[0]:#x} {(ctx.name(w[0]) or '')[:50]} -> call {w[1]:#x} {(ctx.name(w[1]) or '')[:50]}")
    if not wraps:
        lines.append("   WRAP none: no function of this object that aligns in our link is an ancestor. Either the object"
                     " only carries the path for another culprit of the same set (boottask + entitymgr), or the cause"
                     " is not alignment (a NONMATCHING draft caller's own convention, esc58 group 1)")
    return lines


def hunt_one(ctx, va, reg, depth, with_objs=()):
    """with_objs (--with, esc577): objects always linked next to the loser's own one; for a loser that already loses
    with its own object alone because the caller context that keeps the param lives elsewhere (UpdateReplay
    0x165F30 keeps EBX only with race/playerflow's OnMessage 0x167F50 above its caller Update 0x165940)."""
    r = ctx.rows.get(va)
    if not r or r["name"] not in ctx.syms:
        return [f"{va:#x}: not in finaldiff rows or not emitted in 'all'"]
    sym = r["name"]
    own = ctx.objof.get(sym)
    if reg is None:
        a = regs_in(ctx.orig, va) or []
        b = regs_in(ctx.img, ctx.syms[sym]) or []
        reg = next((g for g in REGS if g in a and g not in b), None)
        if reg is None:
            return [f"{va:#x} {sym[:60]}: no lost register param (orig {a}, all {b})"]
    anc = ctx.ancestors(va, depth)
    base = [own] + [obj_name(w) for w in with_objs if obj_name(w) != own]
    if ALL_OBJS:
        objs = sorted(set(f for f in os.listdir(SNAP) if f.endswith(".obj")) - set(base))
    else:
        objs = sorted({ctx.objof[ctx.name(x)] for x in anc if ctx.name(x) in ctx.objof} - set(base))
    count = [1]
    if lost_with(ctx, sym, reg, base):
        what = "its own object " + own + " alone" if len(base) == 1 else " + ".join(base)
        return [f"{va:#x} {reg}: lost with {what} (not an ancestor effect; find the objects whose callers keep it "
                f"with `sub`, then hunt again with --with them)"]
    if not lost_with(ctx, sym, reg, base + objs):
        return [f"{va:#x} {reg}: not reproduced with own={own} + {len(objs)} ancestor objects (non-ancestor cause)"]
    res = bisect_objs(ctx, sym, reg, base, objs, count)
    out = [f"{va:#x} {reg}: own={own} culprits={res} ({len(anc)} ancestors, {len(objs)} objs, {count[0] + 1} links)"]
    for c in res:
        out.append(f"  <- {c}")
        out += path_report(ctx, va, c, depth)
    return out


# ---------------------------------------------------------------- main
def snap(a):
    keep = None
    if a.ltcgfull:
        # ltcgfull has no finallink directory: build finaldiff.json from ltcgfull.json, and copy only the objects
        # its link.rsp names (obj/ keeps objects of deleted TUs: core__random.obj gave LNK1179, esc568)
        import fullgap
        print(fullgap.write_finaldiff(a.dir), "finaldiff rows ->", a.dir)
        lf = LF_OUT
        src = a.objs or os.path.join(lf, "obj")
        keep = {os.path.basename(x.strip().strip('"')) for x in open(os.path.join(lf, "link.rsp"))
                if x.strip().strip('"').endswith(".obj")}
        if os.path.isdir(SNAP):
            for f in os.listdir(SNAP):
                if f.endswith(".obj"):
                    os.remove(os.path.join(SNAP, f))
    else:
        src = a.objs or os.path.join(a.dir, "obj")
    os.makedirs(SNAP, exist_ok=True)
    n = 0
    for f in os.listdir(src):
        if f.endswith(".obj") and (keep is None or f in keep):
            shutil.copy2(os.path.join(src, f), os.path.join(SNAP, f))
            n += 1
    print(f"{n} objects {src} -> {SNAP}")
    # the snapshot's link order, kept next to it (ltcgfull may be re-run later and rewrite link.rsp)
    order = relink.rsp_object_order(os.path.join(LF_OUT, "link.rsp")) if a.ltcgfull else []
    if order:
        with open(ORDER_FILE, "w") as f:
            f.write("\n".join(order) + "\n")
    elif os.path.exists(ORDER_FILE):
        os.remove(ORDER_FILE)
    relink_all(a.ltcgfull, a.sort_objs)


def relink_all(ltcgfull_order=False, sort_objs=False):
    """Link every snapshot object as 'all', in ltcgfull's link order (t2/g9: LTCG walks functions in reverse link
    order, so a name-sorted 'all' changes every walk-order result). The order comes from ORDER_FILE (written by
    `snap --ltcgfull`), else, with --ltcgfull, from $B3_LTCGFULL_OUT/link.rsp; a finallink snapshot has no link.rsp
    and stays name-sorted, like --sort-objs (the pre-t2 behaviour; objects the order does not name go last, sorted)."""
    files = [f for f in os.listdir(SNAP) if f.endswith(".obj")]
    order = []
    if not sort_objs:
        order = read_order()
        if not order and ltcgfull_order:
            order = relink.rsp_object_order(os.path.join(LF_OUT, "link.rsp"))
    objs = relink.order_objs(files, order)
    link("all", objs)
    print(f"sublink 'all' ({len(objs)} objects, {'ltcgfull link order' if order else 'sorted by name'}) -> "
          f"{os.path.join(SUB, 'all')}")


def read_order():
    """The link order recorded by `snap --ltcgfull` ([] if there is none)."""
    if not os.path.exists(ORDER_FILE):
        return []
    return [l.strip() for l in open(ORDER_FILE) if l.strip()]


def cc(a):
    ltcgfull.EXTRA_DEFINES = [] if a.ltcgfull else ["-DB3_FINAL_DRAFTS"]
    real = ltcgfull._obj_path
    bad = 0
    for s in a.srcs:
        dst = os.path.join(SNAP, os.path.basename(real(os.path.abspath(s))))
        ltcgfull._obj_path = lambda p, dst=dst: dst
        try:
            _s, _obj, err = ltcgfull.compile_one(os.path.abspath(s))
        finally:
            ltcgfull._obj_path = real
        print(s, "->", dst, ("ERROR " + err[-600:]) if err else "ok")
        bad += bool(err)
    if not bad:
        relink_all(a.ltcgfull, a.sort_objs)
    return bad


def obj_name(item):
    """Snapshot object basename of a sub argument: `x.obj`, a src path (src/a/b.cpp) or a TU name (a/b)."""
    if item.endswith(".obj"):
        return os.path.basename(item)
    p = item.replace("\\", "/")
    if not p.endswith(".cpp"):
        p += ".cpp"
    if not os.path.isabs(p) and not p.startswith("src/"):
        p = "src/" + p
    return os.path.basename(ltcgfull._obj_path(os.path.join(ROOT, p) if not os.path.isabs(p) else p))


def names_of(d):
    """{va: name} from a finaldiff.json directory (empty if there is none)."""
    f = os.path.join(d, "finaldiff.json")
    if not os.path.exists(f):
        return {}
    return {int(r["va"], 16): r.get("name") for r in json.load(open(f))["rows"]}


def sub(a):
    """Fast sublink of a few snapshot objects, with optional freshly compiled replacements (esc575 sub.py)."""
    ltcgfull.EXTRA_DEFINES = [] if a.ltcgfull else ["-DB3_FINAL_DRAFTS"]
    objs = [obj_name(o) for o in a.objs]
    odir = os.path.join(WORK, "subobj")
    os.makedirs(odir, exist_ok=True)
    real = ltcgfull._obj_path
    for spec in a.cc:
        src, _, ob = spec.partition("=")
        ob = obj_name(ob or src)
        dst = os.path.join(odir, a.name + "__" + ob)
        ltcgfull._obj_path = lambda p, dst=dst: dst
        try:
            _s, _o, err = ltcgfull.compile_one(os.path.abspath(src))
        finally:
            ltcgfull._obj_path = real
        if err:
            print(f"compile error {src}:\n{err[-1500:]}")
            return 2
        # (esc697) the fresh object takes the replaced object's PLACE on the link line. It used to go to the end, and
        # LTCG's alignment / call-cycle decisions follow the object order: a --cc verdict then measured the move, not
        # the source change (esc697: three "fixes" for 0x76010, 0x8A730 and 0x155C00 were only that move).
        objs = [dst if o == ob else o for o in objs] if ob in objs else objs + [dst]
    missing = [o for o in objs if not os.path.isabs(o) and not os.path.exists(os.path.join(SNAP, o))]
    if missing:
        print("not in the snapshot", SNAP + ":", " ".join(missing))
        return 2
    out = link("sub_" + a.name, objs)
    img, syms, _objof, addr = load(out)
    names = names_of(a.dir)
    orig = cp.xbe_image() if a.va else None
    bad = 0
    for v in a.va:
        va = int(v, 16)
        sym = names.get(va)
        if not sym or sym not in addr:
            print(f"{va:#x}: {sym or '?'} not in the sublink")
            continue
        o, n = regs_in(orig, va), regs_in(img, addr[sym])
        bad += o != n
        print(f"{va:#x} {'same' if o == n else 'DIFF'} orig={' '.join(o or []) or '-'} sub={' '.join(n or []) or '-'}"
              f"{' ALIGNED' if aligns(img, addr[sym]) else ''} {sym[:70]}")
    if a.aligned:
        byaddr = {}
        for s, x in addr.items():
            byaddr.setdefault(x, s)
        for x in sorted(byaddr):
            if aligns(img, x):
                print(f"  ALIGNED {byaddr[x][:90]}  ({_objof.get(byaddr[x], '?')})")
    print(f"# sublink {out} ({len(objs)} objects)")
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sp = ap.add_subparsers(dest="cmd", required=True)
    p = sp.add_parser("snap")
    p.add_argument("--dir", default=os.path.join(ROOT, "build", "finallink"))
    p.add_argument("--objs")
    p = sp.add_parser("cc")
    p.add_argument("srcs", nargs="+")
    for name in ("conv", "hunt", "path", "show", "sub"):
        p = sp.add_parser(name)
        p.add_argument("--dir", default=os.path.join(ROOT, "build", "finallink"))
        p.add_argument("--depth", type=int, default=8)
        if name == "sub":
            p.add_argument("objs", nargs="*", help="snapshot objects or TUs (vehicle/entitytable)")
            p.add_argument("--name", default="x", help="sublink name (build/ebxhunt/sub/sub_NAME)")
            p.add_argument("--cc", nargs="*", default=[], help="SRC[=OBJ]: compile SRC and link it instead of OBJ")
            p.add_argument("--va", nargs="*", default=[])
            p.add_argument("--aligned", action="store_true", help="list the sublink's stack-aligning functions")
        if name == "conv":
            p.add_argument("--differs", action="store_true")
            p.add_argument("--out")
        if name == "hunt":
            p.add_argument("targets", nargs="*")
            p.add_argument("--losers", action="store_true")
            p.add_argument("--from", dest="from_file")
            p.add_argument("--jobs", type=int, default=3)
            p.add_argument("--with", dest="with_objs",
                           help="OBJ|TU,...: always link these next to the loser's own object (esc577)")
            p.add_argument("--all-objs", action="store_true",
                           help="bisect over every snapshot object, not only the ancestors' (a 'not reproduced' "
                                "loser: the culprit sits below or beside the path, esc577)")
        if name == "show":
            p.add_argument("vas", nargs="+")
        if name == "path":
            p.add_argument("va")
            p.add_argument("obj")
    for p in sp.choices.values():
        p.add_argument("--ltcgfull", action="store_true",
                       help="work on tools/ltcgfull.py's objects (--dir build/ebxhunt/ltcgfull; esc570)")
        p.add_argument("--no-exports", action="store_true",
                       help="--ltcgfull: link without ltcgfull's /EXPORTs (the pre-esc577 sublinks)")
        p.add_argument("--sort-objs", action="store_true",
                       help="snap/cc: link 'all' with the objects sorted by name (the pre-t2 order) instead of "
                            "ltcgfull's link order")
    a = ap.parse_args()
    if a.ltcgfull and hasattr(a, "dir"):
        a.dir = LTCGFULL_DIR
    if a.ltcgfull and not getattr(a, "no_exports", False):
        EXPORTS[:] = ltcgfull_exports()
    if a.cmd == "snap":
        return snap(a)
    if a.cmd == "cc":
        return cc(a)
    if a.cmd == "sub":
        return sub(a)
    ctx = Ctx(a.dir)
    if a.cmd == "conv":
        rows = conv_rows(ctx, a.differs)
        text = "\n".join(f"{va:#x} orig={' '.join(x) or '-'} ours={' '.join(y) or '-'} lost={lo} {n[:70]}"
                         for va, x, y, lo, n in rows) + f"\n# {len(rows)} functions with other register params\n"
        if a.out:
            with open(a.out, "w") as f:
                f.write(text)
        print(text, end="")
        return 0
    if a.cmd == "show":
        for t in a.vas:
            va = int(t, 16)
            n = ctx.name(va)
            x = regs_in(ctx.orig, va)
            y = regs_in(ctx.img, ctx.syms[n]) if n in ctx.syms else None
            flag = "same" if x == y else "DIFF"
            print(f"{va:#x} {flag} orig={' '.join(x or []) or '-'} all={'not emitted' if y is None else ' '.join(y) or '-'}"
                  f" {(n or '?')[:60]}")
        return 0
    if a.cmd == "path":
        print("\n".join(path_report(ctx, int(a.va, 16), a.obj, a.depth)))
        return 0
    jobs = []
    for t in a.targets:
        va, _, reg = t.partition(":")
        jobs.append((int(va, 16), reg or None))
    if a.from_file:
        for line in open(a.from_file):
            m = re.match(r"(0x[0-9a-fA-F]+)\S*(?:.*lost=(\w+))?", line.strip())
            if m:
                jobs.append((int(m.group(1), 16), m.group(2) if m.group(2) not in (None, "-") else None))
    if a.losers:
        jobs += [(va, lo) for va, _x, _y, lo, _n in conv_rows(ctx, True) if lo in ("ebx", "edx")]
    os.makedirs(WORK, exist_ok=True)
    log = open(os.path.join(WORK, "hunt.log"), "a")
    with concurrent.futures.ThreadPoolExecutor(max(1, a.jobs)) as ex:
        withs = [w for w in (a.with_objs or "").split(",") if w]
        ALL_OBJS[:] = [True] if a.all_objs else []
        futs = {ex.submit(hunt_one, ctx, va, reg, a.depth, withs): va for va, reg in jobs}
        for f in concurrent.futures.as_completed(futs):
            try:
                text = "\n".join(f.result())
            except Exception as e:  # noqa: BLE001
                text = f"{futs[f]:#x}: ERROR {e}"
            print(text, flush=True)
            log.write(text + "\n")
            log.flush()
    print("# hunt done", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
