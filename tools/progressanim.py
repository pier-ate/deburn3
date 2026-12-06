"""Animate the progress-map history (docs/progress-history/*.svg) into a GIF and, if ffmpeg is available, an MP4.

    python tools/progressanim.py [--seconds 60] [--gap-cap-min 20] [--min-ms 40] [--max-ms 0] [--hold-ms 3000] [--out build/progress]

The history is complete from the first commit: live maps (written by tools/progress.py) plus the maps that
tools/progressbackfill.py rebuilt once for the commits before the live history began. Just run progress.py as
usual, then this; there's no need to regenerate anything.

Each frame is one timestamped map, rendered to PNG with resvg (`pip install resvg-py`: a native SVG renderer, no
browser; cached in <out>/frames/). A frame
stays on screen for a time proportional to the wall-clock gap until the next map, with idle time skipped: a gap
longer than --gap-cap-min minutes counts as only that long (overnight pauses and breaks become one ordinary
step; over half the history's wall-clock time is in gaps of an hour or more). The result is scaled so the
animation lasts about --seconds, with every frame shown at least --min-ms (bursts of maps don't flash by) and,
if --max-ms is non-zero, at most --max-ms. The last frame is held for --hold-ms. Every frame gets its timestamp drawn in the bottom-right
corner. The MP4 uses the same timing (ffmpeg concat demuxer); ffmpeg comes from PATH or the imageio-ffmpeg package.
"""
import argparse
import datetime
import os
import shutil
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HIST = os.path.join(ROOT, "docs", "progress-history")
W, H = 820, 536


def stamp_of(name):
    return datetime.datetime.strptime(os.path.splitext(name)[0], "%Y-%m-%d_%H%M%S")


