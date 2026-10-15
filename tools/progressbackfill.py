"""Rebuild the progress-map history from before docs/progress-history/ existed, one map per commit that changed it.

usage: python tools/progressbackfill.py [--until "YYYY-MM-DD HH:MM:SS"] [--jobs 16] [--dry] [--limit N]

ALREADY DONE: run on 2026-10-15, and its 548 maps are committed in docs/progress-history/. To rebuild the
animation, just run tools/progressanim.py. Re-run this only to regenerate the pre-live maps, e.g. after a change to
how tools/progressmap.py draws them. A re-run reuses build/backfill/results.json if it is still there (else
about 40 min of builds with --jobs 12).

Walks the first-parent history up to --until (default: the time of the oldest live entry in
docs/progress-history/history.json) and, for every commit, works out each src TU's harness inputs the way
tools/progress.py's cache does (the TU, its harness files and their transitive repo #includes), straight from
git blobs: no checkout. Each distinct TU input set is built once with the CURRENT tools/harness.py, in a
throwaway mini-tree under build/backfill/jobs/ holding only those files plus today's config/vtables.csv and
config/function_starts_vtable_agent.csv ($B3_SRC_ROOT = the mini-tree, $B3_INPUT_ROOT = this checkout, so
orig/, sdk/ and build/map/ are read in place: no junctions). Results are cached in build/backfill/results.json
by input hash, so an interrupted run resumes and a rerun only builds what is new.

Then every commit is rendered with tools/progressmap.py (that commit's annotations and config/not_functions.txt,
today's build/map/functions.csv) and the SVG is kept in docs/progress-history/ under the commit's local time
whenever it differs from the previous one, the same rule as the live history. Backfilled entries carry a
"commit" key in history.json; a rerun replaces them (and only them). --dry only counts commits and builds.

What the maps show: each commit's sources judged by today's harness, so a function that matched under the
harness of its day but not today's (or the reverse) shows today's verdict.
"""
import argparse
import concurrent.futures
import datetime
import hashlib
import json
import os
import posixpath
import re
import shutil
import subprocess
import sys
import threading
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import progressmap  # noqa: E402

FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"   # keep in sync with tools/progress.py
WORK = os.path.join(ROOT, "build", "backfill")
RESULTS = os.path.join(WORK, "results.json")
CURRENT_CONFIG = ["config/vtables.csv", "config/function_starts_vtable_agent.csv"]
_INC = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^">]+)[">]', re.M)
_FN = re.compile(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)([^\n]*)")


def git(*a):
    return subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True, check=True).stdout


class Blobs:
    """git cat-file --batch, with per-blob memos of what the scans need."""

    def __init__(self):
        self.p = subprocess.Popen(["git", "cat-file", "--batch"], cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.lock = threading.Lock()
        self.incs, self.fns = {}, {}

    def read(self, sha):
        with self.lock:
            self.p.stdin.write(sha.encode() + b"\n")
            self.p.stdin.flush()
            size = int(self.p.stdout.readline().split()[2])
            data = self.p.stdout.read(size)
            self.p.stdout.read(1)
            return data

    def text(self, sha):
        return self.read(sha).decode("utf-8", errors="replace")

    def includes(self, sha):
        if sha not in self.incs:
            self.incs[sha] = _INC.findall(self.text(sha))
        return self.incs[sha]

    def functions(self, sha):
        """[(va, annotated-as-matching)] of a src file's // FUNCTION: lines."""
        if sha not in self.fns:
            self.fns[sha] = [(int(m.group(1), 16), "NONMATCHING" not in m.group(2)) for m in _FN.finditer(self.text(sha))]
        return self.fns[sha]


def tree_of(commit):
    out = {}
    for line in git("ls-tree", "-r", commit, "--", "src", "include", "harness", "config/not_functions.txt").splitlines():
        meta, path = line.split("\t", 1)
        out[path] = meta.split()[2]
    return out


def tu_files(rel, tree):
    """As tools/progress.py tu_files: src/<rel>, harness/<rel>.drv.cpp, then the other harness/<rel>.*.cpp."""
    base = "harness/" + posixpath.splitext(rel)[0]
    drv = base + ".drv.cpp"
    extras = sorted(p for p in tree if p.startswith(base + ".") and p.endswith(".cpp") and "/" not in p[len(base):])
    return ["src/" + rel] + ([drv] if drv in tree else []) + [e for e in extras if e != drv]


def closure(files, tree, blobs):
    """The repo files a TU can include, transitively (tools/progress.py Hasher.closure on git blobs)."""
    roots = sorted({posixpath.dirname(f) for f in files})
    seen, todo = set(), list(files)
    while todo:
        f = todo.pop()
        if f in seen:
            continue
        seen.add(f)
        for kind, name in blobs.includes(tree[f]):
            dirs = ([posixpath.dirname(f)] + roots if kind == '"' else []) + ["include", "harness"]
            for d in dirs:
                p = posixpath.normpath(posixpath.join(d, name))
                if p in tree and p not in seen:
                    todo.append(p)
    return seen


def scan(commit, blobs):
    """{tu: (key, files, closure)}, annotations {va: (tu, matching)} and the not-function set of a commit."""
    tree = tree_of(commit)
    tus, ann = {}, {}
    for path, sha in tree.items():
        if not (path.startswith("src/") and path.endswith(".cpp")) or posixpath.basename(path).startswith("_variant_"):
            continue
        rel = path[4:]
        fns = blobs.functions(sha)
        for va, ok in fns:
            ann[va] = (rel, ok)
        if not fns:
            continue
        files = tu_files(rel, tree)
        cl = closure(files, tree, blobs)
        h = hashlib.sha1("|".join(files).encode())
        for p in sorted(cl):
            h.update(f"\n{p}={tree[p]}".encode())
        tus[rel] = (h.hexdigest(), files, {p: tree[p] for p in cl})
    nf = set()
    if "config/not_functions.txt" in tree:
        for line in blobs.text(tree["config/not_functions.txt"]).splitlines():
            if line.strip() and not line.startswith("#"):
                nf.add(int(line.split()[0], 16))
    return tus, ann, nf


def build_one(key, files, blobmap, blobs):
    """Run the current harness on one TU input set in its own mini-tree; (results, error) as tools/progress.py."""
    d = os.path.join(WORK, "jobs", key[:16])
    shutil.rmtree(d, ignore_errors=True)
    for p, sha in blobmap.items():
        dst = os.path.join(d, *p.split("/"))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        with open(dst, "wb") as f:
            f.write(blobs.read(sha))
    for p in CURRENT_CONFIG:
        if os.path.exists(os.path.join(ROOT, p)):
            os.makedirs(os.path.join(d, "config"), exist_ok=True)
            shutil.copy(os.path.join(ROOT, p), os.path.join(d, p))
    env = dict(os.environ, B3_SRC_ROOT=d, B3_INPUT_ROOT=ROOT)
    try:
        r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py"),
                            *[os.path.join(d, *f.split("/")) for f in files], "--flags", FLAGS],
                           cwd=d, env=env, capture_output=True, text=True, timeout=900)
        out = r.stdout + r.stderr
    except subprocess.TimeoutExpired:
        out = "timeout after 900 s"
    shutil.rmtree(d, ignore_errors=True)
    res = {}
    for m in re.finditer(r"^\s+(0x[0-9a-f]+) (\S+): (MATCH|differs|symbol not found|symbol ambiguous.*)$", out, re.M):
        res[f"{int(m.group(1), 16):#010x}"] = m.group(3).split(":")[0]
    return res, (None if res else out[-2000:])


