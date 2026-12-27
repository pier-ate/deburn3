"""Link the matched RenderWare objects (src/renderware) in the place of the game's own code and data (rwl).

usage: python tools/rwlink.py --check <file substr> [..]     can this file go into the link? what stands in the way
       python tools/rwlink.py [<file substr> ..] [-v]        link: every file that is complete, or only the named ones
       python tools/rwlink.py --list                         one line per file: complete, or its first obstacle

RenderWare is ordinary object code, so an object of ours can stand where the game's stood. Everything around it is a copy of the XBE, cut
at the borders of our objects, with every relocation given back to the linker (as tools/delink.py and tools/ealink.py do). The copies name
our symbols where the game refers into our objects, and our objects name the copies. Then the image is compared with the XBE byte for byte,
imagebld makes an XBE of it and tools/xbe_finalize.py prints the SHA-1. About 20 s. A file finished later joins by itself.

Where a section of an object belongs is read from the game's own code: a matching function's relocation fields give the address of every
variable, string and constant it uses, and those give the next ones. The object's sections must then stand one behind the other as the
linker will put them. --check says what is wrong with that before anything is linked:
  FUNCTION  a function does not match, or the map (config/renderware_functions.csv) gives the file one that the source does not have
  PLACE     a section would not stand where the game has it: the order of definitions, a missing or an extra variable, a missing function
  VALUE     initialised data or a string differs from the game's bytes
  STATIC    code or data outside the file refers to something the file calls static: it was public (or the address is another's)
  NAME      one name for two addresses, two names for one address in two files, a name nobody can give an address
  UNUSED    a variable no matching function uses and no text search finds: its place is unknown (`// GLOBAL: 0x..` on it says it)
Without an obstacle --check links the image with this one file in it. A MATCH in rwmatch.py says nothing about these points.

Output: build/rwlink/ (--out DIR). Exit code 0 only if no named file has an obstacle and the whole image is the original's.
"""
import argparse
import bisect
import csv
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import rwmatch  # noqa: E402
import xdk  # noqa: E402
from blobrelink import (CNT_INIT, GENERATED, INSERTED, MEM_DISCARDABLE, MEM_READ, MEM_WRITE,  # noqa: E402
                        chars_for, imagebld_args, kernel_ordinal_names, verify_sections)
from coff import Coff  # noqa: E402
from ealink import memory, pe_text_va  # noqa: E402

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, "build", "rwlink")
GROUPS = (".text", ".rdata", ".data", ".bss")
FOLD_COPIES = 48                            # as in finallink.py
RDATA = (0x36C38C, 0x374DD8)                # where the text search for a file's $Id string looks


def align_of(ch):
    return 1 << max(0, (ch >> 20 & 15) - 1)


def up(va, al):
    return va + al - 1 & -al


