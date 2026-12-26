"""(q30x) Function addresses in data (vtables, callback tables) of a linked game of ours against the game's, slot by slot. No compile.

usage: python tools/slotcmp.py LINKDIR [--va 0x3A9154 ..] [--all] [--out F.tsv]
       LINKDIR = a final link (default.unplaced.exe + default.map + src_va.csv) or a relink / ltcgfull folder (game.dll + game.map)

The harness masks addresses, so a virtual slot whose body is a placeholder or defined nowhere matches in every caller and does nothing in the game:
CLobbyClient's per-frame poll went to a stub that way (final-link.md "q28x" 2). This tool pairs every data object of ours with the game's through the
code (the address in the same instruction of the same function) and then through pointers inside paired data, and compares each function address of
the game's table with ours.

Rows: table, slot, kind, the game's function, ours. Kinds:
  UNDEF     ours is a symbol nobody defines (the linker's stub, the image base, zero)                  -> a call does nothing or crashes
  STUB      ours is a trap or a stub object's function                                                  -> the same
  NOTABLE   the whole table has no definition of ours (named only), or its bytes are zero / not code
  OTHER     ours is another function of the game, or one the game does not have, and its body differs   -> look at it
  EQUAL     another function with the same body: harmless, the linker folds one into the other (only with --all)
  MISPAIRED no word at our address is a function: two objects that do not belong together, nothing is said (no error)
Exit 1 when there is a row other than EQUAL. Tests: tools/test_slotcmp.py."""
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

