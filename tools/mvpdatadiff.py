"""Audit the data the MVP link (tools/mvplink.py) carries over from the original XBE: which dwords differ, and why.

usage: python tools/mvpdatadiff.py [--link DIR] [--regions rdata,data] [--list N] [--csv OUT] [--all-a]

mvplink copies the original .rdata (minus the IAT) and .data into two relocatable blobs (and RenderWare / EA / XHV
code into code blobs). Every relocation site build/map/relocs.csv lists inside them is rewritten: relocated against
_d_/_f_<va> or a library/src symbol, zeroed (targets in the .CRT$XCU bodies), or kept raw (the keep rules in
Blobs.build). relocs.csv rates every in-image value as a pointer candidate, so data that only looks like an address
(vertex-shader microcode, round 36) gets rewritten too. This tool finds such damage by comparing the linked image
with the original, dword by dword, translating addresses with the link's map (a blob's symbol _d_<va> at our VA V
gives the blob's displacement V - va).

Each differing dword (aligned, or the 4 bytes of an unaligned relocation site) gets one class:
  a  relocated: the site is a relocation in the blob .obj and our value is the symbol's address + addend, i.e. the
     original pointer to S+off now points at our S+off. Sub-kinds: blob (target inside a blob, checked by address),
     lib/src/alias (resolved by the linker to a library or src definition), trap (a trap stub), zero (zero-fill data).
  b  zeroed: the original dword is non-zero, ours is 0 and the site is not a relocation (dropped_init: the original
     value points into the .CRT$XCU initialiser bodies 0x25757B-0x2CC200, whose copy is dropped).
  c  relocated, but the original value is not a plausible pointer by context (see suspect()): inside a VS program,
     in a run of floats, inside a pixel-shader definition, a misaligned data target, a mid-instruction code target,
     a value whose neighbours are the same kind of small integer, etc. These are the candidates for real corruption.
  d  other: a difference with no relocation behind it (e.g. a reloc whose result doesn't match its symbol). Sites
     the dropped static initialisers store to (xcu_store_sites) whose value equals xcu_snapshot.bin are counted as
     class x (explained), not d.
Prints counts per class and region, then lists b (grouped by reason), c and d with the containing symbol from
config/symbols.csv (original VA) and the link map (our VA). --csv writes every classified row. --all-a also lists a.

Rule this exists for (docs/research/mvp-link.md, Rounds 36 and 39): in the MVP link, a render or logic bug that
survives every state comparison may be data, not code. Run this after changing any keep/relocate rule in mvplink.
Read-only: it never changes the link.
"""
import argparse
import bisect
import csv
import math
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import mvplink  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = mvplink.ROOT


# ------------------------------------------------------------------ inputs

class Image:
    """Virtual image of an XBE: bytes by VA, zero beyond each section's raw size."""

    def __init__(self, x):
        self.base = x.base
        end = max(s["va"] + s["vsize"] for s in x.sections)
        self.mem = bytearray(end - x.base)
        for s in x.sections:
            raw = x.d[s["raw"]:s["raw"] + min(s["rsize"], s["vsize"])]
            self.mem[s["va"] - x.base:s["va"] - x.base + len(raw)] = raw

    @classmethod
    def from_pe(cls, path):
        """The linked PE (default.exe): its VAs are the map's (imagebld lays the XBE sections out anew)."""
        d = open(path, "rb").read()
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
        self = cls.__new__(cls)
        self.base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
        secs = [struct.unpack_from("<IIII", d, pe + 24 + opt + 40 * k + 8) for k in range(nsec)]
        self.mem = bytearray(max(rva + max(vs, rs) for vs, rva, rs, raw in secs))
        for vs, rva, rs, raw in secs:
            self.mem[rva:rva + rs] = d[raw:raw + rs]
        return self

    def u32(self, va):
        o = va - self.base
        if o < 0 or o + 4 > len(self.mem):
            return None
        return struct.unpack_from("<I", self.mem, o)[0]


def read_map(path):
    """name -> (our va, obj); sorted [(va, name, obj)] for containing-symbol lookup."""
    rx = re.compile(r"^\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)\s*$")
    by_name, rows = {}, []
    for line in open(path, encoding="latin1"):
        m = rx.match(line)
        if m:
            va = int(m.group(2), 16)
            by_name.setdefault(m.group(1), (va, m.group(3)))
            rows.append((va, m.group(1), m.group(3)))
    rows.sort()
    return by_name, rows


