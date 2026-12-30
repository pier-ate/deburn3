"""Progress dashboard: a block map of the code by area and status, and an interactive .text memory map.

  python tools/progressmap.py [--svg docs/images/progress.svg] [--html build/progress/progress_map.html] [--style memmap]

The SVG (since 2026-12-06): headline cards (game functions, game
code bytes, source files whose functions all match), then panels by origin (game code, frontend, Criterion's engine
library cg1, EA's online SDK, the original libraries and compiler-generated initialisers), one block per area (src/
folder), one square per KB sorted by status. --style memmap writes the old .text address map instead.

With docs/images/imagestatus.json (tools/imagestatus.py, run on the last final link) the top shows four tests instead of
the cards, and what every byte of the whole default.xbe is: finished, not in place, different or a copy, and what is left.

Reads build/progress.json (written by tools/progress.py), build/map/functions.csv, config/symbols.csv and
config/text_regions.csv, and writes
  docs/images/progress.svg            tracked, self-contained dark panel for the README
  build/progress/progress_map.html    untracked, standalone interactive map (hover tooltips, per-subsystem
                                      table, light/dark); data inlined, no external fetches
  docs/progress-history/              tracked: a timestamped copy of the SVG whenever it changes, history.json
                                      (totals per copy) and README.md (the timeline, newest first)
tools/progress.py calls this at the end of every run (skip with --no-map).

Game functions are the functions.csv rows inside progress.GAME (same set and byte total as progress.json).
Per-function status:
  MATCH         harness MATCH in some TU
  NONMATCHING   harness says differs / symbol not found / ambiguous (annotated NONMATCHING or not-yet-annotated)
  DRIFT         annotated as matching in src (no NONMATCHING note) but the harness result isn't MATCH
  ERROR         annotated in a TU whose harness build failed (no per-function results)
  unattempted   in no TU
Everything outside the game range is coloured by region kind from config/text_regions.csv.
"""
import argparse
import bisect
import csv
import datetime
import glob
import html
import json
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import rwstatus  # noqa: E402
GAME = (0x11000, 0x1CF05E)  # keep in sync with tools/progress.py
TEXT = (0x11000, 0x2CC200)
EA = (0x210710, 0x2276EA)   # EA online SDK (CLAUDE.md: 0x210710-0x2276E9)
ROW = 0x10000
ROW0 = 0x10000

# (key, label, dark colour, light colour)
STATUS = [
    ("MATCH", "Matched (harness)", "#3fb950", "#1a7f37"),
    ("NONMATCHING", "Nonmatching", "#d29922", "#9a6700"),
    ("DRIFT", "Drift", "#f778ba", "#bf3989"),
    ("ERROR", "TU build error", "#f85149", "#cf222e"),
    ("unattempted", "Unattempted game code", "#4a5568", "#b6bcc6"),
]
KINDS = [
    ("xdk", "XDK library code", "#58a6ff", "#0969da"),
    ("rw", "RenderWare (extracted)", "#a371f7", "#8250df"),
    ("crt", "C runtime", "#39c5cf", "#0a7f8c"),
    ("ea", "EA online SDK", "#ff9b52", "#bc4c00"),
    ("init", "CRT initialisers / init", "#6e7681", "#8c959f"),
    ("other", "Other / unknown", "#8b6f9e", "#a08ab0"),
    ("pad", "Padding / unmapped", "#21262d", "#e6e9ee"),
]
ALL = {k: (lbl, d, l) for k, lbl, d, l in STATUS + KINDS}


def kind_group(kind, library):
    lib = (library or "").lower()
    if kind == "game":
        return "pad"
    if kind == "rw":
        return "rw"
    if kind == "init":
        return "init"
    if lib.startswith("ea online") or lib.startswith("\"ea online"):
        return "ea"
    if lib.startswith("libcmt") or lib.startswith("libc."):
        return "crt"
    if kind in ("lib", "asm") and lib:
        return "xdk"
    return "other"


def load_regions():
    out = []
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "text_regions.csv"), encoding="utf-8")):
        out.append((int(r["start_va"], 16), int(r["end_va"], 16), kind_group(r["kind"], r["library"]), r["library"], r["object"]))
    return sorted(out)


def load_nf():
    nf = set()
    nfp = os.path.join(ROOT, "config", "not_functions.txt")
    if os.path.exists(nfp):
        for line in open(nfp, encoding="utf-8"):
            if line.strip() and not line.startswith("#"):
                nf.add(int(line.split()[0], 16))
    return nf


def load_data(d=None, nf=None):
    """d: a progress.json payload (default: the ledger); nf: the not-function starts (default: config/not_functions.txt).
    tools/progressbackfill.py passes both for an old commit."""
    if d is None:
        d = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    sizes = {}
    fnames = {}
    for r in csv.DictReader(open(repo_paths.build_map("functions.csv"))):
        va = int(r["va"], 16)
        sizes[va] = int(r["size"])
        fnames[va] = r["name"]
    names = {}
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8")):
        try:
            names[int(r["address"], 16)] = r["name"]
        except (ValueError, TypeError):
            pass
    # config/not_functions.txt: Ghidra starts proven not to be functions (mid-instruction, tools/startaudit.py);
    # their bytes belong to the preceding function, so they are not counted as game functions of their own.
    if nf is None:
        nf = load_nf()
    game = {va: sz for va, sz in sizes.items() if GAME[0] <= va < GAME[1] and va not in nf}
    return d, game, fnames, names