class Placed:
    """One compiled file: for each section its address in the game, the run of sections that stand together, and what is in the way."""

    def __init__(self, f, files):
        self.f, self.src, self.obj = f, f.src, f.obj
        self.rel = os.path.relpath(f.src, rwmatch.SRC).replace("\\", "/")
        self.path, self.audio = getattr(f, "path", None), self.rel.startswith("audio/")
        self.problems, self.notes, self.exported = [], [], set()        # exported: static functions the link must name publicly
        self.at, self.uses, self.runs, self.apart = {}, {}, {}, {}
        if self.obj is None:
            self.problem("FUNCTION", "the file does not compile: " + f.log.strip().splitlines()[-1][:200] if f.log.strip() else "")
            return
        self.functions(files)
        self.follow()
        self.search()
        for g in GROUPS:
            self.lay_out(g)
        self.contents()

    def problem(self, kind, text):
        self.problems.append((kind, text))

    # -- addresses ----------------------------------------------------------------------------------------------------
    def functions(self, files):
        self.start = []
        have = set()
        for r in self.f.results:
            have.add(r["va"])
            y = self.f.symbol(r["name"])
            if not r["ok"]:
                why = "not in the object" if y is None else r["targets"][0] if r["bytes_ok"] else "bytes differ"
                self.problem("FUNCTION", f"{r['va']:#x} {r['name']} does not match ({why})")
            if y is not None:
                i = self.obj.secs.index(y["section"]) + 1
                self.at[i] = r["va"] - y["start"]
                if r["bytes_ok"]:
                    self.start.append(i)
        self.table = {va for va, name in files.items() if name == self.rel}
        for va in sorted(self.table - have):
            self.problem("FUNCTION", f"{va:#x} belongs to this file in config/renderware_{'audio_' if self.audio else ''}functions.csv and has no source here")
        self.have, self.open = have, {r["va"] for r in self.f.results if not r["bytes_ok"]}

    def follow(self):
        """the address of everything the matching functions refer to, and of what that refers to"""
        work, seen, claims = list(self.start), set(self.start), {}
        while work:
            i = work.pop()
            s, va = self.obj.secs[i - 1], self.at[i]
            game = rwmatch.read(va, len(s["body"]))
            for o, (sy, ty) in sorted(s["relocs"].items()):
                if o + 4 > len(game):
                    continue
                add, got = struct.unpack_from("<i", s["body"], o)[0], struct.unpack_from("<I", game, o)[0]
                base = (got - add if ty == Coff.DIR32 else va + o + 4 + got - add) & 0xFFFFFFFF
                if sy["sec"] <= 0:
                    self.uses.setdefault(sy["name"], {}).setdefault(base, []).append(va + o)
                    continue
                j, a = sy["sec"], base - sy["value"]
                claims.setdefault(j, {}).setdefault(a, []).append(va + o)
                self.at.setdefault(j, a)
                if j not in seen and (not self.obj.secs[j - 1]["ch"] & 0x20 or self.code_fits(j)):
                    seen.add(j)
                    work.append(j)
        for j, c in claims.items():
            if len(c) > 1:
                self.problem("PLACE", f"{self.label(j)}: its users put it at " + " and ".join(f"{a:#x} (used at {w[0]:#x})" for a, w in sorted(c.items())[:3])
                             + ("; two variables of the object stand further apart than in the game, or in another order" if len(self.members(j)) > 1 else ""))
        for n, c in self.uses.items():
            if len(c) > 1:
                self.problem("NAME", f"{n} would stand at " + " and ".join(f"{a:#x} (used at {w[0]:#x})" for a, w in sorted(c.items())[:3]))

    def code_fits(self, i):
        """a function reached through another one's call: only one with the game's bytes can say where things are"""
        s = self.obj.secs[i - 1]
        game, mask = rwmatch.read(self.at[i], len(s["body"])), {k for o in s["relocs"] for k in range(o, o + 4)}
        fits = len(game) == len(s["body"]) and all(k in mask or game[k] == s["body"][k] for k in range(len(game)))
        # (`// EXTERN:` on a body: the game has it folded into an equal function of another object)
        if self.is_extern(i):
            if not fits:
                self.problem("FUNCTION", f"{self.label(i)} is `// EXTERN: {self.at[i]:#x}`, and the game's function there has other bytes")
        elif self.at[i] not in {r["va"] for r in self.f.results}:
            self.problem("FUNCTION", f"{self.label(i)} is called at {self.at[i]:#x} and has no `// FUNCTION:` line" + ("" if fits else "; its bytes differ"))
        return fits

    def is_extern(self, i):
        return any(k == "EXTERN" and va == self.at.get(i) and n in self.names(i) for k, va, n in self.f.all_ann)

    def search(self):
        """sections nobody refers to: a variable's annotation, or for a text its own bytes"""
        known = {n: va for k, va, n in self.f.all_ann if k == "GLOBAL"}
        for i, s in enumerate(self.obj.secs, 1):
            if i in self.at or s["name"] not in (".rdata", ".data", ".bss") or not s["body"]:
                continue
            at = {known[rwmatch.plain(y["name"])] - y["value"] for y in self.members(i) if rwmatch.plain(y["name"]) in known}
            if not at and s["name"] == ".rdata" and len(s["body"]) >= 12 and not s["relocs"]:
                hay, k = rwmatch.read(RDATA[0], RDATA[1] - RDATA[0]), -1
                while (k := hay.find(s["body"], k + 1)) >= 0:
                    at.add(RDATA[0] + k)
            if len(at) == 1:
                self.at[i] = at.pop()
            elif s["ch"] & 0x1000 and not self.obj.secs[i - 1]["relocs"] and not any(n.startswith(("??_C@", "__real@")) for n in self.names(i)):
                pass                            # a table of the D3D header that nothing uses: /OPT:REF drops it
            elif s["ch"] & 0x1000:
                self.notes.append(f"{self.label(i)}: used by no function of the game's; the linker may still place it")
            else:
                self.problem("UNUSED", f"{self.label(i)} ({len(s['body'])} bytes): " + ("its place is not known" if not at else "found at several places"))

    def members(self, i):
        name = self.obj.secs[i - 1]["name"]
        return sorted((y for y in self.obj.syms.values() if y["sec"] == i and y["cls"] in (2, 3) and y["name"] != name and
                       not re.match(r"\$[LS]", y["name"])), key=lambda y: y["value"])

    def names(self, i):
        return [rwmatch.plain(y["name"]) for y in self.members(i)]

    def label(self, i):
        m = self.names(i)
        return self.obj.secs[i - 1]["name"] + (" " + ", ".join(m[:3]) + (" .." if len(m) > 3 else "") if m else "")

    # -- the linker's layout ------------------------------------------------------------------------------------------
    def lay_out(self, g):
        """The longest chain of sections of group g in which each stands where the linker puts it behind the last one. What is not in it is a
        constant an earlier object already has, a function folded into an equal one elsewhere, or an obstacle."""
        rows = [(i, self.at[i], rwmatch.game_size(self.at[i], len(s["body"])) if self.at[i] in self.open else len(s["body"]), align_of(s["ch"]),
                 bool(s["ch"] & 0x1000)) for i, s in enumerate(self.obj.secs, 1) if s["name"] == g and i in self.at and s["body"]]
        for r in [r for r in rows if g == ".rdata" and r[4] and not RDATA[0] <= r[1] < RDATA[1]]:       # 1.0f, 2000.0f ..: the game's code generation has it
            self.apart[r[0]] = r[1]
            rows.remove(r)
        best, missing = [], sorted(self.table - self.have)

        def follows(r, va, al):
            """section r is the last one in front of va, or only functions that are not written yet stand between them"""
            return up(r[1] + r[2], al) == va or g == ".text" and r[1] < va and any(r[1] < m < va for m in missing)

        for k, (i, va, size, al, _c) in enumerate(rows):
            prev = max((b for b, r in zip(best, rows) if follows(r, va, al)), key=len, default=[])
            best.append(prev + [k])
        # a run with the file's own (not shared) data in it wins over a longer one of constants
        chain = max(best, key=lambda c: (any(not rows[k][4] for k in c) if g != ".text" else 0, len(c)), default=[])
        if not chain:
            return
        a, b = rows[chain[0]][1], rows[chain[-1]][1] + rows[chain[-1]][2]
        self.runs[g] = (a, b)
        for k, (i, va, size, al, comdat) in enumerate(rows):
            if k in chain:
                if va % al:
                    self.problem("PLACE", f"{self.label(i)} is {al}-aligned here, the game has it at {va:#x}")
                continue
            before = [rows[c] for c in chain if c < k]
            want = up(before[-1][1] + before[-1][2], al) if before else None
            shared = comdat and (va < a or not RDATA[0] <= va < RDATA[1]) if g == ".rdata" else \
                g == ".text" and va not in self.table and (self.is_extern(i) or not self.audio and not any(lo <= va < hi for lo, hi in rwmatch.GRAPHICS))
            if g == ".rdata" and not shared and comdat and any(rows[c][1] == va for c in chain):
                shared = True
            if shared:
                self.apart[i] = va
                continue
            if g == ".text" and self.is_extern(i) and any(rows[c][1] == va for c in chain):
                continue                        # equal to another function of this object: /OPT:ICF makes one of the two, as in the game (0x20E280)
            where = f"the linker puts it at {want:#x}, behind {self.label(before[-1][0])}" if want else \
                f"it is written in front of {self.label(rows[chain[0]][0])} ({a:#x})"
            self.problem("PLACE", f"{self.label(i)} stands at {va:#x} in the game; {where}")

    def contents(self):
        for i, va in sorted(self.at.items()):
            s = self.obj.secs[i - 1]
            if s["ch"] & 0x20:
                continue
            game = rwmatch.read(va, len(s["body"])).ljust(len(s["body"]), b"\0")
            mask = {k for o in s["relocs"] for k in range(o, o + 4)}
            bad = [k for k in range(len(game)) if k not in mask and game[k] != s["body"][k]]
            if bad:
                m = [y for y in self.members(i) if y["value"] <= bad[0]]
                self.problem("VALUE", f"{rwmatch.plain(m[-1]['name']) if m else self.label(i)}+{bad[0] - (m[-1]['value'] if m else 0):#x}: "
                             f"{s['body'][bad[0]:bad[0] + 4].hex()}, the game has {game[bad[0]:bad[0] + 4].hex()} at {va + bad[0]:#x}")

    # -- names --------------------------------------------------------------------------------------------------------
    def in_run(self, va):
        return next((g for g, (a, b) in self.runs.items() if a <= va < b), None)

    def inside_code(self, va):
        """the middle of a function: no object can name that, so a number that looks like it is no address (0x1D8800 at 0x233A4)"""
        return self.in_run(va) == ".text" and va not in self.at.values()

    def symbol_at(self, va):
        """(public name, distance) in front of an address inside the object; name None if only statics are there"""
        for i, a in self.at.items():
            s = self.obj.secs[i - 1]
            if i not in self.apart and a <= va < a + len(s["body"]):
                y = [y for y in self.members(i) if (y["cls"] == 2 or i in self.exported) and y["value"] <= va - a]
                return (y[-1]["name"], va - a - y[-1]["value"]) if y else (None, 0)
        return None, 0

    def static_at(self, va):
        for i, a in self.at.items():
            if a <= va < a + len(self.obj.secs[i - 1]["body"]):
                y = [y for y in self.members(i) if y["value"] <= va - a]
                return rwmatch.plain(y[-1]["name"]) if y else self.label(i)
        return "the padding"

    def public(self):
        """{public name: address} of what stands in the object's runs"""
        return {y["name"]: self.at[y["sec"]] + y["value"] for y in self.obj.syms.values()
                if y["sec"] > 0 and y["cls"] == 2 and y["sec"] in self.at and y["sec"] not in self.apart}

    def linkable(self):
        """the object as it goes on the link: a copy in which the `exported` statics are public (one byte of the symbol table each)"""
        if not self.exported:
            return self.path
        d = bytearray(self.obj.d)
        table = struct.unpack_from("<I", d, 8)[0]
        for n, y in self.obj.syms.items():
            if y["sec"] in self.exported and y["func"]:
                d[table + 18 * n + 16] = 2
        path = self.path[:-4] + ".public.obj"
        with open(path, "wb") as f:
            f.write(d)
        return path

    def rename(self, names):
        """{old: new}: the object goes on the link as a copy in which these symbols have another name"""
        if not any(y["name"] in names for y in self.obj.syms.values()):
            return
        d = bytearray(self.obj.d)
        table, nsym = struct.unpack_from("<II", d, 8)
        end = table + 18 * nsym
        for n, y in self.obj.syms.items():
            if y["name"] in names:
                struct.pack_into("<II", d, table + 18 * n, 0, len(d) - end)
                d += names[y["name"]].encode() + b"\0"
        struct.pack_into("<I", d, end, len(d) - end)
        self.path = self.path[:-4] + ".renamed.obj"
        with open(self.path, "wb") as f:
            f.write(d)
        self.obj = rwmatch.Obj(self.path)
        self.uses = {names.get(n, n): c for n, c in self.uses.items()}
        self.alias = {names.get(n, n): names.get(t, t) for n, t in getattr(self, "alias", {}).items()}

    def redirect(self, names):
        """{address: name}: what refers to a function the game has folded into an equal one of another object refers to that one's name. /OPT:ICF does the same,
        but which copy it keeps is the outcome of a sort. Ours is then used by nothing and /OPT:REF drops it."""
        secs = {i: names[va] for i, va in self.apart.items() if self.obj.secs[i - 1]["ch"] & 0x20}
        if not secs:
            return
        d = bytearray(self.obj.d)
        table, nsym = struct.unpack_from("<II", d, 8)
        end, new, more, texts = table + 18 * nsym, {}, bytearray(), bytearray()
        size = struct.unpack_from("<I", d, end)[0]
        for name in sorted(set(secs.values())):
            new[name] = nsym + len(new)
            more += struct.pack("<IIIhHBB", 0, size + len(texts), 0, 0, 0x20, 2, 0)
            texts += name.encode() + b"\0"
        own = {}
        for n, y in self.obj.syms.items():
            if y["sec"] in secs and y["name"] != self.obj.secs[y["sec"] - 1]["name"]:
                own[n] = new[secs[y["sec"]]]
                if y["cls"] == 2:               # its public name belongs to the function that stays
                    struct.pack_into("<II", d, table + 18 * n, 0, size + len(texts))
                    texts += y["name"].encode() + b"__folded\0"
        for i in range(struct.unpack_from("<H", d, 2)[0]):
            at, _lines, count = struct.unpack_from("<IIH", d, 20 + 40 * i + 24)
            for o in range(at, at + 10 * count, 10):
                k = struct.unpack_from("<I", d, o + 4)[0]
                if k in own:
                    struct.pack_into("<I", d, o + 4, own[k])
        struct.pack_into("<I", d, 12, nsym + len(new))
        struct.pack_into("<I", d, end, size + len(texts))
        self.path = self.path[:-4] + ".folded.obj"
        with open(self.path, "wb") as f:
            f.write(d[:end] + more + d[end:] + texts)
        self.obj = rwmatch.Obj(self.path)

    def folded(self):
        return {va: len(self.obj.secs[i - 1]["body"]) for i, va in self.apart.items() if self.obj.secs[i - 1]["ch"] & 0x20}

    def shared(self):
        """{address: (size, name)} of constants whose first copy is another object's"""
        out = {}
        for i, va in self.apart.items():
            s = self.obj.secs[i - 1]
            if not s["ch"] & 0x20:
                out[va] = (len(s["body"]), next(y["name"] for y in self.obj.syms.values() if y["sec"] == i and y["cls"] == 2))
        return out


