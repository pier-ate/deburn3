"""Re-test a TU's harness escape decisions: drop each escaped entry alone and score every function of the TU.

usage: python tools/escprune.py <tu-substring | 0x<va>> [..] [--all-gameplay] [--jobs 4] [--timeout 900]
                                [--no-combo] [--keep] [--out build/reports/escprune.tsv]

An escape array is a harness definition `void *volatile NAME[] = { &g_a, g_b, (void *)&F, ... };` (any name:
harness_escape*, g_*Escape, g_pins ...; one or more lines) in the TU's driver files (harness/<tu>.drv.cpp and
harness/<tu>.*.cpp). Taking an address there makes the object address-taken for the whole LTCG program, so
VC must assume it may alias; esc565 found such decisions go stale after later fixes (0x18EF10 MATCH from
un-escaping &g_hudTagHeight, while un-escaping g_hudTextures cost 0x2F260).

For every entry the tool writes a copy of the one driver file with that entry removed under
build/escprune/<tu>/eN/ (harness/ and src/ are never touched), compiles only that copy (with the original
file's folder on the include path), relinks it with the other objects compiled once (the tsweep.py approach,
same flags and HARNESS-LINK lines as progress.py) and scores every `// FUNCTION:` target (0 = MATCH). An
array left empty becomes `{ 0 }`. With more than one helpful entry (a MATCH gained or a score lower, no MATCH
lost, nothing worse) the union of them is built and scored too (row kind `combo`).

Output: one TSV row per entry (tu, file, line, array, entry, kind, matched base -> variant, gained, lost,
better, worse, verdict) appended to --out (rows of the same TUs replaced), plus a summary on stdout. Verdicts:
GAIN (a MATCH gained, none lost), BETTER (scores lower, none lost or worse), MIXED (better and worse/lost),
LOSS (a MATCH lost), WORSE, SAME, FAIL (compile/link). A MATCH here is harness evidence only: a removal that is
kept should be noted for tools/linkctx.py (the final link's alias picture is the whole program's).
"""
import argparse
import csv
import glob
import os
import re
import shutil
import sys
import time
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness  # noqa: E402
import tsweep  # noqa: E402

ROOT = harness.ROOT
FLAGS = tsweep.FLAGS
ARRAY_RX = re.compile(r"void\s*\*\s*volatile\s+([A-Za-z_]\w*)\s*\[\s*\]\s*=\s*\{")
SCALAR_RX = re.compile(r"(?<![\w*])void\s*\*\s*volatile\s+([A-Za-z_]\w*)\s*=(?=\s*[^\s{])")
ANY_RX = re.compile(ARRAY_RX.pattern + "|" + SCALAR_RX.pattern)


def _strip_comments(text):
    """text with // and /* */ comments blanked to spaces (offsets unchanged)."""
    out = list(text)
    i, n = 0, len(text)
    while i < n:
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out[i:j] = " " * (j - i)
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out[i:j] = [c if c == "\n" else " " for c in text[i:j]]
            i = j
        elif text[i] in "\"'":
            q, j = text[i], i + 1
            while j < n and text[j] != q:
                j += 2 if text[j] == "\\" else 1
            i = j + 1
        else:
            i += 1
    return "".join(out)


def find_arrays(text):
    """[(array name, line, [(entry text, start, end)], brace_open, brace_close)] for every escape array."""
    clean = _strip_comments(text)
    found = []
    for m in ARRAY_RX.finditer(clean):
        o = m.end() - 1
        depth, j = 0, o
        while j < len(clean):
            if clean[j] in "{(":
                depth += 1
            elif clean[j] in "})":
                depth -= 1
                if depth == 0:
                    break
            j += 1
        entries, start, d = [], o + 1, 0
        for k in range(o + 1, j + 1):
            c = clean[k]
            if c in "({":
                d += 1
            elif c in ")}" and d:
                d -= 1
            elif (c == "," and d == 0) or k == j:
                s = clean[start:k]
                if s.strip():
                    a = start + len(s) - len(s.lstrip())
                    b = start + len(s.rstrip())
                    entries.append((clean[a:b], a, b))
                start = k + 1
        found.append((m.group(1), clean.count("\n", 0, m.start()) + 1, entries, o, j))
    for m in SCALAR_RX.finditer(clean):   # `void *volatile g_escapeX = &g_x;`: one entry, removed as `= 0`
        o, j = m.end() - 1, clean.find(";", m.end())
        s = clean[m.end():j].strip()
        if j < 0 or not s or s == "0":
            continue
        a = clean.index(s, m.end())
        found.append((m.group(1), clean.count("\n", 0, m.start()) + 1, [(s, a, a + len(s))], o, j))
    return sorted(found, key=lambda t: t[3])


