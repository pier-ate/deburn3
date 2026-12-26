"""Data-escape decisions of tools/ltcgfull.py's data stand-ins: candidates, fast relinks, blame (esc639/esc641).

ltcgfull /EXPORTs (= escapes, for LTCG) every data stand-in and defined global except the rows of
config/data_noescape.csv (tools/datadefs.py address_taken_data). Whether a global escapes moves code: an escaped
float's load is not hoisted above unrelated byte stores (esc639: 0x715F0 g_sfxScaleC). This tool measures the
decisions on a FIXED object snapshot, so a relink differs from its base only by the escape set.

usage:
  python tools/escblame.py snap SRC_DIR DST_DIR
        hardlink SRC_DIR/obj/*.obj (the src objects; stand-in objects `extra__*` are copied, they get recompiled)
        into DST_DIR and copy link1.log, game.map and ltcgfull.json (-> DST_DIR/base.json). SRC_DIR = a finished
        full `tools/ltcgfull.py` run (B3_LTCGFULL_OUT). Several snapshots relink in parallel, one per DST_DIR.
  B3_LTCGFULL_OUT=DIR python tools/escblame.py relink [--deny 0xA,0xB] [--escape 0xC] [--tag T] [--base F.json]
        fast relink on DIR's snapshot: the first ltcgfull link is skipped (link1.log is reused: the objects did not
        change), the data stand-ins are regenerated with the escape set (datadefs env DATADEFS_DENY_EXTRA /
        DATADEFS_ESCAPE_EXTRA: extra deny rows / deny rows forced to escape), exports recomputed, one LTCG link,
        compare. Writes DIR/lf_<T>.json and prints gained/lost against --base (default DIR/base.json).
        A relink with no --deny/--escape must reproduce base.json exactly (check it once per snapshot).
  python tools/escblame.py blame A.json B.json [--globals 0xA,0xB | --modes default all] [--map DIR/game.map]
        per gained / lost function (A -> B), the candidate globals its GAME body references ([abs] operands and
        push/mov imm32 inside the global's extent: up to the next known global, at most 0x400 bytes). The
        candidates are --globals, or the globals exported under mode X but not mode Y (DATADEFS_ESCAPE, the esc639
        default-vs-all diff). Prints per global G<n> L<n> with the functions; `taken` = the original image holds the
        address as a push/mov imm32 or an aligned data dword (ltcgfull.address_taken: ground truth that the game
        takes it), `deny` = row of data_noescape.csv.
  python tools/escblame.py cands [--json DIR/ltcgfull.json] [--map DIR/game.map] [--all]
        exported globals referenced by the game bodies of functions that MATCH in their harness (build/progress.json)
        but differ in ltcgfull (--all: every differing function), grouped by global, with the `taken` column.
        `--deny-ok` prints only the not-taken ones as a comma list for `relink --deny`.

  B3_LTCGFULL_OUT=DIR python tools/escblame.py show 0xVA
        harness-style aligned diff of one function in DIR's last link.

Method (esc639/esc641): deny a candidate group in one relink, blame the result, keep the globals referenced only by
gained functions, relink again, keep a row only when the full relink gains with 0 lost.
"""
import argparse
import bisect
import collections
import csv
import json
import os
import re
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
EXTENT_CAP = 0x400


def load_states(path):
    d = json.load(open(path))
    return d.get("matched"), {int(v, 16): (f, s) for f, r in d["files"].items() for v, s in r.items()}


def cmp_states(a, b):
    """(gained, lost) va lists between two {va: (tu, state)} maps."""
    common = sorted(set(a) & set(b))
    gained = [v for v in common if a[v][1] != "MATCH" and b[v][1] == "MATCH"]
    lost = [v for v in common if a[v][1] == "MATCH" and b[v][1] != "MATCH"]
    return gained, lost


def parse_vas(s):
    return [int(v, 16) for v in (s or "").replace(" ", ",").split(",") if v.strip()]


def owner_index(starts):
    """starts: known global addresses -> function(a, cand) giving the candidate whose extent holds a, or None."""
    starts = sorted(set(starts))

    def owner(a, cand):
        i = bisect.bisect_right(starts, a) - 1
        if i < 0:
            return None
        g = starts[i]
        nxt = starts[i + 1] if i + 1 < len(starts) else g + EXTENT_CAP
        if a < min(nxt, g + EXTENT_CAP) and g in cand:
            return g
        return None
    return owner