_RELOCS = None


def relocs():
    global _RELOCS
    if _RELOCS is None:
        from relocs import exceptions
        never = exceptions()                # (config/not_relocs.csv)
        with open(repo_paths.build_map("relocs.csv")) as f:
            _RELOCS = [r for r in ((int(r["site_va"], 16), r["type"], int(r["target_va"], 16)) for r in csv.DictReader(f)) if never.get(r[0]) != r[2]]
    return _RELOCS


def references_into(p):
    """STATIC: what stands outside of the file and refers to something only the file can name"""
    seen = {}
    for site, _t, tgt in relocs():
        if p.in_run(tgt) and not p.in_run(site) and not p.inside_code(tgt) and p.symbol_at(tgt)[0] is None:
            seen.setdefault(tgt, []).append(site)
    for tgt, sites in sorted(seen.items()):
        text = f"{p.static_at(tgt)} ({tgt:#x}) is used from outside the file, at {', '.join(f'{s:#x}' for s in sites[:3])}" + \
            (f" and {len(sites) - 3} more places" if len(sites) > 3 else "")
        i = next((i for i, a in p.at.items() if a == tgt and p.obj.secs[i - 1]["ch"] & 0x20), None)
        if i is None:
            p.problem("STATIC", text)
            continue
        # two equal functions are one in the image (/OPT:ICF), so a static one can have users in another object: 0x1E0DC0 is also RenderWare Audio's
        p.exported.add(i)
        p.notes.append(f"static {text}: it was public, or an equal function of that object was folded into it (the link gives it a public name)")


