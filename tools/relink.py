"""(t2, from g9) Faithful whole-program relink of a finished ltcgfull snapshot, with objects replaced or added.

LTCG walks the program's functions in reverse link order, so a source experiment only means something on a link
that keeps ltcgfull's own object order. A sublink of ebxhunt.py sorted objects by name (esc697/g9: that moved
CMusicStream::Stop's cycle entry); this tool relinks the snapshot's own link.rsp line by line, changing only what
you ask. About a minute per link (the compile of each replaced/added file comes first); needs a finished ltcgfull
run: the objects, link.rsp, support.lib and the native objects it names stay in the snapshot, nothing there is
written.

usage:
  python tools/relink.py NAME [--dir DIR] [--replace SRC=OBJ ..] [--add SRC@AFTER_OBJ ..] [--score] [--base JSON]
                              [--timeout SEC] [--compile-timeout SEC]
  python tools/relink.py --list [--dir DIR]          # the snapshot's object order (index, basename), no link

  NAME       output directory build/relink/NAME/ (game.dll, game.map, link.rsp, link.log, obj/*.obj; with --score
             also ltcgfull.json). Any name; an existing directory is overwritten.
  --dir DIR  the finished ltcgfull output to relink (default $B3_LTCGFULL_OUT, else build/ltcgfull); a relative
             path is taken from the repo root. A link.rsp written before a repo move (paths that no longer exist)
             is rebased onto DIR/obj and DIR.
  --replace SRC=OBJ   compile SRC (the real file or a scratch copy, ltcgfull's flags and defines, including
             B3_WHOLE_PROGRAM) and link it in the PLACE of snapshot object OBJ
  --add SRC@AFTER_OBJ compile SRC and link it right after snapshot object AFTER_OBJ (several adds after the same
             object keep the order given)
             OBJ / AFTER_OBJ: a basename with or without .obj (world__entitymgr), a TU (world/entitymgr) or a src
             path (src/world/entitymgr.cpp); the snapshot's original names, also when that object is replaced.
  --score    compare every annotated function of the snapshot's TUs (plus the replaced / added ones) against the
             game the way ltcgfull does -> build/relink/NAME/ltcgfull.json, then print the gained / lost
             functions against the snapshot's ltcgfull.json (tools/fullgap.py --cmp; --base JSON compares against
             another run instead). ~1 minute; without --score score single functions afterwards with
             `python tools/dllcmp.py 0x<va> <name> build/relink/NAME` or
             `python tools/tuscore.py <tu.cpp> build/relink/NAME`.
  --timeout SEC          bound on the link (default 600; run longer jobs with run_in_background)
  --compile-timeout SEC  bound on each compile (default 300)

Link flags follow ltcgfull ($B3_LTCGFULL_LINKFLAGS) and the snapshot (/OPT:ICF as its ltcgfull.json's "icf" key says;
off for snapshots up to ltcgfull_i7, which have no key; $B3_LTCGFULL_ICF=0/1 overrides), so a null relink reproduces it.
The same for B3_LINK_LIBCMT (m9l: on if the snapshot's link.rsp names sehprolg.obj; $B3_LTCGFULL_LIBCMT=0/1 overrides).
The same for the forced header constants (q1x: the json's "header_consts"; $B3_HEADER_CONSTS=0/1 overrides; tools/hdrlink.py).
Outputs go under build/ only; the snapshot is never touched. Inputs are read through tools/repo_paths.py (the XDK
and the original XBE are found there by xdk.py / ltcgfull.py).

Library use (tools/ebxhunt.py): rsp_object_order(), order_objs().
"""
import argparse
import os
import re
import shlex
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
RELINK_DIR = os.path.join(ROOT, "build", "relink")


# ---------------------------------------------------------------- pure parts (no link, tested by test_relink.py)
def unquote(line):
    return line.strip().strip('"')


def is_obj_line(line):
    return unquote(line).lower().endswith(".obj")


def line_base(line):
    """Object basename of a link.rsp line (either slash)."""
    return unquote(line).replace("\\", "/").rsplit("/", 1)[-1]