def referenced(code, va, owner, cand, md, x86):
    """Candidate globals a function body references: [abs] memory operands and immediates."""
    seen = set()
    for ins in md.disasm(code, va):
        for o in ins.operands:
            a = None
            if o.type == x86.X86_OP_MEM and o.mem.base == 0 and o.mem.index == 0:
                a = o.mem.disp & 0xFFFFFFFF
            elif o.type == x86.X86_OP_MEM and o.mem.base == 0:     # [abs + reg*k]: an array global
                a = o.mem.disp & 0xFFFFFFFF
            elif o.type == x86.X86_OP_IMM and ins.mnemonic in ("push", "mov", "lea", "cmp", "add"):
                a = o.imm & 0xFFFFFFFF
            if a is not None:
                w = owner(a, cand)
                if w is not None:
                    seen.add(w)
    return seen


class Game:
    def __init__(self):
        import harness
        from xbe import Xbe
        self.h = harness
        self.x = Xbe(repo_paths.orig("default.xbe"))
        self.starts = harness.original_function_starts()

    def body(self, va):
        i = bisect.bisect_right(self.starts, va)
        end = self.starts[i] if i < len(self.starts) else va + 0x1000
        return self.x.read_va(va, end - va)

    def refs(self, va, owner, cand):
        return referenced(self.body(va), va, owner, cand, self.h.md, self.h.capstone.x86)


def mapped_globals(mapf):
    """{identifier: va} of the defined data symbols in an ltcgfull map that have a known address."""
    import datadefs
    amap = datadefs.data_address_map()
    out = {}
    for line in open(mapf, errors="replace"):
        m = re.match(r"\s*000[2-9]:[0-9a-f]{8}\s+(\?([A-Za-z_][A-Za-z0-9_]*)(?:@[^@\s]+)*@@3\S*)\s", line)
        if m and m.group(2) in amap:
            out[m.group(2)] = amap[m.group(2)]
    return out


_EXP = re.compile(r"/EXPORT:\?([A-Za-z_][A-Za-z0-9_]*)@[^,\s\"]*,DATA")


def exported_actual(out_dir, gl):
    """VAs of the globals a finished ltcgfull/relink in out_dir really exported: link.rsp's `,DATA` exports (defined
    globals) plus the stand-in TUs' /EXPORT pragmas. (Valued constants are never exported, whatever the mode.)"""
    names = set(_EXP.findall(open(os.path.join(out_dir, "link.rsp"), errors="replace").read()))
    import glob
    for f in glob.glob(os.path.join(out_dir, "standins", "standin_*.cpp")):
        names |= set(_EXP.findall(open(f, errors="replace").read()))
    return {gl[n] for n in names if n in gl}


def escape_set(vas, env):
    import datadefs
    old = {k: os.environ.get(k) for k in env}
    os.environ.update(env)
    try:
        return datadefs.address_taken_data(set(vas))
    finally:
        for k, v in old.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v


def deny_rows():
    return {int(r["address"], 16) for r in csv.DictReader(open(os.path.join(ROOT, "config", "data_noescape.csv")))}


def taken_set(vas):
    import ltcgfull
    return ltcgfull.address_taken(set(vas), slots=False)


def names_by_va(gl):
    out = collections.defaultdict(list)
    for n, v in gl.items():
        out[v].append(n)
    return out


def default_map():
    return os.path.join(os.path.abspath(os.environ.get("B3_LTCGFULL_OUT") or os.path.join(ROOT, "build", "ltcgfull")),
                        "game.map")


def cmd_snap(a):
    src, dst = os.path.abspath(a.src), os.path.abspath(a.dst)
    os.makedirs(os.path.join(dst, "obj"), exist_ok=True)
    n = 0
    for f in os.listdir(os.path.join(src, "obj")):
        s, d = os.path.join(src, "obj", f), os.path.join(dst, "obj", f)
        if os.path.exists(d):
            os.remove(d)
        if f.startswith("extra__"):
            shutil.copy2(s, d)        # recompiled by the relink: never a hardlink (cl would rewrite the source)
        else:
            os.link(s, d)
        n += 1
    for f, g in (("link1.log", "link1.log"), ("game.map", "game.map"), ("ltcgfull.json", "base.json")):
        shutil.copy2(os.path.join(src, f), os.path.join(dst, g))
    print(f"{dst}: {n} objects linked/copied; base {load_states(os.path.join(dst, 'base.json'))[0]}")


