"""Static merge gate for a decomp batch: checks the batch's uncommitted work before integrate.py files it.

usage: python tools/gate.py <batch-name> [--strict] [--info]
       python tools/gate.py --all-src [--strict]      (tune/measure: every line of src/ treated as added)

integrate.py calls check() before it files anything; problems make it exit non-zero unless --force-gate. It also
uses snapshot()/regressions() around its progress run (check 5). Exit code 0 = clean, 1 = problems.

Parallel agents share one checkout, so the gate never judges the whole working tree. Ownership comes from
tools/stagebatch.py (the batch's TUs, their harness/<tu>.* files, and any include/harness/src path its report
names). Every changed path then falls in one class:
  - owned by this batch: full checks (added-line scan of src/, git diff --check, header rule);
  - owned by another in-flight batch (build/batch_*.json cut < 12 h ago, no filed report): ignored;
  - allowed shared: include/ (additions only, see below), config/symbols.csv, this batch's docs/research/batches
    file, build/reports/<name>.txt;
  - unowned but inside this batch's subsystem (src/<dir>/ or harness/<dir>/ of one of its TUs): "outside the fence"
    error, because nothing else explains an edit there;
  - anything else: listed as info only (--info), never fails (another agent's work).
Checks that cannot be mistaken for someone else's work run over the whole tree:
  2. never-paths (build/ orig/ sdk/ *.iso *.xbe *.exe *.dll *.lib *.obj, files > 1 MB) and deletion of tracked
     files. Headers (include/) that lose or change existing lines are merge items, errors only when this batch owns
     the header (its report names it); unattributed ones are info.
Added-line scan of owned src/ files (check 3), each rule tuned so the committed src/ passes with --all-src:
  magic-offset  `(char*)p + 0x..` style byte-offset access. Exempt inside functions annotated NONMATCHING or
                "MVP draft" (structs still unknown) and in a function whose comments carry TODO(merge|header).
                Otherwise an error in a TU with no raw offsets before the change, a warning (an error with
                --strict) in a TU that already has them: 350 such lines in 80 committed files are house style
                where struct fields are still padding, so --all-src (baseline = the file itself) shows them as
                warnings only;
  placeholder   TODO/FIXME/HACK/XXX comments other than TODO(merge|header|split) and the generated
                "TODO: initialised data" lines; guess/probably/maybe/stub are warnings (errors with --strict);
  pragma        only inline_depth, pack and comment(linker, "/alternatename...") occur in src/;
  inline-asm    `__asm` only in a TU that already used it before this change (all-src: anywhere in the file);
  annotation    `// FUNCTION: 0x<va>` without NONMATCHING for a VA that build/progress.json says differs.
  4. git diff --check (and the same whitespace/conflict-marker test for untracked files) on owned files.
  alias (warning only, esc647): an added `extern` in an owned src/harness file or a changed include/ header whose
     address another name already declares (tools/aliasscan.py new_alias_warnings: one game global, one name).
  5. snapshot(tus) before integrate's progress run, regressions(before) after: a VA that was MATCH and no longer
     is (or vanished from the results) fails.
The baseline for check 5 is build/progress.json as it stands when integrate starts (an agent may already have
regressed a function in its own runs; that case is caught only by the annotation rule and by the agent's rules).
"""
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import stagebatch as sb  # noqa: E402
from scratchfiles import is_variant_scratch  # noqa: E402

NEVER_DIRS = ("build/", "orig/", "sdk/")
NEVER_EXT = (".iso", ".xbe", ".exe", ".dll", ".lib", ".obj")
MAX_BYTES = 1 << 20
SRC_EXT = (".cpp", ".h", ".inc", ".c")

