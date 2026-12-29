"""Stage one integrated batch's files for commit, and nothing another in-flight agent is editing.

usage: python tools/stagebatch.py <batch-name> [--dry-run] [--only] [extra paths...]

--only stages just the extra paths, the batch doc and config/symbols.csv (use it whenever you list the batch's files
yourself: reports name files they only read).

With 8+ agents running at once, `git add src harness include` would sweep up other batches' half-finished edits, and
hand-picked path lists missed files (p190's screenmgr.h, p170's new harness files). This stages:
  - the batch's TUs (build/batch_<name>.json) and every harness/<tu>.* file that changed or is new;
  - docs/research/batches/<name>.md and config/symbols.csv;
  - any changed include/, harness/ or src/ path the report names (agents list their header edits as merge items);
  - extra paths given on the command line.
It warns about any staged file that another in-flight batch also holds (its TU list or its report).
"""
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def git(*a):
    return subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True).stdout


def changed_paths():
    out = set()
    for l in git("status", "--porcelain", "--untracked-files=all").splitlines():
        p = l[3:].strip().strip('"').replace("\\", "/")
        if " -> " in p:
            p = p.split(" -> ")[1]
        # never stage a variants.py/permuter scratch copy (`_variant_*`, tools/scratchfiles.py)
        if l[:2].strip() != "D" and not os.path.basename(p).startswith("_variant_"):
            out.add(p)
    return out


def tus_of(b):
    f = os.path.join(ROOT, "build", f"batch_{b}.json")
    return {r["tu"] for r in json.load(open(f))} if os.path.exists(f) else set()


def own_paths(b, changed, tus=None):
    """The changed paths batch b owns: its TUs, their harness files, and paths its report names."""
    out = set()
    for tu in (tus_of(b) if tus is None else tus):
        stem = tu[len("src/"):-len(".cpp")]
        out |= {p for p in changed if p == tu or p.startswith(f"harness/{stem}.")}
    rep = os.path.join(ROOT, "docs", "research", "batches", f"{b}.md")
    if not os.path.exists(rep):
        rep = os.path.join(ROOT, "build", "reports", f"{b}.txt")
    if os.path.exists(rep):
        txt = open(rep, encoding="utf-8", errors="replace").read()
        # a line that attributes the path to someone else names it, but it is not this batch's edit: p567's report
        # said "after another agent's uncommitted edits to src/score/score.cpp, ..." and staged esc58's mid-edit files
        foreign = re.compile(r"another agent|other agent|not mine|not from (?:my|this)|uncommitted edits|in-flight",
                             re.I)
        # judged per bullet/paragraph (a line starting a list item or following a blank line starts a block; deeper-
        # indented lines continue it): esc60's "src/.../onlinemode.cpp (and" had "another agent's" on the next line
        # a list item (`- `, `* `, `1.`) and its deeper-indented continuation lines are one unit; every other line is
        # its own unit (p576's FILES CHANGED list had "another agent" on one line, and dropping the whole section
        # staged nothing)
        blocks, cur, ind = [], [], None
        for l in txt.splitlines():
            m = re.match(r"(\s*)(?:[-*]|\d+[.)])\s", l)
            lead = len(l) - len(l.lstrip())
            if cur and ind is not None and not m and l.strip() and lead > ind:
                cur.append(l)                       # continuation of the current list item
                continue
            if cur:
                blocks.append(cur)
            cur, ind = [l], (len(m.group(1)) if m else None)
        if cur:
            blocks.append(cur)
        # a foreign attribution also covers the wrapped lines after it, up to a blank line, a list item or a new
        # SECTION: heading (esc347: "Other agents' modified files seen in the tree (not mine): src/a.cpp," then
        # "src/vehicle/entitytable.cpp, ..." on the next line staged esc348's mid-edit files)
        keep, carry = [], False
        for b in blocks:
            first = b[0]
            if (not first.strip() or re.match(r"\s*(?:[-*]|\d+[.)])\s", first)
                    or re.match(r"\s*[A-Z][A-Z0-9 ./()-]+:", first)):
                carry = False
            if foreign.search(" ".join(b)):
                carry = True
                continue
            if not carry:
                keep.append(b)
        txt = "\n".join("\n".join(b) for b in keep)
        # brace lists `src/ai/{aibehaviour,ai_004}.cpp` / `harness/x/{a.drv,b.stubs}.cpp` name several files: expand them
        # (p576 listed 45 files that way and only its plain-path header was staged)
        def _expand(m):
            return " ".join(m.group(1) + part + m.group(3) for part in m.group(2).split(","))
        txt = re.sub(r"((?:include|harness|src)/[\w./-]*)\{([\w.,-]+)\}([\w./-]*)", _expand, txt)
        # absolute paths (C:/Users/.../<repo>/harness/x.cpp, either slash) name repo files too: make them relative
        # (esc336/esc346 listed full paths and stagebatch missed every one)
        txt = txt.replace("\\", "/")
        root = os.path.abspath(os.path.join(os.path.dirname(__file__), "..")).replace("\\", "/")
        txt = re.sub(re.escape(root) + "/", "", txt, flags=re.I)
        out |= {p for p in re.findall(r"(?<![\w/])((?:include|harness|src)/[\w./-]+\.(?:h|inc|cpp))", txt) if p in changed}
    out |= stand_in_paths(b, changed)
    return out