def export_data_src(ltcgfull):
    """ltcgfull.export_data() as the full run computes it. The full run reads the map of its FIRST link (no stand-in
    TUs); a snapshot only has the second link's map, where the stand-ins (and the valued g_k constants) are defined
    too, and exporting those through link.rsp measured 3055 -> 3004 on an unchanged config. So: only symbols whose
    map object is not a generated stand-in (`extra__standin_*`); the stand-ins export themselves by pragma."""
    import datadefs
    amap = datadefs.data_address_map()
    objof = ltcgfull.map_objects(os.path.join(ltcgfull.OUT, "game.map"))
    syms = {}
    for line in open(os.path.join(ltcgfull.OUT, "game.map"), errors="replace"):
        m = re.match(r"\s*000[2-9]:[0-9a-f]{8}\s+(\?([A-Za-z_][A-Za-z0-9_]*)(?:@[^@\s]+)*@@3\S*)\s", line)
        if m and m.group(2) in amap and not objof.get(m.group(1), "").startswith("extra__standin"):
            syms[m.group(1)] = amap[m.group(2)]
    taken = datadefs.exported_data(set(syms.values()))      # (q19x) as ltcgfull.export_data
    return sorted(f"{s},DATA" for s, va in syms.items() if va in taken)


def cmd_relink(a):
    out = os.environ.get("B3_LTCGFULL_OUT")
    if not out:
        sys.exit("set B3_LTCGFULL_OUT to a snapshot directory (escblame.py snap)")
    if os.path.abspath(out) == os.path.abspath(os.path.join(ROOT, "build", "ltcgfull")):
        sys.exit("refusing to relink the shared build/ltcgfull: snapshot it first")
    if a.deny:
        os.environ["DATADEFS_DENY_EXTRA"] = a.deny
    if a.escape:
        os.environ["DATADEFS_ESCAPE_EXTRA"] = a.escape
    if a.cpp_escape:
        os.environ["DATADEFS_CPP_ESCAPE_EXTRA"] = a.cpp_escape
    import ltcgfull
    # (esc697) the snapshot run's own object order (ltcgfull.json "order"; runs before esc697 have no key and were
    # path order unless made with --order addr: set B3_LTCGFULL_ORDER for those), so a null relink reproduces it
    order = None
    try:
        order = json.load(open(os.path.join(ltcgfull.OUT, "ltcgfull.json"))).get("order")
    except (OSError, ValueError):
        pass
    srcs = ltcgfull.ordered_sources(order)
    objs = [(s, ltcgfull._obj_path(s)) for s in srcs if os.path.exists(ltcgfull._obj_path(s))]
    extra = ltcgfull.data_standins(a.jobs, True)
    exports = ltcgfull.export_names(objs) + export_data_src(ltcgfull)
    ltcgfull.link(objs + extra, exports)
    import contextlib
    import io
    with contextlib.redirect_stdout(io.StringIO()):
        ltcgfull.compare_all(argparse.Namespace(show_diffs=False), objs, [])
    res = os.path.join(ltcgfull.OUT, f"lf_{a.tag}.json")
    shutil.copy2(os.path.join(ltcgfull.OUT, "ltcgfull.json"), res)
    base = a.base or os.path.join(ltcgfull.OUT, "base.json")
    nb, sb = load_states(base)
    nr, sr = load_states(res)
    g, l = cmp_states(sb, sr)
    print(f"relink {a.tag}: {nb} -> {nr}  +{len(g)} -{len(l)}  ({res})")
    print("  gained " + " ".join(hex(v) for v in g))
    print("  lost   " + " ".join(hex(v) for v in l))


