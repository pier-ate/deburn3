"""(q3x) The values the matching functions READ in a finished whole-program link, game against ours: 4 bytes at every data memory
operand, after the start-up code of both ran (in the emulator of xcuvals.py). No compile, no link, ~1 min.

usage: python tools/linkvals.py [DIR] [--place] [--all] [--out F]
           DIR = a finished ltcgfull directory (default: the newest, as addrcheck.py)
           --place  also the operands whose value is right but whose place in our object does not fit the object's address
           --all    also the rows config/linkvals_ignore.txt explains

xcuvals.py compares DEFINITIONS, one file at a time. It cannot see a read past the end of an object (g_onlineRowTexts[11 + col]
with 11 elements), a read through the wrong neighbour (g_feTune over the game's layout), a name nobody defines or a pointer to it.
Here all of them show, because the function's own operand is followed.

Rows (build/reports/linkvals.tsv): VALUE another value, ZERO ours is zero, ULP the last bits, PLACE; then the game's address and
name, our symbol + offset, its object file, both values, the number of reads, the first functions. Pointers on both sides are skipped.
config/linkvals_ignore.txt: `0x<game address>[-0x<end>] ..  # reason`. Known harmless kinds: a table indexed from 1 or up to its end
(the operand is the address before / behind it), a byte read next to another object. Exit code 1 if a row remains.
"""
import argparse
import collections
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import addrcheck  # noqa: E402
import dataaddr  # noqa: E402
import xcuvals  # noqa: E402

IGNORE = os.path.join(xcuvals.ROOT, "config", "linkvals_ignore.txt")


def load_ignore(lines):
    """[(first address, end)] of the allow list; a reason is required."""
    out = []
    for i, line in enumerate(lines):
        words, _, reason = line.partition("#")
        if words.split() and not reason.strip():
            sys.exit("linkvals_ignore.txt:%d: a row needs a reason" % (i + 1))
        for w in words.split():
            a, _, b = w.partition("-")
            out.append((int(a, 16), int(b, 16) if b else int(a, 16) + 1))
    return out


def verdict(g, u, ours):
    """None or VALUE / ZERO / ULP for the four bytes of the game and ours; ours(n) = n is an address of our image."""
    if g == u:
        return None
    gi, ui = struct.unpack("<I", g)[0], struct.unpack("<I", u)[0]
    if ours(ui) and 0x11000 <= gi < 0x800000:
        return None                                 # a pointer on both sides: addrcheck.py's work
    return "ZERO" if not ui else "ULP" if xcuvals.ulps(g, u) <= 4 else "VALUE"


def scan(directory, place):
    whole = addrcheck.Link.operands
    addrcheck.Link.operands = lambda self, va: [o for o in whole(self, va) if o.mem]        # reads and writes, not addresses
    A = dataaddr.Addresses(directory)
    ln, n, rows = A.ln, 0, []
    for q in sorted(A.pairs):
        ss = A.below(q)
        s = ss[0] if ss else None
        off = q - s.q if s else 0
        dec = next((A.names.exp[x.ident] for x in ss if x.ident and A.names.exp.get(x.ident)), None)
        for p, k in A.pairs[q].items():
            if p < 0x36B7C0:
                continue
            n += 1
            g, u = bytes(ln.gmem[p:p + 4]), ln.value(q, 4) or b"\0\0\0\0"
            kind = verdict(g, u, ln.is_ours) or ("PLACE" if place and dec and dec + off != p else None)
            if kind:
                rows.append((kind, "%#x" % p, A.names.data(p), "%s+%#x" % (s.name if s else "?", off), s.obj if s else "",
                             xcuvals.show(g), xcuvals.show(u), "%d x" % k, ",".join("%#x" % f for f in sorted(A.fns[q])[:4])))
    return n, sorted(rows)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir", nargs="?")
    ap.add_argument("--place", action="store_true")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--out", default=os.path.join(xcuvals.ROOT, "build", "reports", "linkvals.tsv"))
    a = ap.parse_args()
    n, rows = scan(a.dir, a.place)
    known = load_ignore(xcuvals.read_lines(IGNORE) if os.path.exists(IGNORE) else [])
    left = [r for r in rows if a.all or not any(x <= int(r[1], 16) < y for x, y in known)]
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("class\tgame\tgame_name\tours\tobject\tgame_value\tour_value\treads\tfunctions\n")
        for r in left:
            fh.write("\t".join(map(str, r)) + "\n")
    for r in left[:60]:
        print("  " + "  ".join(map(str, r)))
    print("linkvals: %d operands; %s; %d explained" % (n, dict(collections.Counter(r[0] for r in left)), len(rows) - len(left)))
    return 1 if left else 0


if __name__ == "__main__":
    sys.exit(main())