def load(filters=(), out=OUT):
    """[Placed] of the named files, or of all"""
    os.makedirs(os.path.join(out, "obj"), exist_ok=True)
    files = {int(r["address"], 16): r["file"] for r in rwmatch.table()}         # Graphics and Audio
    names, got = rwmatch.Names(), []
    for src in rwmatch.sources(filters):
        o = os.path.join(out, "obj", re.sub(r"[\\/]", "__", os.path.relpath(src, rwmatch.SRC))[:-2] + ".obj")
        f = rwmatch.File(src, names, out=o)
        f.path = o
        p = Placed(f, files)
        if p.obj is not None:
            references_into(p)
        got.append(p)
    return got


def agree(placed):
    """NAME obstacles between files that go in together: both sides of a reference must use one name"""
    home = {}
    for p in placed:
        p.alias = {}
        for n, va in p.public().items():
            q = home.setdefault(n, (va, p))
            if q[0] != va:
                p.problem("NAME", f"{n} is defined here for {va:#x} and in {q[1].rel} for {q[0]:#x}")
    where = {}
    for p in placed:
        for n, c in p.uses.items():
            va = next(iter(c))
            if n.startswith("__imp_"):
                continue
            q = where.setdefault(n, (va, p))
            if q[0] != va:
                p.problem("NAME", f"{n} is {va:#x} here and {q[0]:#x} in {q[1].rel}")
            if n in home and home[n][0] != va:
                p.problem("NAME", f"{n} is {va:#x} here and {home[n][0]:#x} in {home[n][1].rel}, which defines it")
            other = next((q for q in placed if q.in_run(va)), None)
            if other is not None and n not in home:
                name, i = other.symbol_at(va)[0], next((i for i, a in other.at.items() if a == va), None)
                s = other.obj.secs[i - 1] if i else None
                said = any(kind == "EXTERN" and a == va and m == rwmatch.plain(n) for q in [p] + placed for kind, a, m in q.f.all_ann)
                if name and s and s["ch"] & 0x20 and (said or not s["relocs"] and len(s["body"]) <= 16):
                    # `return 1` and the like: the linker made one function of several (0x1E8760); or the source says so with `// EXTERN:` (0x1F09B0)
                    p.alias[n] = name
                    p.notes.append(f"{n} ({va:#x}) is {name} in {other.rel}: equal functions folded into one, or one name is wrong")
                    continue
                p.problem("NAME", f"{n} ({va:#x}) is called {other.symbol_at(va)[0] or other.static_at(va) + ' (static)'} in {other.rel}")


def other_names(placed, rows=None):
    """{public name: new name} for functions and variables of ours whose name the game's sources (config/symbols.csv) give to another address. A call of the
    game's would go to the wrong place and nothing would report it: RwEngineOpen is 0x1DD490 in render/graphicsmgr.cpp and 0x1DB150 in badevice.c."""
    if rows is None:
        with open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8") as f:
            rows = [(int(r["address"], 16), r["name"]) for r in csv.DictReader(f)]
    theirs, out = {}, {}
    for va, n in rows:
        theirs.setdefault(n, set()).add(va)
    for p in placed:
        for n, va in p.public().items():
            t = theirs.get(n[1:] if n.startswith("_") else n)
            if t and va not in t:
                out[n] = f"{n}__{va:08x}"
                print(f"  {rwmatch.plain(n)}: {va:#x} in {p.rel}, {min(t):#x} in config/symbols.csv; one of them is wrong. Linked as {out[n]}")
    return out


class Plan:
    """What a link needs to know of the files that go in."""

    def __init__(self, placed):
        self.files = sorted((p for p in placed if p.runs), key=lambda p: min(p.runs.get(g, (1 << 32,))[0] for g in (".text",)))
        self.holes = {g: sorted((p.runs[g][0], p.runs[g][1], k) for k, p in enumerate(self.files) if g in p.runs) for g in GROUPS}
        self.home, self.where, self.shared, self.folded, self.alias = {}, {}, {}, {}, {}
        for (a, b, j), (c, d, k) in zip(self.holes[".rdata"], self.holes[".rdata"][1:]):
            assert b <= c, f"{self.files[j].rel} and {self.files[k].rel} both have {c:#x}"
        for p in self.files:
            self.alias.update(getattr(p, "alias", {}))
            self.home.update(p.public())
        for p in self.files:
            self.where.update({n: next(iter(c)) for n, c in p.uses.items() if n not in self.home and not n.startswith("__imp_")})
            self.shared.update({va: v for va, v in p.shared().items() if not self.hole(va)})
            names = {}
            for va in p.folded():
                h = self.hole(va)
                names[va] = self.files[h[1]].symbol_at(va)[0] if h else "_rwfold_%08x" % va
                assert names[va], "0x%X: a function of ours is folded into a static one that no copy refers to" % va
                if not h:
                    self.where[names[va]] = va
                self.folded[va] = names[va]
            p.redirect(names)

    def hole(self, va):
        return next(((g, k) for g, h in self.holes.items() for a, b, k in h if a <= va < b), None)

    def unread(self):
        """Names an object asks for and nothing in the image reads: __fltused (every object with floats has it, to bring the C library's float start-up in), and
        what the D3D header's inline functions call, whose own copies /OPT:REF drops again. The linker wants a definition all the same."""
        ask = {y["name"] for p in self.files for y in p.obj.syms.values() if y["sec"] == 0 and y["cls"] == 2 and not y["value"]}
        return sorted(n for n in ask if n not in self.home and n not in self.where and n not in self.alias and n not in self.folded.values() and
                      not n.startswith("__imp_"))

    def unused(self):
        """Public functions of ours nothing in the game's image refers to: /OPT:REF would drop them. There is one in all of RenderWare, 0x204670;
        the game has it because of something that is not in the image. Our link names them in a section imagebld throws away, or on its command line."""
        used = {t for _s, _y, t in relocs()}
        return sorted(n for p in self.files for n, va in p.public().items() if p.in_run(va) == ".text" and va not in used and
                      any(va == a and p.obj.secs[i - 1]["ch"] & 0x1000 for i, a in p.at.items()))

    def order_errors(self):
        """groups in which the files do not follow each other as their code does"""
        return [f"{g}: {self.files[k].rel} stands in front of {self.files[j].rel}" for g, h in self.holes.items()
                for (_a, _b, j), (_c, _d, k) in zip(h, h[1:]) if k < j]


