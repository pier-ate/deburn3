"""Convert screenshot PNGs to JPEG (quality 85) in place and delete the PNGs, to keep disk use down.

usage: python tools/shrinkshots.py [DIR ...]       # default: build/xemurun build/smoke build/macros build/agent_*
       python tools/shrinkshots.py --dry-run

xemurun.py saves JPEGs itself since 2026-10-11; this is for older runs. Golden thumbnails (tools/smoke_golden) are
small and compared pixel-wise, so they are never touched. Tools that look shots up by name accept .png or .jpg.
"""
import glob
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT = ["build/xemurun", "build/smoke", "build/macros"] + \
    sorted(os.path.relpath(p, ROOT) for p in glob.glob(os.path.join(ROOT, "build", "agent_*")))


def main():
    args = [x for x in sys.argv[1:] if x != "--dry-run"]
    dry = "--dry-run" in sys.argv
    n = saved = 0
    for d in args or DEFAULT:
        for dp, _, files in os.walk(os.path.join(ROOT, d)):
            if "smoke_golden" in dp:
                continue
            for f in files:
                if not f.lower().endswith(".png"):
                    continue
                p = os.path.join(dp, f)
                j = p[:-4] + ".jpg"
                before = os.path.getsize(p)
                if dry:
                    n += 1
                    saved += before
                    continue
                try:
                    Image.open(p).convert("RGB").save(j, quality=85)
                except Exception as e:  # noqa: BLE001 - keep the PNG if it cannot be read
                    print(f"skip {p}: {e}")
                    continue
                os.utime(j, (os.path.getatime(p), os.path.getmtime(p)))
                saved += before - os.path.getsize(j)
                os.remove(p)
                n += 1
    print(f"{'would convert' if dry else 'converted'} {n} PNGs; {saved / 2**30:.2f} GiB "
          f"{'in PNGs' if dry else 'freed'}")


if __name__ == "__main__":
    main()
