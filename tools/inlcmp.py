"""Inline-vs-call candidates: NONMATCHING functions whose last harness build calls something out of line that the
game's copy does not call (the signature of a driver -inlT too low for that callee, esc419).

usage: python tools/inlcmp.py [tu-substr] [--out build/reports/inlcmp.tsv] [--threshold-only]

No compile. Reads build/progress.json (which functions differ), our last harness DLLs (build/harness/src__<tu>/
case.dll, through tools/callsiteaudit.py) and the game's direct calls by disassembly over build/map/functions.csv
sizes (build/map/calls.csv misses many callers, so it is not used), names via config/symbols.csv. A row is a
function where ours makes more direct calls than the game and at least one callee name ours calls more often than
the game's named callees do. Columns: tu, va, game_calls, our_calls, our_extra (those names), drv_inlT (the
driver's `// HARNESS-LINK: /d2:"-inlT<n>"`, empty = the default T74).

Read a row as a lead, not a verdict: most rows of TUs without a driver threshold are stand-ins or source shape,
not the inliner. For a row with a drv_inlT, sweep the TU with tools/tsweep.py (keep T56 unless a higher value
expands the callee with no MATCH lost and no NONMATCHING score worse: ltcg-matching.md "esc419").
--counts (esc450) writes build/reports/inlcmp_counts.tsv: every NONMATCHING function's game vs our direct call
count (diff = ours - game), the inline_depth in force at its body and set inside it, depth0=Y when depth 0 covers
any of it, our callees the game calls fewer of (operators by name: `??4CVec4` = operator=), and `rep` block copies
game/ours (ours > game = an aggregate copy where the game copies member by member). `--depth0` keeps the Y rows.
Rows with our_calls 0 are usually not-compiled drafts; game counts of huge functions can include the next
function when Ghidra's size is short (0x34130's tail calls).

(Promoted from build/agent_esc419/inlcmp.py, tools1104b.)
"""
import argparse
import collections
import csv
import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
RE_INLT = re.compile(r"//\s*HARNESS-LINK:.*?-inlT(\d+)")


def short(sym):
    """`?Name@Class@@...` -> `Class::Name`, `?Name@@...` -> `Name`, `_name@8` -> `name`."""
    m = re.match(r"\?(\?[0-9A-Z_]|[^@?]+)@([^@]+)@@", sym)
    if m:
        return m.group(2) + "::" + m.group(1)
    m = re.match(r"\?([^@?]+)@@", sym)
    if m:
        return m.group(1)
    return sym.lstrip("_@").split("@")[0]


def extra_calls(game, ours):
    """The callee names ours calls more often than the game's named callees (game names `Class::Name(...)` or
    `0x...`), or [] when ours does not make more calls in total."""
    gc = collections.Counter(g.split("(")[0].split("::")[-1] for g in game)
    oc = collections.Counter(o.split("::")[-1] for o in ours)
    if len(ours) <= len(game):
        return []
    return sorted({o for o in ours if not o.startswith("0x") and oc[o.split("::")[-1]] > gc[o.split("::")[-1]]})


def driver_inlt(tu):
    """The -inlT of the TU's harness files' HARNESS-LINK line, or '' (default)."""
    base = os.path.join(ROOT, "harness", tu[len("src/"):-len(".cpp")] if tu.startswith("src/") else tu[:-4])
    for f in sorted(glob.glob(base + ".*.cpp")):
        m = RE_INLT.search(open(f, encoding="utf-8", errors="replace").read())
        if m:
            return m.group(1)
    return ""


def game_calls_reader(ins=False):
    """A function va -> the game's direct call targets (or, with ins=True, its capstone instructions)."""
    import callsiteaudit as ca
    fsize = {int(r["va"], 16): int(r["size"])
             for r in csv.DictReader(open(repo_paths.build_map("functions.csv"), newline=""))}
    # Ghidra's sizes are short for some functions (0x33130: 320 of 0x610, so the scan saw no calls and every
    # call of ours looked extra): extend to the next vetted function start, as harness.py does.
    import bisect
    vetted = os.path.join(ROOT, "config", "function_starts_vtable_agent.csv")
    starts = sorted({int(x, 16) for x in open(vetted).read().split()[1:]}) if os.path.exists(vetted) else []
    xbe, secs = ca.sa.load_xbe()
    cs = ca.new_cs()

    def calls(va):
        n = fsize.get(va)
        k = bisect.bisect_right(starts, va)
        if k < len(starts) and (not n or starts[k] - va > n) and starts[k] - va < 0x10000:
            n = starts[k] - va
        if not n:
            return []
        if ins:
            return list(cs.disasm(ca.sa.read(xbe, secs, va, n), va))
        return [int(i.op_str, 16) for i in cs.disasm(ca.sa.read(xbe, secs, va, n), va)
                if i.mnemonic == "call" and i.op_str.startswith("0x") and int(i.op_str, 16) != 0x11000]
    return calls


