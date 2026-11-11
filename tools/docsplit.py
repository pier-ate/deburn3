"""Split a large research doc into era parts plus an index, without breaking section citations (esc650).

usage:
  python tools/docsplit.py [--doc docs/research/ltcg-matching.md] [--dry-run]
                           [--target-kb 520] [--keep-kb 300] [--max-current-kb 700]
  python tools/docsplit.py --check [--orig FILE]

The doc is a list of `## ` sections (fence-aware: a `## ` line inside ``` / ~~~ is body text). Citations across
the repo name a section by its heading, e.g. `ltcg-matching.md "esc631"`, so the main file keeps:
  1. its preamble (everything before the first `## `), byte for byte;
  2. an index between `<!-- docsplit:index-begin -->` and `<!-- docsplit:index-end -->`: every section heading in
     file order mapped to the file that holds it;
  3. the newest sections ("the current part"), where new sections keep being appended.
Older sections move, verbatim and in order, into `<stem>-1.md`, `<stem>-2.md`, ... next to it. Each part starts
with a short header (era, link back to the index) that ends with `<!-- docsplit:header-end -->` and a blank line.

Run it again at any time: existing parts are never changed; the index is rebuilt from the parts and the current
sections (so sections appended since the last run get their rows), and when the current part has grown past
--max-current-kb its oldest sections (all but the newest --keep-kb) are archived into new parts of about
--target-kb each.

--rewrite-headers also re-renders the existing parts' headers (after a change to the header text); sections stay.
--dry-run prints the plan (parts, sizes, eras) and writes nothing.
--check verifies the split files: every section in exactly one file, the index listing each section once with the
right file, every file under the 1 MB gate limit; with --orig FILE (a copy of the doc before the split) also that
the preamble and every original section appear exactly once, byte-identical and in the original order (sections
added after the split are listed, not errors). Exit 1 on any problem.
"""
import argparse
import math
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DEFAULT_DOC = os.path.join("docs", "research", "ltcg-matching.md")
INDEX_BEGIN = "<!-- docsplit:index-begin -->"
INDEX_END = "<!-- docsplit:index-end -->"
HEADER_END = "<!-- docsplit:header-end -->"
GATE_LIMIT = 1_000_000

ESC_RE = re.compile(r"\besc(\d+)", re.I)
DATE_RE = re.compile(r"\b(20\d\d-\d\d-\d\d)\b")


# ---------------------------------------------------------------- parsing

def parse_sections(text):
    """Split `text` into (preamble, [section text]); each section starts with its `## ` line and runs up to the
    next top-level `## ` line outside a code fence. Concatenating the result gives `text` back exactly."""
    lines = text.splitlines(keepends=True)
    pre, secs, cur = [], [], None
    fence = None
    for ln in lines:
        s = ln.lstrip()
        if fence is None and (s.startswith("```") or s.startswith("~~~")):
            fence = s[:3]
        elif fence is not None and s.startswith(fence):
            fence = None
        elif fence is None and ln.startswith("## "):
            cur = [ln]
            secs.append(cur)
            continue
        (cur if cur is not None else pre).append(ln)
    return "".join(pre), ["".join(c) for c in secs]


def heading(sec):
    return sec.split("\n", 1)[0][3:].rstrip("\r").strip()


def part_path(doc, n):
    stem, ext = os.path.splitext(doc)
    return f"{stem}-{n}{ext}"


def strip_part_header(text, path):
    i = text.find(HEADER_END)
    if i < 0:
        raise SystemExit(f"{path}: no {HEADER_END} marker")
    body = text[i + len(HEADER_END):]
    if body.startswith("\n\n"):
        body = body[2:]
    elif body.startswith("\n"):
        body = body[1:]
    return text[:i], body


def load(doc):
    """-> (preamble, [(n, [sections])], [current sections], had_index)."""
    text = read(doc)
    parts = []
    n = 1
    while os.path.exists(part_path(doc, n)):
        ptext = read(part_path(doc, n))
        _, body = strip_part_header(ptext, part_path(doc, n))
        pre, secs = parse_sections(body)
        if pre.strip():
            raise SystemExit(f"{part_path(doc, n)}: text between the header and the first section")
        parts.append((n, secs))
        n += 1
    b, e = text.find(INDEX_BEGIN), text.find(INDEX_END)
    if b >= 0 and e > b:
        preamble = text[:b]
        rest = text[e + len(INDEX_END):]
        if rest.startswith("\n\n"):
            rest = rest[2:]
        elif rest.startswith("\n"):
            rest = rest[1:]
        pre2, cur = parse_sections(rest)
        if pre2.strip():
            raise SystemExit(f"{doc}: text between the index and the first current section")
        return preamble, parts, cur, True
    preamble, cur = parse_sections(text)
    return preamble, parts, cur, False


# ---------------------------------------------------------------- planning

