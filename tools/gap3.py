"""(esc679) Classify fullgap.py's `3+` rows that name one of OUR helpers: which are real inline-vs-call
decisions (esc678 rule 1) and which are name-pairing artefacts.

usage:
  B3_LTCGFULL_OUT=<dir> python tools/fullgap.py        (refreshes build/reports/fullgap.tsv)
  python tools/gap3.py [--tsv build/reports/fullgap.tsv] [--out build/reports/gap3.tsv] [--all]

fullgap counts direct calls per NAME, game vs our whole-program link. A `3+` row "?Helper ours N game 0" is the
esc678 class only when the game really has no call there. Classes (from the function's other rows, no build):

  INLINE-a   the helper has no game copy (not in config/symbols.csv, no `// 0x` on its declaration): make it
             `__forceinline`
  INLINE-b   the helper has a game copy other sites call: leave the header, give the caller a TU-local
             `static __forceinline` copy of the body
  WRAPPER    the game calls the same member name on another class (`3-` row): a forwarding wrapper
             (`void F(x) { ((CBase *)this)->F(x); }`) is called out of line; make the wrapper `__forceinline`
  NAMING     a `5` row pairs the helper with `_f_<addr>` / UNRESOLVED: the game calls the helper's own address,
             our map names it differently (CRT __ftol2, a second declaration of one address); not an inlining
             problem
  TWIN       a `5` / `3-` row pairs it with a function whose name is a prefix of the helper's or the reverse
             (GetQuatOf / GetQuat, PromptResult2 / PromptResult: one game address under two of our names, or two
             identical bodies the game's linker folded); not an inlining problem
  TAIL       no `3-` row and the `conv` row shows a game tail-jmp (or game count = ours - 1): the game jumps to
             the helper, ours calls it (the callee's convention differs); not an inlining problem

Not caught: two identical bodies under unrelated names (0x6E730: FlowState164_Mode4 / FlowState164_6EBA0 show as
INLINE-a; read the `5` row), and operators the game calls at an unnamed address (`3- _f_000115c0`).

Rows of lowprio TUs (build/lowprio_tus.txt) are listed last, or dropped without --all. ~0.1 s.
"""
import argparse
import collections
import csv
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))


def parts(mangled):
    """('Class', 'Name') of a decorated name; operators keep their code as the name."""
    m = re.match(r"\?\?(_?[0-9A-Z])([A-Za-z_]\w*)@@", mangled)     # ??XCVec4@@.. = CVec4::operator*=
    if m:
        return m.group(2), "?" + m.group(1)
    m = re.match(r"\?([A-Za-z_]\w*)@(?:([A-Za-z_]\w*)@)?@", mangled)
    if not m:
        return "", mangled
    return m.group(2) or "", m.group(1)


def game_copies():
    """{name: address} of config/symbols.csv function rows, keyed by `Class::Name` and bare `Name`."""
    out = {}
    path = os.path.join(ROOT, "config", "symbols.csv")
    with open(path, newline="", encoding="utf-8", errors="replace") as f:
        for row in csv.reader(f):
            if len(row) < 3 or not row[0].startswith("0x") or not row[2].startswith("func"):
                continue
            name = re.sub(r"\(.*", "", row[1])
            out.setdefault(name, row[0])
            out.setdefault(name.split("::")[-1], row[0])
    return out


def classify(helper, row, rows, copies):
    cls, name = parts(helper)
    minus = [d.split(" ")[0] for k, d in rows if k == "3-"]
    pairs =[re.match(r"ours calls \S+ where the game calls (\S+)", d).group(1) for k, d in rows
             if k == "5" and d.startswith(f"ours calls {helper} ")]
    for g in minus:
        gc, gn = parts(g)
        if gn == name and gc != cls:
            return "WRAPPER", g
    for g in pairs + minus:
        gn = parts(g)[1]
        if not g.startswith("_f_") and gn != name and (gn.startswith(name) or name.startswith(gn)):
            return "TWIN", g
    if pairs and all(g.startswith("_f_") or g == "UNRESOLVED" for g in pairs):
        return "NAMING", pairs[0]
    if not minus and any(k == "conv" and "tail-jmp" in d.split("|")[0] for k, d in rows):
        return "TAIL", ""
    m = re.search(r" ours (\d+) game (\d+)$", row)
    if not minus and m and int(m.group(2)) > 0 and int(m.group(1)) == int(m.group(2)) + 1:
        return "TAIL", "game count = ours - 1: the last call is a jmp"
    copy = copies.get(f"{cls}::{name}" if cls else name)
    if copy:
        return "INLINE-b", copy
    return "INLINE-a", ""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tsv", default=os.path.join(ROOT, "build", "reports", "fullgap.tsv"))
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "gap3.tsv"))
    ap.add_argument("--all", action="store_true", help="include lowprio TUs")
    a = ap.parse_args()
    low = set()
    lp = os.path.join(ROOT, "build", "lowprio_tus.txt")
    if os.path.exists(lp):
        low = {s.strip().replace("\\", "/") for s in open(lp) if s.strip()}
    by_va = collections.defaultdict(list)
    info = {}
    with open(a.tsv, encoding="utf-8") as f:
        next(f)
        for line in f:
            c = line.rstrip("\n").split("\t")
            if len(c) < 5:
                continue
            by_va[c[0]].append((c[3], c[4]))
            info[c[0]] = (c[1], c[2])
    copies = game_copies()
    out = []
    for va, rows in by_va.items():
        name, tu = info[va]
        if tu in low and not a.all:
            continue
        for k, d in rows:
            if k != "3+" or d.startswith("UNRESOLVED") or d.startswith("_f_"):
                continue
            helper = d.split(" ")[0]
            c, note = classify(helper, d, rows, copies)
            out.append((tu in low, c, va, tu, name, d, note))
    out.sort(key=lambda r: (r[0], r[1], int(r[2], 16)))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("class\tva\ttu\tfunction\trow\tnote\tlowprio\n")
        for lowp, c, va, tu, name, d, note in out:
            f.write(f"{c}\t{va}\t{tu}\t{name}\t{d}\t{note}\t{int(lowp)}\n")
            print(f"{c:9} {va:9} {tu[4:]:40} {d}" + (f"  [{note}]" if note else "") + ("  (lowprio)" if lowp else ""))
    cnt = collections.Counter(r[1] for r in out)
    print(f"{len(out)} rows: " + ", ".join(f"{k} {v}" for k, v in sorted(cnt.items())) + f" -> {os.path.relpath(a.out, ROOT)}")


if __name__ == "__main__":
    main()