def render(svg, png):
    if os.path.exists(png) and os.path.getmtime(png) >= os.path.getmtime(svg):
        return
    import io
    import re
    import resvg_py
    head = open(svg, encoding="utf-8").read(400)
    m = re.search(r'width="(\d+)" height="(\d+)"', head)
    sw, sh = (int(m.group(1)), int(m.group(2))) if m else (W, H)
    if (sw, sh) == (W, H):
        data = resvg_py.svg_to_bytes(svg_path=svg, background="#0d1117", width=W, height=H)
        with open(png, "wb") as f:
            f.write(bytes(data))
        return
    # another layout (the block map since 2026-12-06): fitted into the frame, aspect kept, centred
    k = min(W / sw, H / sh)
    fw, fh = max(1, round(sw * k)), max(1, round(sh * k))
    img = Image.open(io.BytesIO(bytes(resvg_py.svg_to_bytes(svg_path=svg, background="#0d1117", width=fw, height=fh))))
    frame = Image.new("RGB", (W, H), "#0d1117")
    frame.paste(img.convert("RGB"), ((W - fw) // 2, (H - fh) // 2))
    frame.save(png)


def render_native(svg, png, width):
    """One SVG at its own aspect, `width` px wide (the height rounded to even for the MP4)."""
    if os.path.exists(png) and os.path.getmtime(png) >= os.path.getmtime(svg):
        return
    import io
    import re
    import resvg_py
    head = open(svg, encoding="utf-8").read(400)
    m = re.search(r'width="(\d+)" height="(\d+)"', head)
    sw, sh = int(m.group(1)), int(m.group(2))
    w = width - width % 2
    h = round(sh * w / sw)
    h -= h % 2
    img = Image.open(io.BytesIO(bytes(resvg_py.svg_to_bytes(svg_path=svg, background="#0d1117", width=w, height=h))))
    img = img.convert("RGB")
    img.crop((0, 0, img.width - img.width % 2, img.height - img.height % 2)).save(png)   # resvg may round up


def ffmpeg_exe():
    exe = shutil.which("ffmpeg")
    if exe:
        return exe
    try:
        import imageio_ffmpeg
        return imageio_ffmpeg.get_ffmpeg_exe()
    except ImportError:
        return None


def durations(stamps, seconds, gap_cap_s, min_ms, max_ms, hold_ms):
    gaps = [min((b - a).total_seconds(), gap_cap_s) for a, b in zip(stamps, stamps[1:])]
    clamp = lambda v: max(v, min_ms) if not max_ms else min(max(v, min_ms), max_ms)
    lo, hi = 1e-9, 1e3                   # ms of animation per second of (capped) real time, found by bisection
    for _ in range(60):
        k = (lo + hi) / 2
        total = sum(clamp(g * k) for g in gaps)
        lo, hi = (k, hi) if total < seconds * 1000 else (lo, k)
    k = (lo + hi) / 2
    return [int(round(clamp(g * k))) for g in gaps] + [hold_ms]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--seconds", type=float, default=60)
    ap.add_argument("--gap-cap-min", type=float, default=20)
    ap.add_argument("--min-ms", type=int, default=40)
    ap.add_argument("--max-ms", type=int, default=0)
    ap.add_argument("--hold-ms", type=int, default=3000)
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "progress"))
    ap.add_argument("--dir", help="animate the SVGs of this folder at their own aspect instead of docs/progress-history "
                                  "(e.g. build/progress/blocks_history from tools/progressreplay.py); --out is then the "
                                  "output name without extension: <out>.gif, <out>.mp4, scratch frames in <out>_work/")
    ap.add_argument("--width", type=int, default=600, help="frame width in px with --dir (default 600)")
    a = ap.parse_args()

    try:
        import resvg_py  # noqa: F401
    except ImportError:
        sys.exit("needs resvg: pip install resvg-py")
    src = a.dir or HIST
    names = sorted(n for n in os.listdir(src) if n.endswith(".svg"))
    if a.dir:                               # block-map frames: native aspect, the output name from --out
        base = os.path.abspath(a.out)
        a.out = base + "_work"
    stamps = [stamp_of(n) for n in names]
    fdir = os.path.join(a.out, "frames")
    os.makedirs(fdir, exist_ok=True)

    try:
        font = ImageFont.truetype("segoeui.ttf", 13)
    except OSError:
        font = ImageFont.load_default()
    frames = []
    for i, n in enumerate(names):
        png = os.path.join(fdir, n[:-4] + ".png")
        if a.dir:
            render_native(os.path.join(src, n), png, a.width)
            im = Image.open(png).convert("RGB")
        else:
            render(os.path.join(src, n), png)
            im = Image.open(png).convert("RGB").crop((0, 0, W, H))
        fw, fh = im.size
        d = ImageDraw.Draw(im)
        label = stamps[i].strftime("%Y-%m-%d %H:%M")
        tw = d.textlength(label, font=font)
        d.text((fw - tw - 16, fh - 24), label, fill=(139, 148, 158), font=font)
        frames.append(im)
        if (i + 1) % 50 == 0:
            print("rendered %d/%d" % (i + 1, len(names)), flush=True)

    ms = durations(stamps, a.seconds, a.gap_cap_min * 60, a.min_ms, a.max_ms, a.hold_ms)
    print("frame times: min %d ms, max %d ms (gaps capped at %g min)" % (min(ms[:-1]), max(ms[:-1]), a.gap_cap_min))
    gif = base + ".gif" if a.dir else os.path.join(a.out, "progress_history.gif")
    pal = [f.quantize(colors=128, method=Image.Quantize.MEDIANCUT) for f in frames]
    pal[0].save(gif, save_all=True, append_images=pal[1:], duration=ms, loop=0, optimize=True)
    print("%s: %d frames, %.1f s, %d KB" % (gif, len(frames), sum(ms) / 1000, os.path.getsize(gif) // 1024))

    exe = ffmpeg_exe()
    if not exe:
        print("no ffmpeg (PATH or `pip install imageio-ffmpeg`): MP4 skipped")
        return
    stamped = os.path.join(a.out, "frames_stamped")
    os.makedirs(stamped, exist_ok=True)
    lst = os.path.join(a.out, "frames.txt")
    with open(lst, "w", encoding="utf-8") as f:
        for i, (im, d) in enumerate(zip(frames, ms)):
            p = os.path.join(stamped, "%04d.png" % i)
            im.save(p)
            f.write("file '%s'\nduration %.3f\n" % (p.replace("\\", "/"), d / 1000))
        f.write("file '%s'\n" % p.replace("\\", "/"))     # concat demuxer: the last duration needs a trailing entry
    mp4 = base + ".mp4" if a.dir else os.path.join(a.out, "progress_history.mp4")
    r = subprocess.run([exe, "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", lst,
                        "-vf", "fps=30,format=yuv420p", "-c:v", "libx264", "-crf", "20",
                        "-t", "%.3f" % (sum(ms) / 1000), mp4],      # the trailing concat entry would add one more hold
                       capture_output=True, text=True, timeout=600)
    if r.returncode:
        print("ffmpeg failed:", r.stderr[-500:])
    else:
        print("%s: %d KB" % (mp4, os.path.getsize(mp4) // 1024))


if __name__ == "__main__":
    main()