def era(secs):
    """First and last esc number (the first one each heading names, in file order) and the headings' date span."""
    escs = [int(m.group(1)) for s in secs for m in [ESC_RE.search(heading(s))] if m]
    dates = sorted(d for s in secs for d in DATE_RE.findall(heading(s)))
    bits = []
    if escs:
        lead = "" if ESC_RE.search(heading(secs[0])) else "the early notes (before esc numbering), then "
        bits.append(f"{lead}esc{escs[0]} to esc{escs[-1]}")
    else:
        bits.append("notes without esc numbers")
    if dates:
        bits.append(f"dated headings {dates[0]} .. {dates[-1]}" if dates[0] != dates[-1]
                    else f"dated headings {dates[0]}")
    return ", ".join(bits)


def chunk(secs, target):
    """Split `secs` (in order) into ceil(total/target) runs of about equal byte size."""
    total = sum(len(s.encode("utf-8")) for s in secs)
    if not secs:
        return []
    n = max(1, math.ceil(total / target))
    per = total / n
    out, cur, acc, k = [], [], 0, 1
    for s in secs:
        cur.append(s)
        acc += len(s.encode("utf-8"))
        if k < n and acc >= per * k:
            out.append(cur)
            cur, k = [], k + 1
    if cur:
        out.append(cur)
    return out


def plan(parts, cur, target, keep, max_current):
    """-> (new parts [(n, secs)], remaining current sections)."""
    size = sum(len(s.encode("utf-8")) for s in cur)
    if size <= max_current:
        return [], cur
    acc, i = 0, len(cur)
    while i > 0 and acc < keep:
        i -= 1
        acc += len(cur[i].encode("utf-8"))
    move, stay = cur[:i], cur[i:]
    first = len(parts) + 1
    return [(first + j, c) for j, c in enumerate(chunk(move, target))], stay


# ---------------------------------------------------------------- rendering

def md_cell(s):
    return s.replace("|", "\\|")


def render_part(doc, n, secs, nbefore):
    name = os.path.basename(doc)
    hdr = (f"<!-- docsplit:part {n} -->\n"
           f"# {os.path.splitext(name)[0]}, part {n} (archive)\n\n"
           f"Era: {era(secs)}; sections {nbefore + 1}-{nbefore + len(secs)} of the doc in its original order "
           f"(`{md_cell(heading(secs[0]))}` to `{md_cell(heading(secs[-1]))}`).\n\n"
           f"Archived verbatim from [{name}]({name}) by `tools/docsplit.py` to keep each file under the merge "
           f"gate's 1 MB limit. Citations keep naming the main file (`{name} \"<section>\"`); its "
           f"[section index]({name}) maps every heading to the file that holds it. Do not add sections here: new "
           f"sections go at the end of {name}.\n\n"
           f"{HEADER_END}\n\n")
    return hdr + "".join(secs)


def render_main(doc, preamble, parts, cur):
    name = os.path.basename(doc)
    out = [preamble, INDEX_BEGIN, "\n## Section index\n\n",
           f"This doc is split by era (`tools/docsplit.py`, esc650) so that no file passes the merge gate's 1 MB "
           f"limit. The oldest sections live in the part files listed below, unchanged; the newest follow this "
           f"index, and **new sections are appended at the end of this file** as before. A citation "
           f"`{name} \"<name>\"` names a section heading: search the table for it and open the listed file. "
           f"Re-run `python tools/docsplit.py` after adding sections to refresh the table (it also archives the "
           f"oldest sections into a new part once this file grows too big); `--check` verifies the split.\n\n"]
    for n, secs in parts:
        kb = sum(len(s.encode("utf-8")) for s in secs) / 1024
        pn = os.path.basename(part_path(doc, n))
        out.append(f"- [{pn}]({pn}): {era(secs)}; {len(secs)} sections, {kb:.0f} KB\n")
    kb = sum(len(s.encode("utf-8")) for s in cur) / 1024
    out.append(f"- this file: {era(cur) if cur else 'no sections yet'}; {len(cur)} sections, {kb:.0f} KB\n\n")
    out.append("| # | Section | File |\n|---|---|---|\n")
    i = 0
    for n, secs in parts:
        pn = os.path.basename(part_path(doc, n))
        for s in secs:
            i += 1
            out.append(f"| {i} | {md_cell(heading(s))} | [{pn}]({pn}) |\n")
    for s in cur:
        i += 1
        out.append(f"| {i} | {md_cell(heading(s))} | this file |\n")
    out.append(f"\n{INDEX_END}\n\n")
    out += cur
    return "".join(out)


def read(path):
    with open(path, encoding="utf-8", newline="") as f:
        return f.read()


def write(path, text):
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write(text)


# ---------------------------------------------------------------- check

INDEX_ROW = re.compile(r"^\| (\d+) \| (.*) \| (?:\[([^\]]+)\]\([^)]*\)|this file) \|$")