def obj_key(spec, src_root=None):
    """Snapshot object basename (no .obj, lower case) of a user spec: `world__entitymgr`, `x.obj`, a path ending
    in .obj, a TU (`world/entitymgr`) or a src path (`src/world/entitymgr.cpp`, absolute ones relative to
    src_root/src)."""
    s = spec.replace("\\", "/")
    if s.lower().endswith(".obj"):
        return s.rsplit("/", 1)[-1][:-4].lower()
    if s.lower().endswith(".cpp"):
        s = s[:-4]
    if src_root:
        pre = src_root.replace("\\", "/").rstrip("/") + "/src/"
        if s.lower().startswith(pre.lower()):
            s = s[len(pre):]
    if s.startswith("src/"):
        s = s[4:]
    return s.replace("/", "__").lower()


def parse_edit(kind, spec):
    """('replace', src, obj_spec) from `SRC=OBJ`, ('add', src, after_spec) from `SRC@AFTER_OBJ`."""
    sep = "=" if kind == "replace" else "@"
    src, s, ref = spec.rpartition(sep)
    if not s or not src or not ref:
        raise ValueError("--%s expects SRC%sOBJ, got %r" % (kind, sep, spec))
    return kind, src, ref


def apply_edits(lines, edits, src_root=None):
    """link.rsp `lines` with edits applied: edits = [(kind, new_obj_path, ref_spec)] where kind is 'replace' (the
    new object takes the place of the line named by ref) or 'add' (inserted after it). References always name the
    ORIGINAL objects. Returns the new line list; raises LookupError for an unknown or ambiguous reference."""
    bases = [obj_key(line_base(l)) if is_obj_line(l) else None for l in lines]
    replace, adds = {}, {}
    for kind, path, ref in edits:
        k = obj_key(ref, src_root)
        hits = [i for i, b in enumerate(bases) if b == k]
        if not hits:
            raise LookupError("no object %s in the snapshot's link.rsp" % ref)
        if len(hits) > 1:
            raise LookupError("object %s occurs %d times in link.rsp" % (ref, len(hits)))
        (replace if kind == "replace" else adds).setdefault(hits[0], []).append('"%s"' % path)
    for i, v in replace.items():
        if len(v) > 1:
            raise LookupError("two --replace for the object at line %d" % (i + 1))
    out = []
    for i, l in enumerate(lines):
        out.append(replace[i][0] if i in replace else l)
        out.extend(adds.get(i, ()))
    return out


def rsp_object_order(rsp_path):
    """Object basenames (with .obj) in link.rsp order; [] if the file is missing."""
    if not os.path.exists(rsp_path):
        return []
    return [line_base(l) for l in open(rsp_path) if l.strip() and is_obj_line(l)]


def order_objs(files, order):
    """`files` (object basenames) in link order: those named in `order` first, in that order, the rest sorted."""
    have = set(files)
    seen, out = set(), []
    for b in order:
        if b in have and b not in seen:
            seen.add(b)
            out.append(b)
    return out + sorted(have - seen)


def source_objects(lines, srcs, src_root):
    """(q23x) {source: its object on the link line}. A relink folder holds only the objects it made itself, so the others are found through its
    link.rsp: an object by its name (game__eventrecords.obj), a replaced one by what follows its first part (rep_copy__game__eventrecords.obj; not by
    the end alone: rep_x__frontend__render__buttonsprite is not render__buttonsprite). (q25x) An added object is add_<file>__<the object in front of it>:
    it is named by its own file's name, so it counts only for a source that has no other object and only when one source has that name."""
    objs, reps, adds = {}, {}, {}
    for l in lines:
        if is_obj_line(l):
            b = obj_key(line_base(l))
            objs[b] = unquote(l)
            while re.match(r"rep_.*?__(?:rep|add)_", b):        # (q27x) a relink of a relink replaced the object again: rep_aiplanner__rep_aiplanner__ai__aiplanner
                b = b.partition("__")[2]
            if b.startswith("rep_"):
                reps[b[4:]] = reps[b[4:].partition("__")[2]] = unquote(l)
            elif b.startswith("add_"):
                adds[b[4:]] = unquote(l)
    out, left = {}, {}
    for s in srcs:
        k = obj_key(s, src_root)
        if k in reps or k in objs:
            out[s] = reps.get(k) or objs[k]
        else:
            left.setdefault(k.rpartition("__")[2], []).append(s)
    for a, o in adds.items():
        mine = [ss for n, ss in left.items() if a.startswith(n + "__") and a[len(n) + 2:] in {obj_key(q, src_root) for q in srcs}]
        if len(mine) == 1 and len(mine[0]) == 1:
            out[mine[0][0]] = o
        else:
            print("  relink: no single source for the added object %s (%d candidates)" % (o, sum(map(len, mine))))
    return out


