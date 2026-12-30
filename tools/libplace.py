"""Where every object file of the XDK libraries lies in the original XBE, section by section (q4x).

usage: python tools/libplace.py [--sections XPP,DSOUND] [--lib xapilib.lib ..] [--members] [--tsv FILE] [-v]
       python tools/libplace.py --link LINKDIR        # our finished link: member order and section sizes against the game's

The members of the native libraries the game was linked with (LIBS below) are cut into their COFF sections. A section is
found by its bytes, relocated fields masked, in the XBE section it belongs to; then every relocation of a placed section
says where its target lies, which places the ones that are too short or not unique (and .bss). Result per section:
  equal   the bytes agree at that address (relocated fields masked, and every relocation target agrees with the others)
  differs a placed section refers to it there, but the bytes are not ours: another version of the library (QFE)
  absent  nothing refers to it and its bytes are nowhere: not in the game (removed by /OPT:REF, or never loaded)
  ?       too short or several places, and nothing refers to it
A member is `used` when at least one of its code or data sections is placed. The order of the used members by address is the
order in which the linker loaded them (one contribution after the other in each output section).
Output: build/reports/libplace.tsv (one row per section); --write: config/library_order.txt. tools/finallink.py uses the
functions placement, public_names, data_owned and qfe_parts. The CIL libraries (d3d8ltcg, xgraphicsltcg) have no machine code and are not covered.
"""
import argparse
import bisect
import collections
import csv
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import xdk  # noqa: E402
from libmatch import archive_members  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = xdk.ROOT
LIBDIR = repo_paths.sdk("xdk5849", "XDK", "xbox", "lib")
LIBS = ["xapilib.lib", "xmv.lib", "dsound.lib", "xonlines.lib", "xvoice.lib", "libcmt.lib", "libcpmt.lib", "libc.lib"]
# where the libraries' .text lies (docs/research/xbox-platform.md, config/text_regions.csv): not among the game's own
# functions and not in the start-up bodies
TEXT = (0x1CF05E, 0x257580)
# the output section an input section goes to when it is not its own name
MERGED = {".bss": ".data", ".xdata$x": ".rdata", ".idata": ".rdata"}


class Obj:
    """An i386 COFF object: sections (name, bytes, relocations) and symbols."""

    def __init__(self, lib, member, d):
        self.lib, self.member, self.sections, self.syms = lib, member, [], []
        mach, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", d, 0)
        self.native = mach == 0x14C
        if not self.native:
            return
        st = symptr + 18 * nsym

        def name(o):
            if d[o:o + 4] == b"\0\0\0\0":
                s = st + struct.unpack_from("<I", d, o + 4)[0]
                return d[s:d.index(b"\0", s)].decode("latin-1")
            return d[o:o + 8].rstrip(b"\0").decode("latin-1")

        i = 0
        while i < nsym:
            o = symptr + 18 * i
            value, sec, typ, cls, naux = struct.unpack_from("<IhHBB", d, o + 8)
            self.syms.append((name(o), value, sec, typ, cls))
            self.syms += [None] * naux
            i += 1 + naux
        for s in range(nsec):
            o = 20 + optsz + 40 * s
            nm = d[o:o + 8].rstrip(b"\0").decode("latin-1")
            if re.fullmatch(r"/\d+", nm):       # (q20x) a name of more than 8 characters stands in the string table (DSOUND_RD, .XPPDATA)
                p = st + int(nm[1:])
                nm = d[p:d.index(b"\0", p)].decode("latin-1")
            size, raw, rel, _, nrel, _, chars = struct.unpack_from("<IIIIHHI", d, o + 16)
            body = b"" if chars & 0x80 or not raw else d[raw:raw + size]
            relocs = []
            for k in range(nrel):
                va, si, typ = struct.unpack_from("<IIH", d, rel + 10 * k)
                relocs.append((va, si, typ))
            self.sections.append(dict(name=nm, size=size, body=body, relocs=relocs, chars=chars, syms=[]))
        for q in self.syms:
            if q and q[2] > 0 and q[4] in (2, 3) and not q[0].startswith("."):
                self.sections[q[2] - 1]["syms"].append((q[1], q[0], q[4]))


def load(libs):
    out = []
    for lib in libs:
        d = open(os.path.join(LIBDIR, lib), "rb").read()
        for m, body in archive_members(d):
            if body[:4] == b"\0\0\xff\xff" or len(body) < 20:
                continue
            o = Obj(lib, os.path.basename(m.replace("\\", "/")), body)
            if o.native:
                out.append(o)
    return out


def skipped(sec):
    n, c = sec["name"], sec["chars"]
    return n.startswith((".debug", ".drectve", ".XBLD", ".sxdata", ".xdata")) or c & 0x800 or not sec["size"]