def load_results():
    try:
        return json.load(open(RESULTS))
    except (OSError, ValueError):
        return {}


def save_results(results):
    os.makedirs(WORK, exist_ok=True)
    tmp = RESULTS + ".tmp"
    json.dump(results, open(tmp, "w"))
    os.replace(tmp, RESULTS)


def oldest_live():
    try:
        hist = json.load(open(os.path.join(progressmap.HISTORY, "history.json"), encoding="utf-8"))
    except (OSError, ValueError):
        return None
    live = [h["time"] for h in hist if not h.get("commit")]
    return min(live) if live else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--until", help="last commit time to include (default: the oldest live history entry)")
    ap.add_argument("--jobs", type=int, default=16)
    ap.add_argument("--dry", action="store_true", help="count commits and TU builds, build nothing")
    ap.add_argument("--limit", type=int, default=0, help="stop after N builds (testing)")
    a = ap.parse_args()
    until = a.until or oldest_live()
    if not until:
        sys.exit("no --until and no live history entry to stop at")
    log = git("log", "--first-parent", "--reverse", "--format=%H %ct", f"--before={until}", "HEAD").split("\n")
    commits = [(l.split()[0], int(l.split()[1])) for l in log if l.strip()]
    # the cutoff is exclusive: a commit in the same second as the oldest live map is already in it
    cut = datetime.datetime.strptime(until, "%Y-%m-%d %H:%M:%S")
    commits = [c for c in commits if datetime.datetime.fromtimestamp(c[1]) < cut]
    print(f"{len(commits)} commits up to {until}", flush=True)

    blobs = Blobs()
    t0 = time.time()
    scans = []
    jobs = {}                                    # key -> (files, blobmap), first appearance order
    for i, (c, ct) in enumerate(commits):
        tus, ann, nf = scan(c, blobs)
        scans.append((c, ct, {rel: v[0] for rel, v in tus.items()}, ann, nf))
        for rel, (key, files, bm) in tus.items():
            jobs.setdefault(key, (files, bm))
        if (i + 1) % 100 == 0:
            print(f"scanned {i + 1}/{len(commits)} commits, {len(jobs)} distinct TU builds", flush=True)
    results = load_results()
    # each TU's input versions in history order (consecutive repeats dropped)
    seqs = {}
    for _, _, tukeys, _, _ in scans:
        for rel, k in tukeys.items():
            s = seqs.setdefault(rel, [])
            if not s or s[-1] != k:
                s.append(k)
    print(f"scanned in {time.time() - t0:.0f}s: {len(jobs)} distinct TU builds over {len(seqs)} TUs, "
          f"{sum(k in results for k in jobs)} cached", flush=True)
    if a.dry:
        return

    # Per TU, bisect its version sequence: build the two ends of an interval; equal results (same verdicts, both
    # built or both failed) fill the versions between, else build the middle and split. Most versions differ only
    # by a shared header edit that changes nothing, so this builds a small fraction of them. A change that
    # appears and reverts strictly inside an interval with equal ends is missed (fine for a picture).
    same = lambda x, y: x["results"] == y["results"] and (x["error"] is None) == (y["error"] is None)
    inferred = {}
    intervals = [(rel, 0, len(s) - 1) for rel, s in seqs.items()]
    t0, built, rnd = time.time(), 0, 0
    with concurrent.futures.ThreadPoolExecutor(max(1, a.jobs)) as ex:
        while intervals:
            rnd += 1
            need = sorted({seqs[rel][i] for rel, lo, hi in intervals for i in (lo, hi)} - set(results))
            if a.limit and built + len(need) > a.limit:
                need = need[:max(0, a.limit - built)]
            print(f"round {rnd}: {len(intervals)} open intervals, {len(need)} builds", flush=True)
            futs = {ex.submit(build_one, k, *jobs[k], blobs): k for k in need}
            for n, f in enumerate(concurrent.futures.as_completed(futs), 1):
                res, err = f.result()
                results[futs[f]] = dict(results=res, error=err)
                built += 1
                if n % 50 == 0 or n == len(need):
                    save_results(results)
                    rate = built / (time.time() - t0)
                    print(f"  built {n}/{len(need)} this round, {built} in all ({rate * 60:.0f}/min)", flush=True)
            if a.limit and built >= a.limit:
                break
            nxt = []
            for rel, lo, hi in intervals:
                s = seqs[rel]
                x, y = results[s[lo]], results[s[hi]]
                if hi - lo <= 1:
                    continue
                if same(x, y):
                    for i in range(lo + 1, hi):
                        if s[i] not in results:
                            inferred[s[i]] = x
                else:
                    mid = (lo + hi) // 2
                    nxt += [(rel, lo, mid), (rel, mid, hi)]
            intervals = nxt
    save_results(results)
    print(f"{built} built, {len(inferred)} versions inferred from equal neighbours in {time.time() - t0:.0f}s")
    if a.limit:
        return                                   # a test run: results cached, history untouched
    render(scans, {**inferred, **results})