ROOT = repo_paths.ROOT
STUB_OBJ = re.compile(r"mvp_stubs|mvp_traps|fillers|textpad", re.I)
MAPLINE = re.compile(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s(.*)")
DATA = (0x36B7C0, 0x41A7AC)                 # .rdata and the stored part of .data


class Pe:
    def __init__(self, path):
        d = self.d = open(path, "rb").read()
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        n = struct.unpack_from("<H", d, pe + 6)[0]
        opt = struct.unpack_from("<H", d, pe + 20)[0]
        self.base = struct.unpack_from("<I", d, pe + 52)[0]
        self.secs = []
        for i in range(n):
            o = pe + 24 + opt + 40 * i
            vs, va, rs, ro = struct.unpack_from("<4I", d, o + 8)
            self.secs.append((self.base + va, max(vs, rs), rs, ro))

    def rd(self, va, n):
        for a, vs, rs, ro in self.secs:
            if a <= va < a + vs:
                o = va - a
                b = self.d[ro + o:ro + min(rs, o + n)] if o < rs else b""
                return b + bytes(n - len(b))
        return b""

    def u32(self, va):
        b = self.rd(va, 4)
        return struct.unpack("<I", b)[0] if len(b) == 4 else None


def pair(sites, game_u32, ours_u32):
    """{game address: Counter of our addresses} from (game site, our site) pairs"""
    out = collections.defaultdict(collections.Counter)
    for g, o in sites:
        a, b = game_u32(g), ours_u32(o)
        if a is not None and b is not None:
            out[a][b] += 1
    return out


def is_table(slots, is_code):
    """False when no word at our address is a function or an undefined name (zero, the image base): the two objects do not belong together (a
    constant that several instructions share), so nothing is said about the slots"""
    return any(v is not None and (v & 0xFFFF == 0 or is_code(v)) for v in slots)


def verdict(game, ours, same, body_equal, is_undef, is_stub):
    """kind of one slot, or None when it is right"""
    if ours is None or is_undef(ours):
        return "UNDEF"
    if is_stub(ours):
        return "STUB"
    if same(game, ours):
        return None
    return "EQUAL" if body_equal(game, ours) else "OTHER"


def body(md, rd, va, ends, limit=0x800):
    """masked text of a function: absolute addresses and far targets as X, up to `ends` (its size when known) or the first ret / jmp without a branch
    over it"""
    out, far = [], va
    for i in md.disasm(rd(va, min(limit, ends or limit)), va):
        t = i.op_str
        m = re.fullmatch(r"0x([0-9a-f]+)", t)
        if m and (i.mnemonic[0] == "j" or i.mnemonic == "call"):
            a = int(m[1], 16)
            t = "+%x" % (a - va) if va <= a < va + (ends or limit) and i.mnemonic != "call" else "X"
            if i.mnemonic != "call" and t != "X":
                far = max(far, a)
        else:
            t = re.sub(r"0x[0-9a-f]{5,}", "X", t)
        out.append(i.mnemonic + " " + t)
        if i.mnemonic.startswith(("ret", "jmp", "int3")) and i.address >= far:
            break
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir")
    ap.add_argument("--va", nargs="*", default=[])
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "slotcmp.tsv"))
    a = ap.parse_args(argv)
    import capstone
    import harness
    import ltcgfull
    import xbedata
    from xbe import Xbe
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    x = Xbe(repo_paths.orig("default.xbe"))
    final = os.path.exists(os.path.join(a.dir, "default.unplaced.exe"))
    pe = Pe(os.path.join(a.dir, "default.unplaced.exe" if final else "game.dll"))
    syms, names, objof = {}, collections.defaultdict(list), {}
    for line in open(os.path.join(a.dir, "default.map" if final else "game.map"), errors="replace"):
        m = MAPLINE.match(line)
        if m:
            v = int(m[2], 16)
            syms[m[1]] = v
            names[v].append(m[1])
            objof[m[1]] = m[3].split()[-1] if m[3].split() else ""

    xsecs = [(s["va"], s["vsize"], s["raw"], s["rsize"]) for s in x.sections]

    def grd(va, n):
        for s, vs, raw, rs in xsecs:
            if s <= va < s + vs:
                b = x.d[raw + va - s:raw + min(rs, va - s + n)] if va - s < rs else b""
                return b + bytes(n - len(b))
        return b""

    def gu32(va):
        b = grd(va, 4)
        return struct.unpack("<I", b)[0] if len(b) == 4 else None

    funcs = {int(r["va"], 16): r["name"] for r in csv.DictReader(open(repo_paths.build_map("functions.csv")))}
    starts = sorted(set(funcs) | set(harness.original_function_starts()))
    size = {s: e - s for s, e in zip(starts, starts[1:])}
    # our functions: VA -> address and back
    at, back = {}, collections.defaultdict(set)
    move = pe.secs[0][0] - 0x11000 if final else 0          # a final link's .text has the game's distances: only its beginning differs
    if final:
        at = {s: s + move for s in starts if 0x11000 <= s < 0x2CC200}
        for r in csv.DictReader(open(os.path.join(a.dir, "src_va.csv"))):
            if r["symbol"] in syms:
                back[syms[r["symbol"]]].add(int(r["va"], 16))
    else:
        by_name = collections.defaultdict(list)         # the part between ? and @@ -> symbols, so that _pick needs no pass over the whole map
        for s in syms:
            by_name[s.lstrip("?_").split("@")[0].split("(")[0]].append(s)
        for b, _d, fs in os.walk(os.path.join(ROOT, "src")):
            for f in sorted(fs):
                if not f.endswith(".cpp") or f.startswith("_variant"):
                    continue
                src = os.path.join(b, f)
                for va_s, name in harness.find_targets([src]):
                    few = {s: 1 for s in by_name.get(name.lstrip("?_").split("@")[0], ())}
                    c = ltcgfull._pick(few, objof, name, src) or ltcgfull._pick(syms, objof, name, src)
                    if len(c) == 1:
                        va = int(va_s, 16)
                        at[va] = syms[c[0]]
                        back[syms[c[0]]].add(va)
    sym_va = {}
    p = os.path.join(ROOT, "config", "symbols.csv")
    for r in csv.DictReader(l for l in open(p, encoding="utf-8", errors="replace") if not l.startswith("#")):
        try:
            sym_va[int(r["address"] if "address" in r else list(r.values())[0], 16)] = r.get("name") or list(r.values())[1]
        except (ValueError, TypeError):
            pass
    sites, dsites, tables, marks = [], [], collections.defaultdict(list), set(sym_va)
    fs = sorted(at)
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "vtables.csv"), encoding="utf-8")):
        v = int(r["vtable_va"], 16)
        marks |= {v, v + 4 * int(r["n_slots"] or 0)}
    for r in csv.DictReader(open(repo_paths.build_map("relocs.csv"))):
        if r["type"] != "DIR32":
            continue
        s, t = int(r["site_va"], 16), int(r["target_va"], 16)
        if s < 0x2CC200:
            if r["confidence"] != "high" or not DATA[0] <= t < DATA[1]:
                continue
            marks.add(t)
            i = bisect.bisect_right(fs, s) - 1
            if i >= 0 and s < fs[i] + size.get(fs[i], 0) and (not final or s < 0x1D8000):
                sites.append((s, at[fs[i]] + s - fs[i]))
        elif DATA[0] <= s < DATA[1]:
            if t in size and 0x11000 <= t < 0x2CC200:
                tables[s] = t
            elif DATA[0] <= t < DATA[1]:
                marks.add(t)
                dsites.append((s, t))
    votes = pair(sites, gu32, pe.u32)
    ours = {}

    def data_like(o):
        return o is not None and pe.secs[0][0] <= o

    for g, c in votes.items():
        if DATA[0] <= g < DATA[1]:
            best = [o for o, _n in c.most_common() if data_like(o)]
            ours[g] = best[0] if best else c.most_common(1)[0][0]
    edges = sorted(marks)

    def end(g):
        i = bisect.bisect_right(edges, g)
        return edges[i] if i < len(edges) else DATA[1]

    todo, seen = list(ours), set()
    dmap = dict(dsites)
    dkeys = sorted(dmap)
    while todo:                                     # pointers inside paired data
        g = todo.pop()
        if g in seen:
            continue
        seen.add(g)
        if not data_like(ours[g]):
            continue
        for s in dkeys[bisect.bisect_left(dkeys, g):bisect.bisect_left(dkeys, end(g))]:
            o = pe.u32(ours[g] + s - g)
            if dmap[s] not in ours and data_like(o):
                ours[dmap[s]] = o
                todo.append(dmap[s])
    cache = {}

    def txt(side, va):
        k = (side, va)
        if k not in cache:
            cache[k] = body(md, grd if side == "g" else pe.rd, va, size.get(va) if side == "g" else None)
        return cache[k]

    def same(g, o):
        return g in back.get(o, ()) or (final and g + move == o)

    undef = lambda o: o is None or o < pe.secs[0][0]                                               # noqa: E731
    stub = lambda o: any(STUB_OBJ.search(objof.get(n, "")) for n in names.get(o, ()))                   # noqa: E731
    want = {int(v, 16) for v in a.va}
    code = pe.secs[0][0], pe.secs[0][0] + pe.secs[0][1]
    ours_code = lambda v: code[0] <= v < code[1] and v & 15 == 0 or v in names and code[0] <= v < code[1]            # noqa: E731
    rows, odd, ok, unpaired = [], [], 0, set()
    tk = sorted(tables)
    ann = {}
    for r in back.items():
        for v in r[1]:
            ann[v] = "|".join(names[r[0]][:2])
    for g in sorted(ours):
        e = end(g)
        sl = tk[bisect.bisect_left(tk, g):bisect.bisect_left(tk, e)]
        if not sl or want and g not in want:
            continue
        o = ours[g]
        tname = (names.get(o) or [""])[0] or sym_va.get(g, "")
        if not data_like(o) or not any(pe.rd(o, 4 * len(sl))):
            rows.append((g, "", "NOTABLE", sym_va.get(g, ""), "", "%d slots" % len(sl), "%08X %s" % (o or 0, tname)))
            continue
        slots = [pe.u32(o + s - g) for s in sl]
        if not is_table(slots, ours_code):
            odd.append((g, "", "MISPAIRED", tname, "", "%d slots" % len(sl), "%08X" % o))
            continue
        for s, v in zip(sl, slots):
            f = tables[s]
            k = verdict(f, v, same, lambda p, q: txt("g", p) == txt("o", q), undef, stub)
            if k is None:
                ok += 1
            elif k != "EQUAL" or a.all or want:
                rows.append((g, (s - g) // 4, k, tname, "%06X" % f, ann.get(f) or sym_va.get(f) or funcs.get(f, "?"),
                             "%08X %s" % (v or 0, "|".join(names.get(v, ["?"])[:3]))))
    for s in tk:
        i = bisect.bisect_right(edges, s) - 1
        if i >= 0 and edges[i] not in ours and 0x3830E0 <= s:
            unpaired.add(edges[i])
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("table\tslot\tkind\tour_table\tgame_va\tgame_function\tours\n")
        for r in rows + odd:
            f.write("%06X\t%s\n" % (r[0], "\t".join(map(str, r[1:]))))
        for u in sorted(unpaired):
            f.write("%06X\t\tUNPAIRED\t%s\t\t\t\n" % (u, sym_va.get(u, "")))
    n = collections.Counter(r[2] for r in rows)
    print("slots right: %d; %s; tables of the game no code of ours leads to: %d -> %s" % (ok, ", ".join("%s %d" % c for c in sorted(n.items())) or "none wrong",
                                                                                   len(unpaired), a.out))
    return 1 if any(k != "EQUAL" for k in n) else 0


if __name__ == "__main__":
    sys.exit(main())