BT = r"(?:const\s+)?(?:volatile\s+)?(?:char|u8|s8|BYTE|uint8_t|int8_t|unsigned\s+char|byte)"
RE_MAGIC = re.compile(r"\(\s*" + BT + r"\s*\*\s*\)\s*\(?\s*[\w>.\-\[\]]+\s*\)?\s*\+\s*(?:0x[0-9a-fA-F]+|\d+)")
RE_MARK_HARD = re.compile(r"//.*\b(?:TODO|FIXME|HACK|XXX)\b(?!\((?:merge|header|split)\))")
RE_MARK_SOFT = re.compile(r"//.*\b(?:guess|guessed|probably|maybe|stub)\b", re.I)
RE_GEN_TODO = re.compile(r"TODO: initialised data at")
RE_PRAGMA = re.compile(r"^\s*#\s*pragma\s+(\w+)(.*)")
RE_ASM = re.compile(r"\b__asm\b")
RE_FUNC = re.compile(r"//\s*FUNCTION:\s*0x([0-9a-fA-F]+)([^\n]*)")
EXEMPT_SCOPE = re.compile(r"NONMATCHING|MVP draft|not tried", re.I)
RE_EXTERN = re.compile(r"\s*extern\s+(?!\"C\"\s*\{)")


def git(*a):
    return subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True).stdout


# --- pure scanning (unit-tested) -----------------------------------------------------------------------------

def has_magic(text):
    return any(RE_MAGIC.search(l.split("//")[0]) for l in text.split("\n"))


def scan_source(path, lines, added, tu_had_asm=False, differs=frozenset(), tu_had_magic=False):
    """Scan the added lines (1-based numbers in `added`) of one src file. Returns [(lineno, severity, rule, msg)].

    `lines` is the whole new file (needed for the enclosing `// FUNCTION:` annotation); `tu_had_asm` says the TU
    used __asm before the change; `differs` is the set of lowercase 0x%08x VAs progress.json reports as differing.
    """
    out = []
    scope = None            # text after the last `// FUNCTION: 0x..` at or above the line
    # segment ids: lines between two FUNCTION annotations; a TODO(merge|header) note anywhere in a segment
    # (including the comment block above the next function) covers raw offsets in it
    seg, segs, noted, todos = 0, [], set(), []
    for n, line in enumerate(lines, 1):
        if RE_FUNC.search(line):
            seg += 1
        segs.append(seg)
        if re.search(r"TODO\((?:merge|header)\)", line):
            noted.add(seg)
            todos.append((n, seg))
    for n, line in enumerate(lines, 1):
        if RE_FUNC.search(line):
            # a note in the comment block just above an annotation belongs to that function
            noted |= {s + 1 for tn, s in todos if 0 <= n - tn <= 10 and segs[tn - 1] == segs[n - 1] - 1}
    for n, line in enumerate(lines, 1):
        m = RE_FUNC.search(line)
        if m:
            scope = m.group(2)
        if n not in added:
            continue
        if m:
            va = "0x%08x" % int(m.group(1), 16)
            # a note may continue on the next lines, so NONMATCHING is searched on the annotation line only;
            # long annotations put it first, as the existing files do
            if "NONMATCHING" not in m.group(2) and va in differs:
                out.append((n, "error", "annotation", f"{va} annotated as matching but build/progress.json says it differs"))
        exempt_scope = scope is not None and EXEMPT_SCOPE.search(scope) is not None
        code = line.split("//")[0]
        if RE_MAGIC.search(code) and not exempt_scope and segs[n - 1] not in noted:
            # house style in a TU that already has raw offsets (struct fields still unnamed): a warning
            out.append((n, "warn" if tu_had_magic else "error", "magic-offset", "byte-offset access through a cast pointer; add the field to the struct "
                        "(or annotate NONMATCHING / TODO(merge) if the layout is unknown): " + line.strip()[:100]))
        if RE_MARK_HARD.search(line) and not RE_GEN_TODO.search(line):
            out.append((n, "error", "placeholder", "placeholder marker: " + line.strip()[:100]))
        elif RE_MARK_SOFT.search(line) and not (m and exempt_scope):
            out.append((n, "warn", "placeholder", "hedging word in a comment: " + line.strip()[:100]))
        pm = RE_PRAGMA.match(line)
        if pm:
            ok = pm.group(1) in ("inline_depth", "pack") or \
                (pm.group(1) == "comment" and re.match(r'\s*\(\s*linker\s*,\s*"/alternatename', pm.group(2)))
            if not ok:
                out.append((n, "error", "pragma", "pragma not used elsewhere in src/: " + line.strip()[:100]))
        if RE_ASM.search(code) and not tu_had_asm:
            out.append((n, "error", "inline-asm", "__asm in a TU that did not use it before: " + line.strip()[:100]))
    return out


