"""Screenshot housekeeping for xemurun runs, and the milestone gallery.

xemurun saves each run under build/xemurun/runs/<YYYYMMDD_HHMMSS>_<xiso stem>/ (run.log, meta.json, NN.png). It drops
black frames and frames identical to the previous one as it captures them (classify() below).

    python tools/shots.py prune [--dry-run]       # delete black frames and exact repeats in build/xemurun
    python tools/shots.py sort [--dry-run]        # move legacy flat files (HHMMSS_NN.png, run_HHMMSS.log) into runs/
    python tools/shots.py keep PNG [PNG...] --caption "..." [--tag round24]   # copy into the gallery, add to its index
    python tools/shots.py harvest [--dry-run]     # backfill the gallery from shots named in agent check-in files
    python tools/shots.py index                   # rebuild gallery/index.html from gallery/index.json

The gallery (gallery/ in the repo root) is the visual history of the MVP: one entry per screenshot worth keeping, with a
date, a tag and a caption. It is not tracked by git (game imagery stays out of the repo, like the other game data).
"""
import argparse
import datetime
import glob
import hashlib
import html
import json
import os
import re
import shutil
import struct
import sys
import time
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUTDIR = os.path.join(ROOT, "build", "xemurun")
RUNS = os.path.join(OUTDIR, "runs")
GALLERY = os.path.join(ROOT, "gallery")
TOP = 60            # rows skipped at the top: the xemu title bar and (sometimes) its menu bar
DARK = bytes(range(0, 25))
RECENT = 600        # files younger than this (seconds) are left alone: a run may still be writing them


def _pixels(path):
    """(width, height, bpp, raw scanlines) of a non-interlaced 8-bit PNG, or None if it is some other kind."""
    try:
        data = open(path, "rb").read()
    except OSError:
        return None
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        return None
    pos, idat, hdr = 8, [], None
    while pos + 8 <= len(data):
        n, kind = struct.unpack_from(">I4s", data, pos)
        body = data[pos + 8:pos + 8 + n]
        if kind == b"IHDR":
            hdr = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat.append(body)
        pos += 12 + n
    if not hdr or hdr[2] != 8 or hdr[3] not in (2, 6) or hdr[6] != 0:
        return None
    try:
        raw = zlib.decompress(b"".join(idat))
    except zlib.error:
        return None
    return hdr[0], hdr[1], 3 if hdr[3] == 2 else 4, raw


