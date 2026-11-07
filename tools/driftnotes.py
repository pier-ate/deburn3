"""driftnotes.py (esc345 build/ script, rewritten and promoted in esc360): NONMATCHING functions whose current score
is worse than the latest score their own annotation records -- a drift candidate (a later edit, import or header
change lost ground; esc345-351 restored 0x169D70 10 this way).

Current score: build/reports/scores.tsv (build/scoreall.py: `harness.py --score all` per TU). The noted score is read
from the FUNCTION annotation's own NONMATCHING parenthetical only (the annotation line plus the `//` lines that
continue it until its parentheses balance; the prose description below it is ignored), as the LATEST score event,
not the minimum: the event under the highest `escNNN` tag before it, ties (and untagged notes) broken by position,
since notes are mostly appended but sometimes prepended (`(NONMATCHING esc344 68 -> 10: ... best score 68)`).
Score events:
  `best score N` / `best N` / `best: N` (not `best score 0 with <a variant>`), `(score N)`, `unchanged at N`,
  `score now N`;
  an arrow chain `A -> B [-> C ...]` (numbers or MATCH), whose final value counts.
Not score events (the false alarms of the first version):
  - an arrow chain whose numbers are followed by `diff lines`, `lines`, `rows`, `bytes`, `instructions`, `calls`,
    `slots`, `points` or `%`, or that sits after `diff lines` (old notes counted diff lines, not scores);
  - an arrow chain right after another function's address (`0x15F10 559 -> 557` in 0x165F0's note, `Func_166DA0
    costs it 31 -> 54`);
  - an arrow chain inside a variant that never landed: the same clause (`;` to `;`) says `would`, `if `, `with /D`,
    `reverted`, `worse`, `lost`, `not kept`, `measured with`, `instead`, `costs` or `probe` (esc646);
  - numbers in the description lines (state sequences like `0 -> 1 -> 2 -> 4`).
Skipped rows (counted on stderr): the TU's src or harness files are newer than scores.tsv (the score predates the
edit: run build/scoreall.py first), or build/progress.json has the function as MATCH. When build/scoreall.py's
per-TU time sidecar (`<scores>.times.json`, esc462) exists, each TU is judged against its own scoring time instead
of the file's mtime (a --resume table keeps old TUs' rows under a fresh mtime: esc462's 33 leads were all stale
rows), and a TU missing from the sidecar counts as stale.

What it cannot do: tell whether a noted best was measured against a stand-in that was later made faithful (a best
under an unfaithful stand-in doesn't count, esc345), or whether a number in prose without one of the markers above
belongs to a never-landed variant. Treat each row as a lead: read the note and the history before restoring.

usage:
    python tools/driftnotes.py [--min 5] [--scores build/reports/scores.tsv] [--all] [-v]
      --scores build/scoreall_partial.json   the per-TU results of a running or killed scoreall (staleness is then
             judged against the JSON's last write, so a TU edited after its own entry but before the last write is
             missed: prefer the finished scores.tsv)
      --all  also list rows whose TU is newer than the scores file (marked STALE)
      -v     print the evidence clause for each row
"""
import argparse
import csv
import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
FN = re.compile(r"//\s*FUNCTION:\s*0x([0-9a-fA-F]+)(.*)")
NUM = r"(?:\d+|MATCH)"
CHAIN = re.compile(r"(?<![\w.])%s(?:\s*->\s*%s)+(?![\w.])" % (NUM, NUM))
BEST = re.compile(r"\bbest(?:\s+score)?\s*[:=]?\s*(\d+|MATCH)\b(?!\s+with\b)|\(score\s+(\d+)\)|"
                  r"\bunchanged at\s+(\d+)\b|\bscore (?:is )?now\s+(\d+)\b", re.I)
UNIT_AFTER = re.compile(r"\s*\)?\s*(?:diff[- ]lines?|lines?|rows?|bytes?|instructions?|insns?|calls?|slots?|points?|"
                        r"%|pts\b)", re.I)
UNIT_BEFORE = re.compile(r"(?:diff[- ]lines?|lines?|rows?)\s*[:(]?\s*$", re.I)
OTHER_ADDR = re.compile(r"\b(?:0x|Func_|FUN_|sub_)0*([0-9A-Fa-f]{4,8})\b[^;,()]{0,40}$")
UNLANDED = re.compile(r"\bwould\b|\bif (?!/)|with /D|/D\w|\brevert|\bworse\b|\blost\b|not kept|measured with|"
                      r"\binstead\b|\bcosts?\b|\bprobe\b", re.I)   # esc646: `(probe: 26 -> 40)` in 0x12CEF0's note


def note_of(lines, i):
    """The annotation's NONMATCHING parenthetical: line i's text after the address, plus following // lines while
    its parentheses are still open."""
    m = FN.search(lines[i])
    text = m.group(2)
    k = text.find("(")
    if k < 0:
        return ""
    text = text[k:]
    depth = text.count("(") - text.count(")")
    j = i + 1
    while depth > 0 and j < len(lines) and lines[j].lstrip().startswith("//") and "FUNCTION:" not in lines[j]:
        cont = lines[j].lstrip()[2:]
        text += " " + cont
        depth += cont.count("(") - cont.count(")")
        j += 1
    return text


def _val(s):
    return 0 if s.upper() == "MATCH" else int(s)