class Place:
    def __init__(self, x, objs):
        self.x, self.objs = x, objs
        self.mem = {}
        for s in x.sections:
            raw = x.read_va(s["va"], min(s["rsize"], s["vsize"]))
            self.mem[s["name"]] = (s["va"], raw + bytes(s["vsize"] - len(raw)), len(raw))
        self.defs = {}              # external name -> [(obj, section index, value)]
        for o in objs:
            for q in o.syms:
                if q and q[2] > 0 and q[4] == 2:
                    self.defs.setdefault(q[0], []).append((o, q[2] - 1, q[1]))
        self.votes = collections.defaultdict(collections.Counter)      # (id(obj), section) -> Counter(address)
        self.base, self.state = {}, {}
        self.names = collections.defaultdict(collections.Counter)      # external name -> Counter(address)
        self.unknown = collections.Counter()                           # section names the image does not have

    def region(self, sec):
        n = sec["name"].split("$")[0]
        n = MERGED.get(n, n)
        # the libraries' own /merge directives: xapilib .CRT, .XAPI -> .data; .XID, .XPP* -> XPP; xmv, dsound, wmadec, xnet *_RD, *_RW, *_URW
        n = "XPP" if n.startswith((".XPP", ".XID")) else ".data" if n in (".CRT", ".XAPI") else re.sub(r"^(XMV|DSOUND|WMADEC|XNET)_U?R[WD]$", r"\1", n)
        if n not in self.mem:
            self.unknown[n] += 1
            return None
        va, raw, _ = self.mem[n]
        return (TEXT if n == ".text" else (va, va + len(raw))) + (va, raw)

    def bytes_at(self, va, n):
        for s, (a, raw, _) in self.mem.items():
            if a <= va and va + n <= a + len(raw):
                return raw[va - a:va - a + n]
        return None

    @staticmethod
    def mask(sec):
        m = bytearray(len(sec["body"]))
        for va, _si, typ in sec["relocs"]:
            for k in range(va, min(va + (2 if typ in (1, 2, 10) else 4), len(m))):
                m[k] = 1
        return m

    def matches(self, sec, va, quick=False):
        """None: no such address; else the number of fixed bytes that differ (quick: 0 or 1)"""
        if sec["chars"] & 0x80:
            return 0
        b = self.bytes_at(va, sec["size"])
        if b is None:
            return None
        body, bad = sec["body"], 0
        for i, j in self.fixed_runs(sec):
            if body[i:j] != b[i:j]:
                if quick:
                    return 1
                bad += sum(1 for p, q in zip(body[i:j], b[i:j]) if p != q)
        return bad

    @classmethod
    def fixed_runs(cls, sec):
        """[(start, end)] of the bytes no relocation covers"""
        if "runs" not in sec:
            m, sec["runs"], at = cls.mask(sec), [], 0
            while at < len(m):
                j = m.find(1, at)
                j = len(m) if j < 0 else j
                if j > at:
                    sec["runs"].append((at, j))
                at = m.find(0, j) if j < len(m) else len(m)
                at = len(m) if at < 0 else at
        return sec["runs"]

    def search(self, sec):
        """all addresses where the bytes stand (at most 40)"""
        r = self.region(sec)
        if r is None or not sec["body"]:
            return []
        lo, hi, va, raw = r
        body, best = sec["body"], (0, 0)
        for i, j in self.fixed_runs(sec):
            if j - i > best[1] - best[0]:
                best = (i, j)
        if best[1] - best[0] < 3 or not any(body[best[0]:best[1]]):
            return []
        a, b = best
        out, p, key = [], lo - va, bytes(body[a:b])
        while len(out) < 40:
            p = raw.find(key, p, hi - va)
            if p < 0:
                break
            q = va + p - a
            if q >= lo and self.matches(sec, q, True) == 0:
                out.append(q)
            p += 1
        return out

    def targets_agree(self, o, sec, va):
        """every relocation target of the section has a known address, and it is the one the game's bytes at va give"""
        for site, si, typ in sec["relocs"]:
            q, raw = o.syms[si], self.bytes_at(va + site, 4)
            t = self.base.get((id(o), q[2] - 1)) if q[2] > 0 else self.names[q[0]].most_common(1)[0][0] \
                if self.names.get(q[0]) else next((self.base[(id(d), dk)] + dv for d, dk, dv in self.defs.get(q[0], [])
                                                   if (id(d), dk) in self.base), None)
            if t is None or raw is None or typ not in (6, 0x14):
                return False
            v = struct.unpack("<i", raw)[0] - struct.unpack_from("<i", sec["body"], site)[0]
            if (v if typ == 6 else v + va + site + 4) & 0xFFFFFFFF != t + (q[1] if q[2] > 0 else 0):
                return False
        return True

    def contradicts(self, o, sec, va):
        """(q20x) a relocation target whose address is known is another one in the game's bytes at va: `_fread` 0x2459A5 and `_fwrite` 0x245861
        differ only in the function they call"""
        for site, si, typ in sec["relocs"]:
            q, raw = o.syms[si], self.bytes_at(va + site, 4)
            if raw is None or typ not in (6, 0x14):
                return True
            if q[2] > 0:
                t = {self.base[(id(o), q[2] - 1)] + q[1]} if (id(o), q[2] - 1) in self.base else set()
            else:
                t = {self.base[(id(d), dk)] + dv for d, dk, dv in self.defs.get(q[0], []) if (id(d), dk) in self.base}
            v = struct.unpack("<i", raw)[0] - struct.unpack_from("<i", sec["body"], site)[0]
            if t and (v if typ == 6 else v + va + site + 4) & 0xFFFFFFFF not in t:
                return True
        return False

    def ranges(self):
        """(q20x) sorted [(start, end)] of the placed code"""
        out = set()
        for o in self.objs:
            for k, sec in enumerate(o.sections):
                va = self.base.get((id(o), k))
                if va is not None and sec["chars"] & 0x20 and self.state[(id(o), k)][0] == "equal":
                    out.add((va, va + sec["size"]))
        return sorted(out)

    def fill_gaps(self):
        """(q20x) A function whose bytes stand in several files of a library (`__fsopen` / `__wfsopen`), or that is too short to be sure of
        (`_feof`, 11 bytes): placed where the code around it leaves a hole of just its size and no known target speaks against it."""
        rs = self.ranges()
        ends, starts, n = {b for _a, b in rs}, {a for a, _b in rs}, 0
        for o in self.objs:
            for k, sec in enumerate(o.sections):
                if (id(o), k) in self.base or not sec["chars"] & 0x20:
                    continue
                near = lambda va, al: any(e in ends for e in range(va - al + 1, va + 1))        # noqa: E731
                al = 1 << max(0, (sec["chars"] >> 20 & 15) - 1)
                c = [v for v in self.cands.get((id(o), k), []) or (self.forwarder(o, sec) if o.lib == "libcmt.lib" else []) if v not in starts and near(v, al) and self.free(rs, v, v + sec["size"])
                     and not self.contradicts(o, sec, v)]
                if len(c) == 1 and (sec["relocs"] or any(s in starts for s in range(c[0] + sec["size"], c[0] + sec["size"] + 16))):
                    self.settle(o, k, c[0], "gap")
                    n += (id(o), k) in self.base
        return n

    @staticmethod
    def free(rs, a, b):
        i = bisect.bisect_right(rs, (a, 1 << 32))
        return all(q <= a or p >= b for p, q in rs[max(0, i - 3):i + 2])

    def forwarder(self, o, sec):
        """addresses of a function too short for search(): `jmp F`, `mov ecx, [p]; jmp F`; by where it goes"""
        r, runs = self.region(sec), self.fixed_runs(sec)
        if r is None or not runs or sec["size"] > 0x18 or not any(t == 0x14 for _s, _i, t in sec["relocs"]):
            return []
        lo, hi, va, raw = r
        i, j = max(runs, key=lambda q: q[1] - q[0])
        out, p, key = [], lo - va, bytes(sec["body"][i:j])
        while (p := raw.find(key, p, hi - va)) >= 0:
            q = va + p - i
            if q >= lo and self.matches(sec, q, True) == 0 and self.targets_agree(o, sec, q):
                out.append(q)
            p += 1
        return out if len(out) == 1 else []

    def pointer_table(self, o, sec):
        """addresses of a data section with nothing but pointers, by the known addresses of what they point to"""
        r, b, known = self.region(sec), bytearray(sec["body"]), 0
        if r is None or any(any(sec["body"][i:j]) for i, j in self.fixed_runs(sec)):
            return []
        for site, si, typ in sec["relocs"]:
            q = o.syms[si]
            t = self.base.get((id(o), q[2] - 1)) if q[2] > 0 else self.names[q[0]].most_common(1)[0][0] \
                if self.names.get(q[0]) else None
            if t is None or typ != 6:
                continue
            struct.pack_into("<I", b, site, t + (q[1] if q[2] > 0 else 0) + struct.unpack_from("<I", b, site)[0])
            known += 1
        if known < len(sec["relocs"]):
            return self.partial(sec, b, r) if known else []
        raw, out, p = r[3], [], r[0] - r[2]
        while (p := raw.find(bytes(b), p, r[1] - r[2])) >= 0:
            out.append(r[2] + p)
            p += 4
        return out if len(out) == 1 else []

    @staticmethod
    def partial(sec, b, r):
        """the same when some targets are not known: those fields must hold an address of the image"""
        first = next(s for s, _si, _t in sec["relocs"] if b[s:s + 4] != sec["body"][s:s + 4])
        raw, out, p = r[3], [], r[0] - r[2]
        while (p := raw.find(bytes(b[first:first + 4]), p, r[1] - r[2])) >= 0:
            at = p - first
            if at >= 0 and all(b[s:s + 4] == raw[at + s:at + s + 4] if b[s:s + 4] != sec["body"][s:s + 4] else
                               0x11000 <= struct.unpack_from("<I", raw, at + s)[0] < 0x778000
                               for s, _si, _t in sec["relocs"]):
                out.append(r[2] + at)
            p += 4
        return out if len(out) == 1 else []

    def settle(self, o, k, va, how):
        key = (id(o), k)
        if key in self.base:
            return
        sec = o.sections[k]
        bad = self.matches(sec, va)
        if bad is None:
            return
        self.base[key] = va
        self.state[key] = ("equal" if bad == 0 else "differs", how, bad)
        self.queue.append((o, k))

    def follow(self, o, k):
        """each relocation of a placed section tells where its target lies"""
        sec, base = o.sections[k], self.base[(id(o), k)]
        if self.state[(id(o), k)][0] != "equal":
            return
        for site, si, typ in sec["relocs"]:
            if typ not in (6, 0x14):
                continue
            q = o.syms[si]
            raw = self.bytes_at(base + site, 4)
            if q is None or raw is None:
                continue
            add = struct.unpack_from("<i", sec["body"], site)[0]
            v = struct.unpack("<i", raw)[0]
            t = (v - add if typ == 6 else v + base + site + 4 - add) & 0xFFFFFFFF
            if q[2] > 0:
                self.vote(o, q[2] - 1, t - q[1])
            elif q[4] == 2:
                self.names[q[0]][t] += 1
                for d, dk, dv in self.defs.get(q[0], []):
                    self.vote(d, dk, t - dv, len(self.defs[q[0]]))

    def vote(self, o, k, va, among=1):
        key = (id(o), k)
        if key in self.base or va <= 0x11000:       # a weak name without a definition
            return
        sec = o.sections[k]
        if among > 1 and self.matches(sec, va) != 0:
            return                  # one of several objects that define the name: only the one that fits
        self.votes[key][va] += 1
        self.pending[key] = (o, k)

    def run(self):
        self.queue, self.pending = collections.deque(), {}
        self.cands = {}
        for o in self.objs:
            for k, sec in enumerate(o.sections):
                if skipped(sec) or sec["chars"] & 0x80:
                    continue
                c = self.search(sec)
                self.cands[(id(o), k)] = c
        # the same bytes in two members: a unique address counts only when one section claims it, or all claimants are
        # settled later by references
        claim = collections.defaultdict(list)
        for o in self.objs:
            for k, sec in enumerate(o.sections):
                c = self.cands.get((id(o), k), [])
                if len(c) == 1:
                    claim[c[0]].append((o, k))
        for va, who in claim.items():
            # libc and libcmt hold many of the same objects; twins inside one object (DirectSoundUseFullHRTF / UseLightHRTF)
            # differ only in what they refer to: a reference has to place them
            if len({o.member for o, _k in who}) == 1 and len({id(o) for o, _k in who}) == len(who):
                for o, k in who:
                    fixed = len(o.sections[k]["body"]) - sum(self.mask(o.sections[k]))
                    if fixed >= 12:
                        self.settle(o, k, va, "bytes")
        while True:
            while self.queue:
                self.follow(*self.queue.popleft())
            todo, self.pending = self.pending, {}
            for key, (o, k) in todo.items():
                if key not in self.base and self.votes[key]:
                    self.settle(o, k, self.votes[key].most_common(1)[0][0], "reference")
            if not self.queue:
                # members already used: their other sections with a unique place, and ambiguous ones next to a neighbour
                used, rs = {q[0] for q in self.base}, self.ranges()
                for o in self.objs:
                    if id(o) not in used:
                        continue
                    for k, sec in enumerate(o.sections):
                        c = self.cands.get((id(o), k), [])
                        if (id(o), k) not in self.base and not c and sec["relocs"] and not sec["chars"] & 0xA0:
                            c = self.pointer_table(o, sec)
                        if (id(o), k) not in self.base and not c and sec["chars"] & 0x20:
                            c = self.forwarder(o, sec)
                        if (id(o), k) in self.base or not c:
                            continue
                        near = [self.base[(id(o), j)] for j in range(len(o.sections)) if (id(o), j) in self.base]
                        if sec["chars"] & 0x20:     # (q20x) not inside a function (8 bytes of __freefls@4 are `___crtTlsAlloc@4`'s)
                            c = [q for q in c if self.free(rs, q, q + sec["size"]) or (q, q + sec["size"]) in rs]
                        pick = [q for q in c if any(abs(q - b) < 0x4000 for b in near)]
                        if len(pick) > 1 and sec["relocs"]:
                            pick = [q for q in pick if not self.contradicts(o, sec, q)]
                        if len(c) == 1 or len(pick) == 1:
                            va = (pick or c)[0]
                            twins = [j for j in range(len(o.sections)) if va in self.cands.get((id(o), j), [])]
                            if len(twins) > 1 and (any(self.base.get((id(o), j)) == va for j in twins)
                                                   or not self.targets_agree(o, sec, va)):
                                continue        # the same bytes, another callee: only the one whose callee is right
                            self.settle(o, k, va, "same object")
                if not self.queue and not self.fill_gaps():
                    # equal bytes and nothing that tells them apart: the first one stands for the place (public_names does
                    # not use its name)
                    taken = set(self.base.values())
                    for o in self.objs:
                        for k, sec in enumerate(o.sections):
                            c = [v for v in self.cands.get((id(o), k), []) if v not in taken]
                            fixed = len(sec["body"]) - sum(self.mask(sec)) if len(c) == 1 else 0
                            if fixed >= 12 and (id(o), k) not in self.base and len({m.member for m, _j in claim.get(c[0], [])}) == 1:
                                self.settle(o, k, c[0], "twin")
                                taken.add(c[0])
                    break


