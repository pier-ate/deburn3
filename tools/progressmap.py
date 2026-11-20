"""Progress dashboard: a memory map of .text coloured by decompilation status.

  python tools/progressmap.py [--svg docs/images/progress.svg] [--html build/progress/progress_map.html]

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
GAME = (0x11000, 0x1CF05E)  # keep in sync with tools/progress.py
TEXT = (0x11000, 0x2CC200)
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
        nf = set()
        nfp = os.path.join(ROOT, "config", "not_functions.txt")
        if os.path.exists(nfp):
            for line in open(nfp, encoding="utf-8"):
                if line.strip() and not line.startswith("#"):
                    nf.add(int(line.split()[0], 16))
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
    d, game, fnames, names = load_data(d, nf)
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
    return dict(d=d, game=game, fnames=fnames, names=names, status=status, tu_of=tu_of, raw=raw,
                regions=regions, segs=segs, matched=matched, mb=mb, gb=gb)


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


def svg(b, today):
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
<div class="big" id="pct"></div><div class="mut">of game code bytes matched in the harness</div>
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


def html_page(b, today):
    t = totals(b)
    items = []
    for va in sorted(b["game"]):
        nm = b["names"].get(va) or b["fnames"].get(va, "")
        raw = b["raw"].get(va)
        items.append([va, va + b["game"][va], b["status"][va], b["tu_of"].get(va, "(none)") + (f"  [{raw}]" if raw and raw != "MATCH" else ""), nm])
    # name is item[5] for the tooltip, TU/info item[4]; reorder to [s,e,key,label,info,name]
    items = [[s, e, k, "", info, nm] for s, e, k, info, nm in items]
    for s, e, g, lib, obj in b["regions"]:
        if s >= GAME[1]:
            items.append([s, min(e, TEXT[1]), g, "", (lib + " " + obj).strip() or ALL[g][0], ""])
    items.sort()
    css_l = ";".join(f"--{k}:{l}" for k, _, _, l in STATUS + KINDS)
    css_d = ";".join(f"--{k}:{d}" for k, _, d, _ in STATUS + KINDS)
    data = dict(matched=b["matched"], nfunc=len(b["game"]), mb=b["mb"], gb=b["gb"], date=today, row=ROW, row0=ROW0,
                nrows=(TEXT[1] - ROW0 + ROW - 1) // ROW, items=items, subs=subsystems(b),
                labels={k: v[0] for k, v in ALL.items()},
                legend=[[k, ALL[k][0], round(t[k] / 1024)] for k in ALL])
    return (PAGE.replace("__LIGHT__", css_l).replace("__DARK__", css_d)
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


def generate(svg_path=None, html_path=None, quiet=False):
    default_svg = not svg_path
    svg_path = svg_path or os.path.join(ROOT, "docs", "images", "progress.svg")
    html_path = html_path or os.path.join(ROOT, "build", "progress", "progress_map.html")
    b = build()
    today = datetime.date.today().isoformat()
    svg_text = svg(b, today)
    for path, text in ((svg_path, svg_text), (html_path, html_page(b, today))):
        os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        if not quiet:
            print(f"wrote {os.path.relpath(path, ROOT)} ({os.path.getsize(path) / 1024:.0f} KB)")
    if default_svg:                     # only the real map; --svg elsewhere (tests, previews) keeps no history
        keep_history(b, svg_text, today, quiet)
    return b


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--svg")
    ap.add_argument("--html")
    a = ap.parse_args(argv)
    generate(a.svg, a.html)


if __name__ == "__main__":
    main()