def scan(flt=""):
    import callsiteaudit as ca
    names = {}
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), newline="")):
        try:
            names[int(r["address"], 16)] = r["name"]
        except ValueError:
            pass
    gcalls = game_calls_reader()
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    cs = ca.new_cs()
    out = []
    for tu, v in sorted(prog.items()):
        tu = tu.replace("\\", "/")
        if flt not in tu or not tu.endswith(".cpp"):
            continue
        bad = {int(k, 16) for k, s in (v.get("results") or {}).items() if s != "MATCH"}
        if not bad:
            continue
        try:
            ann = ca.annotated(tu)
        except Exception:   # noqa: BLE001 - a TU that moved or no longer parses: skip it
            continue
        dll = ca.Dll(tu)
        if not dll.ok:
            continue
        inlt = None
        for va, deco, name, nm in ann:
            if va not in bad:
                continue
            n, sym = dll.count(deco, name)
            if n is None:
                continue
            ins = dll.func_ins(cs, sym)
            if ins:
                nxt = [s for s in dll.starts if s > ins[0].address]
                end = min(nxt) if nxt else 1 << 32
                ins = [i for i in ins if i.address < end]
            ours = []
            for i in ins:
                if i.mnemonic == "call" and i.op_str.startswith("0x"):
                    t = int(i.op_str, 16)
                    s = short(dll.rev.get(t, hex(t)))
                    if "chkstk" not in s and "alloca_probe" not in s:
                        ours.append(s)
            game = [names.get(t, hex(t)) for t in gcalls(va)]
            extra = extra_calls(game, ours)
            if extra:
                if inlt is None:
                    inlt = driver_inlt(tu if tu.startswith("src/") else "src/" + tu)
                out.append((tu, "0x%X" % va, len(game), len(ours), ";".join(extra), inlt))
    return out


RE_KW = re.compile(r"\b(static|inline|__inline|__forceinline|noinline)\b")
RE_PRAGMA_DEPTH = re.compile(r"#\s*pragma\s+inline_depth\s*\(\s*(\d*)\s*\)")


def source_defs(path):
    """{last name: [(full name, annotated va or None, keywords, offset)]} for the function bodies in `path`.
    Keywords are the inline-relevant words (static/inline/__forceinline/noinline) on the text between the
    previous `;`/`}`/`{` and the name. The annotation is the `// FUNCTION:` comment right in front."""
    import standinaudit as sa
    raw = open(path, encoding="utf-8", errors="replace").read()
    s = sa.strip_comments(raw)
    anns = {}
    for m in re.finditer(r"// FUNCTION: 0x([0-9A-Fa-f]+)", raw):
        d = sa.DEF_RE.search(s, m.end())
        if d:
            anns[d.start()] = int(m.group(1), 16)
    out = collections.defaultdict(list)
    for d in sa.DEF_RE.finditer(s):
        name = d.group(1)
        if name in ("if", "while", "for", "switch", "return", "sizeof", "catch"):
            continue
        k = max(s.rfind(";", 0, d.start()), s.rfind("}", 0, d.start()), s.rfind("{", 0, d.start()))
        pre = s[k + 1:d.start()]
        # a `#pragma inline_depth(0)` line in front of the definition is not part of it (esc450: its `(` made
        # every function right after a pragma look like an expression, so no depth-0 function was found)
        pre = "\n".join(ln for ln in pre.split("\n") if not ln.lstrip().startswith("#"))
        if "=" in pre or "(" in pre.replace("__declspec(", "").replace("noinline)", ""):
            continue
        kw = sorted(set(RE_KW.findall(pre)))
        out[name.split("::")[-1]].append((name, anns.get(d.start()), kw, d.start()))
    return out, s