def rebase_line(line, snap_dir):
    """A link.rsp line whose file is gone (the repo moved since ltcgfull ran): the same basename under
    snap_dir/obj (objects) or snap_dir (libraries, native objects, stand-ins), else unchanged. /EXPORT lines and
    existing paths are kept."""
    u = unquote(line)
    if not u or u.startswith("/") or os.path.exists(u):
        return line
    b = line_base(line)
    for d in (os.path.join(snap_dir, "obj"), snap_dir, os.path.join(snap_dir, "standins")):
        if os.path.exists(os.path.join(d, b)):
            return '"%s"' % os.path.join(d, b)
    return line


def apply_root_order(lines, root_obj):
    """(f42o) link.rsp lines without any rootorder.obj line and, when root_obj is given, with it as the SECOND line
    (LTCG's alignment walk takes roots in link order: tools/rootorder.py; the first TU of the game has no function
    the list could name, and as the very first object it flipped the load-order flipper 0x1B64E0: f42o_r1)."""
    out = [l for l in lines if not (is_obj_line(l) and line_base(l).lower() == "rootorder.obj")]
    return out[:1] + (['"%s"' % root_obj] if root_obj else []) + out[1:]


# ---------------------------------------------------------------- the link
def snapshot_dir(arg=None):
    d = arg or os.environ.get("B3_LTCGFULL_OUT") or os.path.join(ROOT, "build", "ltcgfull")
    return os.path.abspath(d if os.path.isabs(d) else os.path.join(ROOT, d))


def compile_to(ltcgfull, src, dst, timeout):
    """Compile src with ltcgfull's own command line into dst (ltcgfull.compile_one, bounded by timeout)."""
    real_obj, real_run = ltcgfull._obj_path, ltcgfull.xdk.run

    def bounded(tool, args, **kw):
        kw.setdefault("timeout", timeout)
        return real_run(tool, args, **kw)

    ltcgfull._obj_path = lambda p: dst
    ltcgfull.xdk.run = bounded
    try:
        _s, _o, err = ltcgfull.compile_one(os.path.abspath(src))
    except subprocess.TimeoutExpired:
        err = "compile timed out after %d s" % timeout
    finally:
        ltcgfull._obj_path, ltcgfull.xdk.run = real_obj, real_run
    if err:
        sys.exit("compile error %s:\n%s" % (src, err[-2000:]))


def follow_icf(snap):
    """/OPT:ICF as in the snapshot (its json's "icf" key; no key = made before it existed: off), unless
    $B3_LTCGFULL_ICF says otherwise."""
    if "B3_LTCGFULL_ICF" in os.environ:
        return
    import json
    try:
        with open(os.path.join(snap, "ltcgfull.json")) as f:
            icf = json.load(f).get("icf", False)
    except (OSError, ValueError):
        icf = False
    os.environ["B3_LTCGFULL_ICF"] = "1" if icf else "0"


def follow_libcmt(lines):
    """(m9l) B3_LINK_LIBCMT for the compiles as in the snapshot (its link.rsp names libcmt's sehprolg.obj or not),
    unless $B3_LTCGFULL_LIBCMT says otherwise; before `import ltcgfull`, which reads it. A viewrender.obj with the swizzle
    calls in a link without sehprolg.obj ends in LNK1000."""
    if "B3_LTCGFULL_LIBCMT" not in os.environ:
        on = any("sehprolg.obj" in line_base(l).lower() for l in lines)
        os.environ["B3_LTCGFULL_LIBCMT"] = "1" if on else "0"