def clause_of(note, start, end):
    """The text around note[start:end] up to the nearest `;` on each side at the same parenthesis depth (a `;`
    inside a nested (...) aside doesn't end the clause), or the enclosing parenthesis."""
    lo, depth = start, 0
    while lo > 0:
        c = note[lo - 1]
        if c == ")":
            depth += 1
        elif c == "(":
            if depth == 0:
                break
            depth -= 1
        elif c == ";" and depth == 0:
            break
        lo -= 1
    hi, depth = end, 0
    while hi < len(note):
        c = note[hi]
        if c == "(":
            depth += 1
        elif c == ")":
            if depth == 0:
                break
            depth -= 1
        elif c == ";" and depth == 0:
            break
        hi += 1
    return note[lo:hi]


def score_events(note, va):
    """[(pos, value, clause)] score events of one note, in order (see the module docstring)."""
    ev = []
    for m in BEST.finditer(note):
        if UNIT_AFTER.match(note, m.end()):
            continue
        ev.append((m.start(), _val(next(g for g in m.groups() if g)), m.group(0)))
    for m in CHAIN.finditer(note):
        before = note[:m.start()]
        if UNIT_AFTER.match(note, m.end()) or UNIT_BEFORE.search(before):
            continue
        a = OTHER_ADDR.search(before)
        if a and int(a.group(1), 16) != va:
            continue
        if UNLANDED.search(clause_of(note, m.start(), m.end())):
            continue
        ev.append((m.start(), _val(re.split(r"\s*->\s*", m.group(0))[-1]), m.group(0)))
    return sorted(ev)


ESC_TAG = re.compile(r"\besc(\d+)\b")


def noted_best(note, va):
    """(value, evidence) of the latest score event, or None. Latest = the highest escNNN tag at or before the event
    (agents sometimes prepend their note: `(NONMATCHING esc344 68 -> 10: ... best score 68)`), then position."""
    ev = score_events(note, va)
    if not ev:
        return None
    tags = [(m.start(), int(m.group(1))) for m in ESC_TAG.finditer(note)]

    def key(e):
        t = [n for p, n in tags if p <= e[0]]
        return (t[-1] if t else -1, e[0])
    best = max(ev, key=key)
    return best[1], best[2]


def tu_mtime(tu):
    src = os.path.join(ROOT, "src", tu)
    base = os.path.join(ROOT, "harness", os.path.splitext(tu)[0])
    files = [src] + glob.glob(base + ".*")
    return max((os.path.getmtime(f) for f in files if os.path.exists(f)), default=0)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--min", type=int, default=5)
    ap.add_argument("--scores", default=os.path.join(ROOT, "build", "reports", "scores.tsv"))
    ap.add_argument("--all", action="store_true", help="also rows whose TU is newer than the scores (STALE)")
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    cur = {}
    if a.scores.endswith(".json"):     # build/scoreall_partial.json of a running/killed scoreall: {tu: [[va, score]]}
        for tu, res in json.load(open(a.scores, encoding="utf-8")).items():
            for va, sc in res:
                if sc > 0:
                    cur[va] = (sc, tu.replace("\\", "/"))
    else:
        with open(a.scores, encoding="utf-8") as f:
            for r in csv.DictReader(f, delimiter="\t"):
                cur[int(r["va"], 16)] = (int(r["score"]), r["tu"].replace("\\", "/"))
    smt = os.path.getmtime(a.scores)
    # esc462: build/scoreall.py writes per-TU scoring times beside the table/partial (<scores>.times.json). A --resume
    # table mixes TUs scored days apart under one fresh mtime, so judge each TU by its own time when the sidecar
    # exists; a TU missing from it has an unknown age and counts as STALE.
    tpath = os.path.splitext(a.scores)[0] + ".times.json"
    tutimes = None
    if os.path.exists(tpath):
        tutimes = {k.replace("\\", "/"): v for k, v in json.load(open(tpath, encoding="utf-8")).items()}
    matched = set()
    pj = os.path.join(ROOT, "build", "progress.json")
    if os.path.exists(pj):
        for e in (json.load(open(pj, encoding="utf-8")).get("files") or {}).values():
            if isinstance(e, dict):
                matched |= {int(k, 16) for k, v in (e.get("results") or {}).items() if v == "MATCH"}
    rows, stale, skipped_match = [], 0, 0
    for path in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
        for i, line in enumerate(lines):
            m = FN.search(line)
            if not m:
                continue
            va = int(m.group(1), 16)
            if va not in cur:
                continue
            nb = noted_best(note_of(lines, i), va)
            if not nb:
                continue
            now, tu = cur[va]
            if now - nb[0] < a.min:
                continue
            if va in matched:
                skipped_match += 1
                continue
            is_stale = tu_mtime(tu) > (smt if tutimes is None else tutimes.get(tu, 0))
            if is_stale:
                stale += 1
                if not a.all:
                    continue
            rows.append((now - nb[0], nb[0], now, va, tu, nb[1], is_stale))
    for d, b, n, va, tu, ev, st in sorted(rows, reverse=True):
        print("+%5d  noted %5d  now %5d  0x%X  %s%s%s" % (d, b, n, va, tu, "  STALE" if st else "",
                                                          ("  [%s]" % ev) if a.v else ""))
    print("%d functions worse than their latest noted score by >= %d (skipped: %d whose TU is newer than %s, "
          "%d now MATCH)" % (len(rows), a.min, stale, os.path.basename(a.scores), skipped_match), file=sys.stderr)


if __name__ == "__main__":
    main()
