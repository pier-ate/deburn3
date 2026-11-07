"""storescan.py: NONMATCHING functions whose harness diff has misplaced memory stores (esc612/esc613 leads).

Reads the last harness builds (build/harness/src__*/case.dll + case.map) and build/progress.json; no compile.
For each NONMATCHING function it diffs game vs ours (harness.diff_rows) and keeps the ones whose non-equal
rows match the chosen mode, with the member writes its source body has (`a->b = ..`, `a.b.x = ..`):

  --mode moved     (default) moved (`!o`) stores to non-stack memory, plus moved `add e?x,8` block advances
  --mode addchild  any non-equal `add e?x,8` / `mov [e?x+0x48|0x50],reg` row: the inlined CGt2dFrame::AddChild
                   (0x1C1530) node set-up (parent at +0x48, block advance n = block + 8); esc612's lever
  --mode vec       moved float stores pairing with another moved store 4 bytes apart on the same base register:
                   a CVec2/CVec4 member written field by field (esc610's `CVec2 *p = &obj->m` lever)
  --mode intfloat  (esc626) integer/byte stores whose order against float stores within 6 stores differs game vs
                   ours (IF:, any base; registers masked in the key), moved int stores next to float stores (IFo:),
                   and store pairs within 3 rows whose source registers/immediates are crossed (SWAP:): esc622's
                   `int *d = &v->depth; *d = x;` slot and its "write the second store first" rule
  --mode constload (esc638) moved float constant loads (`xorps xN,xN`, `movss xN,[abs]`; CL:, `>` = ours only) with
                   a heap store within 4 rows: esc636's AssignRef lever (wrap a store the constant feeds, inside
                   the inline helper that makes the stores); constants away from any store are not reported

Output: build/reports/storescan_<mode>.tsv sorted by build/reports/scores.tsv score (closest first).
Low-priority TUs (build/lowprio_tus.txt) are skipped unless --all. Positional args filter TU paths by substring.

  python tools/storescan.py [--mode moved|addchild|vec|intfloat|constload] [--all] [--exclude S ..] [tu-substr ..]
"""
import argparse
import collections
import json
import os
import re
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLS)

STORE = re.compile(r"^(mov|movss|movaps|movups|movlps|movhps|movq|movsd)\s+"
                   r"(dword ptr |qword ptr |xmmword ptr |word ptr |byte ptr )?\[([^\]]+)\],")
MEMW = re.compile(r"(\w+)\s*(->|\.)\s*(\w+)(\s*(->|\.)\s*([xyzw]))?\s*=[^=]")
ADD8 = re.compile(r"add e[a-d]x, 8$")
WINDOW = 8
BASEOFF = re.compile(r"^(e[a-z]{2})(?: \+ (0x[0-9a-f]+|\d+))?$")


def heap_store(s):
    """The bracket text of a store to non-stack, non-absolute memory, else None."""
    m = STORE.match(s or "")
    if not m or re.search(r"\b(esp|ebp)\b", m.group(3)) or "0x" in m.group(3).split("+")[0]:
        return None
    return m.group(3)


def classify(rows, mode):
    """Lead tags for one function's diff rows [(kind, off, game_text, our_text)]."""
    tags = []
    if mode == "addchild":
        # esc613: an `add e?x,8` alone is usually a CVec2 pointer walk in a vertex loop (0x1C81C0, 0x1C0430,
        # 0x1C7430, 0x4FCA0 were false positives); require a node set-up window: the advance with a parent
        # store ([r+0x48] after it or [r+0x50] before it) within WINDOW rows, and a non-equal row inside it.
        adds = [i for i, r in enumerate(rows) if any(ADD8.match(s or "") for s in r[2:4])]
        pars = [i for i, r in enumerate(rows)
                if any(re.match(r"mov dword ptr \[e[a-d]x \+ 0x(50|48)\], e", s or "") for s in r[2:4])]
        seen = set()
        for a in adds:
            near = [p for p in pars if abs(p - a) <= WINDOW]
            if not near:
                continue
            lo, hi = min([a] + near) - 4, max([a] + near) + 8
            for i in range(max(lo, 0), min(hi, len(rows))):
                k, _off, t, u = rows[i]
                if k not in (" ", "e") and i not in seen:
                    seen.add(i)
                    tags.append("AC:%s:%s" % (k, t or u))
        return tags
    moved = [(t, u) for k, _o, t, u in rows if k == "o"]
    if mode == "moved":
        for t, u in moved:
            if ADD8.match(t or "") or ADD8.match(u or ""):
                tags.append("ADD8")
                continue
            for s in (t, u):
                if heap_store(s):
                    tags.append(s)
                    break
        return tags
    if mode == "vec":
        fl = collections.defaultdict(set)
        txt = {}
        for t, u in moved:
            for s in (t, u):
                if not (s or "").startswith("movss"):
                    continue
                b = heap_store(s)
                m = BASEOFF.match(b or "")
                if m:
                    off = int(m.group(2) or "0", 0)
                    fl[m.group(1)].add(off)
                    txt[(m.group(1), off)] = s
        for base, offs in fl.items():
            for off in sorted(offs):
                if off + 4 in offs:
                    tags.append("VEC:[%s+0x%x/+0x%x] %s" % (base, off, off + 4, txt[(base, off)]))
        return tags
    if mode == "intfloat":
        return intfloat_tags(rows)
    if mode == "constload":
        return constload_tags(rows)
    raise ValueError(mode)


