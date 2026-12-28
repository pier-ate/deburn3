"""File a finished batch agent's report and check its TUs.

usage: python tools/integrate.py <task-name> [--force-gate]

First runs the static merge gate (tools/gate.py): errors stop integration (exit 1) unless --force-gate. After the
progress run, any function that was MATCH before and is not now fails the run (exit 1).

Copies build/reports/<task>.txt to docs/research/batches/<task>.md, merges its proposed symbols.csv
rows (tools/mergesyms.py), deletes stray _variant_*.cpp files, and runs tools/progress.py on each TU
in build/batch_<task>.json. Prints matched/attempted for the batch's functions.
"""
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
name = [a for a in sys.argv[1:] if not a.startswith("--")][0]
force_gate = "--force-gate" in sys.argv
sys.path.insert(0, os.path.join(ROOT, "tools"))
# static merge gate (tools/gate.py): path fence, never-paths, forbidden source forms, diff --check. Runs before
# anything is filed; --force-gate files the batch anyway (the problems are still printed).
import gate as _gate
_gerr, _gwarn, _ginfo = _gate.check(name)
_gate.report(_gerr, _gwarn, _ginfo)
if _gerr and not force_gate:
    print("integrate: gate failed; fix the problems above or rerun with --force-gate")
    sys.exit(1)
_rc = 0
rep =os.path.join(ROOT, "build", "reports", name + ".txt")
dst_dir = os.path.join(ROOT, "docs", "research", "batches")
os.makedirs(dst_dir, exist_ok=True)
if os.path.exists(rep):
    dst = os.path.join(dst_dir, name + ".md")
    shutil.copy(rep, dst)
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "mergesyms.py"), dst], cwd=ROOT)
else:
    print("no report file", rep)
for f in glob.glob(os.path.join(ROOT, "src", "**", "_variant_*.cpp"), recursive=True):
    # leftovers only: a supervisor session running variants.py at the same time owns its fresh files (and may
    # delete one between the glob and here: esc95's landing died on that, 2026-10-15)
    try:
        if time.time() - os.path.getmtime(f) > 1800:
            os.remove(f)
    except OSError:
        pass
bj = os.path.join(ROOT, "build", f"batch_{name}.json")
if os.path.exists(bj):
    batch = json.load(open(bj))
    vas = {int(r["va"], 16) for r in batch}
    m = a = 0
    _before = _gate.snapshot({r["tu"] for r in batch})   # check 5: MATCH before the progress run
    _claims = _gate.claimed_baseline({r["tu"] for r in batch})   # claimed matching at HEAD (committed annotations)
    for tu in sorted({r["tu"] for r in batch}):
        # filter by the exact path under src/ (a bare stem like "score" ran and printed every score TU)
        relp = tu[4:] if tu.startswith("src/") else tu
        # --force: the cache is keyed by the sources' hash, so a wrong result cached by a racing build for exactly
        # this source ("differs" for a function tryfn calls MATCH) would otherwise fail every landing retry
        # (sv47_05, sv65_05, sv73_10, 2026-10-16). A batch's own TUs are few; rebuilding them is cheap.
        out = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "progress.py"), "--force", relp], cwd=ROOT,
                             capture_output=True, text=True).stdout
        lines = [l for l in out.splitlines() if l.replace("\\", "/").startswith(relp + " ") or l.startswith("DRIFT")]
        print("\n".join(lines) if lines else f"{tu}: no harness result (TU not created?)")
    for _l in _gate.regressions(_before, _claims):
        print("GATE ERROR: regression:", _l)
        _rc = 1
    if _rc and force_gate:
        print("integrate: --force-gate: regression(s) above ignored for the exit code")
        _rc = 0
    src = "".join(open(os.path.join(ROOT, r), encoding="utf-8", errors="replace").read() for r in {x["tu"] for x in batch}
                  if os.path.exists(os.path.join(ROOT, r)))
    for v in vas:
        mm = re.search(r"//\s*FUNCTION:\s*0x0*%x\b([^\n]*)" % v, src, re.I)
        if mm:
            a += 1
            m += "NONMATCHING" not in mm.group(1)
    print(f"batch {name}: {m} annotated as matching / {a} annotated / {len(vas)} assigned")

