"""Re-render the whole progress-map history (docs/progress-history/) in the block-map style, one SVG per entry.

    python tools/progressreplay.py [--out build/progress/blocks_history] [--limit N] [--skip-backfilled]

then `python tools/progressanim.py --dir build/progress/blocks_history --out build/progress/progress_blocks`.

The history's old maps are .text address maps. Per-function status of every entry:
  * backfilled entries (history.json "commit"): from build/backfill/results.json (tools/progressbackfill.py's
    per-TU harness results; nothing is rebuilt). A TU version the backfill never built (it inferred it from equal
    neighbours in memory) takes the result of the nearest built version before it in that TU's history.
  * live entries: decoded from the old SVG. Its `<path fill=STATUS d="M x y h w v4 h -w z ...">` rects map back to
    addresses (x0 64, 732 px per 64 KB row, rows 5 px from y 272); a function gets the status colour that covers most
    of its bytes, a function no rect covers is unattempted. Coordinates are printed to 0.1 px, about 9 bytes.
  * live entries since 2026-12-06 (saved as block maps, which don't say which functions match): the annotations in
    src/ at the commit that added the SVG (functions up to 1% low, bytes up to 2.4%); the headline cards use the recorded totals. The newest
    entry uses build/progress.json when its totals agree.
Every frame uses TODAY's function set and function -> TU / area assignment (so every block keeps its size, the layout
stays still and the areas fill up from grey), leaves the EA online SDK panel out and lists the whole legend.
The headline matched numbers come from the per-function statuses; index.json records them next to the history's own
totals (they differ only where that time's function set differed from today's).
"""
import argparse
import bisect
import datetime
import json
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progressmap as pm  # noqa: E402

HIST = pm.HISTORY
X0, MAPW, Y_MAP, ROWSTEP = 64.0, 732.0, 272, 5      # svg_memmap's layout (unchanged since the first map)
SCALE = MAPW / pm.ROW
COLOURS = {d: k for k, _, d, _ in pm.STATUS}        # dark colour -> status
LETTER = {"MATCH": "M", "NONMATCHING": "N", "DRIFT": "D", "ERROR": "E", "unattempted": "u"}
FROM_LETTER = {v: k for k, v in LETTER.items()}
_PATH = re.compile(r'<path fill="(#\w+)" d="([^"]+)"')
_RECT = re.compile(r"M([\d.]+) ([\d.]+)h([\d.]+)v")


def decode(text, vas, sizes):
    """{va: status} of the functions `vas` (sorted) from an old memmap SVG."""
    rects = []                                       # (start, end, status) in address order
    for colour, d in _PATH.findall(text):
        st = COLOURS.get(colour)
        if st is None:
            continue
        for x, y, w in _RECT.findall(d):
            row = round((float(y) - Y_MAP) / ROWSTEP)
            s = pm.ROW0 + row * pm.ROW + (float(x) - X0) / SCALE
            rects.append((s, s + float(w) / SCALE, st))
    rects.sort()
    starts = [r[0] for r in rects]
    out = {}
    for va in vas:
        a, e = va, va + sizes[va]
        i = max(0, bisect.bisect_right(starts, a) - 2)
        cover = {}
        while i < len(rects) and rects[i][0] < e:
            s, t, st = rects[i]
            ov = min(t, e) - max(s, a)
            if ov > 0:
                cover[st] = cover.get(st, 0) + ov
            i += 1
        out[va] = max(cover, key=cover.get) if cover else "unattempted"
    return out


def git(*a):
    return subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True, check=True).stdout