def remove_entries(text, array, idxs):
    """text with entries idxs (indexes into array's entries) removed; an emptied array becomes { 0 }."""
    name, _, entries, o, c = array
    keep = [e for i, e in enumerate(entries) if i not in idxs]
    body = ", ".join(e[0] for e in keep) if keep else "0"
    return text[:o + 1] + " " + body + " " + text[c:]


def entry_list(cases, kind="all"):
    """[(file, array, index)] for every escape entry in the TU's harness files (the src file is skipped);
    kind 'array' / 'scalar' keeps only `X[] = {..}` arrays / `X = &g;` pointers."""
    out = []
    for f in cases[1:]:
        text = open(f, encoding="utf-8", errors="replace").read()
        for arr in find_arrays(text):
            scalar = text[arr[3]] == "="
            if (kind == "array" and scalar) or (kind == "scalar" and not scalar):
                continue
            for i in range(len(arr[2])):
                out.append((f, arr, i))
    return out


def run_tu(key, jobs, timeout, combo, keep, scorer, ekind="all"):
    """(rows, summary lines) for one TU."""
    t0 = time.time()
    src = tsweep.find_tu(key)
    rel, cases = tsweep.tu_cases(src)
    targets = harness.find_targets([src])
    ents = entry_list(cases, ekind)
    if not ents:
        return [], [f"# {rel}: no escape arrays"]
    root = os.path.join(ROOT, "build", "escprune", rel.replace("/", "__"))
    shutil.rmtree(root, ignore_errors=True)
    lflags = tsweep.link_extra(cases, "drv", 20, [])
    try:
        objs = tsweep.compile_all(cases, os.path.join(root, "obj"))
        out = os.path.join(root, "base")
        os.makedirs(out, exist_ok=True)
        support = harness.build_support(out)
        base = scorer.score_dll(*harness.link_dll(objs, support, FLAGS, out, lflags), targets)
    except harness.BuildError as e:
        return [], [f"# {rel}: baseline build failed: {str(e).strip().splitlines()[-1:]}"]

    def variant(tag, f, arr, idxs):
        if time.time() - t0 > timeout:
            return tag, None, "timeout"
        d = os.path.join(root, tag)
        os.makedirs(d, exist_ok=True)
        text = open(f, encoding="utf-8", errors="replace").read()
        # re-find the array in the original text (combo entries may come from one array only)
        copy = os.path.join(d, os.path.basename(f))
        with open(copy, "w", encoding="utf-8") as fh:
            fh.write(remove_entries(text, arr, idxs))
        ci = cases.index(f)
        try:
            obj = harness.compile_obj(copy, FLAGS, os.path.join(d, "v.obj"), extra_includes=(os.path.dirname(f),))
            vobjs = list(objs)
            vobjs[ci] = obj
            return tag, harness.link_dll(vobjs, os.path.join(out, "support.lib"), FLAGS, d, lflags), ""
        except harness.BuildError as e:
            return tag, None, (str(e).strip().splitlines() or ["?"])[-1][:120]

    def classify(r):
        if r is None:
            return None
        gained = sorted(v for v, s in r.items() if s == 0 and base.get(v) != 0)
        lost = sorted(v for v, s in base.items() if s == 0 and r.get(v) != 0)
        better = sorted(v for v, s in r.items() if s and base.get(v) and s < base[v])
        worse = sorted(v for v, s in r.items() if s and base.get(v) and s > base[v])
        if lost:
            verdict = "MIXED" if gained or better else "LOSS"
        elif gained:
            verdict = "GAIN" if not worse else "MIXED"
        elif better:
            verdict = "BETTER" if not worse else "MIXED"
        else:
            verdict = "WORSE" if worse else "SAME"
        return gained, lost, better, worse, verdict

    def row(kind, f, arr, idxs, r, err):
        c = classify(r)
        m0 = sum(1 for s in base.values() if s == 0)
        fmt = lambda vs, sc=False: " ".join(("%#x:%s->%s" % (v, base[v], r[v])) if sc else "%#x" % v for v in vs)
        return {"tu": rel, "file": os.path.relpath(f, ROOT).replace("\\", "/"), "line": arr[1], "array": arr[0],
                "entry": " + ".join(arr[2][i][0] for i in idxs), "kind": kind,
                "matched": f"{m0}->{sum(1 for s in r.values() if s == 0)}" if r else f"{m0}->?",
                "gained": fmt(c[0]) if c else "", "lost": fmt(c[1]) if c else "",
                "better": fmt(c[2], True) if c else "", "worse": fmt(c[3], True) if c else "",
                "verdict": c[4] if c else ("FAIL " + err).strip()}

    rows = []
    with ThreadPoolExecutor(max(1, jobs)) as ex:
        tags = [(f"e{n}", f, arr, (i,)) for n, (f, arr, i) in enumerate(ents)]
        links = {t: (l, err) for t, l, err in ex.map(lambda a: variant(*a), tags)}
    for tag, f, arr, idxs in tags:
        l, err = links[tag]
        r = scorer.score_dll(*l, targets) if l else None
        rows.append(row("single", f, arr, idxs, r, err))
    if combo:
        # union of helpful entries per (file, array) and across arrays of one file
        good = [(t, f, arr, idxs) for (t, f, arr, idxs), rw in zip(tags, rows) if rw["verdict"] in ("GAIN", "BETTER")]
        by_file = {}
        for t, f, arr, idxs in good:
            by_file.setdefault(f, []).append((arr, idxs[0]))
        for f, lst in by_file.items():
            if len(lst) < 2:
                continue
            text = open(f, encoding="utf-8", errors="replace").read()
            # apply removals array by array, last array first so offsets stay valid
            arrs = {}
            for arr, i in lst:
                arrs.setdefault(arr[3], (arr, set()))[1].add(i)
            new = text
            for o in sorted(arrs, reverse=True):
                arr, idx = arrs[o]
                new = remove_entries(new, arr, idx)
            d = os.path.join(root, "combo_" + os.path.basename(f))
            os.makedirs(d, exist_ok=True)
            copy = os.path.join(d, os.path.basename(f))
            with open(copy, "w", encoding="utf-8") as fh:
                fh.write(new)
            r, err = None, ""
            try:
                obj = harness.compile_obj(copy, FLAGS, os.path.join(d, "v.obj"), extra_includes=(os.path.dirname(f),))
                vobjs = list(objs)
                vobjs[cases.index(f)] = obj
                r = scorer.score_dll(*harness.link_dll(vobjs, os.path.join(out, "support.lib"), FLAGS, d, lflags),
                                     targets)
            except harness.BuildError as e:
                err = (str(e).strip().splitlines() or ["?"])[-1][:120]
            first = lst[0][0]
            pseudo = (",".join(a[0] for a, _ in lst), first[1], [(" + ".join(a[2][i][0] for a, i in lst), 0, 0)], 0, 0)
            rows.append(row("combo", f, pseudo, (0,), r, err))
    if not keep:
        shutil.rmtree(root, ignore_errors=True)
    m0 = sum(1 for s in base.values() if s == 0)
    lines = [f"# {rel}: {len(targets)} functions, {m0} MATCH in the baseline, {len(ents)} escape entries, "
             f"{time.time() - t0:.0f} s"]
    for rw in rows:
        if rw["verdict"] != "SAME":
            lines.append(f"  {rw['verdict']:7} {rw['kind']:6} {rw['file']}:{rw['line']} {rw['array']} -{rw['entry']}"
                         + "".join(f"  {k} {rw[k]}" for k in ("gained", "lost", "better", "worse") if rw[k]))
    return rows, lines