def cmd_blame(a):
    mapf = a.map or default_map()
    gl = mapped_globals(mapf)
    byva = names_by_va(gl)
    if a.globals:
        cand = set(parse_vas(a.globals))
    else:
        ma, mb = a.modes
        cand = escape_set(gl.values(), {"DATADEFS_ESCAPE": ma}) - escape_set(gl.values(), {"DATADEFS_ESCAPE": mb})
        cand &= exported_actual(os.path.dirname(os.path.abspath(mapf)), gl)    # never the valued constants
    _na, sa = load_states(a.a)
    _nb, sb = load_states(a.b)
    gained, lost = cmp_states(sa, sb)
    owner = owner_index(sorted(set(gl.values())))
    game = Game()
    blame = collections.defaultdict(lambda: {"G": [], "L": []})
    for st, vas in (("G", gained), ("L", lost)):
        for va in vas:
            seen = game.refs(va, owner, cand)
            for w in seen or {0}:
                blame[w][st].append(va)
    taken = taken_set(cand)
    deny = deny_rows()
    print(f"{len(cand)} candidate globals; {len(gained)} gained, {len(lost)} lost")
    for w, d in sorted(blame.items(), key=lambda kv: (-len(kv[1]["G"]) + len(kv[1]["L"]), kv[0])):
        nm = ",".join(byva.get(w, ["(none)"]))
        tag = ("taken" if w in taken else "-") + (" deny" if w in deny else "")
        print(f"0x{w:08X} {nm[:34]:34s} {tag:10s} G{len(d['G'])} L{len(d['L'])}  "
              f"G=[{' '.join(hex(v) for v in d['G'])}] L=[{' '.join(hex(v) for v in d['L'])}]")
    if a.only_gain:
        ok = sorted(w for w, d in blame.items() if w and d["G"] and not d["L"])
        print("only-gain: " + ",".join(f"{w:#x}" for w in ok))


def cmd_cands(a):
    out = os.path.dirname(a.map) if a.map else os.path.dirname(default_map())
    mapf = a.map or default_map()
    lf = a.json or os.path.join(out, "ltcgfull.json")
    gl = mapped_globals(mapf)
    byva = names_by_va(gl)
    exported = exported_actual(out, gl)
    if a.denied:
        exported = set(gl.values()) & deny_rows()
    _n, st = load_states(lf)
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    hst = {int(v, 16): s for r in prog["files"].values() for v, s in (r.get("results") or {}).items()}
    want = [v for v, (_f, s) in st.items() if s != "MATCH" and (a.all or hst.get(v) == "MATCH")]
    owner = owner_index(sorted(set(gl.values())))
    game = Game()
    users = collections.defaultdict(list)
    for va in sorted(want):
        for w in game.refs(va, owner, exported):
            users[w].append(va)
    taken = taken_set(set(users))
    print(f"{len(want)} differing functions; {len(users)} {'denied' if a.denied else 'exported'} globals they read")
    for w in sorted(users, key=lambda w: (-len(users[w]), w)):
        print(f"0x{w:08X} {','.join(byva[w])[:34]:34s} {'taken' if w in taken else '-':6s} "
              f"n{len(users[w])} [{' '.join(hex(v) for v in users[w])}]")
    if a.deny_ok:
        print(",".join(f"{w:#x}" for w in sorted(users) if w not in taken))


def game_writers():
    """{global va: sorted writer function starts} over every game function: instructions whose memory operand is an
    absolute address (no base register) and is written (capstone access flag). Cached in build/escblame_writes.json."""
    cache = os.path.join(ROOT, "build", "escblame_writes.json")
    if os.path.exists(cache):
        return {int(k): v for k, v in json.load(open(cache)).items()}
    import capstone
    g = Game()
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    text_lo, text_hi = 0x11000, 0x2CC200
    out = collections.defaultdict(set)
    starts = [s for s in g.starts if text_lo <= s < text_hi]
    for i, st in enumerate(starts):
        end = starts[i + 1] if i + 1 < len(starts) else text_hi
        if end - st > 0x10000:
            continue
        for ins in md.disasm(g.x.read_va(st, end - st), st):
            for o in ins.operands:
                if o.type == capstone.x86.X86_OP_MEM and o.mem.base == 0 and o.mem.index == 0 \
                        and o.access & capstone.CS_AC_WRITE:
                    out[o.mem.disp & 0xFFFFFFFF].add(st)
    res = {k: sorted(v) for k, v in out.items()}
    json.dump({str(k): v for k, v in res.items()}, open(cache, "w"))
    return res