def check(doc, orig=None):
    probs = []
    preamble, parts, cur, had = load(doc)
    if not had:
        probs.append(f"{doc}: no index markers (not split yet)")
    files = [(os.path.basename(part_path(doc, n)), secs) for n, secs in parts] + [(os.path.basename(doc), cur)]
    for p in [part_path(doc, n) for n, _ in parts] + [doc]:
        sz = os.path.getsize(p)
        if sz > GATE_LIMIT:
            probs.append(f"{p}: {sz} bytes > 1 MB gate limit")
    # index rows vs actual placement
    text = read(doc)
    b, e =text.find(INDEX_BEGIN), text.find(INDEX_END)
    rows = []
    for ln in text[b:e].splitlines():
        m = INDEX_ROW.match(ln)
        if m:
            rows.append((m.group(2).replace("\\|", "|"), m.group(3) or os.path.basename(doc)))
    actual = [(heading(s), f) for f, secs in files for s in secs]
    if rows != actual:
        missing = [a for a in actual if a not in rows]
        extra = [r for r in rows if r not in actual]
        probs.append(f"index out of date: {len(missing)} sections without a correct row, {len(extra)} stale rows "
                     f"(re-run tools/docsplit.py)" + "".join(f"\n    missing: {h} -> {f}" for h, f in missing[:10])
                     + "".join(f"\n    stale:   {h} -> {f}" for h, f in extra[:10]))
    allsecs = [s for _, secs in files for s in secs]
    added = []
    if orig:
        otext = read(orig)
        opre, osecs = parse_sections(otext)
        if preamble != opre:
            probs.append("preamble differs from the original")
        # each original section exactly once, in order (as a subsequence of the new order)
        pos, j = {}, 0
        for k, s in enumerate(osecs):
            c = allsecs.count(s)
            if c != 1:
                # the original's last section may lack the blank line a following section adds; compare stripped
                c2 = sum(1 for t in allsecs if t.rstrip("\n") == s.rstrip("\n"))
                if c2 == 1 and k == len(osecs) - 1:
                    continue
                probs.append(f"original section {k + 1} `{heading(s)}` found {c} times")
                continue
            idx = allsecs.index(s)
            if idx < j:
                probs.append(f"original section {k + 1} `{heading(s)}` out of order")
            j = idx
            pos[idx] = k
        added = [heading(s) for i, s in enumerate(allsecs)
                 if i not in pos and not any(s.rstrip("\n") == o.rstrip("\n") for o in osecs)]
    return probs, files, added


# ---------------------------------------------------------------- main

def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--doc", default=DEFAULT_DOC)
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--orig", help="with --check: the doc as it was before the split")
    ap.add_argument("--rewrite-headers", action="store_true",
                    help="also re-render the headers of existing parts (their sections stay as they are)")
    ap.add_argument("--target-kb", type=float, default=520)
    ap.add_argument("--keep-kb", type=float, default=300)
    ap.add_argument("--max-current-kb", type=float, default=700)
    a = ap.parse_args(argv)
    doc = a.doc if os.path.isabs(a.doc) else os.path.join(ROOT, a.doc)

    if a.check:
        probs, files, added = check(doc, a.orig)
        for f, secs in files:
            sz = sum(len(s.encode("utf-8")) for s in secs)
            print(f"  {f:28} {len(secs):4} sections {sz / 1024:7.0f} KB")
        if a.orig:
            print(f"  original sections verified against {a.orig}; added since: {len(added)}"
                  + "".join(f"\n    + {h}" for h in added))
        for p in probs:
            print("PROBLEM:", p)
        print("check:", "OK" if not probs else f"{len(probs)} problem(s)")
        return 1 if probs else 0

    preamble, parts, cur, _ = load(doc)
    heads = [heading(s) for _, secs in parts for s in secs] + [heading(s) for s in cur]
    dups = sorted({h for h in heads if heads.count(h) > 1})
    new, stay = plan(parts, cur, a.target_kb * 1024, a.keep_kb * 1024, a.max_current_kb * 1024)
    allparts = parts + new
    main_text = render_main(doc, preamble, allparts, stay)
    out = []
    nbefore = 0
    if a.rewrite_headers:
        for n, secs in parts:
            out.append((part_path(doc, n), render_part(doc, n, secs, nbefore)))
            nbefore += len(secs)
    nbefore = sum(len(secs) for _, secs in parts)
    for n, secs in new:
        out.append((part_path(doc, n), render_part(doc, n, secs, nbefore)))
        nbefore += len(secs)
    out.append((doc, main_text))
    for n, secs in ([] if a.rewrite_headers else parts):
        print(f"  keep {os.path.basename(part_path(doc, n)):28} {len(secs):4} sections (unchanged)")
    for p, t in out:
        nsec = len(stay) if p == doc else len(parse_sections(strip_part_header(t, p)[1])[1])
        kind = "write" if not a.dry_run else "plan "
        er = era(next(secs for n, secs in allparts if part_path(doc, n) == p)) if p != doc else (era(stay) if stay else "")
        print(f"  {kind} {os.path.basename(p):28} {nsec:4} sections {len(t.encode('utf-8')) / 1024:7.0f} KB  {er}")
    if dups:
        print(f"  note: {len(dups)} headings occur more than once (all listed in the index): "
              + "; ".join(dups[:5]))
    if a.dry_run:
        return 0
    for p, t in out:
        write(p, t)
    return 0


if __name__ == "__main__":
    sys.exit(main())