CONSTLOAD = re.compile(r"^(?:xorps (xmm\d), \1|movss xmm\d, dword ptr \[0x[0-9a-f]+\])$")


def constload_tags(rows, window=4):
    """esc638: moved (`!o`) float constant loads (`xorps xN,xN`, `movss xN,[abs]`) with a heap store within `window`
    rows on either side: esc636's lever (AssignRef on a store the constant feeds, inside the inline helper that makes
    the stores, pulls the constant earlier). A constant with no store nearby sits in an entry block or loop
    pre-header (0xF2010), out of the lever's reach, and is not reported."""
    tags = []
    for idx, (kd, _off, t, u) in enumerate(rows):
        if kd != "o":
            continue
        s = t if CONSTLOAD.match(t or "") else u if CONSTLOAD.match(u or "") else None
        if s is None:
            continue
        near = rows[max(0, idx - window):idx + window + 1]
        # rows holding a store through a base register: stack-slot and absolute stores do not count, their
        # address is no tuple of its own (esc638: 93 AssignRef variants on 0x17D1F0's stack vertex stores, 0 moved;
        # esc633 probe 8 `glob`)
        n = sum(1 for r in near if any(heap_store(x) for x in r[2:4]))
        if n:
            tags.append("CL:%s%s (stores %d)" % ("" if s == t else ">", s, n))
    return tags


IMMREG = re.compile(r"^(?:e[a-z]{2}|[a-d][lh]|[a-d]x|[sd]i|0x[0-9a-f]+|\d+)$")


def store_parts(s):
    """(class 'I'|'F', masked bracket key, source operand) of a heap store, else None. Registers in the bracket are
    masked so a regalloc difference on the base keeps the key; 'I' = mov of 1/2/4 bytes, 'F' = an SSE store."""
    b = heap_store(s)
    if b is None:
        return None
    mn, rest = s.split(None, 1)
    width = (re.match(r"(dword|word|byte|qword|xmmword) ptr", rest) or [None, ""])[1]
    cls = "I" if mn == "mov" and width in ("dword", "word", "byte") else "F" if mn != "mov" else None
    if cls is None:
        return None
    key = "%s %s[%s]" % (cls, width, re.sub(r"\be[a-z]{2}\b", "R", b))
    return cls, key, s.rsplit("], ", 1)[-1].strip()


def _seq(texts):
    """[(key#n, class)] of the heap stores in order; the n-th occurrence of a key gets its own name."""
    seen = collections.Counter()
    out = []
    for s in texts:
        p = store_parts(s)
        if p:
            seen[p[1]] += 1
            out.append(("%s#%d" % (p[1], seen[p[1]]), p[0]))
    return out


def intfloat_tags(rows, window=6):
    """esc626: integer/byte stores whose order against neighbouring float stores differs game vs ours (esc622's
    named-slot lever), and adjacent store pairs whose source registers/immediates come out crossed (esc622's
    'write the second store first')."""
    tags = []
    g = _seq([t for _k, _o, t, _u in rows if t])
    o = _seq([u for _k, _o, _t, u in rows if u])
    opos = {k: i for i, (k, _c) in enumerate(o)}
    # keys of stores in non-equal rows: a pair whose two stores both sit in equal rows is a key collision
    # (another base register with the same masked displacement), not a moved store
    noneq = {p[1] for kd, _o, t, u in rows if kd not in (" ", "e") for p in (store_parts(t), store_parts(u)) if p}
    flagged = set()
    for i, (k, c) in enumerate(g):
        if c != "I" or k not in opos:
            continue
        for j in range(max(0, i - window), min(len(g), i + window + 1)):
            f, fc = g[j]
            if fc != "F" or f not in opos:
                continue
            if k.split("#")[0] not in noneq and f.split("#")[0] not in noneq:
                continue
            if (j < i) != (opos[f] < opos[k]) and k not in flagged:
                flagged.add(k)
                side = "after" if j < i else "before"
                tags.append("IF:%s %s %s (ours %s)" % (k.split("#")[0], side, f.split("#")[0],
                                                       "before" if side == "after" else "after"))
    # moved int stores with a float store within `window` rows (the order test misses a store present once)
    for idx, (kd, _off, t, u) in enumerate(rows):
        if kd != "o":
            continue
        for s in (t, u):
            p = store_parts(s)
            if p and p[0] == "I":
                near = rows[max(0, idx - window):idx + window + 1]
                if any((store_parts(x) or ("",))[0] == "F" for r in near for x in r[2:4]) \
                        and not any(p[1] in tg for tg in tags):
                    tags.append("IFo:%s" % s)
                break
    # crossed pairs: two store rows close together, same bracket key each side, sources swapped
    st = [(i, store_parts(r[2]), store_parts(r[3])) for i, r in enumerate(rows) if r[0] not in (" ", "e")]
    st = [(i, a, b) for i, a, b in st if a and b and a[1] == b[1] and a[2] != b[2]]
    for x in range(len(st)):
        for y in range(x + 1, len(st)):
            i, a1, b1 = st[x]
            j, a2, b2 = st[y]
            if j - i > 3:
                break
            if a1[2] == b2[2] and a2[2] == b1[2] and IMMREG.match(a1[2]) and IMMREG.match(a2[2]):
                tags.append("SWAP:%s=%s / %s=%s (ours crossed)" % (a1[1], a1[2], a2[1], a2[2]))
    return tags