def table(pl):
    """one row per section of every object file"""
    rows = []
    for o in pl.objs:
        for k, sec in enumerate(o.sections):
            if skipped(sec):
                continue
            key = (id(o), k)
            va = pl.base.get(key)
            st = pl.state.get(key)
            nm = next((n for v, n, c in sorted(sec["syms"], key=lambda q: (q[0], q[2])) if v == 0), "")
            comdat = bool(sec["chars"] & 0x1000)
            if st:
                state = st[0]
            else:
                state = "?" if pl.cands.get(key) else "absent"
            rows.append(dict(lib=o.lib, member=o.member, k=k, section=sec["name"], size=sec["size"], va=va, state=state,
                             how=st[1] if st else "", bad=st[2] if st else "", comdat=comdat, symbol=nm,
                             code=bool(sec["chars"] & 0x20)))
    return rows


def report(rows):
    with open(os.path.join(ROOT, "build", "reports", "libplace.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(["va", "size", "section", "state", "how", "differing_bytes", "comdat", "lib", "member", "symbol"])
        for r in sorted(rows, key=lambda r: (r["va"] is None, r["va"] or 0, r["lib"], r["member"], r["k"])):
            w.writerow([f"0x{r['va']:08X}" if r["va"] is not None else "", hex(r["size"]), r["section"], r["state"], r["how"],
                        r["bad"], int(r["comdat"]), r["lib"], r["member"], r["symbol"]])


def read_map(mapf):
    """{public symbol: address} of a linker map"""
    out = {}
    for line in open(mapf, errors="replace"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s", line)
        if m:
            out.setdefault(m.group(1), int(m.group(2), 16))
    return out


def compare_link(pl, linkdir, verbose):
    """where the libraries' public symbols stand in our link, as runs of one distance to the game's address per section"""
    d = open(os.path.join(linkdir, "default.exe"), "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    n, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    base, at = struct.unpack_from("<I", d, pe + 52)[0], {}
    for i in range(n):
        nm, vs, va = struct.unpack_from("<8s2I", d, pe + 24 + opt + 40 * i)
        at.setdefault(nm.rstrip(b"\0").decode(), (base + va, vs))
    ours, names = read_map(os.path.join(linkdir, "default.map")), collections.defaultdict(list)
    for va, s in public_names(pl).items():
        names[next((k for k, (a, b) in SECTIONS.items() if a <= va < b), "")].append((va, s))
    shift = at[".text"][0] - SECTIONS[".text"][0]
    for sec in ("XMV", "DSOUND", "WMADEC", "XONLINE", "XNET", "XPP", "DOLBY", "XON_RD", ".data1", ".text"):
        if sec not in at:
            print(f"{sec}: not in our image")
            continue
        runs, gone, missing, base0 = [], 0, [], (at[sec][0] - SECTIONS[sec][0]) if sec != ".text" else shift
        for va, s in sorted(names[sec]):
            if s not in ours:
                gone += 1
                missing.append((va, s))
                continue
            k = ours[s] - va - base0
            if runs and runs[-1][0] == k:
                runs[-1][3] += 1
            else:
                runs.append([k, va, s, 1])
        lo, hi = SECTIONS[sec]
        print(f"{sec:8} size {at[sec][1]:#x} (game {hi - lo:#x}, {at[sec][1] - (hi - lo):+#x}); "
              f"{sum(r[3] for r in runs)} names in {len(runs)} runs, {gone} of the game's names not in our map")
        for k, va, s, m in runs if verbose or len(runs) < 6 else []:
            print(f"    from 0x{va:06X} {s[:56]:56} {k:+#x} x{m}")
        for va, s in missing if verbose else []:
            print(f"    missing 0x{va:06X} {s[:90]}")


def owned(rows, lo, hi):
    """One row per address in [lo, hi), by address. Several members can claim an address (equal functions folded by /OPT:ICF;
    libc and libcmt hold the same objects): the one that owns the neighbours has it, else the first library's."""
    at = collections.defaultdict(list)
    for r in rows:
        if r["va"] is not None and lo <= r["va"] < hi:
            at[r["va"]].append(r)
    vas, out = sorted(at), []
    who = lambda r: (r["lib"], r["member"])
    for v in vas:
        eq = [r for r in at[v] if r["state"] == "equal"]
        at[v] = eq or at[v]                 # the bytes are those of an object we have: not another version
        big = max(r["size"] for r in at[v])
        at[v] = sorted((r for r in at[v] if r["size"] == big), key=lambda r: LIBS.index(r["lib"]))
    single = [v for v in vas if len({who(r) for r in at[v]}) == 1]
    # libc's hooks.obj (terminate without thread data, 0x24D1CF) can only come from libc.lib: libcmt's round was over then, so
    # what stands behind it is libc's as well
    libc_from = min((v for v in single if TEXT[0] <= v < TEXT[1] and at[v][0]["lib"] == "libc.lib"), default=1 << 32)
    for v in vas:
        c, names = at[v], {who(r) for r in at[v]}
        mine = [r for r in c if r["lib"] == "libc.lib"]
        if len(names) > 1 and mine and (libc_from < v < SWEEP2 or mine[0]["member"] in FROM_LIBC):
            c = mine
            FROM_LIBC.add(mine[0]["member"])
        elif len(names) > 1:
            i = bisect.bisect_left(single, v)
            for j in (i - 1, i):
                near = who(at[single[j]][0]) if 0 <= j < len(single) else None
                if near in names:
                    c = [r for r in c if who(r) == near]
                    break
        if not out or v >= out[-1]["va"] + out[-1]["size"] or who(c[0]) == who(out[-1]):
            out.append(c[0])
    return out


def sequence(rows, sec):
    """[(first address, end, lib, member, states)] of the runs of one member in an output section, by address"""
    out, (lo, hi) = [], SECTIONS[sec]
    for r in owned(rows, lo, hi):
        if out and out[-1][2:4] == [r["lib"], r["member"]]:
            out[-1][1] = max(out[-1][1], r["va"] + r["size"])
            out[-1][4][r["state"]] += 1
        else:
            out.append([r["va"], r["va"] + r["size"], r["lib"], r["member"], collections.Counter({r["state"]: 1})])
    return out


ORDER = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "config", "library_order.txt")   # not $B3_SRC_ROOT's
# the second round of the linker over all libraries starts here in .text (after libc's hooks.obj)
SWEEP2 = 0x24D2D7
# (q20x) Of these libraries only the first file is named (the others have round 0 in the order file). A file that is loaded and has no byte
# in the image (dsound's wavexmo, ac97xmo, dsoundi, main) is in no row, yet its COMDATs take part in /OPT:ICF, whose choice among equal
# functions follows the list of all of them; when every other file is named, these come last and other copies are kept.
NATURAL = {"dsound.lib": "dsapi.obj"}
# (q20x) Files of which every function we have is in the image and one more is: another version too. xnetp.obj has an eleven-byte forwarder at
# 0x33BDD4 (`mov ecx, g_pXn; jmp 0x33F13A`), called by the newer logon.obj at 0x31F98F, that our XDK's file lacks.
ADDED = [("xonlines.lib", "xnetp.obj")]
# (pa1) Places that only a section too short for the search shows: read off the game's .data by hand, file by file from the front. (library, file):
# (the file it stands behind, symbol, address of its .data). Where the row exists it moves, else it is new.
BY_HAND = {
    # its table 0x3C03A8 (0x30 bytes) stands between xapiterm.obj's and contsig.obj's; the function itself is dropped (lcompat.obj asks for it)
    ("xapilib.lib", "compstr.obj"): ("xapiterm.obj", "_xCompareStringW@20", 0x3C03A8),
    # 0x3C6620 = 16 (__amblksiz) and 0x3C6624 = 1 (___lc_clike) stand behind mlock.obj's table; then 8 bytes of padding, which _strnicm.obj's empty,
    # 16-aligned .data makes in front of cmiscdat.obj. In .bss (0x41D498-0x41D4A0) handler.obj, _newmode.obj, nlsdata2.obj
    ("libcmt.lib", "heapinit.obj"): ("mlock.obj", "__amblksiz", 0x3C6620),
    ("libcmt.lib", "_newmode.obj"): ("handler.obj", "__newmode", 0x41D49C),
    ("libcmt.lib", "nlsdata2.obj"): ("_newmode.obj", "___lc_collate_cp", 0x3C6624),
    # crt0msg.obj stands on 0x3C69F0, not 0x3C69E8: ulldvrm.obj's empty, 16-aligned .data lies between days.obj and it
    ("libcmt.lib", "days.obj"): ("tzset.obj", "__days", 0x3C6980),
    # (pa2) "" = the first of its library: its class table 0x3710D4 is the first thing of xvoice.lib in .rdata. Its code (XPP) and .data say nothing
    # about its place among the voice files, so load_order had it behind vfntcreatefont.obj
    ("xvoice.lib", "hawk2.obj"): ("", "?HAWK_gResourceRequirements@@3U_USB_RESOURCE_REQUIREMENTS@@A", 0x3710D4),
    # (pb2) Files of which the image has nothing but zeros in .bss, so that only the room they take between two others shows their place:
    # - winsig.obj (0x10 bytes): ieee87.obj asks for it (___pxcptinfoptrs). tidtable.obj ends at 0x41D2FC, mlock.obj begins at 0x41D310.
    # - asctime.obj (0x1A bytes, the next file on a multiple of 8): the one file that brings timeset.obj, the names of the days. It lies between
    #   _sftbuf.obj, which ends at 0x41D4C8, and tzset.obj at 0x41D4E8.
    # - xonp.obj and xnp.obj (4 bytes each), the precompiled headers' files: every file of xonlines.lib has an /INCLUDE for one of the two. 0x41CC90, between
    #   xnet.obj and presence.obj, and 0x41CCA4, between xrlutil.obj and nicx.obj, are the only 4 bytes left over. Which is which is not known.
    ("libcmt.lib", "winsig.obj"): ("nlsdata1.obj", "_signal", 0x41D2FC),
    ("libcmt.lib", "asctime.obj"): ("iswctype.obj", "_asctime", 0x41D4C8),
    ("xonlines.lib", "xonp.obj"): ("titlecache.obj", "___@@_PchSym_@00@UcylcuivRwvxADUkirezgvUlmormvUoryhUlyqUrDIGUclmkOlyq@xonlines", 0x41CC90),
    ("xonlines.lib", "xnp.obj"): ("xrlutil.obj", "___@@_PchSym_@00@UcylcuivRwvxADUkirezgvUmglhUmvgUorylhUlyqUrDIGUcmkOlyq@xnetos", 0x41CCA4),
}
# (pa1) xapilib.lib has two files xmem.obj. Their tables are the same 16 bytes, which stand once in the game (0x3C02D8): only the one with XMemAlloc /
# XMemFree, which other library files call, was loaded, not the one with XMemAllocDefault / XMemFreeDefault
OTHER_NAME = {("xapilib.lib", "xmem.obj"): "_XMemAlloc@8"}
ORDER_HEAD = """\
# (q4x) The object files of the native XDK libraries in the order in which the game's linker loaded them, written by
# `python tools/libplace.py --write` from the addresses of their sections in the XBE. tools/finallink.py names one symbol
# of each in its first object, so that our linker loads them in this order.
# library | object file | a symbol only this file defines | round (2 = found in the second round over the libraries, not
# named by us; 0 = found by itself in the first round, not named: libplace.NATURAL) | first address | equal/differing sections. "differs" = the XBE has another version of this file (QFE): blob
"""


def load_order(pl, rows):
    """{library: [member row in load order]}: every group of equally named input sections stands in load order; the groups'
    orders are merged (a member of round 2 comes after all of round 1)."""
    own = collections.defaultdict(list)
    for s, (lo, hi) in SECTIONS.items():
        for r in owned(rows, lo, hi):
            # constants and strings many files share say nothing: whoever came first keeps them
            if (r["size"] >= 8 or not r["code"] or r["how"] == "gap") and (r["lib"], r["state"]) != ("libc.lib", "differs") and not r["symbol"].startswith(("__real@", "??_C@")):
                own[(s, r["section"])].append(r)
    # a member's place in a group: its largest contiguous run
    members, edges, chains = {}, collections.defaultdict(set), []
    for (s, name), rs in sorted(own.items()):
        runs = []
        for r in rs:
            k = (r["lib"], r["member"])
            if runs and runs[-1][0] == k:
                runs[-1][2] += r["size"]
            else:
                runs.append([k, r["va"], r["size"]])
        best = {}
        for k, va, size in runs:
            if k not in best or size > best[k][1]:
                best[k] = (va, size)
        seq = sorted(best, key=lambda k: best[k][0])
        for k in seq:
            m = members.setdefault(k, dict(lib=k[0], member=k[1], va=best[k][0], round=1, sec=s))
            if s == ".text":
                m["va"] = best[k][0]
                if SWEEP2 <= best[k][0] < 0x257580:
                    m["round"] = 2
            elif any(r["code"] for r in rs) and any(LIBS.index(p[0]) > LIBS.index(k[0]) for p in seq[:seq.index(k)]):
                m["round"] = 2      # (q20x) behind a file of a later library: mountmu, mu, disk, mrb behind xvoice's hawk2 in XPP
        for lib in LIBS:
            q = [k for k in seq if k[0] == lib]
            rank = 0 if any(r["code"] for r in rs) else 1
            chains.append((rank, s, name, list(zip(q, q[1:]))))

    # a file of data only may be alone in its group: it is loaded between the files its data stands between
    coded = {k for rank, _s, _n, pairs in chains if rank == 0 for p in pairs for k in p}
    for s, (lo, hi) in SECTIONS.items():
        seq = []
        for r in owned(rows, lo, hi):
            k = (r["lib"], r["member"])
            if not r["code"] and "$" not in r["section"] and k in members and not r["symbol"].startswith(("__real@", "??_C@")) \
                    and seq[-1:] != [k]:        # (q20x) `.CRT$XCA`: the linker sorts those by the name behind the $
                seq.append(k)
        chains.append((2, s, "all data", [(a, b) for a, b in zip(seq, seq[1:])
                                          if a[0] == b[0] and (a not in coded or b not in coded)]))

    def reaches(a, b):
        seen, todo = set(), [a]
        while todo:
            k = todo.pop()
            if k == b:
                return True
            if k not in seen:
                seen.add(k)
                todo += edges[k]
        return False

    conflicts = []
    chains.sort(key=lambda c: c[:3])
    for _rank, _s, _n, pairs in chains:             # a file of data only that stands behind one of round 2 is of round 2
        for a, b in pairs:
            if _rank < 2 and members[a]["round"] == 2 and b not in coded and a[0] == b[0]:
                members[b]["round"] = 2
    for _rank, s, name, pairs in chains:
        for a, b in pairs:
            if a[0] == b[0] and members[a]["round"] <= members[b]["round"] and not reaches(b, a):
                edges[a].add(b)
            elif _rank < 2:
                conflicts.append((s, name, a, b))
    out = {}
    for lib in LIBS:
        mine = sorted((k for k in members if k[0] == lib), key=lambda k: (members[k]["round"], members[k]["va"]))
        left, res = list(mine), []
        while left:
            free = [k for k in left if not any(k in edges[p] for p in left if p != k)]
            res.append(free[0])
            left.remove(free[0])
        out[lib] = [members[k] for k in res]
        if lib in NATURAL:
            for m in out[lib]:
                if m["member"] != NATURAL[lib] and m["round"] == 1:
                    m["round"] = 0
    return out, conflicts


def name_of(pl, lib, member):
    """a public symbol of a placed section that no other file of the library defines"""
    o = next(o for o in pl.objs if (o.lib, o.member) == (lib, member))
    cand = []
    for q in o.syms:
        if q and q[2] > 0 and q[4] == 2 and (id(o), q[2] - 1) in pl.base and pl.state[(id(o), q[2] - 1)][0] == "equal":
            if sum(1 for d, _k, _v in pl.defs[q[0]] if d.lib == lib) == 1:
                # (q12x) a literal is a last resort: a file of another library may define it first, and then the name loads nothing
                # (vfntcreatefont.obj, named by __real@3f266666, came 0x19E50 late)
                cand.append((q[0].startswith(("__real@", "??_C@")), bool(o.sections[q[2] - 1]["chars"] & 0x1000) and q[0].startswith("??_"), q[0]))
    return min(cand, key=lambda c: c[:2])[2] if cand else ""


def placement(x=None):
    """(Place, rows) for other tools; about 4 s"""
    x = x or Xbe(repo_paths.orig("default.xbe"))
    SECTIONS.update({s["name"]: (s["va"], s["va"] + s["vsize"]) for s in x.sections})
    pl = Place(x, load(LIBS))
    pl.run()
    return pl, table(pl)


def public_names(pl):
    """{address: public library symbol}; of several names the one of the first library, defined in a section with our bytes"""
    out = {}
    # (q20x) fopen.obj and wfopen.obj are equal byte for byte; wfopen's __wopenfile is not in the image, fopen's __openfile is
    away = collections.Counter()
    for o in pl.objs:
        for k, sec in enumerate(o.sections):
            if (id(o), k) in pl.base:
                away[id(o)] += sum(1 for _site, si, _t in sec["relocs"] if o.syms[si] and o.syms[si][2] == 0 and o.syms[si][0] in pl.defs
                                   and not any((id(d), dk) in pl.base for d, dk, _v in pl.defs[o.syms[si][0]]))
    for n, ds in pl.defs.items():
        for o, k, v in ds:
            st = pl.state.get((id(o), k))
            if st and st[1] != "twin":
                key = (st[0] != "equal", LIBS.index(o.lib), away[id(o)], len(ds), n)
                va = pl.base[(id(o), k)] + v
                if va not in out or key < out[va]:
                    out[va] = key
    return {va: k[-1] for va, k in out.items()}


def data_owned(rows):
    """sorted [(start, end)] of the libraries' own data in the original's .rdata, .data and .bss"""
    out = []
    for r in rows:
        if r["va"] is not None and not r["code"] and any(SECTIONS[s][0] <= r["va"] < SECTIONS[s][1] for s in (".rdata", ".data")):
            out.append((r["va"], r["va"] + r["size"]))
    return sorted(out)


def qfe_parts(pl, rows):
    """The object files of which the XBE has another version: [dict(lib, member, parts=[(section, start, end, flags)],
    names={public symbol: address})]. A part runs to the next file's first byte."""
    parts = {}
    for s, (lo, hi) in SECTIONS.items():
        if s in (".rdata", ".data") or s.startswith(("$", ".XTLID")):
            continue
        seq = sequence(rows, s)
        for i, (a, b, lib, m, st) in enumerate(seq):
            if st["differs"]:
                end = seq[i + 1][0] if i + 1 < len(seq) else b
                parts.setdefault((lib, m), []).append((s, a, end))
    for k in ADDED:
        parts.setdefault(k, [])
    out = []
    at = {r["va"]: r for s, (lo, hi) in SECTIONS.items() for r in owned(rows, lo, hi)}
    rank = {(lib, m["member"]): i for lib, ms in load_order(pl, rows)[0].items() for i, m in enumerate(ms)}
    for (lib, m), ps in parts.items():
        whole = []                       # the other runs of the same file in the other sections
        for s, (lo, hi) in SECTIONS.items():
            if s in (".rdata", ".data") or s.startswith(("$", ".XTLID")):
                continue
            seq = sequence(rows, s)
            whole += [(s, q[0], seq[i + 1][0] if i + 1 < len(seq) else q[1]) for i, q in enumerate(seq)
                      if (q[2], q[3]) == (lib, m)]
        o = next(o for o in pl.objs if (o.lib, o.member) == (lib, m))
        flags = {q["name"]: q["chars"] & ~0x00F01000 for q in o.sections}
        # (q20x) the input section's name: XNET_RD (merged into XNET) stood among the code
        whole = [(at[a]["section"], a, e) for _s, a, e in whole]
        # (q20x) one of its inline functions that is placed under another file's name (`ret 4` 0x33CDBD between two runs of ip.obj)
        for i in range(len(whole) - 1, 0, -1):
            if whole[i - 1][0] == whole[i][0] and 0 < whole[i][1] - whole[i - 1][2] < 16:
                whole[i - 1:i + 1] = [(whole[i][0], whole[i - 1][1], whole[i][2])]
        names = {q[0]: pl.base[(id(o), q[2] - 1)] + q[1] for q in o.syms
                 if q and q[2] > 0 and q[4] == 2 and (id(o), q[2] - 1) in pl.base}
        # (q20x) a literal that stands under a later file's name although this file has it too is this file's: presmsg's two at 0x772D00
        # are presence.obj's. [(section, start, end, flags, symbol)]
        shared = [(r["section"], r["va"], r["va"] + r["size"] + 3 & ~3, flags[r["section"]], r["symbol"]) for r in at.values()
                  if r["lib"] == lib and rank.get((lib, r["member"]), 0) > rank.get((lib, m), 1 << 30)
                  and r["symbol"].startswith("??_C@") and r["section"] in flags
                  and any(q and q[0] == r["symbol"] and q[2] > 0 for q in o.syms)]
        out.append(dict(lib=lib, member=m, parts=[(s, a, e, flags[s]) for s, a, e in whole], names=names, shared=shared,
                        differs=sorted({s for s, _a, _e in ps})))
    return out


def write_order(pl, rows):
    order, conflicts = load_order(pl, rows)
    for s, name, p, q in conflicts:
        print(f"  {s} ({name}) has {p[1]} in front of {q[1]}, the sections before it say otherwise [{p[0]}]")
    count = collections.Counter((r["lib"], r["member"], r["state"]) for r in rows)
    lines = []
    def line(lib, member, name, rnd, va):
        d = count[(lib, member, "differs")]
        return f"{lib} {member} {name or '-'} {rnd} 0x{va:06X} {count[(lib, member, 'equal')]}/{d}{' differs' if d else ''}"

    for lib in LIBS:
        for m in order[lib]:
            if (lib, m["member"]) not in BY_HAND:
                lines.append(line(lib, m["member"], OTHER_NAME.get((lib, m["member"])) or name_of(pl, lib, m["member"]), m["round"], m["va"]))
    for (lib, member), (behind, name, va) in BY_HAND.items():
        at = next(i for i, s in enumerate(lines) if s.split()[:2] == [lib, behind] or not behind and s.split()[0] == lib)
        lines.insert(at + bool(behind), line(lib, member, name, 1, va))
    with open(ORDER, "w", newline="\n") as f:
        f.write(ORDER_HEAD + "\n".join(lines) + "\n")
    print(f"{ORDER}: {len(lines)} object files")


SECTIONS = {}                   # name -> (start, end) in the original
FROM_LIBC = set()               # object files libc.lib and libcmt.lib both have, of which the game has libc's (found in .text)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--sections", default="", help="print the member sequence of these output sections")
    ap.add_argument("-v", action="store_true", help="also the ranges no member covers")
    ap.add_argument("--write", action="store_true", help="write config/library_order.txt")
    ap.add_argument("--qfe", action="store_true", help="the object files of which the XBE has another version")
    ap.add_argument("--link", metavar="DIR", help="compare a finished link (default.exe, default.map) with the game")
    a = ap.parse_args()
    pl, rows = placement()
    if a.link:
        compare_link(pl, a.link, a.v)
        return
    report(rows)
    if a.qfe:
        for q in qfe_parts(pl, rows):
            print(f"{q['lib']:14} {q['member']:18} differs in {','.join(q['differs']):10} " +
                  " ".join(f"{s}:0x{p:06X}-0x{e:06X}" for s, p, e, _f in q["parts"]))
    c = collections.Counter((r["lib"], r["state"]) for r in rows)
    if a.v and pl.unknown:
        print("section names the image does not have:", dict(pl.unknown))
    used = {(r["lib"], r["member"]) for r in rows if r["va"] is not None}
    for lib in LIBS:
        print(f"{lib:14} members used {sum(1 for u in used if u[0] == lib):4}   sections: " +
              ", ".join(f"{s} {c[(lib, s)]}" for s in ("equal", "differs", "?", "absent") if c[(lib, s)]))
    if a.write:
        write_order(pl, rows)
    for sec in [s for s in a.sections.split(",") if s]:
        seq = sequence(rows, sec)
        print(f"\n{sec}: {len(seq)} runs of one member, {len({(q[2], q[3]) for q in seq})} members")
        at = None
        for lo, hi, lib, m, st in seq:
            if a.v and at is not None and lo - at > 15:
                print(f"    0x{at:06X}-0x{lo:06X} {lo - at:#x} not covered")
            print(f"  0x{lo:06X}-0x{hi:06X} {lib[:-4]:9} {m:24} " + " ".join(f"{k} {v}" for k, v in st.items()))
            at = max(at or 0, hi)


if __name__ == "__main__":
    main()
