"""(q23x) Does the final link's data step (tools/finaldata.py) keep every constant's value?

    python tools/redirvalues.py LINKDIR [LINKDIR ..] [-v]      # exit 1 when an instruction reads another number after the step than before
    python tools/redirvalues.py LINKDIR --repair               # put our own address back there (finallink.py does it by itself after the step)

The step points our code at the original's copy of each constant (default.unplaced.exe -> default.exe). A window that is too long, or a run of a file's
statics that is shifted against the game's, sends a read to a neighbour with another value, and the rebuilt XBE computes with a wrong number.
finaldiff.py masks data addresses and does not show it. This compares, for every relocated address the step has changed, what lies at the old and at the
new address in the same image. Counted are operands that read a constant (both places in .rdata, `movss xmm0, [abs]`). With -v also: an address that is
merely taken (the end of a table, a table minus one element: the value there means nothing), and variables whose start value in the file differs (the
game's may be filled by a start-up function; tools/xcuvals.py compares those). Read-only, a few seconds. Tests: tools/test_redirvalues.py."""
import argparse
import bisect
import collections
import csv
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import finaldata  # noqa: E402


def text_end(b, wide):
    """the string at the start of b with its terminator"""
    n = 2 if wide else 1
    for k in range(0, len(b) - n + 1, n):
        if b[k:k + n] == b"\0" * n:
            return b[:k + n]
    return b


def same(a, b, kind="", wide=False):
    """equal as far as a reader looks: strings up to their end, everything else one dword"""
    if kind == "string":
        return text_end(a, wide) == text_end(b, wide)
    return a[:4] == b[:4]


def reads_place(ins, v):
    """the instruction has [v] itself as an operand, without a register in the address"""
    import capstone
    return any(o.type == capstone.x86.X86_OP_MEM and not o.mem.base and not o.mem.index and o.mem.disp & 0xFFFFFFFF == v for o in ins.operands) \
        and ins.mnemonic != "lea"


def changed_sites(before, after):
    """[(file offset, old address, new address)]"""
    out = []
    for fo in before.highlow_sites():
        v, t = struct.unpack_from("<I", before.d, fo)[0], struct.unpack_from("<I", after.d, fo)[0]
        if v != t:
            out.append((fo, v, t))
    return out


def check(d, at_sites=None):
    """-> (number of sites changed, {(old, new): [functions that read the constant]}, the same for addresses taken, the same for variables); at_sites: a
    list that gets (file offset, old address) of each wrong read"""
    import capstone
    before, after = finaldata.Pe(os.path.join(d, finaldata.UNPLACED)), finaldata.Pe(os.path.join(d, "default.exe"))
    rows = sorted((int(r["ours"], 16), int(r["ours"], 16) + int(r["size"] or 0), r["kind"], r["symbol"]) for r in
                  csv.DictReader(open(os.path.join(d, "data_redirects.csv"))) if r["orig"] and r["kind"] == "string")
    starts = [r[0] for r in rows]
    funcs = sorted((a, s) for a, s, f, _o in finaldata.read_map(os.path.join(d, "default.map")) if f)
    at = [a for a, _ in funcs]
    sites = changed_sites(before, after)
    pointers = {fo for fo, _v, _t in sites}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    reads, taken, started = collections.defaultdict(list), collections.defaultdict(list), collections.defaultdict(list)
    ro = next((srva + before.base, srva + before.base + rsize) for n, _vs, srva, rsize, _raw in before.secs if n == ".rdata")
    for fo, v, t in sites:
        a, b = after.read(v, 64), after.read(t, 64)
        i = bisect.bisect_right(starts, v) - 1
        s = rows[i] if i >= 0 and v < rows[i][1] else None
        if not a or not b or before.foff(v - before.base) in pointers or same(a, b, s and s[2], bool(s) and s[3].startswith("??_C@_1")):
            continue
        sec = next(((srva + before.base, raw) for _n, _vs, srva, rsize, raw in before.secs if raw <= fo < raw + rsize), None)
        va = sec[0] + fo - sec[1] if sec else 0
        i = bisect.bisect_right(at, va) - 1
        name, hit = "data", None
        if i >= 0 and va - at[i] < 0x8000:
            name = funcs[i][1]
            hit = next((q for q in md.disasm(before.read(at[i], va - at[i] + 16) or b"", at[i]) if q.address <= va < q.address + q.size), None)
        const = ro[0] <= v < ro[1] and ro[0] <= t < ro[1]
        m = taken if not (hit and reads_place(hit, v)) else reads if const else started
        m[v, t].append(name)
        if m is reads and at_sites is not None:
            at_sites.append((fo, v))
    return len(sites), reads, taken, started


def repair(d):
    """Put our own address back where a read would get another value (default.exe only; the caller rebuilds the XBE). -> number of reads"""
    back = []
    check(d, back)
    p = os.path.join(d, "default.exe")
    b = bytearray(open(p, "rb").read())
    for fo, v in back:
        struct.pack_into("<I", b, fo, v)
    if back:
        open(p, "wb").write(b)
    return len(back)


def show(x):
    b = x[:4]
    f = struct.unpack("<f", b)[0]
    return "%s (%.6g)" % (b[::-1].hex(), f)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dirs", nargs="+")
    ap.add_argument("-v", action="store_true", help="list the places whose address is only taken, too")
    ap.add_argument("--repair", action="store_true", help="put our own address back at the wrong reads and build the XBE again (a link of your own only)")
    a = ap.parse_args(argv)
    rc = 0
    for d in a.dirs:
        if a.repair:
            import finallink
            import repo_paths
            from xbe import Xbe
            print("%s: %d reads put back to our own constant" % (d, repair(d)))
            finallink.build_xbe(Xbe(repo_paths.orig("default.xbe")), os.path.abspath(d))
        n, reads, taken, started = check(d)
        pe = finaldata.Pe(os.path.join(d, "default.exe"))
        print("%s: %d addresses changed by the data step; %d reads of %d constants get another value (%d addresses taken of places with other contents, %d reads of "
              "variables with another start value)" % (d, n, sum(map(len, reads.values())), len(reads), sum(map(len, taken.values())), sum(map(len, started.values()))))
        for title, m in (("read", reads), ("address", taken if a.v else {}), ("start", started if a.v else {})):
            for (v, t), who in sorted(m.items(), key=lambda q: -len(q[1]))[:40]:
                print("  %-7s %#x %s -> %#x %s  %d x: %s" % (title, v, show(pe.read(v, 4)), t, show(pe.read(t, 4)), len(who), " ".join(sorted(set(who)))[:110]))
        rc |= bool(reads)
    return rc


if __name__ == "__main__":
    sys.exit(main())