def annotations():
    """VA -> (TU, annotated-as-matching) from the // FUNCTION: lines of src/."""
    ann = {}
    base = os.path.join(ROOT, "src")
    pat = re.compile(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)([^\n]*)")
    for s in glob.glob(os.path.join(base, "**", "*.cpp"), recursive=True):
        if os.path.basename(s).startswith("_variant_"):
            continue
        try:
            text = open(s, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        rel = os.path.relpath(s, base).replace("\\", "/")
        for m in pat.finditer(text):
            ann[int(m.group(1), 16)] = (rel, "NONMATCHING" not in m.group(2))
    return ann


def classify(d, game, ann=None):
    files = {k.replace("\\", "/"): v for k, v in d["files"].items()}
    result, tu_of, raw = {}, {}, {}
    for tu, f in files.items():
        for va, st in f["results"].items():
            v = int(va, 16)
            tu_of.setdefault(v, tu)
            if st == "MATCH" or v not in raw or raw[v] != "MATCH":
                raw[v] = st
                if st == "MATCH":
                    tu_of[v] = tu
    if ann is None:
        ann = annotations()
    status = {}
    for va in game:
        a = ann.get(va)
        if va in raw:
            st = raw[va]
            if st == "MATCH":
                status[va] = "MATCH"
            elif a and a[1]:
                status[va] = "DRIFT"
            else:
                status[va] = "NONMATCHING"
        elif a and files.get(a[0], {}).get("error"):
            status[va] = "ERROR"
            tu_of[va] = a[0]
        else:
            status[va] = "unattempted"
            if a:
                tu_of[va] = a[0]
    return status, tu_of, raw


def build(d=None, nf=None, ann=None):
    """The map data from the ledger and the working tree, or (tools/progressbackfill.py) from a given progress.json
    payload d, not-function set nf and annotation map ann (see annotations())."""
    if nf is None:
        nf = load_nf()
    d, game, fnames, names = load_data(d, nf)
    if ann is None:
        ann = annotations()
    status, tu_of, raw = classify(d, game, ann)
    regions = load_regions()
    matched = sum(1 for s in status.values() if s == "MATCH")
    mb = sum(game[v] for v, s in status.items() if s == "MATCH")
    gb = sum(game.values())
    assert (matched, mb, gb, len(game)) == (d["matched"], d["matched_bytes"], d["game_bytes"], d["game_functions"]), \
        (matched, mb, gb, len(game), "vs progress.json", d["matched"], d["matched_bytes"], d["game_bytes"], d["game_functions"])
    # segments: (start, end, key) over .text
    segs = []
    for va in sorted(game):
        segs.append((va, va + game[va], status[va]))
    for s, e, g, _, _ in regions:
        if s >= GAME[1]:
            segs.append((s, min(e, TEXT[1]), g))
    segs.sort()
    # EA's online SDK (in scope since 2026-11-28, src/eaonline/, outside GAME): its own panel on the block map
    ea = {}
    for r in csv.DictReader(open(repo_paths.build_map("functions.csv"))):
        va = int(r["va"], 16)
        if EA[0] <= va < EA[1] and va not in (nf or ()):
            ea[va] = int(r["size"])
    ea_status = {va: ("MATCH" if raw.get(va) == "MATCH" else "NONMATCHING" if va in raw else "unattempted") for va in ea}
    return dict(d=d, game=game, fnames=fnames, names=names, status=status, tu_of=tu_of, raw=raw,
                regions=regions, segs=segs, matched=matched, mb=mb, gb=gb, ea=ea, ea_status=ea_status, ann=ann)


def totals(b):
    t = {k: 0 for k in ALL}
    for s, e, k in b["segs"]:
        t[k] += e - s
    covered = sum(t.values())
    t["pad"] += (TEXT[1] - TEXT[0]) - covered
    return t


def merged_rects(segs, gap=16):
    """Merge adjacent runs of one status (bridging inter-function padding up to `gap` bytes), split at rows."""
    runs = []
    for s, e, k in segs:
        if runs and runs[-1][2] == k and s - runs[-1][1] <= gap:
            runs[-1][1] = max(runs[-1][1], e)
        else:
            runs.append([s, e, k])
    out = []
    for s, e, k in runs:
        while s < e:
            row = (s - ROW0) // ROW
            end = min(e, ROW0 + (row + 1) * ROW)
            out.append((row, s - ROW0 - row * ROW, end - s, k))
            s = end
    return out


def svg(b, today, style="blocks"):
    return svg_memmap(b, today) if style == "memmap" else svg_blocks(b, today)


def svg_memmap(b, today):
    """The memory-map panel used until 2026-12-06 (--style memmap): .text by address, one row per 64 KB."""
    W, PAD = 820, 24
    mapw = W - 2 * PAD - 40
    rowh, rowstep = 4, 5
    t = totals(b)
    gb, mb = b["gb"], b["mb"]
    text_total = TEXT[1] - TEXT[0]
    nrows = (TEXT[1] - ROW0 + ROW - 1) // ROW
    out = []
    a = out.append
    # layout
    y_head = 30
    y_pct = 92
    y_bar = 118
    y_leg = y_bar + 40
    keys = [k for k, *_ in STATUS + KINDS]
    legcols = 3
    legrows = (len(keys) + legcols - 1) // legcols
    y_map = y_leg + legrows * 20 + 34
    H = y_map + nrows * rowstep + 44
    a(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
      f'font-family="Segoe UI, Helvetica, Arial, sans-serif">')
    a(f'<rect width="{W}" height="{H}" rx="10" fill="#0d1117"/>')
    a(f'<text x="{PAD}" y="{y_head}" font-size="15" font-weight="600" fill="#e6edf3">Burnout 3: Takedown (Xbox) matching decompilation</text>')
    a(f'<text x="{PAD}" y="{y_head + 20}" font-size="12" fill="#8b949e">'
      f'{b["matched"]:,} / {len(b["game"]):,} functions matched  |  {mb:,} / {gb:,} bytes matched  |  {today}</text>')
    pct = 100 * mb / gb
    a(f'<text x="{PAD}" y="{y_pct}" font-size="46" font-weight="700" fill="#3fb950">{pct:.2f}%</text>')
    a(f'<text x="{PAD + 190}" y="{y_pct - 6}" font-size="12" fill="#8b949e">of game code bytes matched in the harness</text>')
    a(f'<text x="{PAD + 190}" y="{y_pct - 20}" font-size="12" fill="#8b949e">(the final proof is the full-link SHA-1 only)</text>')
    # stacked bar
    x = PAD
    bw = W - 2 * PAD
    a(f'<text x="{PAD}" y="{y_bar - 6}" font-size="11" fill="#8b949e">.text 0x{TEXT[0]:X}-0x{TEXT[1]:X}, {text_total / 1024:,.0f} KB by status</text>')
    for k in keys:
        w = bw * t[k] / text_total
        if w <= 0:
            continue
        a(f'<rect x="{x:.2f}" y="{y_bar}" width="{w:.2f}" height="18" fill="{ALL[k][1]}"/>')
        x += w
    # legend
    for i, k in enumerate(keys):
        cx = PAD + (i % legcols) * ((W - 2 * PAD) // legcols)
        cy = y_leg + (i // legcols) * 20
        a(f'<rect x="{cx}" y="{cy}" width="11" height="11" rx="2" fill="{ALL[k][1]}"/>')
        a(f'<text x="{cx + 17}" y="{cy + 10}" font-size="11.5" fill="#c9d1d9">{html.escape(ALL[k][0])}  '
          f'<tspan fill="#8b949e">{t[k] / 1024:,.0f} KB</tspan></text>')
    # memory map
    a(f'<text x="{PAD}" y="{y_map - 10}" font-size="11" fill="#8b949e">.text memory map, one row per 64 KB, left to right = low to high address</text>')
    x0 = PAD + 40
    a(f'<rect x="{x0 - 1}" y="{y_map - 1}" width="{mapw + 2}" height="{nrows * rowstep + 1}" fill="#161b22"/>')
    scale = mapw / ROW
    by_key = {}
    for row, off, ln, k in merged_rects(b["segs"]):
        x1, x2 = off * scale, (off + ln) * scale
        w = max(x2 - x1, 0.6)
        by_key.setdefault(k, []).append(
            f'M{x0 + x1:.1f} {y_map + row * rowstep}h{w:.1f}v{rowh}h-{w:.1f}z')
    for k in keys:
        if k in by_key and k != "pad":
            a(f'<path fill="{ALL[k][1]}" d="{"".join(by_key[k])}"/>')
    for row in range(0, nrows, 8):
        a(f'<text x="{PAD + 34}" y="{y_map + row * rowstep + 5}" font-size="9" text-anchor="end" fill="#8b949e" '
          f'font-family="Consolas, monospace">{ROW0 + row * ROW:06X}</text>')
    a(f'<text x="{PAD}" y="{H - 14}" font-size="10" fill="#6e7681">generated by tools/progressmap.py from build/progress.json</text>')
    a('</svg>')
    return "\n".join(out)


# ---- the block map (the default since 2026-12-06):
# headline cards, then panels by origin (game code, frontend, Criterion's engine library, EA's online SDK, the original
# libraries); in each panel one block per area (src/ folder), one square per KB, sorted by status ----
PITCH = 7                                   # a tile is 6 px with a 1 px gap; tile origins sit on this grid
TCOL = {  # tile gradients: top, middle, bottom
    "MATCH": ("#6ee07f", "#3fb950", "#238636"),
    "DRIFT": ("#ffa8d6", "#f778ba", "#bf3989"),
    "ERROR": ("#ff8a80", "#f85149", "#b62324"),
    "NONMATCHING": ("#ffb873", "#f0883e", "#b85d16"),
    "unattempted": ("#56606c", "#454d58", "#363c45"),
    "lib": ("#b9a7e8", "#8b77c9", "#5f4f99"),
    "gen": ("#8fb4c9", "#6a8fa6", "#4a6b80"),
}
TORDER = list(TCOL)
LEGEND = [("MATCH", "Matched", "identical bytes"),
          ("NONMATCHING", "Not matched yet", "still differs"),
          ("DRIFT", "Drift", "was matching, now differs"),
          ("ERROR", "Build error", "source does not build"),
          ("unattempted", "Not started", "no source yet"),
          ("gen", "Generated", "compiler-written initialisers"),
          ("lib", "Library", "original code, not decompiled")]
GAME_LABELS = {"ai": "AI drivers", "app": "Application", "assets": "Assets", "audio": "Audio", "camera": "Cameras",
               "core": "Core", "debug": "Debug", "fx": "Effects", "game": "Game", "gamemodes": "Game modes", "hud": "HUD",
               "input": "Input", "net": "Network play", "online": "Online", "physics": "Physics",
               "profile": "Profiles and saves", "race": "Race", "render": "Rendering", "score": "Scoring",
               "track": "Track", "traffic": "Traffic", "vehicle": "Vehicles", "world": "World", "": "Other",
               None: "Not assigned yet"}
FE_LABELS = {"flow": "Flow", "online": "Online menus", "render": "Rendering", "screens": "Screens", "widgets": "Widgets",
             "": "Core"}
CG_LABELS = {"audio": "Audio", "fs": "File system", "input": "Input", "math": "Math", "movie": "Movies",
             "render2d": "2D drawing", "string": "Strings", "timer": "Timers", "valuedb": "Value database", "": "Other"}
EA_GROUPS = [("buddy", "Buddy list"), ("crypt", "Crypto"), ("dirtynet", "Networking"), ("netconn", "Networking"),
             ("xluser", "Networking"), ("lobby", "Lobby"), ("proto", "Protocols"), ("rank", "Rankings"),
             ("tagfield", "Tag fields"), ("eaonline_", "Not named yet")]


# ---- the whole file (since 2026-12-26): tools/imagestatus.py sorts every byte of default.xbe by what the last final link has there
STATUS_JSON = os.path.join(ROOT, "docs", "images", "imagestatus.json")
FILE_STATES = [("done", "Finished, ours", "#3fb950", "built from our source, right in the final file"),
               ("libdone", "Finished, library", "#58a6ff", "real Xbox library file, right in the final file"),
               ("todo", "Not in place yet", "#e3b341", "we have it; wrong address, or a copy stands in"),
               ("wrong", "Not the same yet", "#f85149", "ours differs from the original"),
               ("copied", "Copied", "#8b77c9", "taken from the original, nothing of ours behind it"),
               ("other", "Header and padding", "#56606c", "file header with Microsoft's signature, filler bytes")]
NOTE = "Finished code of ours still points at the copied data, so it stays finished only once our own data stands in the same places."


def note(st):
    """The line under the list: what "finished" does not say. With --own-data links the data is ours, but placerun.py moved some of it."""
    if not st.get("placed_by_tool"):
        return NOTE
    return (f"{st['placed_by_tool'] / 1024:,.0f} KB of the finished data are ours, but our own tool puts them in the right place after the link; "
            "the original's linker did that by itself.")
XBOX_LIBS = ("Video and sound libraries", "Network libraries", "Voice library", "Graphics libraries", "Other Xbox libraries", "C runtime")


def load_file_status():
    try:
        return json.load(open(STATUS_JSON, encoding="utf-8"))
    except (OSError, ValueError):
        return None


def percent(n, d):
    """One decimal, rounded down: 100.0% only when nothing is missing."""
    return f"{int(1000 * n / d) / 10 if d else 0:.1f}%"


def goal(st):
    """The line under the title. An equal SHA-1 is never stated without how much of the file is a copy."""
    if not st["sha1_equal"]:
        return "Goal: our source builds the original default.xbe byte for byte. It does not yet. Four tests, each stricter than the one before:"
    copied, moved = st["states"].get("copied", 0), st.get("placed_by_tool", 0)
    if copied or moved:
        return (f"Not a full match yet: the SHA-1 is right only after our scripts copy {copied / 1024:,.0f} KB from the original and move "
                f"{moved / 1024:,.0f} KB into place. Four tests:")
    return "The compiler and the linker alone build the original default.xbe (same SHA-1). Four tests, each stricter:"


def steps(b, st):
    """[(title, done, total, unit text)]: the four tests, each stricter than the one before."""
    n = len(b["game"])
    f = st["final"]
    out = [("1. Functions match on their own", b["matched"], n, f"{b['matched']:,} of {n:,}")]
    if st.get("full_total"):
        out.append(("2. Match when built together", st["full_matched"], st["full_total"], f"{st['full_matched']:,} of {st['full_total']:,}"))
    out.append(("3. Identical in the final file", f.get("identical", 0), f["total"], f"{f.get('identical', 0):,} of {f['total']:,}"))
    fin = st["states"]["done"] + st["states"]["libdone"]
    out.append(("4. Whole game file finished", fin, st["size"], f"{fin / 1024:,.0f} of {st['size'] / 1024:,.0f} KB"))
    return out


def rw_text(st):
    """What has to happen with RenderWare: how much of it matches (tools/rwstatus.py), and whether any of that is in the final file."""
    rows = rwstatus.load()
    if not rows:
        return "extracted from the original"
    m, t = sum(r[1] for r in rows if r[4] == "MATCH"), sum(r[1] for r in rows)
    if m == t and st["parts"].get("RenderWare", {}).get("copied", t) < 0x1000:
        return "every function is decompiled and in the final file; small pieces of data are still a copy"
    text = f"being decompiled:{m / 1024:,.0f} of {t / 1024:,.0f} KB match on their own"
    own = st["parts"].get("RenderWare", {}).get("done", 0)
    return text + (f"; {own / 1024:,.0f} KB are in the final file, the rest is a copy" if own else ", not in the final file yet")


def left_rows(st):
    """[(what, bytes, state colour key, what has to happen)]: everything that is not finished, in work order."""
    p = st["parts"]

    def n(parts, *states):
        return sum(p.get(q, {}).get(s, 0) for q in ([parts] if isinstance(parts, str) else parts) for s in states)
    rows = [("Game code", n("Game code", "todo"), "todo", "matches, but refers to things that sit at another address"),
            ("Game code", n("Game code", "wrong"), "wrong", "comes out differently in the final file"),
            ("Start-up functions", n("Start-up functions", "todo"), "todo", "equal to the original's, but not in the right position"),
            ("Start-up functions", n("Start-up functions", "copied"), "copied", "still missing from our source, or no room for them"),
            ("Game data", n("Game data", "todo"), "todo", "our source has the values; the final file still uses a copy"),
            ("Game data", n("Game data", "wrong"), "wrong", "ours does not agree yet, or is not checked"),
            ("Game data", n("Game data", "copied"), "copied", "not in our source, such as the built-in fonts"),
            ("EA online code", n("EA online SDK", "todo"), "todo", "matches on its own, but not in the right position"),
            ("Xbox libraries", n(XBOX_LIBS, "todo", "wrong"), "todo", "real library files, not in the right position"),
            ("Xbox libraries", n(XBOX_LIBS, "copied"), "copied", "a version of the files that our Xbox SDK does not have"),
            ("Library data", n("Library data", "todo", "copied", "wrong"), "copied", "belongs to library versions we do not have"),
            ("RenderWare", n("RenderWare", "todo", "copied", "wrong"), "copied", rw_text(st)),
            ("Title pictures", n("Title pictures", "todo", "copied", "wrong"), "copied", "artwork, stays a copy")]
    return [r for r in rows if r[1]]


def _esc(s):
    return html.escape(str(s), quote=True)


def block_groups(b):
    """{panel: {block label: {status: bytes}}} for the block map."""
    panels = {k: {} for k in ("game", "fe", "cg", "ea", "rw", "lib")}

    def add(panel, label, key, n):
        c = panels[panel].setdefault(label, {})
        c[key] = c.get(key, 0) + n
    for va, sz in b["game"].items():
        tu = b["tu_of"].get(va)
        parts = tu.split("/") if tu else []
        if parts and parts[0] == "frontend":
            add("fe", FE_LABELS.get(parts[1] if len(parts) > 2 else "", parts[1].title()), b["status"][va], sz)
        elif parts and parts[0] == "cg1":
            add("cg", CG_LABELS.get(parts[1] if len(parts) > 2 else "", parts[1].title()), b["status"][va], sz)
        else:
            top = parts[0] if len(parts) > 1 else ("" if parts else None)
            add("game", GAME_LABELS.get(top, top.title() if top else "Not assigned yet"), b["status"][va], sz)
    for va, sz in b["ea"].items():
        tu = b["tu_of"].get(va) or (b["ann"].get(va) or ("",))[0]
        base = os.path.basename(tu or "")
        label = next((lbl for p, lbl in EA_GROUPS if base.startswith(p)), "Not started" if not tu else "Other")
        add("ea", label, b["ea_status"][va], sz)
    for label, c in rwstatus.counts(b.get("rw") or []).items():
        for k, sz in c.items():
            add("rw", label, k, sz)
    xdk = {}
    for s, e, g, lib, obj in b["regions"]:
        if s < GAME[1] or g in ("ea", "pad") or obj == "padding":
            continue
        n = min(e, TEXT[1]) - s
        if g == "rw":
            if not b.get("rw"):             # (2026-12-27) with tools/rwstatus.py's file RenderWare has a panel of its own
                add("lib", "RenderWare 3.6", "lib", n)
        elif g == "crt":
            add("lib", "C runtime", "lib", n)
        elif g == "init":
            add("lib", "Global initialisers", "gen", n)
        elif g == "xdk":
            name = re.sub(r"\.lib.*$", "", lib or "XDK")
            xdk[name] = xdk.get(name, 0) + n
        else:
            add("lib", "Not identified yet", "lib", n)
    for name, n in xdk.items():   # XDK libraries under 8 KB share a block
        add("lib", f"XDK {name}" if n >= 8 * 1024 else "Other XDK libraries", "lib", n)
    return panels


def tile_counts(c):
    """Bytes per status -> tiles per status (1 KB each, at least 1 for a block), in TORDER."""
    total = sum(c.values())
    n = max(1, round(total / 1024))
    out, cum, done = [], 0, 0
    for k in TORDER:
        if c.get(k):
            cum += c[k]
            upto = round(n * cum / total)
            if upto > done:
                out.append((k, upto - done))
                done = upto
    return out, n


def pct_of(c, key="MATCH"):
    t = sum(c.values())
    return 100.0 * c.get(key, 0) / t if t else 0.0


BLOCK_HEAD, BLOCK_PAD, BLOCK_GAP, MIN_BLOCK = 22, 8, 8, 112


def block_height(n, w):
    cols = max(1, int((w - 2 * BLOCK_PAD + 1) // PITCH))
    rows = -(-n // cols)
    return BLOCK_HEAD + BLOCK_PAD + rows * PITCH - 1 + BLOCK_PAD


def pack_blocks(blocks, width):
    """blocks: [(label, counts)] -> [(x, y, w, h, label, counts)] in rows, widths proportional to size (each at least
    MIN_BLOCK wide), largest first; returns (placed, height)."""
    items = sorted(blocks, key=lambda bl: -sum(bl[1].values()))
    rows, cur = [], []
    for it in items:
        trial = cur + [it]
        tot = sum(max(1, round(sum(c.values()) / 1024)) for _, c in trial)
        avail = width - BLOCK_GAP * (len(trial) - 1)
        smallest = min(max(1, round(sum(c.values()) / 1024)) for _, c in trial)
        if cur and avail * smallest / tot < MIN_BLOCK:
            rows.append(cur)
            cur = [it]
        else:
            cur = trial
    if cur:
        rows.append(cur)
    placed, y = [], 0
    for row in rows:
        ns = [max(1, round(sum(c.values()) / 1024)) for _, c in row]
        avail = width - BLOCK_GAP * (len(row) - 1)
        ws = [max(MIN_BLOCK, avail * n / sum(ns)) for n in ns]
        scale = avail / sum(ws)
        ws = [w * scale for w in ws]
        h = max(block_height(n, w) for n, w in zip(ns, ws))
        x = 0
        for (label, c), w in zip(row, ws):
            placed.append((x, y, w, h, label, c))
            x += w + BLOCK_GAP
        y += h + BLOCK_GAP
    return placed, max(0, y - BLOCK_GAP)


def svg_blocks(b, today, full_legend=False):
    """full_legend: list every legend entry even for a status with no tiles (tools/progressreplay.py: every replayed
    frame gets the same height)."""
    W, M = 920, 28
    out = []
    a = out.append
    panels = block_groups(b)
    nfunc, gb, mb = len(b["game"]), b["gb"], b["mb"]
    tus = {}
    for va in b["game"]:
        tu = b["tu_of"].get(va)
        if tu:
            tus.setdefault(tu, []).append(b["status"][va] == "MATCH")
    tu_done = sum(all(v) for v in tus.values())
    totals_all = {}
    for p in panels.values():
        for c in p.values():
            for k, v in c.items():
                totals_all[k] = totals_all.get(k, 0) + v

    defs = ['<linearGradient id="g-bg" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#161b22"/>'
            '<stop offset="1" stop-color="#0b0f14"/></linearGradient>',
            '<linearGradient id="g-card" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#222a34"/>'
            '<stop offset="1" stop-color="#141a21"/></linearGradient>',
            '<linearGradient id="g-block" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#1c232c"/>'
            '<stop offset="0.12" stop-color="#0c1116"/><stop offset="1" stop-color="#090d12"/></linearGradient>']
    for k, (c0, c1, c2) in TCOL.items():
        defs.append(f'<linearGradient id="g-{k}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{c0}"/>'
                    f'<stop offset="0.45" stop-color="{c1}"/><stop offset="1" stop-color="{c2}"/></linearGradient>'
                    f'<pattern id="p-{k}" width="{PITCH}" height="{PITCH}" patternUnits="userSpaceOnUse">'
                    f'<rect width="6" height="6" rx="1.2" fill="url(#g-{k})"/>'
                    f'<rect x="0.6" y="0.5" width="4.8" height="1" rx="0.5" fill="#ffffff" opacity="0.35"/></pattern>')

    def text(x, y, s, size=12, fill="#9aa3ad", weight=400, anchor="start", extra=""):
        a(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" fill="{fill}" font-weight="{weight}" '
          f'text-anchor="{anchor}"{extra}>{s}</text>')

    def tiles(x0, y0, cols, runs):
        """Tile runs in row-major order from the grid point (x0, y0) (multiples of PITCH)."""
        i = 0
        for k, n in runs:
            j = i + n
            r0, r1 = i // cols, (j - 1) // cols
            rects = []
            if r0 == r1:
                rects.append((i % cols, r0, n, 1))
            else:
                if i % cols:
                    rects.append((i % cols, r0, cols - i % cols, 1))
                    r0 += 1
                last = (j - 1) % cols + 1
                if last < cols:
                    if r1 > r0:
                        rects.append((0, r0, cols, r1 - r0))
                    rects.append((0, r1, last, 1))
                else:
                    rects.append((0, r0, cols, r1 - r0 + 1))
            for cx, ry, cw, rh in rects:
                a(f'<rect x="{x0 + cx * PITCH}" y="{y0 + ry * PITCH}" width="{cw * PITCH - 1}" height="{rh * PITCH - 1}" '
                  f'fill="url(#p-{k})"/>')
            i = j

    def draw_block(x, y, w, h, label, c):
        a(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="5" fill="url(#g-block)" stroke="#30363d"/>')
        a(f'<line x1="{x + 1:.1f}" y1="{y + BLOCK_HEAD:.1f}" x2="{x + w - 1:.1f}" y2="{y + BLOCK_HEAD:.1f}" stroke="#30363d"/>')
        lib = not any(k in c for k in ("MATCH", "NONMATCHING", "DRIFT", "ERROR", "unattempted"))
        tag = "" if lib else f' <tspan fill="#9aa3ad" font-weight="400" font-size="11">{pct_of(c):.0f}%</tspan>'
        if lib:
            tag = f' <tspan fill="#9aa3ad" font-weight="400" font-size="11">{sum(c.values()) / 1024:,.0f} KB</tspan>'
        text(x + w / 2, y + 15, _esc(label) + tag, size=12, fill="#e6edf3", weight=600, anchor="middle")
        runs, n = tile_counts(c)
        cols = max(1, int((w - 2 * BLOCK_PAD + 1) // PITCH))
        rows = -(-n // cols)
        used = min(cols, n) * PITCH - 1
        gx = x + (w - used) / 2
        gy = y + BLOCK_HEAD + BLOCK_PAD + (h - BLOCK_HEAD - 2 * BLOCK_PAD - (rows * PITCH - 1)) / 2
        gx, gy = round(gx / PITCH) * PITCH, round(gy / PITCH) * PITCH   # on the pattern grid
        tiles(gx, gy, cols, runs)

    def panel_summary(p):
        c = {}
        for cc in p.values():
            for k, v in cc.items():
                c[k] = c.get(k, 0) + v
        t = sum(c.values())
        if not any(k in c for k in ("MATCH", "NONMATCHING", "DRIFT", "ERROR", "unattempted")):
            return f"not decompiled · {t / 1024:,.0f} KB"
        return f"{pct_of(c):.1f}% matched · {t / 1024:,.0f} KB"

    PANEL_HEAD, PANEL_PAD = 50, 10

    def panel_layout(key, width):
        blocks = list(panels[key].items())
        placed, h = pack_blocks(blocks, width - 2 * PANEL_PAD)
        return placed, PANEL_HEAD + h + PANEL_PAD

    def draw_panel(x, y, w, h, title, key, placed):
        a(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="url(#g-card)" stroke="#30363d"/>')
        text(x + w / 2, y + 22, _esc(title), size=15, fill="#f0f6fc", weight=600, anchor="middle")
        text(x + w / 2, y + 39, panel_summary(panels[key]), size=12, anchor="middle")
        for bx, by, bw, bh, label, c in placed:
            draw_block(x + PANEL_PAD + bx, y + PANEL_HEAD + by, bw, bh, label, c)

    # Game code across the width, then two columns of stacked panels; the last panel of the shorter column is
    # stretched so both columns end together
    GAP = 14
    inner = W - 2 * M
    laid = []   # (x, y, w, h, title, key, placed)
    y = 0
    if panels["game"]:
        placed, h = panel_layout("game", inner)
        laid.append([0, 0, inner, h, "Game code", "game", placed])
        y = h + GAP
    lower = [p for p in [("Frontend and menus", "fe"), ("Criterion engine library", "cg"), ("EA online SDK", "ea"),
                         ("RenderWare 3.6", "rw"), ("Original libraries and generated code", "lib")] if panels[p[1]]]

    def columns_for(assign, frac):
        x, ends, cols = 0, [], []
        for ci, f in enumerate((frac, 1 - frac)):
            wpx = round((inner - GAP) * f)
            cy, col = y, []
            for (title, key), c in zip(lower, assign):
                if c == ci:
                    placed, h = panel_layout(key, wpx)
                    col.append([x, cy, wpx, h, title, key, placed])
                    cy += h + GAP
            ends.append((cy - GAP if col else y - GAP, col))
            cols += col
            x += wpx + GAP
        return ends, cols
    # the most even two-column arrangement: each lower panel left or right (in this order), a few width splits
    best = None
    for mask in range(1 << len(lower)):
        assign = [(mask >> i) & 1 for i in range(len(lower))]
        if assign and assign[0] != 0 or 0 not in assign or 1 not in assign:
            continue
        for frac in (0.44, 0.48, 0.52, 0.56, 0.6):
            ends, cols = columns_for(assign, frac)
            hs = [e for e, _ in ends]
            score = (max(hs), max(hs) - min(hs))
            if best is None or score < best[0]:
                best = (score, ends, cols)
    ends, cols = (best[1], best[2]) if best else ([], [])
    laid += cols
    bottom = max(e for e, _ in ends) if ends else y - GAP
    for e, col in ends:
        if col:
            col[-1][3] += bottom - e
    body_h = bottom

    st = b.get("file_status")
    y_cards, card_h = 88, 100
    left = left_rows(st) if st else []
    y_file = y_cards + card_h + 16                          # the whole-file panel, when there is an inventory
    file_h = 138 + 22 * ((len(FILE_STATES) + 1) // 2) + 20 * len(left) if st else 0
    y_leg = y_file + file_h + 58 if st else y_cards + card_h + 26
    legend = [l for l in LEGEND if full_legend or totals_all.get(l[0])]
    leg_rows = (len(legend) + 3) // 4
    y_body = y_leg + leg_rows * 22 + 12
    H = y_body + body_h + 44
    a(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
      f'font-family="-apple-system, \'Segoe UI\', Helvetica, Arial, sans-serif" role="img">')
    whole = (f"; {percent(st['states']['done'] + st['states']['libdone'], st['size'])} of the whole game file finished" if st else "")
    a(f'<title>Burnout 3: Takedown decompilation progress: {100 * b["matched"] / nfunc:.1f}% of game functions, '
      f'{100 * mb / gb:.1f}% of game code matched{whole}</title>')
    a("<defs>" + "".join(defs) + "</defs>")
    a(f'<rect width="{W}" height="{H}" rx="12" fill="url(#g-bg)" stroke="#30363d"/>')
    text(M, 46, 'Burnout 3: Takedown <tspan fill="#9aa3ad" font-weight="400">Xbox decompilation progress</tspan>',
         size=22, fill="#f0f6fc", weight=700)
    text(W - M, 46, f"Updated {today}", anchor="end")
    if st:
        text(M, 68, _esc(goal(st)), size=12)
        cards, gap = steps(b, st), 12
    else:
        text(M, 68, "Goal: source that builds the original default.xbe byte for byte. Matched = identical in its harness "
                    "build; the full-link SHA-1 is the final proof.", size=12)
        cards = [("Game functions matched", b["matched"], nfunc, f"{b['matched']:,} of {nfunc:,}"),
                 ("Game code matched", mb, gb, f"{mb / 1024:,.0f} of {gb / 1024:,.0f} KB"),
                 ("Source files finished", tu_done, len(tus), f"{tu_done:,} of {len(tus):,}")]
        gap = 16
    cw = (W - 2 * M - (len(cards) - 1) * gap) / len(cards)
    for i, (lbl, n, d, sub) in enumerate(cards):
        cx = M + i * (cw + gap)
        a(f'<rect x="{cx:.1f}" y="{y_cards}" width="{cw:.1f}" height="{card_h}" rx="8" fill="url(#g-card)" stroke="#30363d"/>')
        text(cx + 14, y_cards + 26, lbl, size=12 if st else 13)
        text(cx + 14, y_cards + 60, percent(n, d), size=26 if st else 30, fill="#f0f6fc", weight=700)
        text(cx + cw - 14, y_cards + 60, sub, size=11 if st else 12, anchor="end")
        segs, bx, bw = 28 if st else 40, cx + 16, cw - 32
        sw = bw / segs
        on = int(segs * n / d) if d else 0
        a(f'<rect x="{bx - 2:.1f}" y="{y_cards + 72:.1f}" width="{bw + 4:.1f}" height="12" rx="3" fill="#0b0f14" stroke="#30363d"/>')
        for s in range(segs):
            fill = "url(#g-MATCH)" if s < on else "#1b2129"
            a(f'<rect x="{bx + s * sw + 0.5:.1f}" y="{y_cards + 74:.1f}" width="{sw - 1.2:.1f}" height="8" rx="1.2" fill="{fill}"/>')
    if st:
        size, colour = st["size"], {k: c for k, _l, c, _d in FILE_STATES}
        a(f'<rect x="{M}" y="{y_file}" width="{inner}" height="{file_h}" rx="8" fill="url(#g-card)" stroke="#30363d"/>')
        text(M + 16, y_file + 26, "The whole game file", size=15, fill="#f0f6fc", weight=600)
        text(M + inner - 16, y_file + 26, f"{size / 1024:,.0f} KB in default.xbe, checked {st['date']}", anchor="end")
        x, bw = M + 16, inner - 32
        for k, _l, c, _d in FILE_STATES:
            w = bw * st["states"].get(k, 0) / size
            if w:
                a(f'<rect x="{x:.1f}" y="{y_file + 40}" width="{max(w - 1, 0.8):.1f}" height="22" rx="2" fill="{c}"/>')
            x += w
        yy = y_file + 84
        for i, (k, lbl, c, desc) in enumerate(FILE_STATES):
            lx, ly = M + 16 + (i % 2) * (inner / 2 - 4), yy + (i // 2) * 22
            n = st["states"].get(k, 0)
            a(f'<rect x="{lx:.1f}" y="{ly - 10:.1f}" width="12" height="12" rx="2.5" fill="{c}"/>')
            text(lx + 18, ly, f'<tspan fill="#f0f6fc" font-weight="600">{percent(n, size)} {_esc(lbl)}</tspan> {_esc(desc)}', size=11)
        yy += 22 * ((len(FILE_STATES) + 1) // 2) + 12
        text(M + 16, yy, "What is left", size=13, fill="#f0f6fc", weight=600)
        for i, (what, n, k, todo) in enumerate(left):
            ly = yy + 22 + 20 * i
            a(f'<rect x="{M + 16}" y="{ly - 10:.1f}" width="12" height="12" rx="2.5" fill="{colour[k]}"/>')
            text(M + 34, ly, _esc(what), fill="#e6edf3", weight=600)
            text(M + 230, ly, f"{n / 1024:,.0f} KB" if n >= 10240 else f"{n / 1024:,.1f} KB", fill="#e6edf3", anchor="end")
            text(M + 250, ly, _esc(todo))
        text(M + 16, yy + 24 + 20 * len(left), note(st), size=11)
        text(M, y_leg - 26, f'Test 1 by area <tspan fill="#9aa3ad" font-weight="400" font-size="12">each function compiled on its own; '
             'addresses are not compared</tspan>', size=15, fill="#f0f6fc", weight=600)
    for i, (k, lbl, desc) in enumerate(legend):
        lx = M + (i % 4) * ((W - 2 * M) / 4)
        ly = y_leg + (i // 4) * 22
        a(f'<rect x="{lx:.1f}" y="{ly - 10:.1f}" width="12" height="12" rx="2.5" fill="url(#g-{k})"/>')
        text(lx + 18, ly, f'<tspan fill="#f0f6fc" font-weight="600">{_esc(lbl)}</tspan> {_esc(desc)}', size=12)
    for x, y0, wpx, h, title, key, placed in laid:
        draw_panel(M + x, y_body + y0, wpx, h, title, key, placed)
    text(M, H - 20, "One square is 1 KB of code, sorted inside a block: matched, not matched, not started. "
                    "A block's percentage is its matched share.", size=11.5)
    a("</svg>")
    return "\n".join(out)


def subsystems(b):
    rows = {}
    for va, sz in b["game"].items():
        tu = b["tu_of"].get(va)
        key = tu.split("/")[0] if tu and "/" in tu else ("(root)" if tu else "(unattempted)")
        r = rows.setdefault(key, dict(name=key, funcs=0, matched=0, bytes=0, mbytes=0))
        r["funcs"] += 1
        r["bytes"] += sz
        if b["status"][va] == "MATCH":
            r["matched"] += 1
            r["mbytes"] += sz
    return sorted(rows.values(), key=lambda r: -r["bytes"])


PAGE = r"""<!doctype html><html lang="en"><head><meta charset="utf-8"><title>B3 decomp progress map</title>
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
:root{--bg:#fff;--fg:#1f2328;--mut:#656d76;--card:#f6f8fa;--line:#d0d7de;__LIGHT__}
@media(prefers-color-scheme:dark){:root{--bg:#0d1117;--fg:#e6edf3;--mut:#8b949e;--card:#161b22;--line:#30363d;__DARK__}}
body{margin:0;padding:20px;background:var(--bg);color:var(--fg);font:14px/1.4 Segoe UI,Helvetica,Arial,sans-serif}
h1{font-size:18px;margin:0 0 4px}.mut{color:var(--mut)}.big{font-size:40px;font-weight:700;color:var(--MATCH)}
#legend{display:flex;flex-wrap:wrap;gap:6px 18px;margin:12px 0}.sw{display:inline-block;width:11px;height:11px;border-radius:2px;margin-right:6px}
canvas{display:block;background:var(--card);border:1px solid var(--line);max-width:100%}
#tip{position:fixed;pointer-events:none;background:var(--card);border:1px solid var(--line);padding:6px 9px;border-radius:6px;font:12px Consolas,monospace;display:none;white-space:pre;z-index:9}
table{border-collapse:collapse;margin-top:18px}th,td{padding:3px 12px;border-bottom:1px solid var(--line);text-align:right}th:first-child,td:first-child{text-align:left}
.bar{display:inline-block;height:8px;background:var(--MATCH);vertical-align:middle;margin-left:6px}
</style></head><body>
<h1>Burnout 3: Takedown (Xbox) matching decompilation</h1>
<div class="mut" id="sub"></div>
<div id="file">__FILE__</div>
<script>if(self!==top)document.getElementById('file').remove()</script>
<div class="big" id="pct"></div><div class="mut">of game code bytes matched, each function compiled on its own (addresses are not compared)</div>
<div id="legend"></div>
<canvas id="map"></canvas>
<div id="tip"></div>
<table id="tbl"></table>
<script>
const D=__DATA__;
const dark=()=>matchMedia('(prefers-color-scheme:dark)').matches;
const col=k=>getComputedStyle(document.documentElement).getPropertyValue('--'+k).trim();
const hex=n=>'0x'+n.toString(16).toUpperCase().padStart(6,'0');
document.getElementById('sub').textContent=D.matched.toLocaleString()+' / '+D.nfunc.toLocaleString()+' functions matched | '+D.mb.toLocaleString()+' / '+D.gb.toLocaleString()+' bytes | '+D.date;
document.getElementById('pct').textContent=(100*D.mb/D.gb).toFixed(2)+'%';
document.getElementById('legend').innerHTML=D.legend.map(l=>'<span><i class="sw" style="background:var(--'+l[0]+')"></i>'+l[1]+' <span class="mut">'+l[2].toLocaleString()+' KB</span></span>').join('');
const ROW=D.row,ROW0=D.row0,NR=D.nrows,rh=12,lm=64,mw=1024;
const cv=document.getElementById('map'),ctx=cv.getContext('2d');cv.width=lm+mw+8;cv.height=NR*rh+8;
// items: [start,end,statusKey,label,tu,name]
const items=D.items;const starts=items.map(i=>i[0]);
function draw(){ctx.clearRect(0,0,cv.width,cv.height);ctx.font='10px Consolas,monospace';ctx.fillStyle=col('mut');
 for(let r=0;r<NR;r+=4){ctx.fillText((ROW0+r*ROW).toString(16).toUpperCase().padStart(6,'0'),2,r*rh+rh-3)}
 for(const it of items){let s=it[0],e=it[1];const c=col(it[2]);ctx.fillStyle=c;
  while(s<e){const r=Math.floor((s-ROW0)/ROW),end=Math.min(e,ROW0+(r+1)*ROW);const x=lm+(s-ROW0-r*ROW)/ROW*mw;
   ctx.fillRect(x,r*rh+2,Math.max((end-s)/ROW*mw,0.7),rh-3);s=end}}}
draw();matchMedia('(prefers-color-scheme:dark)').addEventListener('change',draw);
const tip=document.getElementById('tip');
cv.addEventListener('mousemove',ev=>{const b=cv.getBoundingClientRect(),k=cv.width/b.width;
 const x=(ev.clientX-b.left)*k-lm,y=(ev.clientY-b.top)*k-2;const r=Math.floor(y/rh);
 if(x<0||x>=mw||r<0||r>=NR){tip.style.display='none';return}
 const a=ROW0+r*ROW+Math.floor(x/mw*ROW);let i=bisect(a)-1,hit=null;
 for(let j=i;j>=0&&j>i-3;j--){if(items[j][0]<=a&&a<items[j][1]){hit=items[j];break}}
 if(!hit){tip.textContent=hex(a)+'\n(padding / unmapped)';}
 else tip.textContent=hit[5]?hit[5]+'\n'+hex(hit[0])+'  size '+(hit[1]-hit[0])+'\n'+hit[4]:hex(hit[0])+'  size '+(hit[1]-hit[0])+'\n'+hit[4];
 if(hit&&hit[5]){}
 tip.textContent+=hit?'\n'+D.labels[hit[2]]:'';
 tip.style.display='block';tip.style.left=Math.min(ev.clientX+14,innerWidth-260)+'px';tip.style.top=(ev.clientY+14)+'px'});
cv.addEventListener('mouseleave',()=>tip.style.display='none');
function bisect(a){let lo=0,hi=starts.length;while(lo<hi){const m=(lo+hi)>>1;if(starts[m]<=a)lo=m+1;else hi=m}return lo}
document.getElementById('tbl').innerHTML='<tr><th>Subsystem (src/ dir)</th><th>Functions</th><th>Matched</th><th>Bytes</th><th>Matched bytes</th><th>%</th></tr>'+
 D.subs.map(s=>{const p=s.bytes?100*s.mbytes/s.bytes:0;return '<tr><td>'+s.name+'</td><td>'+s.funcs+'</td><td>'+s.matched+'</td><td>'+s.bytes.toLocaleString()+'</td><td>'+s.mbytes.toLocaleString()+'</td><td>'+p.toFixed(1)+'<span class="bar" style="width:'+Math.round(p*0.6)+'px"></span></td></tr>'}).join('');
</script></body></html>
"""


def file_section(b):
    """The four tests and the whole-file inventory as HTML, for the page's top; empty without an inventory."""
    st = b.get("file_status")
    if not st:
        return ""
    size, colour = st["size"], {k: c for k, _l, c, _d in FILE_STATES}

    def sw(k):
        return f'<i class="sw" style="background:{colour[k]}"></i>'
    out = [f"<p>{_esc(goal(st))}</p>",
           "<table><tr><th>Test</th><th>Passed</th><th>%</th></tr>"]
    out += [f"<tr><td>{_esc(t)}</td><td>{_esc(s)}</td><td>{percent(n, d)}</td></tr>" for t, n, d, s in steps(b, st)]
    out.append(f'</table><h1 style="margin-top:22px">The whole game file</h1><div class="mut">{size / 1024:,.0f} KB, checked {_esc(st["date"])}</div>'
               '<div style="display:flex;height:24px;max-width:1096px;margin:8px 0;gap:1px">'
               + "".join(f'<div title="{_esc(l)}" style="flex:{st["states"].get(k, 0)} 0 0;background:{c}"></div>' for k, l, c, _d in FILE_STATES)
               + "</div>")
    out += [f'<div>{sw(k)}<b>{percent(st["states"].get(k, 0), size)}</b> {_esc(l)} <span class="mut">{_esc(d)}</span></div>' for k, l, _c, d in FILE_STATES]
    out.append("<table><tr><th>What is left</th><th>KB</th><th style=\"text-align:left\">What has to happen</th></tr>")
    out += [f'<tr><td>{sw(k)}{_esc(w)}</td><td>{n / 1024:,.1f}</td><td style="text-align:left">{_esc(t)}</td></tr>' for w, n, k, t in left_rows(st)]
    out.append(f'</table><p class="mut">{note(st)}</p><h1 style="margin-top:26px">Test 1 by address</h1>')
    return "\n".join(out)


def html_page(b, today):
    t = totals(b)
    items = []
    for va in sorted(b["game"]):
        nm = b["names"].get(va) or b["fnames"].get(va, "")
        raw = b["raw"].get(va)
        items.append([va, va + b["game"][va], b["status"][va], b["tu_of"].get(va, "(none)") + (f"  [{raw}]" if raw and raw != "MATCH" else ""), nm])
    # name is item[5] for the tooltip, TU/info item[4]; reorder to [s,e,key,label,info,name]
    items = [[s, e, k, "", info, nm] for s, e, k, info, nm in items]
    rw = {r[0]: r for r in b.get("rw") or []}
    for va, sz, f, nm, state in rw.values():
        items.append([va, va + sz, state, "", f"RenderWare {f}", nm])
    for s, e, g, lib, obj in b["regions"]:
        if g == "rw" and rw and s >= GAME[1]:       # only what lies between its functions
            at = s
            for va in sorted(v for v in rw if s <= v < e) + [e]:
                if va > at:
                    items.append([at, va, g, "", "RenderWare: between functions", ""])
                at = max(at, va + (rw[va][1] if va in rw else 0))
        elif s >= GAME[1]:
            items.append([s, min(e, TEXT[1]), g, "", (lib + " " + obj).strip() or ALL[g][0], ""])
    items.sort()
    css_l = ";".join(f"--{k}:{l}" for k, _, _, l in STATUS + KINDS)
    css_d = ";".join(f"--{k}:{d}" for k, _, d, _ in STATUS + KINDS)
    data = dict(matched=b["matched"], nfunc=len(b["game"]), mb=b["mb"], gb=b["gb"], date=today, row=ROW, row0=ROW0,
                nrows=(TEXT[1] - ROW0 + ROW - 1) // ROW, items=items, subs=subsystems(b),
                labels={k: v[0] for k, v in ALL.items()},
                legend=[[k, ALL[k][0], round(t[k] / 1024)] for k in ALL])
    return (PAGE.replace("__LIGHT__", css_l).replace("__DARK__", css_d).replace("__FILE__", file_section(b))
            .replace("__DATA__", json.dumps(data, separators=(",", ":")).replace("</", "<\\/")))


HISTORY = os.path.join(ROOT, "docs", "progress-history")


def write_history(hist):
    """Write history.json and README.md (the timeline, newest first) from the history entries, oldest first.
    Entries with a "commit" key were rebuilt from that commit by tools/progressbackfill.py."""
    with open(os.path.join(HISTORY, "history.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(hist, f, indent=1)
        f.write("\n")
    lines = ["# Progress map history", "",
             "One copy of `docs/images/progress.svg` per change, written by `tools/progressmap.py` (run by "
             "`tools/progress.py`). Newest first; `history.json` has the totals. Entries marked *backfilled* "
             "predate the live history: `tools/progressbackfill.py` rebuilt them once, from the commit named, running "
             "the current harness on that commit's sources. They are kept, so there is no need to backfill again: "
             "`tools/progress.py` adds new maps, and `python tools/progressanim.py` turns all of them into "
             "build/progress/progress_history.gif and .mp4.", ""]
    for h in reversed(hist):
        pct = 100.0 * h["matched_bytes"] / h["game_bytes"] if h["game_bytes"] else 0.0
        tag = f" (backfilled, commit {h['commit']})" if h.get("commit") else ""
        lines += [f"## {h['time']}: {h['matched']:,} / {h['functions']:,} functions, "
                  f"{h['matched_bytes']:,} / {h['game_bytes']:,} bytes ({pct:.2f}%){tag}", "",
                  f"![{h['time']}]({h['svg']})", ""]
    with open(os.path.join(HISTORY, "README.md"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))


def keep_history(b, svg_text, today, quiet=False):
    """Copy the map to docs/progress-history/<YYYY-MM-DD_HHMMSS>.svg when it differs from the newest copy (the
    date in the header aside), log the totals in history.json and rewrite README.md (newest first)."""
    os.makedirs(HISTORY, exist_ok=True)
    jpath = os.path.join(HISTORY, "history.json")
    try:
        with open(jpath, encoding="utf-8") as f:
            hist = json.load(f)
    except (OSError, ValueError):
        hist = []
    if hist:
        try:
            with open(os.path.join(HISTORY, hist[-1]["svg"]), encoding="utf-8") as f:
                prev = f.read().replace(hist[-1]["date"], "")
        except OSError:
            prev = None
        if prev == svg_text.replace(today, ""):
            return None
    now = datetime.datetime.now()
    name = now.strftime("%Y-%m-%d_%H%M%S") + ".svg"
    with open(os.path.join(HISTORY, name), "w", encoding="utf-8", newline="\n") as f:
        f.write(svg_text)
    hist.append(dict(svg=name, date=today, time=now.strftime("%Y-%m-%d %H:%M:%S"), matched=b["matched"],
                     functions=len(b["game"]), matched_bytes=b["mb"], game_bytes=b["gb"]))
    write_history(hist)
    if not quiet:
        print(f"kept {os.path.relpath(os.path.join(HISTORY, name), ROOT)} (progress history)")
    return name


def generate(svg_path=None, html_path=None, quiet=False, style="blocks"):
    default_svg = not svg_path
    svg_path = svg_path or os.path.join(ROOT, "docs", "images", "progress.svg")
    html_path = html_path or os.path.join(ROOT, "build", "progress", "progress_map.html")
    b = build()
    b["rw"] = rwstatus.load()
    b["file_status"] = load_file_status()       # not for replayed or backfilled maps: it speaks of the present only
    today = datetime.date.today().isoformat()
    svg_text = svg(b, today, style)
    for path, text in ((svg_path, svg_text), (html_path, html_page(b, today))):
        os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        if not quiet:
            print(f"wrote {os.path.relpath(path, ROOT)} ({os.path.getsize(path) / 1024:.0f} KB)")
    if default_svg:                     # only the real map; --svg elsewhere (tests, previews) keeps no history
        keep_history(b, svg_text, today, quiet)
        import readmestatus                 # the numbers in README.md follow the map
        readmestatus.main()
    return b


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--svg")
    ap.add_argument("--html")
    ap.add_argument("--style", choices=["blocks", "memmap"], default="blocks",
                    help="blocks (default): cards and per-area blocks of 1 KB squares; memmap: the .text address map")
    a = ap.parse_args(argv)
    generate(a.svg, a.html, style=a.style)


if __name__ == "__main__":
    main()