# ---- the link --------------------------------------------------------------------------------------------------------
def pieces_of(x, plan, iat_end):
    """[(blob number, XBE section, start, end, output section, (symbol, kind) of a COMDAT or None)]. Blob k stands in front of object k. .data's zero-filled tail
    is .bss, and .bss follows all .data"""
    out = []
    comdats = {va: (size, name, "shared") for va, (size, name) in plan.shared.items()}
    for s in x.sections:
        if s["name"] in INSERTED or s["name"] in GENERATED:
            continue
        lo, end = iat_end if s["name"] == ".rdata" else s["va"], s["va"] + s["vsize"]
        parts = [(s["name"], lo, end)]
        if s["name"] == ".data":
            # the linker begins .bss on the largest alignment any part of it asks for; nothing refers to the bytes in between
            raw = s["va"] + s["rsize"]
            al = max([align_of(q["ch"]) for p in plan.files for q in p.obj.secs if q["name"] == ".bss"], default=1)
            parts = [(".data", lo, raw), (".bss", up(raw, al), end)]
        for g, a, b in parts:
            holes = [h for h in plan.holes.get(g, ()) if a <= h[0] < b]
            marks = {a, b} | {v for h in holes for v in h[:2]} | {v for va, c in comdats.items() if a <= va < b for v in (va, va + c[0])}
            marks = sorted(marks)
            for u, v in zip(marks, marks[1:]):
                if any(h[0] <= u < h[1] for h in holes):
                    continue
                k = max((h[2] + 1 for h in holes if h[1] <= u), default=0)
                # what follows our last object is the libraries' and, at 0x3B1684, the game's own code generation: 1.0f, 2.0f and 0.5f stand there,
                # named before RenderWare is loaded. So the first copy has it, in a group of sections that sorts behind all others
                last = g == ".rdata" and holes and u >= holes[-1][1]
                out.append((0 if last else k, s, u, v, ".rdata$z" if last else g, comdats[u][1:] if u in comdats else None))
    return out