def ws_problems(lines, added):
    """git diff --check equivalent for lines without a git diff (untracked files)."""
    out = []
    for n, line in enumerate(lines, 1):
        if n not in added:
            continue
        raw = line.rstrip("\n")
        if raw != raw.rstrip(" \t"):
            out.append((n, "error", "whitespace", "trailing whitespace"))
        if re.match(r"(<<<<<<<|>>>>>>>) |=======$", raw):
            out.append((n, "error", "conflict", "conflict marker"))
    return out


def header_removals(diff_text):
    """Existing header lines a unified diff (-U0) removes or changes: [(hunk header, removed line)]."""
    out, hunk = [], ""
    for l in diff_text.splitlines():
        if l.startswith("@@"):
            hunk = l
        elif l.startswith("-") and not l.startswith("---"):
            out.append((hunk, l[1:]))
    return out


def parse_added(diff_text):
    """Added line numbers per the new file from `git diff -U0` output."""
    added = set()
    for m in re.finditer(r"^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@", diff_text, re.M):
        start, cnt = int(m.group(1)), int(m.group(2)) if m.group(2) is not None else 1
        added |= set(range(start, start + cnt))
    return added


def extern_lines(path, lines, added):
    """[(path, lineno, line)] for the added lines that are `extern` statements."""
    return [(path, n, lines[n - 1]) for n in sorted(added) if 0 < n <= len(lines) and RE_EXTERN.match(lines[n - 1])]


def alias_warnings(added_externs, src=None, syms=None):
    """esc647 alias warning: an added `extern` whose address (`// 0x` comment, symbols.csv, name suffix) another name
    already declares in src/ or include/ (one game global, one name; tools/aliasscan.py). A warning, never an error:
    a member-of-container name (first field of a bigger object) is legitimate."""
    if not added_externs:
        return []
    import aliasscan
    import datadefs
    src = datadefs.declarations() if src is None else src
    syms = datadefs.symbols_csv() if syms is None else syms
    return aliasscan.new_alias_warnings(added_externs, src, syms)


def never_path(p, size=None):
    """Reason a path may never be part of a change, or None."""
    if p.startswith(NEVER_DIRS):
        return "under build/ orig/ sdk/"
    if p.lower().endswith(NEVER_EXT):
        return "binary/game artefact"
    if size is not None and size > MAX_BYTES:
        return f"{size} bytes (> 1 MB)"
    return None


# --- progress snapshot (check 5) -----------------------------------------------------------------------------

def _progress():
    try:
        return json.load(open(os.path.join(ROOT, "build", "progress.json")))
    except (OSError, ValueError):
        return {"files": {}}


def _key(tu):
    return (tu[4:] if tu.startswith("src/") else tu).replace("/", "\\")


def snapshot(tus):
    """{(tu, va): status} for the given TUs ('src/x/y.cpp') from build/progress.json."""
    files = _progress().get("files", {})
    out = {}
    for tu in tus:
        for va, st in (files.get(_key(tu)) or {}).get("results", {}).items():
            out[(tu, va)] = st
    return out


def head_claims(text):
    """VAs (lowercase 0x%08x) whose `// FUNCTION:` line carries no NONMATCHING: claimed matching (progress.py's DRIFT rule)."""
    return {"0x%08x" % int(m.group(1), 16) for m in re.finditer(r"//\s*FUNCTION:\s*0x([0-9a-fA-F]+)([^\n]*)", text)
            if "NONMATCHING" not in m.group(2)}


def claimed_baseline(tus):
    """{(tu, va)} claimed matching at HEAD (committed annotations; progress.json is not trusted: the worker's own
    progress runs already overwrote it). TUs absent at HEAD have no baseline."""
    out = set()
    for tu in tus:
        r = subprocess.run(["git", "show", f"HEAD:{tu}"], cwd=ROOT, capture_output=True, text=True)
        if r.returncode == 0:
            out |= {(tu, va) for va in head_claims(r.stdout)}
    return out