def src_function_vas():
    import glob
    import harness
    srcs = [s for s in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
            if not os.path.basename(s).startswith("_variant_")]
    return {int(v, 16) for v, _n in harness.find_targets(srcs)}


def cmd_writers(a):
    """Per global: the game functions that write it ([abs] stores), and how many of them are not in src/. A global
    whose every game writer is decompiled is modelled faithfully unescaped (LTCG sees all its stores); one written by
    undecompiled code (an opaque call in ltcgfull) may need the escape as a stand-in for those stores."""
    mapf = a.map or default_map()
    gl = mapped_globals(mapf)
    byva = names_by_va(gl)
    vas = set(parse_vas(a.globals)) if a.globals else set(gl.values())
    w = game_writers()
    src = src_function_vas()
    starts = sorted(set(gl.values()))
    owner = owner_index(starts)
    per = collections.defaultdict(set)
    for addr, fns in w.items():
        o = owner(addr, vas)
        if o is not None:
            per[o].update(fns)
    for v in sorted(vas):
        fns = sorted(per.get(v, ()))
        und = [f for f in fns if f not in src]
        print(f"0x{v:08X} {','.join(byva.get(v, ['?']))[:34]:34s} writers {len(fns):3d} undecompiled {len(und):3d} "
              f"[{' '.join(hex(f) for f in und[:12])}{' ...' if len(und) > 12 else ''}]")


def cmd_show(a):
    """harness-style diff of one function in $B3_LTCGFULL_OUT's last link (game.dll/game.map)."""
    import harness
    import ltcgfull
    from xbe import Xbe
    dll, mapf = os.path.join(ltcgfull.OUT, "game.dll"), os.path.join(ltcgfull.OUT, "game.map")
    va = int(a.va, 16)
    src = None
    lf = json.load(open(os.path.join(ltcgfull.OUT, "ltcgfull.json")))
    for f, r in lf["files"].items():
        if any(int(v, 16) == va for v in r):
            src = os.path.join(ROOT, f)
    name = next(n for v, n in harness.find_targets([src]) if int(v, 16) == va)
    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    cand = ltcgfull._pick(syms, ltcgfull.map_objects(mapf), name, src)
    sva = syms[cand[0]]
    orig = Xbe(repo_paths.orig("default.xbe"))
    starts = harness.original_function_starts()
    new_starts = sorted(set(syms.values()))
    o_end = next((f for f in starts if f > va), None)
    n_end = next((v for v in new_starts if v > sva), None)
    o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
    n = harness.func_insns(text[sva - tva:], sva, n_end)
    ok = harness.compare(o, n, (orig.base, orig.base + orig.hdr["size_image"]), (base, base + 0x1000000), True,
                         (base, base + 0x1000))
    print(f"{va:#x} {cand[0]}: {'MATCH' if ok else 'differs'}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("snap")
    p.add_argument("src")
    p.add_argument("dst")
    p = sub.add_parser("relink")
    p.add_argument("--deny", default="")
    p.add_argument("--escape", default="")
    p.add_argument("--cpp-escape", default="", help="export these .cpp-declared stand-ins (data_cppescape.csv rows)")
    p.add_argument("--tag", default="relink")
    p.add_argument("--base")
    p.add_argument("--jobs", type=int, default=6)
    p = sub.add_parser("blame")
    p.add_argument("a")
    p.add_argument("b")
    p.add_argument("--globals")
    p.add_argument("--modes", nargs=2, default=("default", "all"))
    p.add_argument("--map")
    p.add_argument("--only-gain", action="store_true", help="also print the globals referenced only by gains")
    p = sub.add_parser("cands")
    p.add_argument("--json")
    p.add_argument("--map")
    p.add_argument("--all", action="store_true")
    p.add_argument("--denied", action="store_true", help="the deny-list globals instead (reverse direction)")
    p.add_argument("--deny-ok", action="store_true")
    p = sub.add_parser("show")
    p.add_argument("va")
    p = sub.add_parser("writers")
    p.add_argument("--globals")
    p.add_argument("--map")
    a = ap.parse_args()
    {"snap": cmd_snap, "relink": cmd_relink, "blame": cmd_blame, "cands": cmd_cands, "show": cmd_show,
     "writers": cmd_writers}[a.cmd](a)


if __name__ == "__main__":
    main()