def depth_at(s, pos):
    """The `#pragma inline_depth(n)` in force at offset `pos` of stripped source `s` ('' = default)."""
    cur = ""
    for m in RE_PRAGMA_DEPTH.finditer(s, 0, pos):
        cur = m.group(1)
    return cur


_HDR = None


def header_inlines():
    """{last name: header path} for inline-looking definitions in include/ (bodies in a class or `inline`)."""
    global _HDR
    if _HDR is None:
        _HDR = {}
        for p in glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True):
            try:
                defs, _ = source_defs(p)
            except OSError:
                continue
            for last, ds in defs.items():
                if any("noinline" in d[2] for d in ds):
                    continue      # LerpCall-style out-of-line copies (esc383) are calls on purpose
                _HDR.setdefault(last, os.path.relpath(p, ROOT).replace("\\", "/"))
    return _HDR


def hex_paired(game, ours):
    """Last names of our calls that align (difflib over the two call sequences) with a game call to an address
    symbols.csv does not name: the game calls *something* there (0x655A0: CB3HeadingComponent::SetText against
    the game's 0xC9240), so the row is not an inline-vs-call lead."""
    import difflib
    g = [x.split("(")[0].split("::")[-1] for x in game]
    o = [x.split("::")[-1] for x in ours]
    out = set()
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, g, o, autojunk=False).get_opcodes():
        if tag == "replace":
            for k in range(min(i2 - i1, j2 - j1)):
                if g[i1 + k].startswith("0x"):
                    out.add(o[j1 + k])
    return out


def local_rows(flt=""):
    """esc444/esc447: calls in our harness build of a NONMATCHING function to a function whose BODY is our own
    source (defined in the TU, or a header inline) that the game's copy of the caller does not call at that
    address. The total call count does not matter: 0x194EE0's MvpScorePoints call paired with the game's Max
    call (same count), which the totals rule of `scan` missed.
    Row: tu, caller va, callee, where (tu/hdr), callee va (or ''), keywords, game_elsewhere (sites calls.csv has
    for the callee va: > 0 = the game also calls it out of line, esc327), caller pragma inline_depth."""
    import callsiteaudit as ca
    names = {}
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), newline="")):
        try:
            names[int(r["address"], 16)] = r["name"]
        except ValueError:
            pass
    gcalls = game_calls_reader()
    gsites = collections.Counter()
    for r in csv.DictReader(open(repo_paths.build_map("calls.csv"), newline="")):
        gsites[int(r["callee_va"], 16)] += 1
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    cs = ca.new_cs()
    hdr = header_inlines()
    out = []
    for tu, v in sorted(prog.items()):
        tu = tu.replace("\\", "/")
        if flt not in tu or not tu.endswith(".cpp"):
            continue
        bad = {int(k, 16) for k, st in (v.get("results") or {}).items() if st != "MATCH"}
        if not bad:
            continue
        try:
            ann = ca.annotated(tu)
            defs, s = source_defs(os.path.join(ROOT, "src", tu))
        except Exception:   # noqa: BLE001
            continue
        dll = ca.Dll(tu)
        if not dll.ok:
            continue
        for va, deco, name, nm in ann:
            if va not in bad:
                continue
            n, sym = dll.count(deco, name)
            if n is None:
                continue
            ins = dll.func_ins(cs, sym)
            if ins:
                nxt = [x for x in dll.starts if x > ins[0].address]
                end = min(nxt) if nxt else 1 << 32
                ins = [i for i in ins if i.address < end]
            game = set(gcalls(va))
            gnames = {names.get(t, "").split("(")[0].split("::")[-1] for t in game}
            cdef = [d for d in defs.get(name.split("::")[-1], []) if d[1] == va]
            depth = depth_at(s, cdef[0][3]) if cdef else ""
            seen = set(hex_paired([names.get(t, hex(t)) for t in gcalls(va)],
                                  [short(dll.rev.get(int(i.op_str, 16), "")) for i in ins
                                   if i.mnemonic == "call" and i.op_str.startswith("0x")]))
            for i in ins:
                if i.mnemonic != "call" or not i.op_str.startswith("0x"):
                    continue
                callee = short(dll.rev.get(int(i.op_str, 16), ""))
                last = callee.split("::")[-1]
                if not callee or last in seen or last == name.split("::")[-1]:
                    continue
                seen.add(last)
                if last in gnames:
                    continue              # the game calls a function of that name here (symbols.csv)
                cands = defs.get(last, [])
                if "::" in callee:
                    # CSoundPlayer::Play is not CVehicleSoundBank::Play (audio/trafficaudio): the class must agree when the
                    # definition names one; a bare in-class definition is kept as a lead
                    cands = [d for d in cands if "::" not in d[0] or d[0] == callee]
                m = re.search(r"_([0-9A-Fa-f]{5,6})$", last)
                if m and int(m.group(1), 16) in game:
                    continue              # Func_6A130 named after the address the game calls
                if cands and "noinline" in cands[0][2]:
                    continue              # deliberately out of line (esc327 COMDAT wrappers, CrashLengthOf)
                if cands:
                    full, cva, kw, _ = cands[0]
                    if cva is not None and cva in game:
                        continue          # the game calls it here too
                    out.append((tu, "0x%X" % va, callee, "tu", "0x%X" % cva if cva else "", ",".join(kw),
                                gsites.get(cva, 0) if cva else "", depth))
                elif last in hdr and not last.startswith("?"):
                    out.append((tu, "0x%X" % va, callee, "hdr:" + hdr[last], "", "", "", depth))
    return out