DEFLINE = re.compile(r"(?:extern\s+(?=.*=))?(?!extern\b|static\b|typedef\b|struct\s+\w+\s*\{)[A-Za-z_].*?\b(g_\w+)\s*(?:\[[^\]]*\]\s*)*"
                     r"(?:=|;|\().*//\s*0x([0-9A-Fa-f]{8})")


def data_exports(pairs, lines, decide=None):
    """(b7x) The /EXPORT lines ltcgfull.export_data would add in a full run for the data the new objects define: the snapshot's
    link.rsp cannot have them, because a stand-in carried its own /EXPORT pragma. Without them LTCG takes such an object as
    unreachable for a store through a pointer and moves its loads (first b7x relink: 0x21C20, 0x5A010, 0xBAB00, 0xC1630, 0xD3060);
    with an /EXPORT for every one, other functions lose (0x14090, 0x4C390, 0xF24A0). pairs: (source, object); decide: the
    addresses -> the subset to export (tests).
    (o4x) Only names tools/datadefs.py has an extern declaration of, as in a full run: g_djStreamVolume (0x3EC95C, defined and used in
    musicplayer.cpp alone) was exported here only, which moved its load (0x1544C0, 0x154800: 6 in the relink, 0 in the full run)."""
    known = None
    if decide is None:
        import datadefs
        known = datadefs.data_address_map()

        def decide(vas):
            return datadefs.exported_data(set(vas))     # (q19x) as ltcgfull.export_data
    have = {l.strip() for l in lines if l.startswith("/EXPORT:")}
    defs = {}
    for src, obj in pairs:
        names = {}
        with open(src, encoding="utf-8", errors="replace") as f:
            for l in f:
                m = DEFLINE.match(l)
                if m:
                    names[m.group(1)] = int(m.group(2), 16)
        if not names or os.path.basename(src).startswith(("standin_", "native_")):
            continue
        with open(obj, "rb") as f:
            data = f.read()
        for m in re.finditer(rb"\?(g_\w+)@@3[\w@?$]+", data):
            n = m.group(1).decode()
            if n in names and (known is None or n in known):
                defs[m.group(0).decode()] = names[n]
    take = decide(set(defs.values())) if defs else set()
    return [l for l in ("/EXPORT:%s,DATA" % s for s, va in sorted(defs.items()) if va in take) if l not in have]


def stale_exports(lines):
    """(o4x) (lines without the /EXPORTs of data that no object names any more, the symbols dropped): a global whose last definition and
    uses went away with a replaced object. Its line would stay an undefined symbol of its own, which the full run does not have; ties
    on the number of symbols (0x5F4A0) see it."""
    want = {l.strip()[8:].split(",")[0] for l in lines if l.startswith("/EXPORT:?g_")}
    left = set(want)
    for l in lines:
        if left and is_obj_line(l) and os.path.exists(unquote(l)):
            with open(unquote(l), "rb") as f:
                data = f.read()
            left = {s for s in left if s.encode() + b"\0" not in data}
    return [l for l in lines if not (l.startswith("/EXPORT:?g_") and l.strip()[8:].split(",")[0] in left)], sorted(left)


def do_link(xdk, out, rsp, timeout):
    dll, mapf = os.path.join(out, "game.dll"), os.path.join(out, "game.map")
    for f in (dll, mapf):
        if os.path.exists(f):
            os.remove(f)
    icf = ["/OPT:ICF"] if os.environ.get("B3_LTCGFULL_ICF") != "0" else []
    xflags = shlex.split(os.environ.get("B3_LTCGFULL_LINKFLAGS", ""))
    try:
        r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:NOREF", *icf, "/LTCG", *xflags,
                             "/FORCE:UNRESOLVED", "/FORCE:MULTIPLE", "/MAP:" + mapf, "/OUT:" + dll, "@" + rsp],
                    capture_output=True, text=True, timeout=timeout)
        text = r.stdout + r.stderr
    except subprocess.TimeoutExpired:
        text = "link timed out after %d s" % timeout
    with open(os.path.join(out, "link.log"), "w") as f:
        f.write(text)
    return link_ok(os.path.exists(dll), text), text


