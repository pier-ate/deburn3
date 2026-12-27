"""(q37x) The named constants of each source file against the game's: block K of .rdata, file by file.

    python tools/krows.py SNAP [ROW|FILE ..] [--jobs 6] [--all] [--src]       # -> build/reports/krows.tsv; about 3 minutes for all files

SNAP: a finished ltcgfull / relink folder (its link.rsp names the objects). Each object is linked alone, so that its .rdata begins with its own named
constants (class tables, strings and float literals follow behind them); that run is compared, dword by dword, with the run of the same file in the
game (config/xcu/header_profiles.csv: row, const_va, const_end). Unlike a comparison of the two whole blocks a difference is charged to its file.
A file of ours without a row must have no constants at all. --src takes the present sources instead of the snapshot's objects (compiles them).
The names of our own constants are found by their values in the source (a value two constants have is named by its first)."""
import argparse
import collections
import concurrent.futures
import csv
import difflib
import os
import re
import struct
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, "build", "reports", "krows.tsv")


def tok(v):
    """a dword as a number: float if it looks like one"""
    if v in (0, 0x80000000):
        return "0" if not v else "-0"
    e = v >> 23 & 0xFF
    if 0x5C <= e <= 0xA0:
        return "%.7g" % struct.unpack("<f", struct.pack("<I", v))[0]
    return "x%x" % v if v > 9999 else "#%d" % v