def read_coff_relocs(path):
    """(section offset -> (type, symbol name)) of a one-section COFF written by tools/coff.py."""
    d = open(path, "rb").read()
    nsec, symptr, nsym = struct.unpack_from("<H", d, 2)[0], *struct.unpack_from("<II", d, 8)
    strtab = symptr + nsym * 18

    def symname(i):
        raw = d[symptr + i * 18:symptr + i * 18 + 8]
        if raw[:4] == b"\0\0\0\0":
            o = strtab + struct.unpack_from("<I", raw, 4)[0]
            return d[o:d.index(b"\0", o)].decode("latin1")
        return raw.rstrip(b"\0").decode("latin1")
    out = {}
    for k in range(nsec):
        sh = 20 + k * 40
        prel, nrel = struct.unpack_from("<I", d, sh + 24)[0], struct.unpack_from("<H", d, sh + 32)[0]
        for j in range(nrel):
            off, si, typ = struct.unpack_from("<IIH", d, prel + j * 10)
            out[off] = (typ, symname(si))
    return out


def load_symbols():
    """original va -> name from config/symbols.csv (sorted list for containing lookup)."""
    rows = []
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8")):
        try:
            rows.append((int(r["va"], 16), r["name"]))
        except (KeyError, ValueError):
            pass
    rows.sort()
    return rows


def containing(rows, va, limit=0x10000):
    i = bisect.bisect_right(rows, (va, "￿")) - 1
    if i < 0 or va - rows[i][0] > limit:
        return "?"
    return f"{rows[i][1]}+{va - rows[i][0]:#x}" if va != rows[i][0] else rows[i][1]


# ------------------------------------------------------------------ context: is the original value a pointer?

def is_float_like(w):
    """A normal float of moderate magnitude (1e-6 .. 1e7) or 0.0 / 1.0-style: never an in-image address
    (those are denormals: exponent 0)."""
    if w == 0:
        return True
    e = (w >> 23) & 0xFF
    return 107 <= e <= 150


class Context:
    def __init__(self, x, img, blobs):
        self.x, self.img, self.blobs = x, img, blobs
        self.funcs = sorted(blobs.funcs)
        self.fset = blobs.funcs
        self.vs = blobs.vs_microcode_sites()
        self.ps = ps_def_sites(img, x)

    def suspect(self, site, o, relsites=frozenset()):
        """Reason the original dword o at site is probably not a pointer, or ''. relsites: the blob's
        relocated sites."""
        if site in self.vs:
            return "vs-microcode"
        if site in self.ps:
            return "ps-definition"
        u = self.img.u32
        nb = [u(site + k) for k in (-8, -4, 4, 8)]
        nb = [w for w in nb if w is not None]
        if sum(is_float_like(w) and w != 0 for w in nb) >= 3:
            return "float-run"
        sec = self.blobs.section_of(o)
        if sec in (".rdata", ".data") and o % 4:
            b = self.img.mem[o - self.img.base - 1:o - self.img.base + 1]
            if not (b[0] == 0 and 0x20 <= b[1] < 0x7F):
                return "misaligned-data-target"
        if sec == ".text" and o not in self.fset:
            # a data pointer into code that isn't a function start: only plausible for code blobs' own tables
            return "mid-code-target"
        # both adjacent dwords share the high half but are not relocated themselves (an integer run: NV2A method
        # words 0x0004xxxx); a run of relocated neighbours is a pointer table (library vtables 0x36C0F0)
        adj = [(site + k, u(site + k)) for k in (-4, 4)]
        if sec in (".text", ".rdata", ".data") and all(w and w >> 16 == o >> 16 and s not in relsites for s, w in adj):
            return "same-high-word-neighbours"
        return ""


def ps_def_sites(img, x):
    """Dwords of D3DPIXELSHADERDEF structures (0xF0 bytes) in .rdata/.data, found by their fixed shape:
    PSCombinerCount at +0xC4 is 0x000X01Y? (count 1..8 in the low byte, flags in bits 8/16) and the PSRGBOutputs /
    PSAlphaOutputs of unused stages are zero. Conservative: only structures whose combiner count and output
    words are consistent. Returns a set of dword VAs."""
    out = set()
    for s in x.sections:
        if s["name"] not in (".rdata", ".data"):
            continue
        for va in range(s["va"], s["va"] + s["rsize"] - 0xF0, 4):
            cc = img.u32(va + 0xC4)
            if cc is None or cc & ~0x00011107 or not 1 <= cc & 0xF <= 8:
                continue
            n = cc & 0xF
            rgbo = [img.u32(va + 0xA4 + 4 * i) for i in range(8)]
            alo = [img.u32(va + 0x60 + 4 * i) for i in range(8)]
            if any(rgbo[i] for i in range(n, 8)) or any(alo[i] for i in range(n, 8)):
                continue
            if not any(rgbo[:n]):
                continue
            # PSTextureModes +0xC8: four 5-bit modes; the rest of the dword is zero
            if img.u32(va + 0xC8) >> 20:
                continue
            out.update(range(va, va + 0xF0, 4))
    return out