def link(x, plan, out, verbose=False):
    """links and returns (exe, map file)"""
    n = 0
    while struct.unpack_from("<I", x.read_va(x.kthunk + 4 * n, 4))[0]:
        n += 1
    iat_end = x.kthunk + 4 * (n + 1)
    thunks, ords = struct.unpack("<%dI" % n, x.read_va(x.kthunk, 4 * n)), kernel_ordinal_names()
    pieces = sorted(pieces_of(x, plan, iat_end), key=lambda p: p[2])
    starts = [p[2] for p in pieces]
    with open(repo_paths.build_map("functions.csv")) as f:
        funcs = {int(r["va"], 16) for r in csv.DictReader(f)}

    def piece_of(va):
        i = bisect.bisect_right(starts, va) - 1
        while i >= 0:
            if va < pieces[i][3] or va == pieces[i][3]:
                return i
            i -= 1
            if i >= 0 and pieces[i][3] < va:
                return None
        return None

    lost = []

    def symbol(t):
        if x.kthunk <= t < iat_end - 4 and (t - x.kthunk) % 4 == 0:
            return "__imp_" + ords[thunks[(t - x.kthunk) // 4] & 0xFFFF], 0
        h = plan.hole(t)
        if h:
            name, add = plan.files[h[1]].symbol_at(t)
            if name:
                return name, add
            lost.append(t)
        return ("_f_%08x" if t in funcs else "_d_%08x") % t, 0

    defs, per, first_va = {}, {}, min(s["va"] for s in x.sections)
    for site, typ, tgt in relocs():
        i = piece_of(site)
        if i is None or plan.hole(site) or x.kthunk <= site < iat_end or tgt < first_va or not pieces[i][2] <= site < pieces[i][3]:
            continue
        if piece_of(tgt) is None and not plan.hole(tgt) and not x.kthunk <= tgt < iat_end:
            continue                                                               # no address (as in delink.py)
        h = plan.hole(tgt)
        if h and plan.files[h[1]].inside_code(tgt):
            continue
        name, add = symbol(tgt)
        if name[:3] in ("_f_", "_d_"):
            defs[name] = tgt
        per.setdefault(i, []).append((site, typ, name, add))
    defs.update({name: va for name, va in plan.where.items() if not plan.hole(va)})
    byp = {}
    for name, va in defs.items():
        i = piece_of(va)
        if i is not None:
            byp.setdefault(i, []).append((va, name))
    names = [s["name"] for s in x.sections]
    first_data = names.index(".rdata")
    blobs = [Coff() for _ in range(len(plan.files) + 1)]
    for i, (k, s, lo, hi, group, comdat) in enumerate(pieces):
        c, rend = blobs[k], s["va"] + s["rsize"]
        if group == ".bss":
            idx, data = c.section(".bss", None, Coff.BSS & ~0xF00000 | Coff.align_flag(1), size=hi - lo), None
        else:
            data = bytearray(x.read_va(lo, max(0, min(hi, rend) - lo)) if lo < rend else b"")
            data += bytes(hi - lo - len(data))
            chars = chars_for(s["name"], s["flags"], names.index(s["name"]) < first_data)
            idx = c.section(group, data, chars, comdat=2 if comdat else 0)
            if comdat:
                c.symbol(comdat[0], idx, 0)
        for site, typ, sym, add in per.get(i, ()):
            struct.pack_into("<i", data, site - lo, add)
            c.reloc(idx, site - lo, sym, Coff.DIR32 if typ == "DIR32" else Coff.REL32)
        for va, name in byp.get(i, ()):
            if not comdat or name != comdat[0]:
                c.symbol(name, idx, va - lo)
        if lo <= x.entry < hi:
            c.symbol("_blob_entry", idx, x.entry - lo)
        if lo <= x.hdr["tls_addr"] < hi:
            c.symbol("__tls_used", idx, x.hdr["tls_addr"] - lo)
    line = []
    for k, c in enumerate(blobs):
        if c.sections:
            line.append(os.path.join(out, "blob_%02d.obj" % k))
            c.write(line[-1])
        if k < len(plan.files):
            line.append(plan.files[k].linkable())
    if lost:
        print("the copies refer to %d places in our objects that have no public name: %s" % (len(set(lost)), " ".join("0x%X" % t for t in sorted(set(lost))[:20])))
    impo, exe, mapf = (os.path.join(out, f) for f in ("imports.obj", "default.exe", "rwlink.map"))      # (not default.map: "p4x" 6)

    imp, include = Coff(), ["/ALTERNATENAME:%s=%s" % a for a in sorted(plan.alias.items())] + ["/INCLUDE:" + n for n in plan.unused()]
    si = imp.section(".idref", bytes(4 * n), CNT_INIT | MEM_READ | MEM_DISCARDABLE)
    for name in plan.unread():
        imp.symbol(name, si, 0)
    for i, t in enumerate(thunks):
        imp.reloc(si, 4 * i, "__imp_" + ords[t & 0xFFFF])
    libs = b"".join(struct.pack("<8s4H", a.encode(), mj, mn, bd, fl) for a, mj, mn, bd, fl in x.libs)
    imp.section(".XBLD$V", libs, CNT_INIT | MEM_READ | MEM_WRITE | MEM_DISCARDABLE | Coff.align_flag(4))
    imp.write(impo)
    if os.path.exists(exe):
        os.remove(exe)
    rsp = os.path.join(out, "link.rsp")
    with open(rsp, "w") as f:
        f.write("\n".join('"%s"' % a for a in [*include, "/MAP:" + mapf, "/OUT:" + exe, impo, *line]))
    r = xdk.run("link", ["/nologo", "/MACHINE:I386", "/SUBSYSTEM:XBOX", "/NODEFAULTLIB", "/ENTRY:blob_entry", "/OPT:REF", "/OPT:ICF",
                         "@" + rsp, "xboxkrnl.lib"], capture_output=True, text=True, timeout=200)
    for text in (r.stdout + r.stderr).strip().splitlines()[:25]:
        print("link: " + text)
    if not os.path.exists(exe):
        sys.exit("the link failed")
    return exe, mapf


def compare(x, new, exe, mapf, plan, verbose=False):
    """prints what differs; (bytes that differ, symbols that stand elsewhere)"""
    delta = pe_text_va(exe) - next(s["va"] for s in x.sections if s["name"] == ".text")
    at = {}
    with open(mapf, errors="replace") as f:
        for text in f:
            m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s", text)
            if m:
                at.setdefault(m.group(1), int(m.group(2), 16) - delta)
    total, elsewhere, ours = 0, 0, 0
    for p in plan.files:
        diff = {}
        for g, (a, b) in p.runs.items():
            u, v = memory(new, a, b), memory(x, a, b)
            d = [k for k in range(b - a) if u[k] != v[k]]
            ours += b - a if g != ".bss" else 0
            if d:
                diff[g] = "%s %d of %d, first at 0x%X" % (g, len(d), b - a, a + d[0])
                total += len(d)
        moved = sorted((va, n, at[n]) for n, va in p.public().items() if n in at and at[n] != va)
        elsewhere += len(moved)
        if verbose or diff or moved:
            print("  %-34s %s" % (p.rel, "; ".join(diff.values()) or "all bytes equal"))
        for va, n, a in moved[:None if verbose else 3]:
            print("      %s stands at 0x%X, the game's at 0x%X (%+d)" % (n, a, va, a - va))
    rest = 0
    for s in x.sections:
        if s["name"] in INSERTED or s["name"] in GENERATED:
            continue
        u, v = memory(new, s["va"], s["va"] + s["vsize"]), memory(x, s["va"], s["va"] + s["vsize"])
        if u != v:
            d = [s["va"] + k for k in range(len(v)) if u[k] != v[k]]
            d = [va for va in d if not plan.hole(va)]
            rest += len(d)
            if d:
                print("  %s outside our objects: %d bytes differ, first at 0x%X" % (s["name"], len(d), d[0]))
    print("%d files, %d bytes of our own; %d bytes differ in them, %d in the rest; %d names stand elsewhere" % (len(plan.files), ours, total, rest, elsewhere))
    return total + rest, elsewhere


def build(placed, out, verbose=False):
    """links the files into the copy of the game; True when the XBE is the original's"""
    from xbe import Xbe
    x = rwmatch.game()
    plan = Plan(placed)
    wrong = plan.order_errors()
    for t in wrong:
        print("  ORDER of files: " + t)
    exe, mapf = link(x, plan, out, verbose)
    xbe_out = os.path.join(out, "default.xbe")
    r = xdk.run("imagebld", imagebld_args(x, exe, xbe_out, out), capture_output=True, text=True, timeout=200)
    if r.returncode:
        print(r.stdout + r.stderr)
        return False
    if compare(x, Xbe(xbe_out), exe, mapf, plan, verbose)[0]:
        return False
    if verbose:
        verify_sections(x, Xbe(xbe_out))
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "xbe_finalize.py"), xbe_out, os.path.join(out, "default.final.xbe")],
                       cwd=ROOT, capture_output=True, text=True, timeout=200)
    said = (r.stdout + r.stderr).strip().splitlines()
    print("\n".join(said[:-1] if r.returncode else [t for t in said if "SHA-1" in t][:1]))
    print("Our own in it: the %d files above. Everything else is copied from the original." % len(plan.files))
    return r.returncode == 0