def batch_function_names(b):
    """The C++ names of batch b's functions (`Class::Method` or a free name), read from the signature line that
    follows each one's `// FUNCTION: 0x<va>` annotation in its TU."""
    f = os.path.join(ROOT, "build", f"batch_{b}.json")
    if not os.path.exists(f):
        return set()
    names = set()
    for r in json.load(open(f)):
        src = os.path.join(ROOT, r["tu"])
        if not os.path.exists(src):
            continue
        lines = open(src, encoding="utf-8", errors="replace").read().splitlines()
        va = int(r["va"], 16)
        for i, l in enumerate(lines):
            m = re.match(r"\s*//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)", l)
            if not m or int(m.group(1), 16) != va:
                continue
            for sig in lines[i + 1:i + 40]:
                if sig.lstrip().startswith("//") or not sig.strip():
                    continue
                n = re.search(r"([A-Za-z_]\w*(?:::~?[A-Za-z_]\w*)?)\s*\(", sig)
                if n:
                    names.add(n.group(1))
                break
    return names


def stand_in_paths(b, changed):
    """Changed harness/ and include/ files whose added lines mention one of the batch's functions: the stand-ins
    and prototypes a batch updates in OTHER TUs' harnesses when it changes a signature (p424, p447, p449, p450 each
    left one unstaged). Free names shorter than 6 characters are ignored (too generic)."""
    names = {n for n in batch_function_names(b) if "::" in n or len(n) >= 6}
    if not names:
        return set()
    pat = re.compile("|".join(r"(?<![\w:])" + re.escape(n) + r"\b" for n in sorted(names)))
    out = set()
    for p in changed:
        if not p.startswith(("harness/", "include/")):
            continue
        if p in git("ls-files", "--others", "--exclude-standard", "--", p):
            text = open(os.path.join(ROOT, p), encoding="utf-8", errors="replace").read()     # a new file
        else:
            text = "\n".join(l[1:] for l in git("diff", "-U0", "--", p).splitlines()
                             if l.startswith("+") and not l.startswith("+++"))
        if pat.search(text):
            out.add(p)
    return out


def harness_tu(p):
    """harness/<dir>/<tu>.<part>.cpp -> src/<dir>/<tu>.cpp (None for anything else)."""
    m = re.match(r"harness/(.+/)?([^/.]+)\.[^/]*\.(?:cpp|h)$", p)
    return f"src/{m.group(1) or ''}{m.group(2)}.cpp" if m else None


def main():
    args =[a for a in sys.argv[1:] if not a.startswith("--")]
    name, extra = args[0], args[1:]
    dry = "--dry-run" in sys.argv
    changed = changed_paths()
    # --only: just the extra paths (plus the batch doc and symbols.csv). Escalation reports name files they only
    # read or mention (esc602 staged the user's crashstyle.drv.cpp, esc629 staged esc628's in-flight effectsmanager.cpp)
    mine = set() if "--only" in sys.argv else own_paths(name, changed)
    for p in (f"docs/research/batches/{name}.md", "config/symbols.csv"):
        if p in changed:
            mine.add(p)
    mine |= {e.replace("\\", "/") for e in extra}
    # other in-flight batches (cut in the last 12 h, no filed report): flag overlaps
    for f in os.listdir(os.path.join(ROOT, "build")):
        b = f[len("batch_"):-len(".json")] if f.startswith("batch_") and f.endswith(".json") else None
        if not b or b == name or os.path.exists(os.path.join(ROOT, "docs", "research", "batches", b + ".md")):
            continue
        if time.time() - os.path.getmtime(os.path.join(ROOT, "build", f)) > 12 * 3600:
            continue
        both = mine & own_paths(b, changed)
        # another in-flight batch's own TUs are its half-finished work: never stage them for this batch, even when
        # this batch's report names them (p489 named accountdetails.cpp, p490's TU, and committed p490's partial edits)
        # ... and the same for their TUs' harness files (esc157's landing committed esc158's half-written drivers,
        # picked up as stand-ins because they named one of esc157's functions)
        theirs = {p for p in both if (p in tus_of(b) or harness_tu(p) in tus_of(b))
                  and p not in tus_of(name) and harness_tu(p) not in tus_of(name) and p not in extra}
        if theirs:
            print(f"SKIPPED (a TU of in-flight {b}): {', '.join(sorted(theirs))}")
            mine -= theirs
            both -= theirs
        if both:
            print(f"WARNING: also held by in-flight {b}: {', '.join(sorted(both))}")
    for p in sorted(mine):
        print("  " + p)
    if mine and not dry:
        subprocess.run(["git", "add", "--", *sorted(mine)], cwd=ROOT)
    print(f"{'would stage' if dry else 'staged'} {len(mine)} file(s) for {name}")


if __name__ == "__main__":
    main()
