#!/usr/bin/env python3
"""(f41d) XDK CIL-library members as explicit link inputs for the whole-program link.

    python tools/libmembers.py            # extract the configured members, print their paths
    python tools/libmembers.py --game-order [ltcgfull dir]   # the game's member order by address (symbols.csv
                                                             # names joined with the members of a ltcgfull map)

    python tools/libmembers.py --pulled <ltcgfull dir>       # members a finished link still pulled from the libraries

Why: with `d3d8ltcg.lib` / `xgraphicsltcg.lib` on the link line the linker pulls their CIL members while it resolves
references, in the order of first reference. The conventions LTCG gives the library's recursive cycle
D3D::BlockOnTime 0x351770 -> SetFence 0x351490 -> MakeRequestedSpace 0x3518E0 -> BlockOnTime then follow the CIL
MODULE ORDER (final-link.md "f41d"): the game's state (MakeRequestedSpace keeps stdcall with no pin, BlockOnTime
takes the time in EAX) appears exactly when d3d8ltcg's globals.obj is the last CIL module that matters: no game
object, xgraphicsltcg header.obj or xgmath.obj after it. The order of the modules in front of it is neutral.
Pulled from the libraries, header.obj / xgmath.obj land after globals.obj and BlockOnTime keeps stdcall.

config/ltcgfull_lib_members.txt lists `<lib> <member>` rows (member = the name `lib /list` prints): the code members
in the game's address order, globals.obj last. With $B3_LTCGFULL_LIB_MEMBERS=1 tools/ltcgfull.py and
tools/relink.py put the extracted objects, in that order, in front of the first library's line (the libraries stay
on the line for anything the list does not name; --pulled shows what that was).
Extracted objects are cached in build/libmembers/<lib>/ (same bytes every time: `lib /extract`).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
CONFIG = os.path.join(ROOT, "config", "ltcgfull_lib_members.txt")
CACHE = os.path.join(ROOT, "build", "libmembers")


def enabled():
    # default on since 2026-11-27 (build/ltcgfull_f42, 3542: the baseline); B3_LTCGFULL_LIB_MEMBERS=0 = the old
    # recipe (members pulled from the libraries), another baseline
    return os.environ.get("B3_LTCGFULL_LIB_MEMBERS", "1") == "1"


SWIZZLER = ("xgraphicsltcg.lib", r"obj\i386\swizzler.obj")


def libcmt_enabled():
    """(m9l) Default on: the rows of the list that XGSwizzleRect needs (libcmt's sehprolg.obj, a native object with
    __SEH_prolog / __SEH_epilog, and swizzler.obj) are linked and ltcgfull defines B3_LINK_LIBCMT, which turns the
    swizzle calls of LoadWaterTextures 0x40820 on. Without sehprolg.obj those calls end the link in LNK1000.
    B3_LTCGFULL_LIBCMT=0 = the recipe up to ltcgfull_i16, another baseline; also off when the member objects are off
    or when the list has no libcmt row."""
    return enabled() and any(lib.lower() == "libcmt.lib" for lib, _m in read_config())


def read_config(path=None):
    """[(lib file name, member name)] in file order (without the libcmt / swizzler rows if B3_LTCGFULL_LIBCMT=0)."""
    rows = []
    # $B3_LTCGFULL_LIB_MEMBERS_FILE: another list for experiments
    for ln in open(path or os.environ.get("B3_LTCGFULL_LIB_MEMBERS_FILE") or CONFIG, encoding="utf-8"):
        ln = ln.split("#", 1)[0].strip()
        if ln:
            lib, member = ln.split(None, 1)
            rows.append((lib, member.strip()))
    if os.environ.get("B3_LTCGFULL_LIBCMT", "1") == "0":
        rows = [r for r in rows if r[0].lower() != "libcmt.lib" and r != SWIZZLER]
    return rows


def obj_name(member):
    """Cache file name of a member: its path with separators flattened (xgraphicsltcg has two debug.obj)."""
    return re.sub(r"[\\/:]+", "__", member)


def lib_path(lib):
    p = repo_paths.sdk("xdk5849", "XDK", "xbox", "lib", lib)
    if not os.path.exists(p):
        raise FileNotFoundError(p)
    return p


def extract(rows=None, cache=None):
    """Extract the configured members (cached); {lib lower: [object paths in config order]}."""
    import xdk
    rows = read_config() if rows is None else rows
    cache = cache or CACHE
    out = {}
    for lib, member in rows:
        d = os.path.join(cache, os.path.splitext(lib)[0])
        os.makedirs(d, exist_ok=True)
        o = os.path.join(d, obj_name(member))
        if not os.path.exists(o):
            r = xdk.run("lib", ["/nologo", "/extract:" + member, "/out:" + o, lib_path(lib)],
                        capture_output=True, text=True)
            if not os.path.exists(o):
                raise RuntimeError("lib /extract %s %s failed:\n%s%s" % (lib, member, r.stdout, r.stderr))
        out.setdefault(lib.lower(), []).append(o)
        out.setdefault("*", []).append(o)       # every member in config order (expand_lines)
    return out


def is_member_line(line):
    # any checkout's build/libmembers/ cache, not only this one's: a snapshot linked in another worktree (e.g. a
    # clean-HEAD run) names its own copies, and a relink must not add a second set (f42b: LNK1179 in xgmath.obj)
    p = os.path.normcase(line.strip().strip('"')).replace("\\", "/")
    return "/build/libmembers/" in p or p.startswith("build/libmembers/")


def expand_lines(lines, objs_by_lib):
    """link.rsp `lines` with ALL configured member objects, in the config's order, inserted in front of the first
    configured library's line (one block: the config's order is the CIL module order, and d3d8ltcg's globals.obj
    must be the last CIL module of the link). Lines that already name extracted members are dropped first, so
    the function is idempotent; an empty `objs_by_lib` only removes them."""
    res, done = [], False
    for ln in lines:
        if is_member_line(ln):
            continue
        key = ln.strip().strip('"').replace("\\", "/").rsplit("/", 1)[-1].lower()
        if not done and key in objs_by_lib:
            res += ['"%s"' % o for o in objs_by_lib["*"]]
            done = True
        res.append(ln)
    return res


def pulled(mapf, rows=None):
    """CIL-library members of the configured libraries that the link still pulled from the library itself
    (`lib:member.obj` in the map's function rows): with the explicit members in place there should be none; one
    that defines code lands after globals.obj and can flip the D3D conventions again (final-link.md "f41d")."""
    libs = {os.path.splitext(lib)[0].lower() for lib, _m in (read_config() if rows is None else rows)}
    out = set()
    for ln in open(mapf, errors="replace"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+\S+\s+[0-9a-f]{8} f\s+(?:i\s+)?(\S+):(\S+)", ln)
        if m and m.group(1).lower() in libs:
            out.add(m.group(1) + ":" + m.group(2))
    return sorted(out)


def game_order(snap):
    """[(lib:member, first game address, named functions)] from symbols.csv names x the members of snap/game.map."""
    import csv
    mem = {}
    for ln in open(os.path.join(snap, "game.map"), errors="replace"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) f\s+(?:i\s+)?(\S+)", ln)
        if not m or ":" not in m.group(3):
            continue
        dec = m.group(1)
        names = {re.split("@", dec.lstrip("_@?"))[0]}
        mm = re.match(r"\?(\w+)@(\w+)@@", dec)
        if mm:
            names |= {mm.group(2) + "::" + mm.group(1), mm.group(2) + "_" + mm.group(1)}
        for n in names:
            mem.setdefault(n, set()).add(m.group(3))
    rows = []
    for r in csv.reader(open(os.path.join(ROOT, "config", "symbols.csv"), errors="replace")):
        if len(r) >= 3 and r[0].startswith("0x") and r[2] == "func" and len(mem.get(r[1], ())) == 1:
            rows.append((int(r[0], 16), list(mem[r[1]])[0]))
    seq = []
    for a, m in sorted(rows):
        if not seq or seq[-1][0] != m:
            seq.append([m, a, 0])
        seq[-1][2] += 1
    return seq


def main():
    a = sys.argv[1:]
    if a and a[0] == "--game-order":
        snap = a[1] if len(a) > 1 else os.environ.get("B3_LTCGFULL_OUT") or os.path.join(ROOT, "build", "ltcgfull")
        for m, addr, n in game_order(snap):
            print("%-36s 0x%X  %d" % (m, addr, n))
        return 0
    if a and a[0] == "--pulled":
        for m in pulled(os.path.join(a[1], "game.map")):
            print(m)
        return 0
    for o in extract().get("*", []):
        print(o)
    return 0


if __name__ == "__main__":
    sys.exit(main())