def link_ok(dll_exists, text):
    """(k2t) A DLL on disk is not enough: LNK1000 "Internal error during BuildImage" leaves a half-written one."""
    return dll_exists and not re.search(r"\bLNK1\d\d\d\b|: fatal error ", text)


def score(ltcgfull, snap, out, extra_srcs, base_json):
    """ltcgfull.compare_all on the relinked DLL -> out/ltcgfull.json; then the fullgap --cmp against base_json."""
    import json
    import types
    base = json.load(open(os.path.join(snap, "ltcgfull.json")))
    srcs = [os.path.join(ROOT, rel.replace("/", os.sep)) for rel in base["files"]]
    for s in extra_srcs:
        s = os.path.abspath(s)
        if s not in srcs:
            srcs.append(s)
    ltcgfull.OUT = out          # compare_all reads game.dll / game.map and writes ltcgfull.json here
    a = types.SimpleNamespace(show_diffs=False, order=base.get("order"), reuse=False)
    ltcgfull.compare_all(a, [(s, None) for s in srcs if os.path.exists(s)], [])
    import fullgap
    print("--- vs", base_json)
    fullgap.cmp(base_json, os.path.join(out, "ltcgfull.json"))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name", nargs="?", help="output directory name under build/relink/")
    ap.add_argument("--dir", help="finished ltcgfull output (default $B3_LTCGFULL_OUT, else build/ltcgfull)")
    ap.add_argument("--replace", action="append", default=[], metavar="SRC=OBJ")
    ap.add_argument("--add", action="append", default=[], metavar="SRC@AFTER_OBJ")
    ap.add_argument("--pad", metavar="N[,N@OBJ ..]", help="symbol pads of N data symbols (0-63) behind the first object / in front "
                    "of OBJ instead of the snapshot's; they decide the load-order ties (tools/linkpad.py, tools/tiepads.py)")
    ap.add_argument("--name-undefined", action="store_true", help="define every undefined symbol of the snapshot in a native stub "
                    "object, each at its own address (tools/undefobj.py), for tools/addrcheck.py")
    ap.add_argument("--score", action="store_true", help="score the relinked DLL and compare with the snapshot")
    ap.add_argument("--base", help="ltcgfull.json to compare against with --score (default: the snapshot's)")
    ap.add_argument("--list", action="store_true", help="print the snapshot's object order and exit")
    ap.add_argument("--timeout", type=int, default=600, help="link timeout in seconds")
    ap.add_argument("--compile-timeout", type=int, default=300, help="per-compile timeout in seconds")
    a = ap.parse_args(argv)
    snap = snapshot_dir(a.dir)
    os.environ["B3_LTCGFULL_OUT"] = snap          # ltcgfull / xdk read it at import
    rsp_in = os.path.join(snap, "link.rsp")
    if not os.path.exists(rsp_in):
        sys.exit("no %s: run tools/ltcgfull.py first (or pass --dir)" % rsp_in)
    lines = [rebase_line(l, snap) for l in open(rsp_in).read().splitlines()]
    if a.list:
        for i, b in enumerate(rsp_object_order(rsp_in)):
            print("%4d %s" % (i, b))
        return 0
    if not a.name:
        ap.error("NAME is required")
    if os.sep in a.name or "/" in a.name or a.name.startswith("."):
        ap.error("NAME must be a plain directory name")
    try:
        parsed = [parse_edit("replace", s) for s in a.replace] + [parse_edit("add", s) for s in a.add]
    except ValueError as e:
        ap.error(str(e))
    out = os.path.join(RELINK_DIR, a.name)
    os.makedirs(os.path.join(out, "obj"), exist_ok=True)
    follow_libcmt(lines)
    import hdrlink
    hdrlink.follow(snap)            # (q1x) the forced header constants as in the snapshot; before `import ltcgfull`
    import ltcgfull
    import xdk
    edits, srcs = [], []
    for kind, src, ref in parsed:
        if kind == "replace" and hdrlink.tu_of(src) is None:        # a scratch copy gets the headers of the file it stands for
            hdrlink.ALIAS[hdrlink.norm(src)] = next((t for t in hdrlink.rows() if obj_key(t) == obj_key(ref, ROOT)), None)
        tag = ("rep_" if kind == "replace" else "add_") + os.path.splitext(os.path.basename(src))[0] + "__" + \
            obj_key(ref, ROOT)
        dst = os.path.join(out, "obj", tag + ".obj")
        compile_to(ltcgfull, src, dst, a.compile_timeout)
        print("compiled", src, "->", dst, flush=True)
        edits.append((kind, dst, ref))
        srcs.append(src)
    try:
        lines = apply_edits(lines, edits, ROOT)
    except LookupError as e:
        sys.exit(str(e))
    # (f41d) link-recipe switches applied to the snapshot's lines, so a recipe can be tried without a full run:
    # $B3_LTCGFULL_LIB_MEMBERS=1 = the CIL-library members as explicit objects (tools/libmembers.py; "0" removes
    # them from a snapshot made with them), $B3_LTCGFULL_NATIVE_PINS=0 = without nativepins.obj.
    import libmembers
    if "B3_LTCGFULL_LIB_MEMBERS" in os.environ:
        lines = libmembers.expand_lines(lines, libmembers.extract() if libmembers.enabled() else {})
    if os.environ.get("B3_LTCGFULL_NATIVE_PINS", "1") == "0":
        lines = [l for l in lines if line_base(l).lower() != "nativepins.obj"]
    # (f42o) $B3_LTCGFULL_ROOT_ORDER, when set: "0" removes a snapshot's root-order object, "1" / a list file puts
    # a freshly generated one (tools/rootorder.py) in front of every object; unset = the snapshot's lines as they are
    if "B3_LTCGFULL_ROOT_ORDER" in os.environ:
        import json
        lines = apply_root_order(lines, None)
        snap_srcs = [os.path.join(ROOT, rel.replace("/", os.sep))
                     for rel in json.load(open(os.path.join(snap, "ltcgfull.json")))["files"]]
        root = ltcgfull.root_order_obj([s for s in snap_srcs if os.path.exists(s)], os.path.join(out, "obj"),
                                       os.path.join(snap, "game.map"))
        lines = apply_root_order(lines, root)
    if a.pad is not None:               # (i9t, q23x) other symbol pads than the snapshot's (tools/linkpad.py)
        import linkpad
        import shlex as _shlex
        lines = linkpad.apply_pads(lines, linkpad.build_all(os.path.join(out, "obj"), linkpad.parse(a.pad),
                                                            _shlex.split(ltcgfull.FLAGS), xdk.run))
    if a.name_undefined:                # (b3x) one stub per undefined symbol, so the map and addrcheck.py can name them
        import undefobj
        stub = os.path.join(out, "obj", "undefobj.obj")
        logs = [os.path.join(snap, n) for n in ("link.log", "link1.log") if os.path.exists(os.path.join(snap, n))]
        text = "\n".join(open(s, encoding="utf-8", errors="replace").read() for s in srcs)
        print("%d undefined symbols named" % len(undefobj.build(logs[0], stub, text)), flush=True)
        at = max(i for i, l in enumerate(lines) if is_obj_line(l)) + 1
        lines = lines[:at] + ['"%s"' % stub] + lines[at:]
    new = data_exports([(s, d) for s, (_k, d, _r) in zip(srcs, edits)], lines)
    if new:
        print("%d data symbols exported that the snapshot's stand-ins exported themselves" % len(new), flush=True)
        lines = lines + new
    if edits:
        lines, gone = stale_exports(lines)
        if gone:
            print("%d exports dropped, no object has the symbol any more: %s" % (len(gone), " ".join(gone)), flush=True)
    rsp = os.path.join(out, "link.rsp")
    with open(rsp, "w") as f:
        f.write("\n".join(lines) + "\n")
    follow_icf(snap)
    ok, text = do_link(xdk, out, rsp, a.timeout)
    print("relink", a.name, "ok" if ok else "FAILED " + text[-800:], "->", out)
    if ok and a.score:
        score(ltcgfull, snap, out, srcs, a.base or os.path.join(snap, "ltcgfull.json"))
    print("done")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