def backfilled_statuses(b, entries, log):
    """{svg name: {va: status}} for the history entries that carry a commit, from the backfill's results.json."""
    import progressbackfill as bf
    results = bf.load_results()
    until = min(h["time"] for h in json.load(open(os.path.join(HIST, "history.json"), encoding="utf-8"))
                if not h.get("commit"))
    cut = datetime.datetime.strptime(until, "%Y-%m-%d %H:%M:%S")
    lines = git("log", "--first-parent", "--reverse", "--format=%H %ct", f"--before={until}", "HEAD").split("\n")
    commits = [(l.split()[0], int(l.split()[1])) for l in lines if l.strip()]
    commits = [c for c in commits if datetime.datetime.fromtimestamp(c[1]) < cut]
    want = {h["commit"]: h for h in entries}
    blobs = bf.Blobs()
    seqs, at = {}, {}                                # TU -> versions in history order; commit -> (keys, ann)
    for n, (c, _) in enumerate(commits):
        tus, ann, _nf = bf.scan(c, blobs)
        keys = {}
        for rel, (key, _f, _bm) in tus.items():
            s = seqs.setdefault(rel, [])
            if not s or s[-1] != key:
                s.append(key)
            keys[rel] = (key, len(s) - 1)
        if c[:8] in want:
            at[c[:8]] = (keys, ann)
        if (n + 1) % 50 == 0:
            log(f"scanned {n + 1}/{len(commits)} commits")
    out = {}
    for c8, h in want.items():
        if c8 not in at:
            log(f"{h['svg']}: commit {c8} not found, skipped")
            continue
        keys, ann = at[c8]
        files, bad = {}, False
        for rel, (key, idx) in keys.items():
            s = seqs[rel]
            if key not in results:                   # inferred by the backfill: the nearest built version before it
                j = next((j for j in range(idx - 1, -1, -1) if s[j] in results),
                         next((j for j in range(idx + 1, len(s)) if s[j] in results), None))
                if j is None:
                    bad = True
                    break
                r = results[s[j]]
            else:
                r = results[key]
            files[rel] = dict(results=r["results"], error=r["error"])
        if bad:
            log(f"{h['svg']}: no built version of some TU, skipped")
            continue
        st, _tu, _raw = pm.classify(dict(files=files), b["game"], ann)
        out[h["svg"]] = st
    return out