def body_span(s, pos):
    """(open, close) offsets of the `{ ... }` body of the definition whose name starts at `pos` in stripped
    source `s`, or None. Braces are matched naively (comments are already stripped; string literals with braces
    are rare in this code base)."""
    o = s.find("{", pos)
    if o < 0:
        return None
    d = 0
    for k in range(o, len(s)):
        c = s[k]
        if c == "{":
            d += 1
        elif c == "}":
            d -= 1
            if d == 0:
                return o, k
    return None


def depth_info(s, pos):
    """esc450: the inline_depth picture of the definition at `pos`: (depth in force at the body's opening brace,
    depths set by pragmas inside the body as a ','-joined list, 'Y' when any depth 0 is in force for some part of
    the body). '' = the default depth."""
    span = body_span(s, pos)
    if not span:
        return depth_at(s, pos), "", ""
    at = depth_at(s, span[0])
    inner = [m.group(1) for m in RE_PRAGMA_DEPTH.finditer(s, span[0], span[1])]
    zero = "Y" if at == "0" or "0" in inner else ""
    return at, ",".join(x or "()" for x in inner), zero


_OPS = {"??4": "operator=", "??G": "operator-", "??H": "operator+", "??D": "operator*", "??K": "operator/",
        "??X": "operator*=", "??Y": "operator+=", "??Z": "operator-=", "??_0": "operator/=", "??8": "operator==",
        "??9": "operator!=", "??A": "operator[]"}


def op_name(o):
    """`??4CVec4` (short()'s operator form) -> `operator=`, the last name symbols.csv uses for the game's copy,
    so --counts compares operators by name; anything else -> its last name."""
    for k in sorted(_OPS, key=len, reverse=True):
        if o.startswith(k):
            return _OPS[k]
    return o.split("::")[-1]