# File boundaries are the original object files (config/tu_split.csv), and the final link's .text order follows
# them. p69_rend moved 0x3FE10 into a new src file to dodge an LTCG effect in its harness; flag any annotated
# function whose VA lies outside its own file's split range.
import csv as _csv
_ranges = {}
for _r in _csv.reader(open(os.path.join(ROOT, "config", "tu_split.csv"), encoding="utf-8", errors="replace")):
    if len(_r) > 3 and _r[1].startswith("src/"):
        try:
            _ranges.setdefault(_r[1], []).append((int(_r[2], 16), int(_r[3], 16)))
        except ValueError:
            pass
for _f in subprocess.run(["git", "status", "--porcelain", "--", "src"], cwd=ROOT, capture_output=True,
                         text=True).stdout.splitlines():
    _p = _f[3:].strip().replace("\\", "/")
    if not _p.endswith(".cpp") or not os.path.exists(os.path.join(ROOT, _p)):
        continue
    _txt = open(os.path.join(ROOT, _p), encoding="utf-8", errors="replace").read()
    for _m in re.finditer(r"//\s*FUNCTION:\s*0x([0-9a-fA-F]+)", _txt):
        _va = int(_m.group(1), 16)
        # A HEADER_INLINE marker records where a header inline's out-of-line COMDAT copy sits (it lands in
        # the first module using it, e.g. vec4.cpp's 0x114E0-0x11FA8 at the head of boottask, score/combo's
        # 0x199350 in score.cpp): not a definition of this file, so no range check (consolidation4).
        _rest = [l.strip() for l in _txt[_m.end():].split(chr(10))[1:6]]
        _rest = [l for l in _rest if l and not l.startswith("//")]
        if _rest and _rest[0].startswith("HEADER_INLINE("):
            continue
        if _p not in _ranges:
            print(f"WARNING: {_p} is not a TU in config/tu_split.csv (new file outside the object-file split?)")
            break
        if not any(lo <= _va < hi for lo, hi in _ranges[_p]):
            print(f"WARNING: {_p} defines {_va:#x}, outside its tu_split range(s) "
                  + ", ".join(f"{lo:#x}-{hi:#x}" for lo, hi in _ranges[_p]))

# Truncated files: an agent's failed shell redirect emptied src/frontend/widgets/heading.cpp (p44_hot) and
# the TU silently dropped out of progress ("no harness result"). Flag any tracked src/harness/include file that is
# now empty or lost more than half its lines against HEAD.
for l in subprocess.run(["git", "diff", "--numstat", "HEAD", "--", "src", "harness", "include"], cwd=ROOT,
                        capture_output=True, text=True).stdout.splitlines():
    add, dele, path = l.split("\t")
    if add == "-" or not os.path.exists(os.path.join(ROOT, path)):
        continue
    now = sum(1 for _ in open(os.path.join(ROOT, path), encoding="utf-8", errors="replace"))
    if now == 0 or (int(dele) > 20 and int(dele) > 2 * int(add) and now < int(dele)):
        print(f"WARNING: {path} is now {now} lines (-{dele} +{add} vs HEAD): truncated or overwritten?")

# Changed headers that lost or changed lines (not pure additions) can break other TUs: p31_rend overwrote an
# existing header and p33_fe changed a signature that three stand-ins defined, and neither showed in the
# batch's own TUs. Re-run every other TU that includes such a header (directly, or via its harness files).
# Only this batch's own changes count (tools/stagebatch.py's ownership: its TUs, their harness files, the paths its
# report names). With 8+ agents in flight, every other agent's uncommitted header edit used to be re-checked too, which
# made each integration take 10+ minutes and re-test TUs this batch never touched.
import stagebatch as _sb
_owned = _sb.own_paths(name, _sb.changed_paths()) if os.path.exists(bj) else None
num = subprocess.run(["git", "diff", "--numstat", "HEAD", "--", "include", "harness", "src"], cwd=ROOT,
                     capture_output=True, text=True).stdout
if _owned is not None:
    num = "\n".join(l for l in num.splitlines() if l.split("\t")[2] in _owned)