def claim_regressions(claims, now, cur_text):
    """Problems for HEAD-claimed (tu, va) whose result in `now` ({(tu, va): status}) is not MATCH. `cur_text` maps
    tu -> current source, to tell a re-annotation to NONMATCHING (hiding the regression) from a plain drift."""
    out = []
    for tu, va in sorted(claims):
        if now.get((tu, va)) == "MATCH":
            continue
        hidden = va not in head_claims(cur_text.get(tu, "")) and va in {
            "0x%08x" % int(m.group(1), 16) for m in re.finditer(r"//\s*FUNCTION:\s*0x([0-9a-fA-F]+)", cur_text.get(tu, ""))}
        out.append(f"{tu} {va}: claimed matching at HEAD, now {now.get((tu, va), 'missing from results')}"
                   + (" (re-annotated to hide a regression)" if hidden else ""))
    return out


def regressions(before, claims=None):
    """Problems for every (tu, va) that was MATCH in `before` (progress.json snapshot) and is not MATCH now, plus
    every HEAD-claimed function (`claims`, from claimed_baseline) that is not MATCH now."""
    tus = {tu for tu, _ in before} | {tu for tu, _ in (claims or ())}
    now = snapshot(tus)
    out = [f"{tu} {va}: was MATCH, now {now.get((tu, va), 'missing from results')}"
           for (tu, va), st in sorted(before.items()) if st == "MATCH" and now.get((tu, va)) != "MATCH"]
    if claims:
        cur = {tu: open(os.path.join(ROOT, tu), encoding="utf-8", errors="replace").read()
               for tu in tus if os.path.exists(os.path.join(ROOT, tu))}
        out += claim_regressions(claims, now, cur)
    return out


# --- working-tree checks -------------------------------------------------------------------------------------

def _status():
    """[(xy, path)] for every change, untracked files expanded."""
    out = []
    for l in git("status", "--porcelain", "--untracked-files=all").splitlines():
        p = l[3:].strip().strip('"').replace("\\", "/")
        if " -> " in p:
            p = p.split(" -> ")[1]
        out.append((l[:2], p))
    return out


def _in_flight(name):
    out = []
    bdir = os.path.join(ROOT, "build")
    for f in os.listdir(bdir):
        b = f[len("batch_"):-len(".json")] if f.startswith("batch_") and f.endswith(".json") else None
        if b and b != name and not os.path.exists(os.path.join(ROOT, "docs", "research", "batches", b + ".md")) \
                and time.time() - os.path.getmtime(os.path.join(bdir, f)) < 12 * 3600:
            out.append(b)
    return out


def _tracked(p):
    return bool(git("ls-files", "--", p).strip())


