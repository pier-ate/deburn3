"""Where each of our data objects belongs, proved by the code of the link itself (q12x). A function with the game's instructions reads its data in
the game's order, so our operand and the game's at the same place are one object: address pairs (ours, the game's) over every such function of a
finished link. tools/finaldata.py places objects by them before it asks names and comments; tools/finaldiff.py's "moved data operands" are what is left.

usage (test, no link): python tools/finalpairs.py LINKDIR [-v]      LINKDIR with a default.exe whose data has not been redirected yet
        prints objects read at two of the game's addresses (one object of ours, two of the game's: a source merge item), and addresses of the
        game that two of our objects claim (two of ours, one of the game's).
"""
import bisect
import collections
import contextlib
import csv
import io
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness  # noqa: E402

DATA = (0x36B7C0, 0x76B940)         # the game's .rdata and .data with its zero part
HEAD = struct.Struct("<I")


def code_pairs(exe, syms, src_va, x, functions, by_function=None):
    """{our address: Counter(the game's address)}, {our address: set of functions}: every relocated data operand of the functions that have the
    game's instructions. exe: finaldata.Pe; syms: its map rows (address, name, is function, object); functions: finallink.game_functions().
    by_function (q26x): a dict that gets {(file offset, end) of our function: {our address: the game's, None if it reads two there}}."""
    text = [s for s in exe.secs if s[0] == ".text"]
    tlo, thi = min(s[2] for s in text) + exe.base, max(s[2] + s[1] for s in text) + exe.base
    at = {}
    for a, s, _f, _o in syms:
        at.setdefault(s, a)
    starts = sorted({a for a, s, f, _o in syms if f and tlo <= a < thi} | {thi})
    fixed = {}                      # file offset of a relocated field -> its value
    for fo in exe.highlow_sites():
        fixed[fo] = HEAD.unpack_from(exe.d, fo)[0]
    sites = sorted(fixed)
    img, oimg = (exe.base, exe.base + max(s[2] + s[1] for s in exe.secs)), (x.base, x.base + x.hdr["size_image"])
    pairs, readers = collections.defaultdict(collections.Counter), collections.defaultdict(set)
    for va, end in functions:
        a = at.get(src_va.get(va))
        if a is None:
            continue
        aend = starts[bisect.bisect_right(starts, a)]
        n = min(aend - a, 0x10000) + 0x40
        code = exe.read(a, n)
        if not code:
            continue
        o, u = harness.func_insns(harness.orig_code(x, va, end), va, end), harness.func_insns(code, a, aend)
        if len(o) != len(u) or [i.size for i in o] != [i.size for i in u]:
            continue
        lim, out = (o[0].address, o[-1].address + o[-1].size, u[0].address, u[-1].address + u[-1].size), []
        with contextlib.redirect_stdout(io.StringIO()):
            if not all(harness.same(harness.text(p, *lim[:2]), harness.text(q, *lim[2:]), oimg, img, out) for p, q in zip(o, u)):
                continue
        fo = exe.foff(a - exe.base)
        mine = {fixed[k] for k in sites[bisect.bisect_left(sites, fo):bisect.bisect_left(sites, fo + aend - a)]}
        own = {}
        for g, w in out:
            if DATA[0] <= g < DATA[1] and w in mine and not tlo <= w < thi:
                pairs[w][g] += 1
                readers[w].add(va)
                own[w] = g if own.get(w, g) == g else None
        if by_function is not None and own:
            by_function[(fo, fo + aend - a)] = own
    return pairs, readers


def drop_ends(pairs, front):
    """(q26x, found by q27x) The end of one object is the start of the next: FeTextDrawA and FeTextDrawB compare a pointer with g_feGlowOffsetsData + 8 =
    0x409020, and in our image that is the address of g_feBoxShadesData, which the game has at 0x4094A0. Such a vote speaks of the object in front, not
    of its neighbour. front: [(our start, start of the next name, the game's start of ours or None, the game's start of the next one by name or None)].
    Votes for the end of the object in front go, unless the neighbour's own name says the same or nothing else is known of it. -> [(our address, the
    game's, votes)] taken out of `pairs`"""
    out = []
    for a, nxt, va, named in front:
        c = pairs.get(nxt)
        if va is None or not c or va + nxt - a not in c or named == va + nxt - a:
            continue
        if named is None and len(c) == 1:
            continue
        out.append((nxt, va + nxt - a, c.pop(va + nxt - a)))
        if not c:
            del pairs[nxt]
    return out


def drop_fronts(pairs, objects, reach=0x84):
    """drop_ends for the other side: code reads a little in front of a table (`table[i - 1]`: 7 functions name g_2dScratch - 8 = 0x49FAC8), and in our image
    another object can start exactly there (g_appCallback, 0x499E4C). objects: sorted [(our start, the game's start)]. The votes for an object's
    start that fit an object behind it, at most `reach` bytes away, go if other votes confirm the object's own name. -> [(our address, the game's, votes)]"""
    out = []
    for i, (a, va) in enumerate(objects):
        c = pairs.get(a)
        if not c or va not in c:
            continue
        for b, vb in objects[i + 1:]:
            if b - a > reach:
                break
            g = vb - (b - a)
            if g != va and g in c:
                out.append((a, g, c.pop(g)))
    return out