def count_rows(flt="", depth0=False):
    """esc450 --counts: per NONMATCHING function, the game's direct calls vs our last harness build's, the
    difference, the inline_depth in force at the body and inside it, and our calls the game makes fewer of (by
    last name). `depth0` keeps only functions with some depth 0 in force in their body."""
    import callsiteaudit as ca
    names = {}
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), newline="")):
        try:
            names[int(r["address"], 16)] = r["name"]
        except ValueError:
            pass
    gcalls = game_calls_reader()
    gins = game_calls_reader(ins=True)
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    cs = ca.new_cs()
    out = []
    for tu, v in sorted(prog.items()):
        tu = tu.replace("\\", "/")
        if flt not in tu or not tu.endswith(".cpp"):
            continue
        res = v.get("results") or {}
        bad = {int(k, 16): st for k, st in res.items() if st != "MATCH"}
        if not bad:
            continue
        try:
            ann = ca.annotated(tu)
            defs, s = source_defs(os.path.join(ROOT, "src", tu))
        except Exception:   # noqa: BLE001
            continue
        dll = None
        for va, deco, name, nm in ann:
            if va not in bad:
                continue
            cdef = [d for d in defs.get(name.split("::")[-1], []) if d[1] == va]
            at, inner, zero = depth_info(s, cdef[0][3]) if cdef else ("", "", "")
            if depth0 and not zero:
                continue
            if dll is None:
                dll = ca.Dll(tu)
            if not dll.ok:
                break
            n, sym = dll.count(deco, name)
            if n is None:
                continue
            ins = dll.func_ins(cs, sym)
            if ins:
                nxt = [x for x in dll.starts if x > ins[0].address]
                end = min(nxt) if nxt else 1 << 32
                ins = [i for i in ins if i.address < end]
            ours = [short(dll.rev.get(int(i.op_str, 16), hex(int(i.op_str, 16)))) for i in ins
                    if i.mnemonic == "call" and i.op_str.startswith("0x")]
            ours = [o for o in ours if "chkstk" not in o and "alloca_probe" not in o]
            game = [names.get(t, hex(t)) for t in gcalls(va)]
            gc = collections.Counter(g.split("(")[0].split("::")[-1] for g in game)
            oc = collections.Counter(op_name(o) for o in ours)
            more = ";".join("%s+%d" % (k, oc[k] - gc[k]) for k in sorted(oc) if oc[k] > gc[k] and not k.startswith("0x"))
            # esc450: block copies (`rep movsd`) ours has and the game does not = an aggregate struct/matrix copy
            # where the game copies member by member (CMatrix: 4 movaps rows, 0x12FA40)
            rep = "%d/%d" % (sum(1 for i in gins(va) if i.mnemonic.startswith("rep")),
                             sum(1 for i in ins if i.mnemonic.startswith("rep")))
            out.append((tu, "0x%X" % va, bad[va], len(game), len(ours), len(ours) - len(game), at, inner, zero, more,
                        rep))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--counts", action="store_true",
                    help="esc450: per NONMATCHING function game vs our call counts + inline_depth in force "
                         "(-> build/reports/inlcmp_counts.tsv)")
    ap.add_argument("--depth0", action="store_true", help="with --counts: only functions under inline_depth(0)")
    ap.add_argument("filter", nargs="?", default="", help="TU path substring (default: every TU)")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "inlcmp.tsv"))
    ap.add_argument("--threshold-only", action="store_true", help="only TUs whose driver sets -inlT")
    ap.add_argument("--local", action="store_true",
                    help="esc447: calls to our own TU functions / header inlines the game's caller does not call "
                         "(-> build/reports/inlcmp_local.tsv)")
    a = ap.parse_args(argv)
    if a.counts:
        rows = count_rows(a.filter, a.depth0)
        rows.sort(key=lambda r: -r[5])
        outp = a.out.replace("inlcmp.tsv", "inlcmp_counts.tsv")
        os.makedirs(os.path.dirname(os.path.abspath(outp)), exist_ok=True)
        with open(outp, "w", encoding="utf-8") as f:
            f.write("tu\tva\tstatus\tgame_calls\tour_calls\tdiff\tdepth_at_body\tdepths_in_body\tdepth0\tours_more\trep_game/ours\n")
            for r in rows:
                f.write("\t".join(map(str, r)) + "\n")
        print(f"{len(rows)} rows -> {os.path.relpath(outp, ROOT)}")
        for r in rows[:25]:
            print("  " + "  ".join(map(str, r)))
        return 0
    if a.local:
        rows = local_rows(a.filter)
        outp = a.out.replace("inlcmp.tsv", "inlcmp_local.tsv")
        os.makedirs(os.path.dirname(os.path.abspath(outp)), exist_ok=True)
        with open(outp, "w", encoding="utf-8") as f:
            f.write("tu\tva\tcallee\twhere\tcallee_va\tkeywords\tgame_elsewhere\tcaller_inline_depth\n")
            for r in rows:
                f.write("\t".join(map(str, r)) + "\n")
        print(f"{len(rows)} rows -> {os.path.relpath(outp, ROOT)}")
        return 0
    rows = scan(a.filter)
    if a.threshold_only:
        rows = [r for r in rows if r[5]]
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("tu\tva\tgame_calls\tour_calls\tour_extra\tdrv_inlT\n")
        for r in rows:
            f.write("\t".join(map(str, r)) + "\n")
    print(f"{len(rows)} rows -> {os.path.relpath(a.out, ROOT)}")
    for r in rows[:15]:
        print("  " + "  ".join(map(str, r)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
