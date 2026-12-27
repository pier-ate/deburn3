"""Matching progress over the game source tree (incremental, with an always-current ledger).

usage: python tools/progress.py [--jobs N] [--json FILE] [--force] [--why] [--dry] [path-filter]

For every src/**/*.cpp with `// FUNCTION:` annotations, runs tools/harness.py on
the source file plus its driver harness/<same path>.drv.cpp (and any
harness/<same path>.*.cpp stand-ins). Reports per-file and overall matched
functions and bytes, against the game totals from build/map/functions.csv
(game code is 0x11000-0x1CF05E).

Ledger: build/progress.json is the canonical whole-tree record. Every run merges
its TUs into it (under a lock, so parallel runs don't lose updates), also when
--json names another file; that file gets the run's report too (merged with its
old contents for a filtered run, as before).

Cache: build/progress_cache.json holds per TU {hash, results}. The hash covers
everything that can change the TU's harness result: the src file, its harness
files (drv + extras, which carry the HARNESS-LINK flags), every repo header or
source they #include, transitively (own scanner over the file's dir, include/
and harness/, conservatively following every #include line whatever #if guards
it), the compiler flags, $HARNESS_LINKFLAGS, tools/{harness,xdk,xbe}.py,
the function-start/vtable lists harness.py reads, and orig/default.xbe's
size/mtime. A TU whose hash is unchanged and whose DLL in build/harness/ is still
the one that build left (q35x) is not rebuilt; its cached results are
printed with "(cached)". Build errors are never cached, nor is a harness that
died part-way (no closing "m/n matched" line, or fewer status lines than n:
esc575, tests in tools/test_progress.py). --force rebuilds all;
--why names the changed inputs of each TU that is rebuilt; --dry only lists them.
"""
import argparse
import concurrent.futures
import csv
import glob
import hashlib
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
GAME = (0x11000, 0x1CF05E)
LEDGER = os.path.join(ROOT, "build", "progress.json")
CACHE = os.path.join(ROOT, "build", "progress_cache.json")
CACHE_VERSION = 1
INCLUDE_DIRS = [os.path.join(ROOT, "include"), os.path.join(ROOT, "harness")]
# tool and data inputs of every harness run (beyond the TU's own files)
GLOBAL_INPUTS = ["tools/harness.py", "tools/xdk.py", "tools/xbe.py", "tools/datacheck.py", "tools/srcsets.py",
                 "config/function_starts_vtable_agent.csv", "build/map/functions.csv", "config/vtables.csv"]
_INC = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^">]+)[">]', re.M)


def tu_files(src):
    """The files tools/harness.py gets for a src TU: the TU, its driver, then the other stand-ins."""
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    base = os.path.join(ROOT, "harness", os.path.splitext(rel)[0])
    extras = sorted(glob.glob(base + ".*.cpp"))
    drv = base + ".drv.cpp"
    rest = [e for e in extras if e != drv]
    if os.path.exists(drv):
        # esc674: a driver carrying `// HARNESS-ORDER: drv-first` is compiled and linked before the TU. LTCG's
        # stack-alignment decisions follow object order (frontend/screens/collection: Func_81320 0x81320 keeps
        # its pad-only frame only with the driver's object first).
        if "// HARNESS-ORDER: drv-first" in open(drv, encoding="utf-8", errors="replace").read():
            return rel, [drv, src] + rest
        return rel, [src, drv] + rest
    return rel, [src] + rest


def dll_stamp(rel, root=ROOT):
    """[size, time in ns] of the DLL harness.py builds for src/<rel>, None without one. (q35x) A cache entry names the build it describes: a run by hand, or a
    progress run that was stopped before it wrote its cache, leaves another one there."""
    p = os.path.join(root, "build", "harness", "__".join(["src", *os.path.splitext(rel)[0].replace("\\", "/").split("/")]), "case.dll")
    try:
        s = os.stat(p)
        return [s.st_size, s.st_mtime_ns]
    except OSError:
        return None


def run_one(src):
    rel, files = tu_files(src)
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py"), *files, "--flags", FLAGS],
                       capture_output=True, text=True, cwd=ROOT)
    res, err, data = parse_harness(r.stdout, r.stderr, r.returncode)
    return rel, res, err, data