# ---- the real final link (tools/finallink.py --own-rw) ----------------------------------------------------------------
def multiplied(path, out, wanted, copies=FOLD_COPIES):
    """(out, [public names of the copies]): the object with each function of `wanted` {public name} standing `copies` times more behind itself, for /OPT:ICF
    as finallink.fold_object() does it: any of the equal copies gives the same image, and the linker drops the others."""
    d = open(path, "rb").read()
    machine, nsec, stamp, table, nsym, opt, flags = struct.unpack_from("<HHIIIHH", d, 0)
    heads = [bytearray(d[20 + 40 * i:60 + 40 * i]) for i in range(nsec)]
    o = rwmatch.Obj(path)
    twin = {y["sec"]: n for n, y in ((y["name"], y) for y in o.syms.values()) if n in wanted and y["sec"] > 0}
    assert all(not o.secs[i - 1]["relocs"] for i in twin), "a function with relocations cannot be repeated like this"
    number, new, k = {}, [], 0
    for i, h in enumerate(heads, 1):
        number[i] = len(new) + 1
        new += [h] * (1 + (copies if i in twin else 0))
    shift = 40 * (len(new) - nsec)
    for h in heads:
        for off in (20, 24, 28):                # raw data, relocations, line numbers
            v = struct.unpack_from("<I", h, off)[0]
            if v:
                struct.pack_into("<I", h, off, v + shift)
    syms, strings, k = bytearray(d[table:table + 18 * nsym]), bytearray(d[table + 18 * nsym:]), 0
    aux_of = {}
    while k < nsym:
        sec, _typ, cls, aux = struct.unpack_from("<hHBB", syms, 18 * k + 12)
        if sec > 0:
            struct.pack_into("<h", syms, 18 * k + 12, number[sec])
            if cls == 3 and aux:                # a section's own symbol: its checksum; and which section an associated one belongs to
                aux_of[sec] = bytes(syms[18 * k + 18:18 * k + 36])
                assoc = struct.unpack_from("<H", syms, 18 * k + 18 + 12)[0]
                if assoc:
                    struct.pack_into("<H", syms, 18 * k + 18 + 12, number[assoc])
        k += 1 + aux
    names, more = [], bytearray()
    for sec, n in twin.items():
        for m in range(copies):
            names.append("_fold%d%s" % (m, n))
            more += struct.pack("<8sIhHBB", b".text", 0, number[sec] + 1 + m, 0, 3, 1) + aux_of[sec]
            more += struct.pack("<IIIhHBB", 0, len(strings), 0, number[sec] + 1 + m, 0x20, 2, 0)
            strings += names[-1].encode() + b"\0"
    struct.pack_into("<I", strings, 0, len(strings))
    with open(out, "wb") as f:
        f.write(struct.pack("<HHIIIHH", machine, len(new), stamp, table + shift, nsym + len(more) // 18, opt, flags) + b"".join(new) +
                d[20 + 40 * nsec:table] + syms + more + strings)
    return out, names


class FinalPart:
    """What finallink.py --own-rw needs. The complete files' objects go into b3rw.lib (b3rw2.lib behind 0x24D594) among the parts that stay copies; the
    linker loads the members in the order of names(), piece, object, piece .., so each section comes to the game's place."""
    SECOND = 0x24D594

    def __init__(self, x, out):
        self.x, self.out = x, out
        good = [p for p in load(out=out) if not p.problems]
        agree(good)
        for p in good:
            for _k, text in p.problems:
                print(f"  {p.rel} stays a copy: {text}")
        good = [p for p in good if not p.problems]
        self.renamed = other_names(good)
        for p in good:
            p.rename(self.renamed)
        self.plan = Plan([p for p in good if not p.problems])
        self.files, self.home, self.uses = self.plan.files, dict(self.plan.home), self.plan.where
        for p in self.files:                    # world/bameshop.c is static all through and nobody refers to it: one name, so that a library can bring it
            if not p.exported and not any(p.in_run(va) for va in p.public().values()):
                p.exported.add(min((va, i) for i, va in p.at.items() if p.in_run(va) == ".text")[1])
        for p in self.files:                    # the statics a copy refers to (Placed.linkable makes them public)
            p.rename({y["name"]: "%s__%08x" % (y["name"], p.at[i]) for i in p.exported for y in p.members(i) if self.home.get(y["name"], p.at[i]) != p.at[i]})
            self.home.update({y["name"]: p.at[i] for i in p.exported for y in p.members(i)})
        self.at = {va: n for n, va in self.home.items() if self.plan.hole(va)}
        self.paths = [p.linkable() for p in self.files]
        self.repeat, self.rows = [], []

    def data_names(self):
        """[(address, size, name)] for mvplink.LIB_DATA: a reference into an object becomes its name, for data with the distance"""
        out, ats = [], sorted(self.at)
        for i, va in enumerate(ats):
            group, k = self.plan.hole(va)
            end = min(self.plan.files[k].runs[group][1], ats[i + 1] if i + 1 < len(ats) else 1 << 32)
            out.append((va, 1 if group == ".text" else end - va, self.at[va]))
        return out

    def no_address(self, tgt):
        """a number in a copy that only looks like an address: the middle of one of our functions"""
        h = self.plan.hole(tgt)
        return bool(h) and self.plan.files[h[1]].inside_code(tgt)

    def repeat_folds(self, vas):
        """the functions at these addresses are the ones into which the game's linker folded others (finallink.folded_functions)"""
        for va in vas if not self.repeat else ():
            h = self.plan.hole(va)
            if h:
                k = h[1]
                self.paths[k], names = multiplied(self.paths[k], os.path.join(self.out, "obj", "folds_" + os.path.basename(self.files[k].path)), {self.at[va]})
                self.repeat += names
                self.rows.append((self.at[va], va, self.paths[k]))

    def choices(self):
        """rows for linkicf.CHOICES: which of several equal functions has to stay, for the functions repeated here"""
        import linkicf
        out = []
        for name, va, path in self.rows:
            obj = rwmatch.Obj(path)
            secs = [y["sec"] for y in obj.syms.values() if y["sec"] > 0 and y["cls"] == 2 and re.fullmatch(r"(_fold\d+)?" + re.escape(name), y["name"])]
            out.append((".text", f"{name} 0x{va:X}", [(os.path.basename(path), s) for s in secs], linkicf.EQUAL))
        return out

    def cut(self, regions):
        """the regions of RenderWare's copy without our objects' runs. A part begins on the boundary to which the linker fills up anyway"""
        out = []
        for r in regions:
            group = r["sec"]
            holes = [h for h in self.plan.holes.get(group, ()) if h[0] < r["end"] and r["start"] < h[1]]
            if not holes or not r["name"].startswith(("code_", "libd_")):
                out.append(r)
                continue
            lo = r["start"]
            for a, b in [h[:2] for h in holes] + [(r["end"], None)]:        # (a part of 4 or 6 bytes, a constant or `return 1`, can lie inside one)
                if lo < a:
                    out.append(dict(r, name="%s%06x" % (r["name"][:5], lo), start=lo, end=a))
                    if r.get("bss"):
                        out[-1]["raw_end"] = lo
                if b is None:
                    break
                if b >= r["end"]:
                    break
                lo = up(b, r["align"])
                fill = self.x.read_va(b, lo - b) if group != ".bss" else b""
                assert not fill.strip(b"\xcc" if group == ".text" else b"\0"), "0x%X: not what the linker fills up with" % b
        # constants that stand in a part that stays a copy and are used by one of our objects too: under their own names, so that ours are dropped
        for va, (size, name) in sorted(self.plan.shared.items()):
            r = next((r for r in out if r["name"].startswith("libd_") and r["sec"] == ".rdata" and r["start"] <= va < r["end"] and not r.get("label")), None)
            if r is None:
                continue
            tail = up(va + size, 4)
            out += [dict(r, name="libd_%06x" % va, start=va, end=va + size, comdat=2, label=name)] + \
                ([dict(r, name="libd_%06x" % tail, start=tail)] if tail < r["end"] else [])
            r["end"] = va
        return [r for r in out if r["start"] < r["end"]]

    def names(self, regions, sym, second):
        """symbols of the members of b3rw.lib (second: b3rw2.lib) in the order in which they must be loaded"""
        rows = []
        for r in regions:
            if r["name"].startswith(("code_", "libd_")) and self.mine(r["start"]) is second:
                k = max((h[2] + 1 for h in self.plan.holes[r["sec"]] if h[1] <= r["start"]), default=0)
                rows.append((k, 0, r["start"], sym(r["start"])))
        for k, p in enumerate(self.files):
            if (p.runs[".text"][0] >= self.SECOND) is second:
                # (a file can have static functions only, and a public table of them)
                rows.append((k, 1, 0, min((p.in_run(va) != ".text", va, n) for n, va in self.home.items() if p.in_run(va))[2]))
        return [r[3] for r in sorted(rows)]

    def mine(self, va):
        """False for b3rw.lib, True for b3rw2.lib, None for what is not RenderWare's"""
        import finallink
        for second, lib in ((False, "b3rw.lib"), (True, "b3rw2.lib")):
            if any(a <= va < b for n, rs, _x in finallink.BLOB_LIBS if n == lib for a, b in rs) or \
                    any(a <= va < b for n, _s, a, b in finallink.LIB_BLOB_DATA if n == lib):
                return second
        return None

    def members(self, regions, sym):
        """{library: objects to add}. Two small ones: `_b3_rw_second` names b3rw2.lib's members in their order as soon as b3rw.lib is read, which is behind it,
        so they come in the linker's second round over the libraries, where the game has them; `_b3_rw_folds` keeps the copies of repeat_folds() and what nothing refers to"""
        for name, refs in (("second", self.names(regions, sym, True)), ("folds", self.repeat + self.plan.unused())):
            c = Coff()
            i = c.section(".idref", bytes(4 * len(refs) + 4), CNT_INIT | MEM_READ | MEM_DISCARDABLE)
            c.symbol("_b3_rw_" + name, i, 0)
            for k, n in enumerate(refs):
                c.reloc(i, 4 * k, n)
            c.write(os.path.join(self.out, name + ".obj"))
        out = {"b3rw.lib": [os.path.join(self.out, "second.obj"), os.path.join(self.out, "folds.obj")], "b3rw2.lib": []}
        for p, path in zip(self.files, self.paths):
            out["b3rw2.lib" if p.runs[".text"][0] >= self.SECOND else "b3rw.lib"].append(path)
        return out

    def order(self, regions, sym):
        return ["_b3_rw_second"] + self.names(regions, sym, False) + ["_b3_rw_folds"]

    def sections(self):
        """for tools/placerun.py: [(object as the map names it, [(name, distance)], bytes, distances inside address fields, size, the game's address)] of our
        initialised data and .bss"""
        out = []
        for p, path in zip(self.files, self.paths):
            lib = "b3rw2:" if p.runs[".text"][0] >= self.SECOND else "b3rw:"
            for i, va in sorted(p.at.items()):
                s = p.obj.secs[i - 1]
                if s["ch"] & 0x20 or i in p.apart or not p.in_run(va) or s["name"] == ".bss":
                    continue
                names = [(y["name"], y["value"]) for y in p.members(i)]
                out.append((lib + os.path.basename(path), names, s["body"], {o + k for o in s["relocs"] for k in range(4)}, len(s["body"]), va))
        return out

    def summary(self):
        """for summary.json: what in the finished file is made from src/renderware"""
        return dict(files=[p.rel for p in self.files], ranges=[[g, a, b, p.rel] for p in self.files for g, (a, b) in p.runs.items() if g != ".bss"],
                    code=sum(b - a for a, b, _k in self.plan.holes[".text"]), data=sum(b - a for g in (".rdata", ".data") for a, b, _k in self.plan.holes[g]))


def show(p):
    print("%-34s %s" % (p.rel, "complete: " + ", ".join("%s 0x%X-0x%X" % (g, a, b) for g, (a, b) in p.runs.items()) if not p.problems
                        else "%d obstacles" % len(p.problems)))
    for kind, text in p.problems:
        print("  %-9s %s" % (kind, text))
    for text in p.notes:
        print("  note      " + text)


def main(argv=None):
    ap = argparse.ArgumentParser(usage=__doc__)
    ap.add_argument("files", nargs="*")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--no-link", action="store_true", help="with --check: only the obstacles")
    ap.add_argument("--out", default=None)
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args(argv)
    if a.check and not a.files:
        ap.error("--check needs a file")
    out = os.path.abspath(a.out) if a.out else os.path.join(OUT, "check_" + re.sub(r"\W+", "_", a.files[0]).strip("_")) if a.check else OUT
    placed = load(a.files, out)
    if not placed:
        sys.exit("no such file under src/renderware/")
    good = [p for p in placed if not p.problems]
    if a.check:
        for p in placed:
            show(p)
        if len(good) < len(placed):
            return 1
        if a.no_link:
            return 0
    elif a.list:
        for p in placed:
            print("%-34s %s" % (p.rel, "complete" if not p.problems else "%d obstacles: %s %s" % (len(p.problems), *p.problems[0])))
        print("%d of %d files are complete" % (len(good), len(placed)))
        return 0
    agree(good)
    for p in good:
        if p.problems:
            show(p)
    good = [p for p in good if not p.problems]
    if not good:
        return 1
    ok = build(good, out, a.v)
    print("the image is the original's" if ok else "the image differs from the original")
    return 0 if ok and (not a.files or len(good) == len(placed)) else 1


if __name__ == "__main__":
    sys.exit(main())