def annotated_statuses(entries, vas, log):
    """{svg name: {va: status}} for the entries already saved as block maps (nothing to decode): the // FUNCTION:
    annotations of the commit that added the SVG. A little low (about 0.6%): a function that matches while its
    annotation still says NONMATCHING counts as not matching."""
    import progressbackfill as bf
    added, commit = {}, None
    for line in git("log", "--first-parent", "--since=2026-12-05", "--diff-filter=A", "--name-only", "--format=@%H",
                    "--", "docs/progress-history").split("\n"):
        if line.startswith("@"):
            commit = line[1:]
        elif line.endswith(".svg"):
            added[line.rsplit("/", 1)[1]] = commit
    blobs, anns, out = bf.Blobs(), {}, {}
    for h in entries:
        c = added.get(h["svg"])
        if c is None:
            log(f"{h['svg']}: not in a commit yet, skipped")
            continue
        if c not in anns:
            anns[c] = bf.scan(c, blobs)[1]
        ann = anns[c]
        out[h["svg"]] = {v: ("unattempted" if v not in ann else "MATCH" if ann[v][1] else "NONMATCHING") for v in vas}
    log(f"block-style entries: {len(out)} read from {len(anns)} commits")
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "progress", "blocks_history"))
    ap.add_argument("--limit", type=int, default=0, help="only the last N entries (testing)")
    ap.add_argument("--skip-backfilled", action="store_true")
    a = ap.parse_args()
    log = lambda s: print(s, flush=True)
    os.makedirs(a.out, exist_ok=True)
    hist = json.load(open(os.path.join(HIST, "history.json"), encoding="utf-8"))
    b0 = pm.build()
    game = b0["game"]
    vas = sorted(game)
    log(f"HEAD: {len(game)} game functions, {sum(game.values())} bytes")
    b0["ea"], b0["ea_status"] = {}, {}               # the EA panel is left out of every frame
    entries = hist[-a.limit:] if a.limit else hist
    # two entries written in one second share a file name (the later map overwrote the earlier SVG): keep the later
    last = {h["svg"]: i for i, h in enumerate(entries)}
    dups = [h for i, h in enumerate(entries) if last[h["svg"]] != i]
    entries = [h for i, h in enumerate(entries) if last[h["svg"]] == i]
    if dups:
        log(f"{len(dups)} entries share a file name with a later one and are skipped: {[h['svg'] for h in dups]}")
    back = {}
    bf_entries = [h for h in entries if h.get("commit")]
    cache = os.path.join(a.out, "backfill_status.json")
    if bf_entries and not a.skip_backfilled:
        cached = json.load(open(cache)) if os.path.exists(cache) else {}
        if all(h["svg"] in cached for h in bf_entries):
            back = {k: {va: FROM_LETTER[ch] for va, ch in zip(vas, v)} for k, v in cached.items()}
        else:
            back = backfilled_statuses(b0, bf_entries, log)
            json.dump({k: "".join(LETTER[v[va]] for va in vas) for k, v in back.items()}, open(cache, "w"))
    live = {h["svg"]: open(os.path.join(HIST, h["svg"]), encoding="utf-8").read()
            for h in entries if not h.get("commit")}
    blocks = [h for h in entries if "g-block" in live.get(h["svg"], "")]
    # the newest map is the ledger itself when the totals agree; the other block maps come from git
    newest = {h["svg"] for h in blocks[-1:] if (h["matched"], h["matched_bytes"]) == (b0["matched"], b0["mb"])}
    from_git = annotated_statuses([h for h in blocks if h["svg"] not in newest], vas, log) if blocks else {}
    block_names = {h["svg"] for h in blocks}
    index = []
    heights = set()
    for n, h in enumerate(entries):
        if h.get("commit"):
            status = back.get(h["svg"])
        elif h["svg"] in newest:
            status = dict(b0["status"])
        elif h["svg"] in block_names:
            status = from_git.get(h["svg"])
        else:
            status = decode(live[h["svg"]], vas, game)
        if status is None:
            index.append(dict(svg=h["svg"], skipped="no statuses"))
            continue
        matched = sum(1 for v in vas if status[v] == "MATCH")
        mbytes = sum(game[v] for v in vas if status[v] == "MATCH")
        b = dict(b0, status=status, matched=matched, mb=mbytes)
        if h["svg"] in from_git:                     # the cards show the recorded totals, the tiles are close
            b.update(matched=h["matched"], mb=h["matched_bytes"])
        text = pm.svg_blocks(b, h["date"], full_legend=True)
        m = re.search(r'height="(\d+)"', text)
        heights.add(m.group(1))
        with open(os.path.join(a.out, h["svg"]), "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        index.append(dict(svg=h["svg"], date=h["date"], time=h["time"], commit=h.get("commit"), matched=matched,
                          matched_bytes=mbytes, hist_matched=h["matched"], hist_matched_bytes=h["matched_bytes"],
                          hist_functions=h["functions"], hist_game_bytes=h["game_bytes"],
                          counts={k: sum(1 for v in vas if status[v] == k) for k in LETTER}))
        if (n + 1) % 200 == 0:
            log(f"rendered {n + 1}/{len(entries)}")
    with open(os.path.join(a.out, "index.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(index, f, indent=1)
    done = [e for e in index if "skipped" not in e]
    log(f"{len(done)} frames written, {len(index) - len(done)} skipped; frame heights {sorted(heights)}")
    for label, sel in (("backfilled", [e for e in done if e["commit"]]), ("live", [e for e in done if not e["commit"]])):
        if not sel:
            continue
        exact = within = worse = 0
        worst = []
        for e in sel:
            dm = e["matched"] - e["hist_matched"]
            db = (e["matched_bytes"] - e["hist_matched_bytes"]) / max(1, e["hist_matched_bytes"])
            rel = abs(dm) / max(1, e["hist_matched"])
            if dm == 0 and e["matched_bytes"] == e["hist_matched_bytes"]:
                exact += 1
            elif rel <= 0.01 and abs(db) <= 0.01:
                within += 1
            else:
                worse += 1
                worst.append((rel, e["svg"], e["matched"], e["hist_matched"]))
        log(f"{label}: {len(sel)} frames; exact {exact}, within 1% {within}, worse {worse}")
        for w in sorted(worst, reverse=True)[:8]:
            log(f"   worst {w}")


if __name__ == "__main__":
    main()