# headers that lost or changed lines, plus any changed src/*.cpp: some harness files compile another TU's real
# source in as a callee (partdebugdraw.render.cpp includes src/render/shadow.cpp), and new callees there break them
# and harness files that lost or changed lines: other harnesses #include them for their stand-ins (p554 removed the
# DrawRaceMessages stand-in from oneplayerstage.standins.cpp; splitscreenstage.standins.cpp includes it and stopped linking,
# losing 4 matches the gate never re-checked)
risky = [l.split("\t")[2] for l in num.splitlines()
         if (l.split("\t")[1] not in ("0", "-") and l.split("\t")[2].endswith(".h"))
         or (l.split("\t")[2].startswith("src/") and l.split("\t")[2].endswith(".cpp"))
         or (l.split("\t")[1] not in ("0", "-") and l.split("\t")[2].startswith("harness/"))]
# an added `virtual` is an addition that still breaks other TUs: every driver that instantiates the class's vtable
# needs the new slots (p43_hot's CModeIface Slot38+ left C_vt_003ABE6C with 22 unresolved externals)
for l in num.splitlines():
    path = l.split("\t")[2]
    if path.endswith(".h") and path not in risky:
        d = subprocess.run(["git", "diff", "HEAD", "--", path], cwd=ROOT, capture_output=True, text=True).stdout
        if re.search(r"^\+(?!\+).*\bvirtual\b", d, re.M):
            risky.append(path)