def parse_harness(stdout, stderr, returncode):
    """harness.py output -> (results {va: status}, error or None, data findings). A non-None error keeps the TU out
    of build/progress_cache.json (main() caches only error-free builds), so the next run rebuilds it."""
    res, lines = {}, 0
    for m in re.finditer(r"^\s+(0x[0-9a-f]+) (\S+): (MATCH|differs|symbol not found|symbol ambiguous.*)$", stdout, re.M):
        res[int(m.group(1), 16)] = m.group(3).split(":")[0]
        lines += 1        # one status line per target (a VA listed twice is two targets)
    # harness.py exits 1 both for "some target differs" and for a failed build, so a TU with annotations
    # but no per-function results is a build failure (it used to show as a silent 0/0: p33_fe broke 5 TUs)
    # A harness killed mid-run (a paused or stopped session) prints nothing: that is not a clean empty result, and
    # caching it as one wiped 198 TUs' results on 2026-10-15 (2621 -> 1733 matched until rebuilt with --force).
    err = None if res else ((stdout + stderr)[-2000:].strip() or f"harness printed nothing (exit {returncode}; killed?)")
    # esc575: a harness that died part-way through the target loop (a traceback after some status lines: esc572's
    # scratch tree without research/ made datacheck's import fail at the first MATCH) printed a partial result,
    # which was cached as a clean one ("0/1 matched" until --force). harness.py always ends with "<m>/<n> matched";
    # without that line, or with fewer status lines than its n, the build is broken: report it, never cache it.
    if not err:
        tail = re.search(r"^(\d+)/(\d+) matched\s*$", stdout, re.M)
        if not tail:
            err = (f"harness did not finish (no 'n/m matched' line, exit {returncode}; partial result of "
                   f"{len(res)} target(s)): " + (stderr or stdout)[-1500:].strip())
        elif lines < int(tail.group(2)):
            err = (f"harness reported {lines} of {tail.group(2)} targets (exit {returncode}): "
                   + (stderr or stdout)[-1500:].strip())
    # esc62: data-operand findings of MATCHes (tools/datacheck.py): advisory, MATCH still counts
    data = {}
    for m in re.finditer(r"^\s+(0x[0-9a-f]+) DATA\? (\S+) (.*)$", stdout, re.M):
        data.setdefault(f"{int(m.group(1), 16):#010x}", []).append(f"{m.group(2)} {m.group(3)}")
    return res, err, data


class Hasher:
    """Content hashes and #include edges, memoised for one run (the tree doesn't change much within a run;
    run() re-hashes after the build and caches only if nothing moved)."""

    def __init__(self):
        self.content = {}
        self.incs = {}

    def digest(self, path):
        if path not in self.content:
            try:
                self.content[path] = hashlib.sha1(open(path, "rb").read()).hexdigest()
            except OSError:
                self.content[path] = "missing"
        return self.content[path]

    def includes(self, path, roots):
        """Repo files a #include line of `path` can resolve to: every existing candidate among the file's own
        dir, the root files' dirs and the /I paths (over-approximating is safe, it only costs a rebuild)."""
        key = (path, roots)
        if key not in self.incs:
            try:
                text = open(path, encoding="utf-8", errors="replace").read()
            except OSError:
                text = ""
            out = []
            for kind, name in _INC.findall(text):
                dirs = ([os.path.dirname(path)] + list(roots) if kind == '"' else []) + INCLUDE_DIRS
                for d in dirs:
                    p = os.path.normpath(os.path.join(d, name))
                    if os.path.isfile(p):
                        out.append(p)
            self.incs[key] = sorted(set(out))
        return self.incs[key]

    def closure(self, files):
        roots = tuple(sorted({os.path.dirname(f) for f in files}))
        seen, todo = set(), [os.path.normpath(f) for f in files]
        while todo:
            f = todo.pop()
            if f in seen:
                continue
            seen.add(f)
            todo += self.includes(f, roots)
        return seen

    def tu_hash(self, src, glob_hash):
        """(hash, {input file: content digest}) of a TU; the map lets --why name what changed."""
        _, files = tu_files(src)
        h = hashlib.sha1(glob_hash.encode())
        h.update("|".join(os.path.relpath(f, ROOT) for f in files).encode())  # the harness file list and order
        inputs = {}
        for f in sorted(self.closure(files)):
            r = os.path.relpath(f, ROOT)
            inputs[r] = self.digest(f)
            h.update(f"\n{r}={inputs[r]}".encode())
        return h.hexdigest(), inputs


