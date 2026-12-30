"""(q37x) The float constants of .rdata's block of named constants (K) that our link reads from another place than the game, with the place in OUR source that has
to use the name.

    python -X utf8 tools/namedconsts.py SNAP [--out build/reports/namedconsts.tsv] [-v]

SNAP: a finished ltcgfull / relink folder (game.dll, game.map). The rule (docs/research/final-link.md "q37x"): LTCG keeps one address per float value for the whole
program, and the first function it GENERATES that reads the value decides. When that function reads a `const float` by name, every literal of the value uses the constant's
address; when it reads a literal, all use the float pool. So the function of the owner's file that needs the number must read it by the constant's NAME, and the constant
must have INTERNAL linkage (`const float krX = 0.1f;`): with an `extern const float` the same reads move loads in other functions (p576, q28x: about twenty).
Other files keep a literal, or a name defined as `extern __declspec(selectany) const float g_kADDR = V;`, which the linker drops.

A row: address, value, file, constant, its linkage, and per function of that file that reads the address in the game the lines of ours that hold the number.
`elsewhere`: no function of the owner's file reads it in the game; the readers' files are listed. Functions without callees left to generate come first, the last file
of the link line to the first, so a literal of the same value in a leaf function of a LATER file still wins over the name: the last column counts them.
Reads only."""
import argparse
import bisect
import collections
import glob
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import constalias  # noqa: E402
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, "build", "reports", "namedconsts.tsv")
NUMBER = re.compile(r"(?<![\w.])(\d+\.\d*(?:[eE][+-]?\d+)?|\d+[eE][+-]?\d+)f?(?![\w.])")
FUNCTION = re.compile(r"^// FUNCTION: 0x([0-9a-fA-F]+)")


def bits(x):
    try:
        return struct.unpack("<I", struct.pack("<f", x))[0]
    except OverflowError:
        return None


def functions(text):
    """[(va, first line, last line)] of the annotated functions of a source text, lines from 0; a function ends in front of the next annotation"""
    lines = text.split("\n")
    at = [(int(m.group(1), 16), i) for i, l in enumerate(lines) for m in [FUNCTION.match(l)] if m]
    return [(va, i, (at[k + 1][1] if k + 1 < len(at) else len(lines)) - 1) for k, (va, i) in enumerate(at)]


def holders(lines, first, last, value, name, value_at):
    """[(line number from 1, 'name' | 'number' | 'g_k')] of the lines that use the constant `name`, a literal of its value, or another constant's name of the same value"""
    out = []
    for i in range(first, last + 1):
        l = lines[i].split("//")[0]
        if re.search(r"\b%s\b" % re.escape(name), l):
            out.append((i + 1, "name"))
        elif any(bits(float(m.group(1))) == value for m in NUMBER.finditer(l)):
            out.append((i + 1, "number"))
        elif any(value_at(int(m.group(1), 16)) == value for m in re.finditer(r"\bg_k([0-9A-F]{6})\b", l)):
            out.append((i + 1, "g_k"))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("snap")
    ap.add_argument("--out", default=OUT)
    ap.add_argument("-v", action="store_true", help="print the source lines")
    a = ap.parse_args(argv)
    import relink
    import steerdata
    from xbe import Xbe
    snap = relink.snapshot_dir(a.snap)
    os.environ["B3_LTCGFULL_OUT"] = snap
    x = Xbe(repo_paths.orig("default.xbe"))
    text = x.section_bytes(".text")
    base = next(s["va"] for s in x.sections if s["name"] == ".text")

    def value_at(va):
        try:
            return struct.unpack("<I", x.read_va(va, 4))[0]
        except Exception:  # noqa: BLE001 - an address outside the image has no value
            return None
    sources, where = {}, {}
    for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        f = os.path.relpath(p, os.path.join(ROOT, "src")).replace("\\", "/")[:-4]
        t = constalias.expand(open(p, encoding="utf-8", errors="replace").read())       # kDegToRad -> g_k3A1248
        sources[f] = t.split("\n")
        for va, i, j in functions(t):
            where.setdefault(va, (f, i, j))
    order = sorted(where)
    rows, count = [], collections.Counter()
    for va, v in sorted(steerdata.wrong_values(snap)):
        c = steerdata.constant_at(va)
        value = value_at(va)
        sites, p = [], text.find(struct.pack("<I", va))
        while p >= 0:
            sites.append(base + p)
            p = text.find(struct.pack("<I", va), p + 1)
        readers = []
        for s in sites:
            k = bisect.bisect_right(order, s) - 1
            if k >= 0 and order[k] not in readers:
                readers.append(order[k])
        if not c:
            rows.append((va, v, "", "", "none", "no constant of ours", ""))
            count["no constant"] += 1
            continue
        f, name, kind = c
        mine = [r for r in readers if where[r][0] == f]
        got = []
        for r in mine:
            _f, i, j = where[r]
            h = holders(sources[f], i, j, value, name, value_at)
            got.append("0x%X: %s" % (r, " ".join("%d(%s)" % q for q in h) or "?"))
            if a.v:
                for n, how in h:
                    print("    %s:%d %s %s" % (f, n, how, sources[f][n - 1].strip()[:150]))
        state = "elsewhere" if not mine else "named" if any("(name)" in g for g in got) else "number"
        count[state] += 1
        others = collections.Counter(where[r][0] for r in readers if where[r][0] != f)
        rows.append((va, v, f, name, kind, state + "  " + "; ".join(got), " ".join("%s*%d" % q for q in others.most_common(8))))
    with open(a.out, "w", encoding="utf-8") as o:
        o.write("address\tvalue\tfile\tconstant\tlinkage\treaders in the file\treaders in other files\n")
        for r in rows:
            o.write("0x%X\t" % r[0] + "\t".join(map(str, r[1:])) + "\n")
            print("0x%X %-10s %-36s %-26s %-7s %s | %s" % (r[0], r[1], r[2], r[3], r[4], r[5][:150], r[6][:90]))
    print("%d values: %s -> %s" % (len(rows), ", ".join("%s %d" % q for q in count.items()), a.out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