if risky:
    names = {os.path.basename(h) for h in risky}
    own = {r["tu"][4:] for r in json.load(open(bj))} if os.path.exists(bj) else set()
    tus = set()
    files = glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True) + \
        glob.glob(os.path.join(ROOT, "harness", "**", "*.*"), recursive=True)
    # functions whose definition line changed in src/ (return type or parameters): another TU may carry its own
    # prototype or stand-in with the old signature (p67_rend made InitPoolView2D return int; render2d/batch2d kept a
    # void prototype and stand-in and stopped linking), so every file that mentions the name is re-checked too
    sig = set()
    d = subprocess.run(["git", "diff", "-U0", "HEAD", "--"] + (sorted(p for p in _owned if p.startswith(("src/", "include/")))
                       if _owned is not None else ["src", "include"]), cwd=ROOT, capture_output=True, text=True).stdout
    if _owned is not None and not any(p.startswith(("src/", "include/")) for p in _owned):
        d = ""
    kw = {"if", "while", "for", "switch", "return", "sizeof", "else", "case", "new", "delete", "void", "int",
          "bool", "char", "float", "unsigned", "const", "static", "inline", "extern"}
    touched = {m.group(1) for m in re.finditer(r"^\+(?!\+)\s*(?:[\w:<>]+[\s*&]+)+(\w+)\s*\(", d, re.M)} - kw
    touched = {n for n in touched if not n.startswith("__")}   # __declspec(noinline), __stdcall: keywords, not names
    if touched:
        # every free-function declaration/definition of those names: `<ret> name(` at line start (not calls)
        # column 0 only: free functions (LookAt). Indented ones are class members, where Setup/Reset in unrelated
        # classes made every TU look suspect (p71_rend)
        decl = re.compile(r"^((?:(?:static|inline|extern|__forceinline|__declspec\(\w+\))\s+)*"
                          r"(?:const\s+)?[\w:<>]+[\s*&]+)(%s)\s*\(" % "|".join(map(re.escape, sorted(touched))), re.M)
        rets = {}
        for f in files + glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True):
            for m in decl.finditer(open(f, encoding="utf-8", errors="replace").read()):
                r = re.sub(r"\b(static|inline|extern|__forceinline|__declspec\(\w+\))\s+", "", m.group(1))
                rets.setdefault(m.group(2), set()).add(" ".join(r.replace("*", " * ").split()))
        sig = {n for n, rs in rets.items() if len(rs) > 1}
    if sig:
        print(f"WARNING: return types disagree across declarations of: {', '.join(sorted(sig))} "
              "(re-checking every TU that mentions them)")
    for f in files:
        if os.path.basename(f).startswith("_variant_"):
            continue
        txt = open(f, encoding="utf-8", errors="replace").read()
        if not any(re.search(r'#include\s*"([^"]*/)?%s"' % re.escape(n), txt) for n in names) \
                and not any(re.search(r"\b%s\s*\(" % re.escape(n), txt) for n in sig):
            continue
        rel = os.path.relpath(f, ROOT).replace("\\", "/")
        if rel.startswith("harness/"):                  # harness/<tu>.<x>.cpp|h -> src/<tu>.cpp
            stem = rel[len("harness/"):].split(".")[0]
            if not os.path.exists(os.path.join(ROOT, "src", stem + ".cpp")):
                continue
            rel = "src/" + stem + ".cpp"
        tus.add(rel[4:])
    tus -= own
    # TUs an in-flight batch is editing right now (cut < 12h ago, no report filed yet: mkbatch's busy rule) are
    # skipped: their half-finished state is not this batch's doing, and building them races the agent for the same
    # build/harness/<tu> folder ("Cannot open compiler generated file", p154/p158 false alarms)
    import time as _t
    for _f in os.listdir(os.path.join(ROOT, "build")):
        _b = _f[len("batch_"):-len(".json")] if _f.startswith("batch_") and _f.endswith(".json") else None
        if _b and _b != name and not os.path.exists(os.path.join(ROOT, "docs", "research", "batches", _b + ".md")) \
                and _t.time() - os.path.getmtime(os.path.join(ROOT, "build", _f)) < 12 * 3600:
            _busy = {r["tu"][4:] for r in json.load(open(os.path.join(ROOT, "build", _f)))}
            if tus & _busy:
                print(f"  skipping {len(tus & _busy)} TU(s) held by in-flight batch {_b}")
            tus -= _busy
    print(f"headers with deleted/changed lines: {', '.join(risky)}; re-checking {len(tus)} other TU(s) that include them")
    bad = 0
    # each TU builds in its own build/harness/<tu> folder, so the re-checks run in parallel (serially they took
    # over 10 minutes once a batch touched widely included headers, p188/p191)
    from concurrent.futures import ThreadPoolExecutor
    def _run(t):
        # a private --json for this TU's own report; progress.py also merges it into the ledger (build/progress.json)
        # under a lock, so the parallel re-checks keep the ledger current without losing each other's updates
        j = os.path.join(ROOT, "build", "recheck", t[:-4].replace("/", "__") + ".json")
        os.makedirs(os.path.dirname(j), exist_ok=True)
        return subprocess.run([sys.executable, os.path.join(ROOT, "tools", "progress.py"), "--json", j, t[:-4]],
                              cwd=ROOT, capture_output=True, text=True).stdout
    with ThreadPoolExecutor(max_workers=int(os.environ.get("JOBS", "6"))) as ex:
        outs = list(ex.map(_run, sorted(tus)))
    retry = []
    for t, out in zip(sorted(tus), outs):
        if any("ERROR" in l or l.startswith("DRIFT") for l in out.splitlines()):
            retry.append(t)
    # a problem seen in the parallel pass may be a build race with another agent (LNK1104 / C1083 / PermissionError
    # on the same build/harness/<tu> folder): re-run each flagged TU once, alone, with --force before believing it.
    # A problem that persists is a regression this batch caused in another TU: it fails the gate (landbatch refuses
    # to commit; p554 broke C_vt_003A939C and p560 broke C_vt_003AB5D0, both printed here but committed anyway)
    _dirty = set(_sb.changed_paths())
    for t in retry:
        # the other TU's own files (src + harness/<stem>.*) carry uncommitted edits this batch does not own: another
        # agent is mid-edit there (esc58's score.drv.cpp blocked p567), so its error can't be blamed on this batch
        _stem = t[:-4]
        _foreign = sorted(p for p in _dirty if (p == "src/" + t or p.startswith("harness/" + _stem + "."))
                          and (_owned is None or p not in _owned))
        if _foreign:
            print(f"  WARNING: {t} fails, but its files carry another agent's uncommitted edits "
                  f"({', '.join(_foreign)}): not counted against this batch")
            continue
        j = os.path.join(ROOT, "build", "recheck", t[:-4].replace("/", "__") + ".json")
        out = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "progress.py"), "--force", "--json", j,
                              t[:-4]], cwd=ROOT, capture_output=True, text=True).stdout
        for l in out.splitlines():
            if "ERROR" in l or l.startswith("DRIFT"):
                print("GATE ERROR: regression: (other TU) " + l.strip()[:220])
                bad += 1
                _rc = 1
    print(f"  {bad} problem line(s) after a serial re-check of {len(retry)}" if bad else
          f"  all clean ({len(retry)} race(s) cleared on a serial re-check)" if retry else "  all clean")
sys.exit(_rc)