# ------------------------------------------------------------------ audit

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--link", default=os.path.join(ROOT, "build", "mvp"), help="mvplink output directory")
    ap.add_argument("--regions", default="rdata,data", help="blob regions to audit (rdata,data,code_*; 'all')")
    ap.add_argument("--list", type=int, default=60, help="rows to list per class/reason")
    ap.add_argument("--csv", default=None, help="write every classified dword here")
    ap.add_argument("--all-a", action="store_true", help="also list class a")
    a = ap.parse_args()

    x = Xbe(repo_paths.orig("default.xbe"))
    ox = Image(x)
    oy = Image.from_pe(os.path.join(a.link, "default.exe"))
    by_name, maprows = read_map(os.path.join(a.link, "default.map"))
    syms = load_symbols()
    blobs = mvplink.Blobs(x)
    ctx = Context(x, ox, blobs)
    mvplink.OUT = a.link
    snap_path = mvplink.xcu_snapshot_path()
    snap = open(snap_path, "rb").read() if os.path.exists(snap_path) else b""
    da = x.section(".data")
    xcu_sites = blobs.xcu_store_sites() if snap else set()

    # blob displacement: any _d_/_f_ symbol the map attributes to the blob's object
    delta = {}
    for name, (va, obj) in by_name.items():
        m = re.fullmatch(r"_[df]_([0-9a-f]{8})", name)
        if m and obj.endswith(".obj") and obj[:-4] in {r["name"] for r in blobs.regions}:
            delta.setdefault(obj[:-4], va - int(m.group(1), 16))
    regions = [r for r in blobs.regions if a.regions == "all" or r["name"] in a.regions.split(",")]

    def our_va(va):
        r = blobs.region_of(va, end_ok=True)
        return va + delta[r["name"]] if r is not None and r["name"] in delta else None

    def our_sym(v):
        if v is None:
            return "?", "?"
        i = bisect.bisect_right(maprows, (v, "￿")) - 1
        if i < 0:
            return "?", "?"
        va, name, obj = maprows[i]
        return (name if v == va else f"{name}+{v - va:#x}"), obj

    rows = []
    for r in regions:
        if r["name"] not in delta:
            print(f"{r['name']}: no blob symbol in the map, skipped")
            continue
        base = r["start"] - r["start"] % r["align"]
        relocs = {base + off: v for off, v in
                  read_coff_relocs(os.path.join(a.link, "blobs", f"{r['name']}.obj")).items()}
        rsites = sorted(relocs)
        done = set()
        start = r["start"] - r["start"] % 4
        for va in range(start, r["end"] - 3, 4):
            o, v = ox.u32(va), oy.u32(our_va(va))
            if o == v:
                continue
            # an unaligned relocation site overlapping this dword decides it
            i = bisect.bisect_left(rsites, va - 3)
            site = next((s for s in rsites[i:i + 3] if s < va + 4), None)
            if site is None:
                site = va
            if site in done:
                continue
            done.add(site)
            o, v = ox.u32(site), oy.u32(our_va(site))
            if o == v:
                continue
            row = dict(region=r["name"], site=site, ours=our_va(site), orig=o, val=v, cls="d", kind="",
                       why="", osym=containing(syms, site))
            if site in relocs:
                typ, name = relocs[site]
                m = re.fullmatch(r"_[df]_([0-9a-f]{8})", name)
                addend = struct.unpack_from("<I", blobs_data(a.link, r, site, base), 0)[0]
                if m and blobs.region_of(int(m.group(1), 16), end_ok=True) is not None:
                    exp = our_va(int(m.group(1), 16))
                    want = (exp + addend) & 0xFFFFFFFF if typ == 6 else None
                    row["kind"] = "blob"
                else:
                    tv = by_name.get(name)
                    want = (tv[0] + addend) & 0xFFFFFFFF if tv and typ == 6 else None
                    s, obj = our_sym(v)
                    row["kind"] = ("trap" if obj == "mvp_stubs.obj" and "MvpZero" not in s else
                                   "zero" if "zero" in obj.lower() else "lib" if ":" in obj else "src/alias")
                if typ != 6:      # REL32 in a data blob would be odd; compare as relative
                    want = v
                row["target"] = name
                if o == 0 and site in xcu_sites:
                    row["cls"], row["why"] = "x", "xcu-pointer"   # Blobs.xcu_overlay: a pointer the initialiser stored
                elif want is None or v == want:
                    why = ctx.suspect(site, o, relocs)
                    row["cls"], row["why"] = ("c", why) if why else ("a", "")
                else:
                    row["cls"], row["why"] = "d", f"reloc {name}+{addend:#x}: expected {want:#x}"
            elif v == 0 and o:
                row["cls"] = "b"
                row["why"] = ("dropped_init" if mvplink.INIT[0] <= o < mvplink.INIT[1] else "zeroed")
            elif site in xcu_sites and snap and site - da["va"] + 4 <= len(snap) and \
                    struct.unpack_from("<I", snap, site - da["va"])[0] == v:
                row["cls"], row["why"] = "x", "xcu-snapshot"
            else:
                row["why"] = "xcu-site" if site in xcu_sites else "no reloc"
            row["nsym"] = our_sym(v)[0] if v else ""
            rows.append(row)
        # class e: relocs.csv candidates kept raw whose value points into the game data blobs. Raw, such a pointer
        # aims at the original address, which in our image is something else (the blobs moved). Expected for the
        # integers the keep rules exist for; a real pointer here is corruption that the value diff can't see.
        kept = load_kept_raw(a.link)
        for site, typ, tgt, kind, conf in blobs.relocs:
            if blobs.region_of(site) is not r or site in relocs or not mvplink.GAME_DATA[0] <= tgt < mvplink.GAME_DATA[1]:
                continue
            if ox.u32(site) != oy.u32(our_va(site)):
                continue
            why = kept.get(site) or ("low" if conf == "low" else "high-kept")
            if why == "low":
                bs = [(tgt >> k) & 0xFF for k in (0, 8, 16, 24)]
                if all(b == 0 or 0x20 <= b < 0x7F for b in bs) and sum(b != 0 for b in bs) >= 2:
                    why = "low-text"            # ASCII / UTF-16 bytes ("Ti" 0x00690054)
                else:
                    why = "low-aligned" if tgt % 4 == 0 else "low-misaligned"
            rows.append(dict(region=r["name"], site=site, ours=our_va(site), orig=ox.u32(site), val=oy.u32(our_va(site)),
                             cls="e", kind=kind, why=why, osym=containing(syms, site), nsym="",
                             target=containing(syms, tgt, 0x1000)))

    # ---- report
    classes = "abcdxe"
    regs = sorted({r["region"] for r in rows})
    print(f"link {a.link}: {len(rows)} differing sites")
    print("region      " + "".join(f"{c:>8}" for c in classes))
    for g in regs:
        print(f"{g:<12}" + "".join(f"{sum(1 for r in rows if r['region'] == g and r['cls'] == c):>8}" for c in classes))
    print(f"{'total':<12}" + "".join(f"{sum(1 for r in rows if r['cls'] == c):>8}" for c in classes))
    for c in classes:
        sub = {}
        for r in rows:
            if r["cls"] == c:
                sub.setdefault(r["why"] or r["kind"], []).append(r)
        if sub:
            print(f"class {c}: " + ", ".join(f"{k or '-'} {len(v)}" for k, v in sorted(sub.items())))
    for c in ("b", "c", "d", "e") + (("a",) if a.all_a else ()):
        sub = {}
        for r in rows:
            if r["cls"] == c:
                sub.setdefault(r["why"] or r["kind"], []).append(r)
        for why, lst in sorted(sub.items()):
            print(f"\n== class {c} / {why or '-'}: {len(lst)}")
            for r in lst[:a.list]:
                print(f"  {r['site']:#010x} (ours {r['ours']:#010x}) orig {r['orig']:#010x} ours {r['val']:#010x}"
                      f"  {r['osym']}  -> {r.get('target', '')} {r['nsym']}")
            if len(lst) > a.list:
                print(f"  ... {len(lst) - a.list} more")
    if a.csv:
        with open(a.csv, "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            w.writerow(["class", "why", "kind", "region", "site_va", "our_va", "orig", "ours", "orig_symbol",
                        "target", "our_symbol"])
            for r in rows:
                w.writerow([r["cls"], r["why"], r["kind"], r["region"], f"0x{r['site']:08X}", f"0x{r['ours']:08X}",
                            f"0x{r['orig']:08X}", f"0x{r['val']:08X}", r["osym"], r.get("target", ""), r["nsym"]])
    return 0


def load_kept_raw(link):
    """site -> reason, from the link's blobs/kept_raw.csv (mvplink: relocation candidates kept as raw bytes)."""
    p = os.path.join(link, "blobs", "kept_raw.csv")
    if not os.path.exists(p):
        return {}
    return {int(r["site_va"], 16): r["reason"] for r in csv.DictReader(open(p, encoding="utf-8"))}


_blob_cache = {}


def blobs_data(link, r, site, base):
    """The 4 in-place addend bytes of a blob relocation site (the blob .obj's section data)."""
    if r["name"] not in _blob_cache:
        d = open(os.path.join(link, "blobs", f"{r['name']}.obj"), "rb").read()
        ptr = struct.unpack_from("<I", d, 20 + 20)[0]
        size = struct.unpack_from("<I", d, 20 + 16)[0]
        _blob_cache[r["name"]] = d[ptr:ptr + size]
    o = site - base
    return _blob_cache[r["name"]][o:o + 4]


if __name__ == "__main__":
    sys.exit(main())