def global_hash():
    h = hashlib.sha1(f"v{CACHE_VERSION}|{FLAGS}|{os.environ.get('HARNESS_LINKFLAGS', '')}".encode())
    for p in GLOBAL_INPUTS:
        try:
            h.update(f"\n{p}=".encode() + hashlib.sha1(open(os.path.join(ROOT, p), "rb").read()).digest())
        except OSError:
            h.update(f"\n{p}=missing".encode())
    st = os.stat(repo_paths.orig("default.xbe"))
    h.update(f"\nxbe={st.st_size}/{st.st_mtime_ns}".encode())
    return h.hexdigest()


class Lock:
    """A lock file around the read-merge-write of the ledger and cache (integrate.py runs progress.py in
    parallel; without it, concurrent merges lost each other's updates)."""

    def __init__(self, path):
        self.path = path + ".lock"

    def __enter__(self):
        os.makedirs(os.path.dirname(os.path.abspath(self.path)), exist_ok=True)
        t0 = time.time()
        while True:
            try:
                os.close(os.open(self.path, os.O_CREAT | os.O_EXCL | os.O_WRONLY))
                return self
            except FileExistsError:
                # a lock left by a killed run: break it after a minute (holders keep it for milliseconds)
                try:
                    if time.time() - os.path.getmtime(self.path) > 60:
                        os.remove(self.path)
                        continue
                except OSError:
                    continue
                if time.time() - t0 > 300:
                    raise
                time.sleep(0.05)

    def __exit__(self, *exc):
        try:
            os.remove(self.path)
        except OSError:
            pass


def load_json(path, key):
    try:
        return json.load(open(path))[key]
    except (OSError, ValueError, KeyError):
        return {}


def write_json(path, obj):
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    tmp = f"{path}.{os.getpid()}"
    json.dump(obj, open(tmp, "w"), indent=1)
    os.replace(tmp, path)


def summary(report, game):
    """Matched / attempted functions and matched bytes over `game` only (ea1: src/eaonline's EA online SDK functions
    lie outside it and are counted by lib_summary; progressmap.py asserts these totals)."""
    matched = {int(va, 16) for f in report.values() for va, v in f["results"].items() if v == "MATCH"} & set(game)
    attempted = {int(va, 16) for f in report.values() for va in f["results"]} & set(game)
    mb = sum(game.get(v, 0) for v in matched)
    return matched, attempted, mb