def classify(path):
    """('black' | 'frame' | 'unknown', content hash or None). The window chrome at the top is ignored."""
    px = _pixels(path)
    if not px:
        return "unknown", None
    w, h, bpp, raw = px
    stride = w * bpp + 1
    if h <= TOP or len(raw) < stride * h:
        return "unknown", None
    body = raw[TOP * stride:h * stride]
    digest = hashlib.sha1(body).hexdigest()
    if any(raw[y * stride] for y in range(TOP, h, max(1, h // 16))):
        return "unknown", digest     # filtered scanlines (not xemurun's writer): no cheap brightness test
    bright = len(body.translate(None, DARK))
    return ("black" if bright * 10000 < len(body) else "frame"), digest


def _old_enough(path):
    return time.time() - os.path.getmtime(path) > RECENT


def _all_pngs():
    return sorted(p for ext in ("png", "jpg") for p in glob.glob(os.path.join(OUTDIR, "*." + ext)) +
                  glob.glob(os.path.join(RUNS, "*", "*." + ext)))


def _group(path):
    """Run key of a screenshot: its run directory, or the HHMMSS stem of a legacy flat name."""
    d = os.path.dirname(path)
    if os.path.normcase(d) != os.path.normcase(OUTDIR):
        return d
    m = re.match(r"(\d{6})_", os.path.basename(path))
    return m.group(1) if m else path


def cmd_prune(a):
    pngs = [p for p in _all_pngs() if _old_enough(p)]
    prev = {}
    black = dup = kept = 0
    freed = 0
    for i, p in enumerate(pngs):
        kind, digest = classify(p)
        g = _group(p)
        drop = kind == "black" or (digest is not None and prev.get(g) == digest)
        if kind == "black":
            black += 1
        elif drop:
            dup += 1
        else:
            kept += 1
            prev[g] = digest
        if drop:
            freed += os.path.getsize(p)
            if not a.dry_run:
                os.remove(p)
        if (i + 1) % 500 == 0:
            print(f"  {i + 1}/{len(pngs)} ...", flush=True)
    verb = "would delete" if a.dry_run else "deleted"
    print(f"{len(pngs)} screenshots checked: {verb} {black} black + {dup} repeats ({freed / 2**30:.2f} GiB); kept {kept}")


def cmd_sort(a):
    """Legacy names carry only HH:MM:SS; the date comes from the log's (or first shot's) modification time."""
    stems = {}
    for p in glob.glob(os.path.join(OUTDIR, "*.png")) + glob.glob(os.path.join(OUTDIR, "run_*.log")):
        m = re.match(r"(?:run_)?(\d{6})(?:_(\d+))?\.(png|log)$", os.path.basename(p))
        if m and _old_enough(p):
            stems.setdefault(m.group(1), []).append(p)
    moved = 0
    for stem, files in sorted(stems.items()):
        log = next((f for f in files if f.endswith(".log")), None)
        t = os.path.getmtime(log or min(files, key=os.path.getmtime))
        day = datetime.datetime.fromtimestamp(t)
        # a run that crossed midnight: its HHMMSS is later than the log's time of day, so it started the day before
        if stem > day.strftime("%H%M%S"):
            day -= datetime.timedelta(days=1)
        dest = os.path.join(RUNS, f"{day:%Y%m%d}_{stem}_legacy")
        for f in files:
            base = os.path.basename(f)
            new = "run.log" if base.endswith(".log") else base.split("_", 1)[1]
            moved += 1
            if not a.dry_run:
                os.makedirs(dest, exist_ok=True)
                shutil.move(f, os.path.join(dest, new))
    print(f"{'would move' if a.dry_run else 'moved'} {moved} files into {len(stems)} run directories under {RUNS}")


def _load_index():
    path = os.path.join(GALLERY, "index.json")
    return json.load(open(path, encoding="utf-8")) if os.path.exists(path) else []


def _save_index(entries):
    os.makedirs(GALLERY, exist_ok=True)
    entries.sort(key=lambda e: (e["when"], e["file"]))
    json.dump(entries, open(os.path.join(GALLERY, "index.json"), "w", encoding="utf-8"), indent=1)
    write_html(entries)


def _slug(s, n=40):
    return re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-")[:n].strip("-") or "shot"


def add(src, caption, tag="", when=None, source=None, entries=None):
    """Copy one screenshot into the gallery (once per content hash). Returns the entry or None if already there."""
    own = entries is None
    entries = _load_index() if own else entries
    digest = hashlib.sha1(open(src, "rb").read()).hexdigest()
    if any(e.get("sha1") == digest for e in entries):
        return None
    when = when or datetime.datetime.fromtimestamp(os.path.getmtime(src)).strftime("%Y-%m-%d %H:%M")
    name = f"{when[:10]}_{when[11:13]}{when[14:16]}_{_slug(tag, 16) + '_' if tag else ''}{_slug(caption)}.png"
    while any(e["file"] == name for e in entries):
        name = name[:-4] + "_b.png"
    os.makedirs(GALLERY, exist_ok=True)
    shutil.copyfile(src, os.path.join(GALLERY, name))
    e = {"file": name, "when": when, "tag": tag, "caption": caption, "sha1": digest,
         "source": source or os.path.relpath(src, ROOT).replace("\\", "/")}
    entries.append(e)
    if own:
        _save_index(entries)
    return e


def cmd_keep(a):
    entries = _load_index()
    for p in a.png:
        e = add(p, a.caption, a.tag, entries=entries)
        print(f"{p}: {'kept as gallery/' + e['file'] if e else 'already in the gallery'}")
    _save_index(entries)


def _find_shot(name, near):
    """A screenshot by its legacy basename (HHMMSS_NN.png), wherever sort put it; the closest in time to `near`."""
    m = re.match(r"(\d{6})_(\d+)\.png$", name)
    cands = glob.glob(os.path.join(OUTDIR, name))
    if m:
        cands += glob.glob(os.path.join(RUNS, f"*_{m.group(1)}_legacy", f"{m.group(2)}.png"))
    cands = [c for c in cands if os.path.exists(c)]
    if not cands:
        return None
    return min(cands, key=lambda c: abs(os.path.getmtime(c) - near))


def cmd_harvest(a):
    """Every screenshot a check-in POST line names becomes a gallery entry captioned with that line."""
    entries = _load_index()
    added = missing = 0
    for ck in sorted(glob.glob(os.path.join(ROOT, "build", "agent_*", "checkins.txt"))):
        tag = os.path.basename(os.path.dirname(ck)).replace("agent_", "")
        text = open(ck, encoding="utf-8", errors="replace").read()
        # one block per check-in: a line starting with '[' opens it
        blocks = re.split(r"\n(?=\[)", text)
        day = None
        for b in blocks:
            hm = re.match(r"\[(\d{4}-\d{2}-\d{2}) (\d{2}:\d{2})", b)
            if hm:
                day = hm.group(1)
            if "POST" not in b[:80] or not day:
                continue
            when = f"{day} {hm.group(2)}" if hm else f"{day} 00:00"
            near = time.mktime(time.strptime(when, "%Y-%m-%d %H:%M"))
            caption = re.sub(r"\s+", " ", re.sub(r"^\[[^\]]*\]\s*", "", b)).strip()
            for name in dict.fromkeys(re.findall(r"(\d{6}_\d+)(?:\.png)?\b", b)):
                src = _find_shot(name + ".png", near)
                if not src:
                    missing += 1
                    continue
                if a.dry_run:
                    print(f"{tag} {when} {name}: {caption[:100]}")
                    added += 1
                elif add(src, caption, tag, when, entries=entries):
                    added += 1
    if not a.dry_run:
        _save_index(entries)
    print(f"{'would add' if a.dry_run else 'added'} {added} screenshots; {missing} named shots no longer exist")


def write_html(entries):
    rows = []
    for e in sorted(entries, key=lambda e: (e["when"], e["file"]), reverse=True):
        rows.append(f'<figure><a href="{html.escape(e["file"])}"><img loading="lazy" src="{html.escape(e["file"])}"></a>'
                    f'<figcaption><b>{html.escape(e["when"])}</b> <i>{html.escape(e["tag"])}</i><br>'
                    f'{html.escape(e["caption"])}</figcaption></figure>')
    page = ("<!doctype html><meta charset=utf-8><title>MVP gallery</title><style>"
            "body{font:14px system-ui;margin:16px;background:#111;color:#ddd}"
            "main{display:grid;grid-template-columns:repeat(auto-fill,minmax(360px,1fr));gap:16px}"
            "figure{margin:0;background:#1b1b1b;padding:8px;border-radius:6px}img{width:100%;display:block}"
            "figcaption{margin-top:6px;line-height:1.35}i{color:#8ab}</style>"
            f"<h1>Burnout 3 MVP gallery ({len(entries)})</h1><main>{''.join(rows)}</main>")
    open(os.path.join(GALLERY, "index.html"), "w", encoding="utf-8").write(page)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for n in ("prune", "sort", "harvest"):
        sub.add_parser(n).add_argument("--dry-run", action="store_true")
    k = sub.add_parser("keep")
    k.add_argument("png", nargs="+")
    k.add_argument("--caption", required=True)
    k.add_argument("--tag", default="")
    sub.add_parser("index")
    a = ap.parse_args()
    if a.cmd == "index":
        os.makedirs(GALLERY, exist_ok=True)
        write_html(_load_index())
        return
    {"prune": cmd_prune, "sort": cmd_sort, "keep": cmd_keep, "harvest": cmd_harvest}[a.cmd](a)


if __name__ == "__main__":
    sys.exit(main())