def render(scans, results, partial=False):
    """Render every commit, then merge the changed maps into the history. Another session's tools/progress.py
    may append to history.json at any time, so it is read and rewritten only at the end, in one go."""
    games = {}
    prev, frames = None, []
    for c, ct, tukeys, ann, nf in scans:
        if not tukeys or any(k not in results for k in tukeys.values()):
            if not partial and tukeys:
                print(f"{c[:8]}: missing results, skipped")
            continue
        files = {rel: dict(results=results[k]["results"], error=results[k]["error"]) for rel, k in tukeys.items()}
        fk = frozenset(nf)
        if fk not in games:
            games[fk] = progressmap.load_data({"files": {}}, nf)[1]
        game = games[fk]
        matched = {int(va, 16) for f in files.values() for va, v in f["results"].items() if v == "MATCH"}
        d = dict(files=files, matched=len(matched), game_functions=len(game),
                 matched_bytes=sum(game.get(v, 0) for v in matched), game_bytes=sum(game.values()))
        b = progressmap.build(d, nf, ann)
        when = datetime.datetime.fromtimestamp(ct)
        today = when.date().isoformat()
        text = progressmap.svg(b, today)
        if prev is not None and prev == text.replace(today, ""):
            continue
        prev = text.replace(today, "")
        frames.append((when, today, text, dict(matched=b["matched"], functions=len(b["game"]), matched_bytes=b["mb"],
                                               game_bytes=b["gb"], commit=c[:8])))
    hist = json.load(open(os.path.join(progressmap.HISTORY, "history.json"), encoding="utf-8"))
    old = [h for h in hist if h.get("commit")]
    hist = [h for h in hist if not h.get("commit")]
    for h in old:
        try:
            os.remove(os.path.join(progressmap.HISTORY, h["svg"]))
        except OSError:
            pass
    kept, names = [], {h["svg"] for h in hist}
    for when, today, text, totals in frames:
        while when.strftime("%Y-%m-%d_%H%M%S") + ".svg" in names:
            when += datetime.timedelta(seconds=1)
        name = when.strftime("%Y-%m-%d_%H%M%S") + ".svg"
        names.add(name)
        with open(os.path.join(progressmap.HISTORY, name), "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        kept.append(dict(svg=name, date=today, time=when.strftime("%Y-%m-%d %H:%M:%S"), **totals))
    progressmap.write_history(sorted(kept + hist, key=lambda h: h["time"]))
    print(f"kept {len(kept)} backfilled maps from {len(scans)} commits (replaced {len(old)})")
    if kept:
        print(f"first {kept[0]['time']} {kept[0]['matched']} matched; last {kept[-1]['time']} {kept[-1]['matched']} matched")


if __name__ == "__main__":
    main()