def lib_summary(report, sizes, nf):
    """(ea1) [(label, matched, attempted, functions, matched_bytes, bytes)] per non-/GL library region of
    tools/srcsets.py that src/ has results in."""
    import srcsets
    out = []
    for label, lo, hi in srcsets.regions():
        fn = {va: sz for va, sz in sizes.items() if lo <= va < hi and va not in nf}
        m, att, mb = summary(report, fn)
        if att:
            out.append((label, len(m), len(att), len(fn), mb, sum(fn.values())))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("filter", nargs="?", default="")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--json", default=LEDGER, help="also write the report here (build/progress.json, the ledger, "
                                                   "is always updated)")
    ap.add_argument("--force", action="store_true", help="ignore build/progress_cache.json and rebuild every TU")
    ap.add_argument("--dry", action="store_true", help="only list the TUs that would be rebuilt (with --why: and why)")
    ap.add_argument("--why", action="store_true", help="print the changed inputs of every TU that isn't cached")
    ap.add_argument("--no-map", action="store_true", help="don't regenerate docs/images/progress.svg and build/progress/progress_map.html (tools/progressmap.py)")
    a = ap.parse_args()
    t0 = time.time()
    sizes = {int(r["va"], 16): int(r["size"]) for r in csv.DictReader(open(repo_paths.build_map("functions.csv")))}
    # config/not_functions.txt lists Ghidra starts proven not to be functions (tools/startaudit.py): not game functions.
    # (Only the totals use it, so it is not a cache input.)
    nfp = os.path.join(ROOT, "config", "not_functions.txt")
    nf = {int(l.split()[0], 16) for l in open(nfp, encoding="utf-8") if l.strip() and not l.startswith("#")} if os.path.exists(nfp) else set()
    game = {va: sz for va, sz in sizes.items() if GAME[0] <= va < GAME[1] and va not in nf}
    # skip variants.py/permuter scratch copies (_variant_*.cpp, tools/scratchfiles.py): a stale one carries the TU's
    # FUNCTION annotations and must never count (tools/test_scratchfiles.py checks this filter)
    srcs = [s for s in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
            if not os.path.basename(s).startswith("_variant_")
            and a.filter in s.replace("\\", "/") and "FUNCTION:" in open(s, encoding="utf-8", errors="replace").read()]
    gh = global_hash()
    hasher = Hasher()
    cache = {} if a.force else load_json(CACHE, "tus")
    hashes = {s: hasher.tu_hash(s, gh) for s in srcs}
    todo, fresh = [], {}
    for s in srcs:
        rel = os.path.relpath(s, os.path.join(ROOT, "src"))
        c = cache.get(rel)
        if c and c.get("hash") == hashes[s][0] and c.get("dll", dll_stamp(rel)) == dll_stamp(rel):
            fresh[rel] = (dict(results=c["results"], error=None, **({"data": c["data"]} if c.get("data") else {})), True)
        else:
            todo.append(s)
            if a.why:
                old, new = (c or {}).get("inputs"), hashes[s][1]
                ch = sorted(k for k in set(old or {}) | set(new) if (old or {}).get(k) != new.get(k))
                print(f"why {rel}: " + ("no cache entry (new, or failed/changed mid-build last time)" if not c
                      else "inputs changed (the cache entry predates input lists)" if old is None
                      else ", ".join(ch[:8]) + (f" (+{len(ch) - 8} more)" if len(ch) > 8 else "") if ch
                      else "another build replaced its DLL in build/harness/" if c["hash"] == hashes[s][0]
                      else "flags/tools/function lists/xbe changed"))
    print(f"{len(srcs)} TU(s): {len(srcs) - len(todo)} cached, {len(todo)} to build"
          + (" (--force)" if a.force else ""), flush=True)
    if a.dry:
        for s in todo:
            print("would build", os.path.relpath(s, os.path.join(ROOT, "src")))
        return
    newcache = {}

    def show(rel, entry, cached):
        res, err = entry["results"], entry["error"]
        ok = [v for v in res.values() if v == "MATCH"]
        print(f"{rel:60} {len(ok):4}/{len(res):<4} matched" + ("  (cached)" if cached else "")
              + (f"  ERROR: {next((l for l in reversed(err.splitlines()) if 'error' in l.lower()), err.strip().splitlines()[-1] if err.strip() else '?')[:160]}" if err else ""),
              flush=True)

    for rel, (entry, _) in sorted(fresh.items()):
        show(rel, entry, True)
    with concurrent.futures.ThreadPoolExecutor(max(1, a.jobs)) as ex:
        for s, (rel, res, err, data) in zip(todo, ex.map(run_one, todo)):
            entry = dict(results={f"{k:#010x}": v for k, v in res.items()}, error=err)
            if data:
                entry["data"] = data
            fresh[rel] = (entry, False)
            show(rel, entry, False)
            # cache only a clean build whose inputs didn't change while it ran (another agent editing a header)
            if not err and Hasher().tu_hash(s, gh)[0] == hashes[s][0]:
                newcache[rel] = dict(hash=hashes[s][0], results=entry["results"], inputs=hashes[s][1], dll=dll_stamp(rel))
                if data:
                    newcache[rel]["data"] = data
    report = {rel: e for rel, (e, _) in fresh.items()}
    # drift: functions annotated as matching (no NONMATCHING note) whose harness result isn't MATCH. They went
    # unnoticed (C_vt_003ABF94: 6 annotated, 1 matching) because nothing compared the two.
    drift = []
    for s in srcs:
        rel = os.path.relpath(s, os.path.join(ROOT, "src"))
        res = report[rel]["results"]
        for m in re.finditer(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)([^\n]*)", open(s, encoding="utf-8", errors="replace").read()):
            key = f"{int(m.group(1), 16):#010x}"
            if "NONMATCHING" not in m.group(2) and res.get(key, "MATCH") != "MATCH":
                drift.append((rel, key, res[key]))
    for rel, key, v in drift:
        print(f"DRIFT {rel} {key}: annotated as matching, harness says {v}")

    live = {os.path.relpath(s, os.path.join(ROOT, "src")) for s in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)}
    tb = sum(game.values())

    def payload(files):
        m, _, mb = summary(files, game)
        return dict(files=files, matched=len(m), game_functions=len(game), matched_bytes=mb, game_bytes=tb)

    with Lock(LEDGER):
        # the ledger: a whole-tree run replaces it; a filtered run merges into it (files that no longer exist
        # drop out). Read inside the lock so parallel runs (integrate.py's re-checks) don't lose updates.
        old = load_json(LEDGER, "files")
        if a.filter:
            # A build that failed (an error, results missing) in a filtered run is usually a race with another
            # session's build or a vanishing scratch file; writing its empty results let every other landing's
            # gate see that TU's matches as lost (esc104 failed on 124 "missing" gamemodes/onlinemode results it never
            # touched, 2026-10-16). Keep the previous results, flagged stale; the run itself still prints the
            # ERROR, which is what integrate checks for the batch's own TUs.
            for rel, e in report.items():
                prev = old.get(rel) or {}
                if e.get("error") and len(e.get("results") or {}) < len(prev.get("results") or {}):
                    report[rel] = dict(prev, error=e["error"], stale=True)
        ledger = report if not a.filter else {k: v for k, v in old.items() if k in live} | report
        write_json(LEDGER, payload(ledger))
        c = load_json(CACHE, "tus")
        # (q35x) a build that failed or whose files changed while it ran drops the old entry too: its DLL replaced the one the entry describes, and with the
        # old text back the TU counted as cached while every tool that reads build/harness/ saw the other build
        gone = {os.path.relpath(s, os.path.join(ROOT, "src")) for s in todo} - set(newcache)
        c = {k: v for k, v in c.items() if k in live and k not in gone} | newcache
        write_json(CACHE, dict(version=CACHE_VERSION, tus=c))
    total = ledger
    if os.path.normcase(os.path.abspath(a.json)) != os.path.normcase(LEDGER):
        with Lock(os.path.abspath(a.json)):
            other = report if not a.filter else {k: v for k, v in load_json(a.json, "files").items() if k in live} | report
            write_json(a.json, payload(other))
        total = other
    matched, attempted, mb = summary(total, game)
    scope = "whole tree" if not a.filter else f"whole tree, merged with {os.path.relpath(os.path.abspath(a.json), ROOT)}"
    flagged = {va for f in total.values() for va in f.get("data", {}) if f["results"].get(va) == "MATCH"}
    if flagged:   # esc62: MATCHes whose data operands are not the game's objects (tools/datacheck.py; advisory)
        print(f"\ndata-operand check: {len(flagged)} MATCH(es) address a different data object than the game "
              f"(`DATA?` lines of tools/harness.py; list: python tools/datacheck.py --all)")
    print(f"\nfunctions: {len(matched)} matched / {len(attempted)} attempted / {len(game)} game "
          f"({100 * len(matched) / len(game):.2f}%)   bytes: {mb} / {tb} ({100 * mb / tb:.2f}%)   [{scope}]")
    for label, lm, la, lf, lmb, lb in lib_summary(total, sizes, nf):   # ea1: non-/GL library TUs, not game code
        print(f"{label}: {lm} matched / {la} attempted / {lf} functions   bytes: {lmb} / {lb} ({100 * lmb / lb:.2f}%)")
    print(f"{len(srcs) - len(todo)} cached, {len(todo)} built in {time.time() - t0:.0f}s")
    if not a.no_map:
        try:  # regenerate docs/images/progress.svg and build/progress/progress_map.html from the ledger
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            import progressmap
            progressmap.generate(quiet=True)
        except Exception as ex:  # never fail a progress run over the dashboard
            print(f"progressmap skipped: {ex}")


if __name__ == "__main__":
    main()