def body_of(lines, va):
    """(1-based line, body lines) of the `// FUNCTION: <va>` block in a source file's lines."""
    for i, l in enumerate(lines):
        m = re.match(r"// FUNCTION: (0x[0-9a-fA-F]+)", l)
        if m and int(m.group(1), 16) == va:
            j = i + 1
            while j < len(lines) and not lines[j].startswith("// FUNCTION:"):
                j += 1
            return i + 1, lines[i:j]
    return None, []


def member_writes(body):
    """Member assignments in a body (comment lines skipped), left side only."""
    out = []
    for l in body:
        if l.strip().startswith("//"):
            continue
        for w in MEMW.finditer(l):
            out.append(w.group(0).strip()[:-1].strip())
    return out


def load_scores():
    scores = {}
    p = os.path.join(ROOT, "build", "reports", "scores.tsv")
    if os.path.exists(p):
        for l in open(p):
            f = l.split("\t")
            if f[0].isdigit():
                scores[int(f[1], 16)] = int(f[0])
    return scores


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("filters", nargs="*")
    ap.add_argument("--mode", default="moved", choices=("moved", "addchild", "vec", "intfloat", "constload"))
    ap.add_argument("--all", action="store_true", help="include build/lowprio_tus.txt TUs")
    ap.add_argument("--exclude", action="append", default=[], help="skip TUs containing this substring")
    ap.add_argument("--out")
    a = ap.parse_args(argv)

    sys.path.insert(0, TOOLS)
    import harness, datacheck, repo_paths, fieldcheck  # noqa: E401
    from xbe import Xbe

    low = set()
    lp = os.path.join(ROOT, "build", "lowprio_tus.txt")
    if not a.all and os.path.exists(lp):
        low = {l.strip().replace("src/", "").replace("/", "\\") for l in open(lp) if l.strip()}
    scores = load_scores()
    led = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    tus = led.get("files") or led
    orig = Xbe(repo_paths.orig("default.xbe"))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    starts = harness.original_function_starts()
    out = []
    for rel, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or "results" not in entry or rel in low:
            continue
        relf = rel.replace("\\", "/")
        if any(x in relf for x in a.exclude) or (a.filters and not any(f in relf for f in a.filters)):
            continue
        bad = {int(k, 16) for k, v in entry["results"].items() if v not in ("MATCH", "symbol not found")}
        if not bad:
            continue
        outdir = os.path.join(ROOT, "build", "harness",
                              "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))
        dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
        if not os.path.exists(dll):
            continue
        try:
            _files, targets = datacheck.tu_targets(rel)
        except Exception:
            continue
        syms = harness.map_symbols(mapf)
        new_starts = sorted(set(syms.values()))
        _, tva, text = harness.pe_text(dll)
        new_img = (0x10000000, 0x11000000)
        src_lines = None
        for va_s, name in targets:
            va = int(va_s, 16)
            if va not in bad:
                continue
            sva = fieldcheck.resolve_symbol(name, syms)
            if sva is None:
                continue
            o, n = fieldcheck.function_pair(orig, va, starts, text, tva, syms, new_starts, sva)
            if not o or not n or len(o) > 1500:
                continue
            o_lo, o_hi = o[0].address, o[-1].address + o[-1].size
            n_lo, n_hi = n[0].address, n[-1].address + n[-1].size
            rows = harness.diff_rows(o, n, [harness.text(i, o_lo, o_hi) for i in o],
                                     [harness.text(i, n_lo, n_hi) for i in n], orig_img, new_img)
            tags = classify(rows, a.mode)
            if not tags:
                continue
            kinds = dict(collections.Counter(r[0] for r in rows if r[0] != " "))
            if src_lines is None:
                src_lines = open(os.path.join(ROOT, "src", rel), encoding="utf-8", errors="replace").read().split("\n")
            line, body = body_of(src_lines, va)
            out.append((scores.get(va, -1), va, relf, line, len(tags), kinds, tags[:6], member_writes(body)[:12]))
    out.sort(key=lambda r: (r[0] if r[0] >= 0 else 9999))
    path = a.out or os.path.join(ROOT, "build", "reports", "storescan_%s.tsv" % a.mode)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write("score\tva\tsrc\ttags\tkinds\n")
        for r in out:
            fh.write("%d\t0x%X\t%s:%s\ttags=%d\t%s\n\t\tTAGS %s\n\t\tSRC %s\n" % r)
    print("%d rows -> %s" % (len(out), path))


if __name__ == "__main__":
    main()