def run_of(pe, symbols):
    """the dwords of .rdata in front of the first class table, string or literal; pointers into the image become P. pe: steerdata.Pe"""
    r = pe.rdata
    first = [v for v, n, _o in symbols if re.match(r"\?\?_[7C]|__real@|_D3D[A-Z]", n) and r[0] <= v < r[0] + r[1]]       # _D3D..: tables of <xtl.h>
    end = min(first + [r[0] + r[1]])
    return [v for v in struct.unpack("<%dI" % ((end - r[0]) // 4), pe.at(r[0], (end - r[0]) // 4 * 4))]


def compare(game, ours, image_game, image_ours):
    """[(tag, i1, i2, j1, j2)] of the differences; two pointers count as equal"""
    both = set(game) & set(ours)            # two blanks (0x200020) are in the range of the addresses

    def norm(l, im):
        return ["P" if im[0] <= v < im[1] and v not in both else v for v in l]
    a, b = norm(game, image_game), norm(ours, image_ours)
    return [o for o in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if o[0] != "equal"]


def make_fronts(d, flags):
    """{n: object with n dwords of constants}: stands in front, because the first object's tables and strings would lie in front of its constants, and
    gives the file behind it the start it has in the game (alignment)"""
    import xdk
    out = {}
    for n in (1, 2, 3, 4):
        p = os.path.join(d, "front%d.cpp" % n)
        with open(p, "w") as f:
            f.write("extern const int g_krowsFront[%d] = { %s };\n" % (n, ", ".join(["0x12345678"] * n)))
        xdk.run("cl", ["/nologo", "/c", *flags, p, "/Fo" + p[:-3] + "obj"], capture_output=True, text=True, timeout=60)
        out[n] = p[:-3] + "obj"
    return out


def link_alone(obj, d, front, skip):
    """(dwords of the object's own constants, image range), or an error text. front: an object with `skip` dwords"""
    import steerdata
    import xdk
    dll = os.path.join(d, os.path.basename(obj)[:-4] + ".dll")
    r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/LTCG", "/OPT:NOREF", "/FORCE", "/MAP:" + dll[:-3] + "map", "/OUT:" + dll, front, obj],
                capture_output=True, text=True, timeout=200)
    if not os.path.exists(dll):
        return "no link: " + (r.stdout + r.stderr)[-300:].replace("\n", " ")
    pe = steerdata.Pe(dll)
    b = pe.d
    e, = struct.unpack_from("<I", b, 0x3C)
    n, = struct.unpack_from("<H", b, e + 6)
    o, = struct.unpack_from("<H", b, e + 20)
    base, = struct.unpack_from("<I", b, e + 24 + 28)
    size, = struct.unpack_from("<I", b, e + 24 + 56)
    pe.rdata = next(((base + struct.unpack_from("<I", b, e + 24 + o + 40 * i + 12)[0], struct.unpack_from("<I", b, e + 24 + o + 40 * i + 8)[0]) for i in range(n)
                     if b[e + 24 + o + 40 * i:e + 24 + o + 40 * i + 8].rstrip(b"\0") == b".rdata"), None)
    out = (run_of(pe, steerdata.map_symbols(dll[:-3] + "map"))[skip:] if pe.rdata else [], (base, base + size))
    for x in (".dll", ".map", ".lib", ".exp"):
        if os.path.exists(dll[:-4] + x):
            os.remove(dll[:-4] + x)
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("snap")
    ap.add_argument("what", nargs="*")
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--all", action="store_true", help="print the files that agree, too")
    ap.add_argument("--src", action="store_true")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args(argv)
    import relink
    import steerdata
    from xbe import Xbe
    snap = relink.snapshot_dir(a.snap)
    os.environ["B3_LTCGFULL_OUT"] = snap
    import hdrlink
    hdrlink.follow(snap)
    import ltcgfull
    lines = [relink.rebase_line(l, snap) for l in open(os.path.join(snap, "link.rsp")).read().splitlines()]
    index = steerdata.link_index(lines)
    if a.src:                                       # files that came after the snapshot too
        for f in hdrlink.rows():
            if os.path.exists(os.path.join(ROOT, "src", f + ".cpp")):
                index.setdefault(f, None)
    files = [f for f in index if os.path.exists(os.path.join(ROOT, "src", f + ".cpp"))]
    row = {f: r for f, r in hdrlink.rows().items() if r}
    files.sort(key=lambda f: (float(row[f]["row"]) if f in row else 9999, f))          # 11.5: a file without constants between rows 11 and 12
    if a.what:
        files = [f for f in files if f in a.what or f in row and str(row[f]["row"]) in a.what]
    x = Xbe(repo_paths.orig("default.xbe"))
    d = tempfile.mkdtemp(prefix="krows_", dir=os.path.join(ROOT, "build"))
    import shlex
    front = make_fronts(d, shlex.split(ltcgfull.FLAGS))

    def one(f):
        o = lines[index[f]].strip().strip('"') if index[f] is not None else ""
        if a.src:
            o = os.path.join(d, f.replace("/", "__") + ".obj")
            src = os.path.join(ROOT, "src", f + ".cpp")
            import xdk
            ren = ["/D%s=%s%s" % (k, k, ltcgfull.OPAQUE_SUFFIX) for k in ltcgfull.opaque_consts(src)]
            r = xdk.run("cl", ["/nologo", "/c", *shlex.split(ltcgfull.FLAGS), "/D_XBOX", "/DNDEBUG", *ltcgfull.EXTRA_DEFINES, *ren, *hdrlink.cl_flags(src),
                               "/I" + os.path.join(ROOT, "include"), src, "/Fo" + o], capture_output=True, text=True, timeout=200)
            if r.returncode:
                return f, "no compile: " + (r.stdout + r.stderr)[-300:].replace("\n", " ")
        n = int(row[f]["const_va"], 16) // 4 % 4 or 4 if f in row and row[f]["const_va"] else 4
        q = f, link_alone(o, d, front[n], n)
        if a.src:
            os.remove(o)
        return q

    out, right, total = [], 0, collections.Counter()
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for f, q in ex.map(one, files):
            r = row.get(f)
            if isinstance(q, str):
                print("%-5s %-44s %s" % (r["row"] if r else "-", f, q))
                continue
            ours, image = q
            game = []
            if r and r["const_va"]:
                va, end = int(r["const_va"], 16), int(r["const_end"], 16)
                game = list(struct.unpack("<%dI" % ((end - va) // 4), x.read_va(va, end - va)))
            while ours and len(ours) > len(game) and ours[-1] == 0:         # alignment in front of what follows
                ours = ours[:-1]
            ops = compare(game, ours, (0x11000, 0x5B0000), image)
            if not ops:
                right += 1
                if not a.all:
                    continue
            print("%-5s %-44s game %4d ours %4d %s" % (r["row"] if r else "-", f, len(game), len(ours), "" if ops else "right"))
            for tag, i1, i2, j1, j2 in ops:
                g = " ".join(tok(v) for v in game[i1:i2])
                o = " ".join(tok(v) for v in ours[j1:j2])
                total["missing"] += i2 - i1
                total["too many"] += j2 - j1
                at = "0x%X" % (va + 4 * i1) if game else "-"
                out.append((r["row"] if r else "", f, at, i2 - i1, j2 - j1, g, o))
                print("      %-9s missing %3d: %-70s | too many %3d: %s" % (at, i2 - i1, g[:200], j2 - j1, o[:200]))
    for x in os.listdir(d):
        os.remove(os.path.join(d, x))
    os.rmdir(d)
    print("%d of %d files right; %d dwords missing, %d too many" % (right, len(files), total["missing"], total["too many"]))
    if not a.what:
        with open(a.out, "w", encoding="utf-8") as f:
            f.write("row\tfile\tgame\tmissing\ttoo_many\tgame_values\tour_values\n")
            for q in out:
                f.write("\t".join(map(str, q)) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