def check(name, strict=False):
    """Run checks 1-4 for batch `name`. Returns (errors, warnings, infos) as lists of strings."""
    err, warn, info = [], [], []
    st = _status()
    # variants.py/permuter scratch copies (`_variant_*`) are never part of a batch: not judged, never staged
    for xy, p in st:
        if is_variant_scratch(p):
            info.append(f"scratch variant ignored (delete it: python tools/scratchfiles.py --remove): {p}")
    st = [(xy, p) for xy, p in st if not is_variant_scratch(p)]
    changed = {p for xy, p in st if "D" not in xy}
    deleted = {p for xy, p in st if "D" in xy}
    tus = sb.tus_of(name)
    own = sb.own_paths(name, changed, tus)
    others = set()
    for b in _in_flight(name):
        others |= sb.own_paths(b, changed)
    dirs = set()
    for tu in tus:
        d = os.path.dirname(tu[len("src/"):])
        dirs |= {"src/" + d + "/", "harness/" + d + "/"} if d else {"src/", "harness/"}
    shared_ok = {"config/symbols.csv", f"docs/research/batches/{name}.md"}
    differs = {va for f in _progress().get("files", {}).values() for va, s in f.get("results", {}).items() if s == "differs"}

    # 2. never-paths and deletions: whole tree
    for p in sorted(changed | deleted):
        full = os.path.join(ROOT, p)
        why = never_path(p, os.path.getsize(full) if p in changed and os.path.isfile(full) else None)
        if why:
            err.append(f"never: {p} ({why})")
    for p in sorted(deleted):
        err.append(f"never: tracked file deleted: {p}")

    # 1. fence
    for p in sorted(changed):
        if p in own or p in others or p in shared_ok or p.startswith("build/") or p.startswith("include/"):
            continue
        if p.startswith(tuple(dirs)):
            err.append(f"outside the fence: {p} (in this batch's subsystem, but not one of its TUs/harness files "
                       "or named in its report)")
        else:
            info.append(f"unrelated change (not judged): {p}")
    if not tus:
        info.append(f"no build/batch_{name}.json: only the whole-tree checks ran")

    # header rule: removals/changes of existing include/ lines
    for p in sorted(c for c in changed if c.startswith("include/") and _tracked(c)):
        rem = header_removals(git("diff", "-U0", "HEAD", "--", p))
        if rem:
            msg = f"merge item: {p} modifies/deletes {len(rem)} existing line(s), e.g. {rem[0][1].strip()[:80]!r}"
            (err if p in own else info).append(msg)

    # 3/4. owned files (and changed headers, for the alias warning)
    added_externs = []
    for p in sorted(own | {c for c in changed if c.startswith("include/")}):
        if p.endswith(SRC_EXT) and p.startswith(("src/", "include/", "harness/")) and os.path.isfile(os.path.join(ROOT, p)):
            lines = open(os.path.join(ROOT, p), encoding="utf-8", errors="replace").read().split("\n")
            added = parse_added(git("diff", "-U0", "HEAD", "--", p)) if _tracked(p) else set(range(1, len(lines) + 1))
            added_externs += extern_lines(p, lines, added)
    warn += alias_warnings(added_externs)
    for p in sorted(own):
        if not os.path.isfile(os.path.join(ROOT, p)):
            continue
        lines = open(os.path.join(ROOT, p), encoding="utf-8", errors="replace").read().split("\n")
        tracked = _tracked(p)
        diff = git("diff", "-U0", "HEAD", "--", p) if tracked else ""
        added = parse_added(diff) if tracked else set(range(1, len(lines) + 1))
        if tracked:
            chk = subprocess.run(["git", "diff", "--check", "HEAD", "--", p], cwd=ROOT, capture_output=True, text=True).stdout
            err += [f"diff --check: {l}" for l in chk.splitlines() if l and not l.startswith("+")]
        else:
            err += [f"{p}:{n}: {msg}" for n, _, _, msg in ws_problems(lines, added)]
        if p.startswith("src/") and p.endswith(SRC_EXT):
            old = git("show", f"HEAD:{p}") if tracked else ""
            for n, sev, rule, msg in scan_source(p, lines, added, bool(RE_ASM.search(old)), differs, has_magic(old)):
                (warn if sev == "warn" and not strict else err).append(f"{p}:{n}: [{rule}] {msg}")
    return err, warn, info


def all_src(strict=False):
    """--all-src: every line of src/ as if added; the TU-level asm rule uses the file itself as its baseline."""
    differs = {va for f in _progress().get("files", {}).values() for va, s in f.get("results", {}).items() if s == "differs"}
    err, warn = [], []
    for root, _, files in os.walk(os.path.join(ROOT, "src")):
        for f in sorted(files):
            if not f.endswith(SRC_EXT) or is_variant_scratch(f):
                continue
            p = os.path.join(root, f)
            lines = open(p, encoding="utf-8", errors="replace").read().split("\n")
            rel = os.path.relpath(p, ROOT).replace("\\", "/")
            had_asm = any(RE_ASM.search(l.split("//")[0]) for l in lines)
            for n, sev, rule, msg in scan_source(rel, lines, set(range(1, len(lines) + 1)), had_asm, differs,
                                                 has_magic("\n".join(lines))):
                (warn if sev == "warn" and not strict else err).append(f"{rel}:{n}: [{rule}] {msg}")
    return err, warn


def report(err, warn, info=(), show_info=False):
    for l in err:
        print("GATE ERROR:", l)
    for l in warn:
        print("gate warning:", l)
    if show_info:
        for l in info:
            print("gate info:", l)
    print(f"gate: {len(err)} error(s), {len(warn)} warning(s), {len(info)} info")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    strict = "--strict" in sys.argv
    if "--all-src" in sys.argv:
        err, warn = all_src(strict)
        report(err, warn)
        return 1 if err else 0
    if not args:
        print(__doc__)
        return 2
    err, warn, info = check(args[0], strict)
    report(err, warn, info, "--info" in sys.argv)
    return 1 if err else 0


if __name__ == "__main__":
    sys.exit(main())