def best(counter):
    """the game's address most operands name (the lowest of equals)"""
    return min(counter, key=lambda g: (-counter[g], g))


def start_up(pairs, unnamed):
    """The objects that hdrlink pairs through their start-up functions ("start-up N": the shape of the function and the order, so the choice between
    two functions of one shape is a guess), corrected by the code that reads them. Every reader of the object must agree on another address; an
    object that had that address, and is not itself proved there, takes the place that becomes free. -> the list, corrected."""
    rows = [list(r) for r in unnamed]
    ours = [k for k, r in enumerate(rows) if r[3].startswith("start-up")]
    keys = sorted(pairs)

    def proved(r):
        got = {g - u for u in keys[bisect.bisect_left(keys, r[0]):bisect.bisect_left(keys, r[0] + r[1])] for g in pairs[u]}
        return got.pop() + r[0] if len(got) == 1 else None
    said = {k: proved(rows[k]) for k in ours}
    holder = {}
    for k in ours:
        holder.setdefault(rows[k][2], k)
    for k in ours:
        g, h = said[k], rows[k][2]
        if g is None or g == h:
            continue
        q = holder.get(g)
        if q is not None and q != k and said[q] is None and rows[q][1] == rows[k][1]:
            rows[q][2] = h
            holder[h] = q
        rows[k][2], rows[k][3] = g, rows[k][3] + ", by its readers"
        holder[g] = k
    return [tuple(r) for r in rows]


def objects(pairs, spans, taken=()):
    """Windows from the pairs. spans: sorted [(first, end of the object or None, next symbol, name)] of our named data objects; taken: sorted
    [(first, end)] placed by other evidence (header constants). -> {name's first address: (delta, votes, votes against)}, and
    [(first, end, delta, votes)] of data behind a named object the map has no name for (statics of a file)."""
    named, unnamed, keys = {}, [], sorted(pairs)
    tl = [t[0] for t in taken]

    def is_taken(u):
        i = bisect.bisect_right(tl, u) - 1
        return i >= 0 and u < taken[i][1]
    for lo, end, nxt, _name in spans:
        us = [u for u in keys[bisect.bisect_left(keys, lo):bisect.bisect_left(keys, nxt)] if not is_taken(u)]
        inside = [u for u in us if u == lo or (u < end if end else False)]
        if not inside and us and not end:
            inside = us[:1] if us[0] - lo < 4 else []
        votes = collections.Counter()
        for u in inside:
            for g, n in pairs[u].items():
                votes[g - u] += n * (4 if u == lo else 1)           # an operand that names the start says most
        if votes:
            d = min(votes, key=lambda k: (-votes[k], k))
            named[lo] = (d, votes[d], sum(votes.values()) - votes[d])
        run = None
        for u in us:
            if u in inside:
                continue
            d = best(pairs[u]) - u
            if run and run[2] == d:
                run[3] += sum(pairs[u].values())
                continue
            if run:
                run[1] = u
                unnamed.append(tuple(run))
            run = [u, nxt, d, sum(pairs[u].values())]
        if run:
            unnamed.append(tuple(run))
    return named, unnamed


def main():
    import finaldata
    import finallink
    import repo_paths
    from xbe import Xbe
    d = sys.argv[1]
    exe = finaldata.Pe(next(p for p in (os.path.join(d, finaldata.UNPLACED), os.path.join(d, "default.exe")) if os.path.exists(p)))
    syms = finaldata.read_map(os.path.join(d, "default.map"))
    src_va = {int(r["va"], 16): r["symbol"] for r in csv.DictReader(open(os.path.join(d, "src_va.csv")))}
    pairs, readers = code_pairs(exe, syms, src_va, Xbe(repo_paths.orig("default.xbe")), finallink.game_functions())
    names = sorted((a, s, o) for a, s, f, o in syms if not f and not re.match(r"_d_|__imp_", s))
    starts = [n[0] for n in names]

    def where(u):
        i = bisect.bisect_right(starts, u) - 1
        return "%s+%#x [%s]" % (names[i][1], u - names[i][0], names[i][2]) if i >= 0 else "?"
    print("%d of our data addresses read by %d functions" % (len(pairs), len({f for s in readers.values() for f in s})))
    two = [(u, c) for u, c in sorted(pairs.items()) if len(c) > 1]
    back = collections.defaultdict(set)
    for u, c in pairs.items():
        for g in c:
            back[g].add(u)
    many = [(g, us) for g, us in sorted(back.items()) if len(us) > 1]
    print("one address of ours, several of the game's: %d" % len(two))
    for u, c in two if "-v" in sys.argv else two[:40]:
        print("  %s  %s  %s" % (where(u), " ".join("%#x(%d)" % k for k in c.most_common()), " ".join("%#x" % f for f in sorted(readers[u])[:5])))
    print("one address of the game's, several of ours: %d" % len(many))
    for g, us in many if "-v" in sys.argv else many[:40]:
        print("  %#x  %s" % (g, " | ".join(where(u) for u in sorted(us))))


if __name__ == "__main__":
    main()