def gameplay_tus():
    """TUs with a NONMATCHING function in build/progress.json and an escape array, minus build/lowprio_tus.txt."""
    import json
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json"), encoding="utf-8"))["files"]
    low = set()
    lp = os.path.join(ROOT, "build", "lowprio_tus.txt")
    if os.path.exists(lp):
        low = {l.strip().replace("\\", "/") for l in open(lp, encoding="utf-8") if l.strip()}
    out = []
    for f, v in sorted(prog.items()):
        res = (v or {}).get("results") or {}
        if not any(s != "MATCH" for s in res.values()):
            continue
        src = "src/" + f.replace("\\", "/")
        if src in low:
            continue
        rel = src[4:-4]
        base = os.path.join(ROOT, "harness", rel)
        files = [p for p in glob.glob(base + ".*.cpp")]
        if any(ANY_RX.search(_strip_comments(open(p, encoding="utf-8", errors="replace").read())) for p in files):
            out.append(rel)
    return out


FIELDS = ["tu", "file", "line", "array", "entry", "kind", "matched", "gained", "lost", "better", "worse", "verdict"]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("tu", nargs="*", help="TU path substrings under src/ or 0x<va> of one of its functions")
    ap.add_argument("--all-gameplay", action="store_true",
                    help="every TU with a NONMATCHING function and an escape array, minus build/lowprio_tus.txt")
    ap.add_argument("--exclude", action="append", default=[], help="skip TUs containing this substring (repeatable)")
    ap.add_argument("--kind", choices=("all", "array", "scalar"), default="all",
                    help="which escapes to test: `X[] = {..}` arrays, `void *volatile X = &g;` pointers, or both")
    ap.add_argument("--list", action="store_true", help="only list the TUs and their escape entries")
    ap.add_argument("--jobs", type=int, default=4, help="parallel variant compiles+links per TU (default 4)")
    ap.add_argument("--timeout", type=int, default=900, help="per-TU time budget in seconds (default 900)")
    ap.add_argument("--no-combo", action="store_true", help="skip the union-of-helpful-entries build")
    ap.add_argument("--keep", action="store_true", help="keep build/escprune/<tu>/")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "escprune.tsv"))
    ap.add_argument("--log", help="also append the summary lines to this file")
    a = ap.parse_args(argv)
    tus = list(a.tu) + (gameplay_tus() if a.all_gameplay else [])
    tus = [t for t in dict.fromkeys(tus) if not any(x in t for x in a.exclude)]
    if not tus:
        ap.error("no TUs")
    if a.list:
        for t in tus:
            rel, cases = tsweep.tu_cases(tsweep.find_tu(t))
            ents = entry_list(cases, a.kind)
            print(f"{rel}: {len(ents)} entries")
        return 0
    scorer = tsweep.Scorer()
    allrows = []
    done = set()
    for t in tus:
        try:
            rows, lines = run_tu(t, a.jobs, a.timeout, not a.no_combo, a.keep, scorer, a.kind)
        except SystemExit as e:
            rows, lines = [], [f"# {t}: {e}"]
        print("\n".join(lines), flush=True)
        if a.log:
            with open(a.log, "a", encoding="utf-8") as f:
                f.write("\n".join(lines) + "\n")
        allrows += rows
        done |= {r["tu"] for r in rows}
        # write after every TU so a killed run keeps its results
        old = []
        if os.path.exists(a.out):
            old = [r for r in csv.DictReader(open(a.out, encoding="utf-8"), delimiter="\t") if r.get("tu") not in done]
        os.makedirs(os.path.dirname(a.out), exist_ok=True)
        with open(a.out, "w", encoding="utf-8", newline="") as f:
            w = csv.DictWriter(f, FIELDS, delimiter="\t")
            w.writeheader()
            w.writerows(old + allrows)
    if a.log:
        with open(a.log, "a", encoding="utf-8") as f:
            f.write("done\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
