"""Play the MVP build (or the original game) in xemu, by hand. See docs/PLAYING.md.

usage: python tools/play.py                    # the newest MVP link under build/ that passed a smoke test
       python tools/play.py --link build/mvp_96
       python tools/play.py --original         # the retail game, for comparison
       python tools/play.py --mute             # no sound
       python tools/play.py --fresh-save       # start from the pinned test save instead of your own play save

The MVP build still has a few hundred functions that are not written yet ("traps"). xemu runs under its GDB stub
and tools/xemurun.py steps over each trap the first time it is hit, then patches it to return straight away, so
play runs at full speed after a few seconds; a feature that depends on a trap simply does nothing. Close the xemu
window (or press Ctrl-C here) to stop; the run log and any fault are in build/xemurun/runs/<timestamp>_.../run.log.

Your progress is kept in C:/Tools/xemu/hdd_play.qcow2 (made from the pinned test save on first use), separate from
the copies the automated runs use. Uses GDB port 1250 and its own disc image (C:/Tools/b3_mvp_play.xiso, a 7.4 GB
copy made once), so it never clashes with the agents' or smoke tests' emulator runs.
"""
import argparse
import glob
import json
import os
import shutil
import sys

sys.path.insert(0, os.path.dirname(__file__))
import xemurun  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG_ISO = "C:/Tools/b3.xiso"
PLAY_ISO = "C:/Tools/b3_mvp_play.xiso"
BASE_HDD = "C:/Tools/xemu/hdd_macro_base.qcow2"      # the pinned save every automated run starts from
PLAY_HDD = "C:/Tools/xemu/hdd_play.qcow2"
PORT = 1250


def sha1(path):
    import hashlib
    return hashlib.sha1(open(path, "rb").read()).hexdigest()


def newest_link():
    """The newest build/mvp_* whose current default.xbe passed a smoke test (build/smoke/*/report.json), so a
    half-finished link an agent is still working on is never picked; falls back to the newest link."""
    links = [d for d in glob.glob(os.path.join(ROOT, "build", "mvp_*"))
             if os.path.isfile(os.path.join(d, "default.xbe")) and os.path.isfile(os.path.join(d, "default.map"))]
    if not links:
        raise SystemExit("no MVP link in build/ - make one with: python tools/mvplink.py --out build/mvp_play")
    passed = set()
    for f in glob.glob(os.path.join(ROOT, "build", "smoke", "*", "report.json")):
        try:
            r = json.load(open(f))
        except (OSError, ValueError):
            continue
        if r.get("verdict") == "PASS" and r.get("xbe_sha1"):
            passed.add(r["xbe_sha1"])
    good = [d for d in links if sha1(os.path.join(d, "default.xbe")) in passed]
    if not good:
        print("warning: no link has a passing smoke test; using the newest link", flush=True)
        good = links
    return max(good, key=lambda d: os.path.getmtime(os.path.join(d, "default.xbe")))


def start_watch(a):
    """--watch/--watch-file/--sheet -> xemurun's --mem-watch options; checks the specs now (an error before xemu
    starts, not after) and opens the live table in a console window of its own, to keep beside xemu."""
    import subprocess
    import memwatch
    if a.sheet and not a.original:
        print("warning: the question sheet's addresses are the retail game's; use --original with --sheet", flush=True)
    if a.original:          # a bad spec stops here, before the viewer opens (an MVP build's map names: xemurun checks)
        memwatch.parse_watches(a.watch, a.watch_file, a.sheet, a.base)
    opts = [x for s in a.watch for x in ("--mem-watch", s)] + \
           [x for f in a.watch_file for x in ("--mem-watch-file", f)] + ["--mem-watch-hz", str(a.watch_hz)]
    if a.sheet:
        opts += ["--mem-watch-sheet", a.sheet]
    if a.base:
        opts += ["--mem-watch-base", a.base]
    live = memwatch.live_path(PORT)
    if os.path.exists(live):
        os.remove(live)                         # the viewer then waits for this session's first sample
    if not a.no_viewer:
        subprocess.Popen([sys.executable, os.path.join(ROOT, "tools", "memwatch.py"), "view", "--port", str(PORT)],
                         creationflags=getattr(subprocess, "CREATE_NEW_CONSOLE", 0), cwd=ROOT)
        print("memory watch: the live table opens in its own window", flush=True)
    return opts


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--link", help="MVP link dir (default: the newest build/mvp_*)")
    ap.add_argument("--original", action="store_true", help="play the retail game instead")
    ap.add_argument("--mute", action="store_true")
    ap.add_argument("--keyboard", action="store_true",
                    help="play with the keyboard (Return=START, arrows=d-pad, A/B/X/Y, O=accelerate, W=brake, "
                         "Backspace=BACK); default: xemu's own input settings (a connected controller)")
    ap.add_argument("--fresh-save", action="store_true", help="reset the play save to the pinned test save first")
    ap.add_argument("--hours", type=float, default=4, help="stop the session after this long (default 4)")
    w = ap.add_argument_group("watching memory (tools/memwatch.py; docs/PLAYING.md 'Watching memory while you play')")
    w.add_argument("--watch", action="append", default=[], metavar="SPEC",
                   help="watch guest memory live: ADDR[:TYPE[:LABEL]], e.g. 0x54FFA0+0x8E4:byte:mapState, "
                        "*0x4D532C+0xC (pointer), +0x8E4:byte (with --base or --sheet). Repeatable")
    w.add_argument("--watch-file", action="append", default=[], metavar="FILE", help="watch specs from a file")
    w.add_argument("--sheet", metavar="SECTION",
                   help="watch the *xemu* addresses of one section of docs/research/frontend-widgets-questions.md "
                        "(its number or class, e.g. 1 or AB4D0; 'base' for the base-class section)")
    w.add_argument("--base", metavar="ADDR", help="object address that '+0xN' watch specs are relative to")
    w.add_argument("--watch-hz", type=float, default=4.0, help="samples per second (default 4)")
    w.add_argument("--no-viewer", action="store_true",
                   help="don't open the live table window (run python tools/memwatch.py view yourself)")
    a = ap.parse_args()

    if a.fresh_save or not os.path.exists(PLAY_HDD):
        shutil.copyfile(BASE_HDD, PLAY_HDD)
        print(f"play save: fresh copy of {BASE_HDD}")
    common = ["--port", str(PORT), "--timeout", str(int(a.hours * 3600)), "--stops", "100000000",
              "--sample", "60", "--hdd", PLAY_HDD, "--keep-hdd", PLAY_HDD]
    if not a.mute:
        common.append("--audio")
    if a.keyboard:
        common.append("--keyboard")
    if a.watch or a.watch_file or a.sheet:
        common += start_watch(a)

    if a.original:
        print("starting the original game; close the xemu window to stop", flush=True)
        return xemurun.run([ORIG_ISO] + common)

    link = os.path.abspath(a.link) if a.link else newest_link()
    print(f"starting the MVP build from {os.path.relpath(link, ROOT)}; close the xemu window to stop", flush=True)
    return xemurun.run([os.path.join(link, "default.xbe"), "--xiso", PLAY_ISO,
                        "--map", os.path.join(link, "default.map"), "--exe", os.path.join(link, "default.exe"),
                        "--traps", os.path.join(link, "traps.csv"),
                        "--skip-traps", "--silence-traps", "1", "--max-skips", "100000000",
                        "--continue-faults"] + common)


if __name__ == "__main__":
    sys.exit(main())
