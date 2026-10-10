"""Record a human's pad input in xemu as a replayable macro (.keys) for tools/xemurun.py --keys-file.

usage: python tools/xemurecord.py build/mvp/default.retail.xbe --out build/macros/single_event.keys
       python tools/xemurecord.py C:/Tools/b3.xiso --out build/macros/orig_route.keys      # the original game
       (any further xemurun option is passed through, e.g. --trap-ret NAME=1, --anchor SYMBOL, --hdd FILE)

xemu starts exactly as for xemurun (same toml, GDB stub, --skip-traps, xemu killed at the end), booted from a fresh
copy of the pinned HDD image C:/Tools/xemu/hdd_macro_base.qcow2 (so every recording and replay starts from the same
save state). Play with the keyboard in the xemu window (xemu's default map: Return = START, A/B/X/Y, arrow keys =
d-pad, Backspace = BACK, O = right trigger (accelerate), W = left trigger (brake)). Stop by closing xemu or with
Ctrl-C here; the .keys file is rewritten after every key and anchor, so it is complete either way.

Privacy: only those twelve keys are polled (GetAsyncKeyState), and only while an xemu window is the foreground window.
No keyboard hook is installed; nothing typed into another window is ever read or logged.

Each key press is timed from the most recent anchor: a write to g_feCurrentScreen (a screen change; the screen
object is the anchor key) or a hit of a set-up function (title, name keyboard, question box, main menu, plus
--anchor). A screenshot of the xemu window (only that window) is saved at each anchor in build/macros/<name>/.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import xemurun  # noqa: E402


def main():
    argv = sys.argv[1:]
    if "--out" not in argv or len(argv) < 3:
        raise SystemExit(__doc__)
    i = argv.index("--out")
    out = argv[i + 1]
    rest = argv[:i] + argv[i + 2:]
    os.makedirs(os.path.dirname(os.path.abspath(out)) or ".", exist_ok=True)
    extra = [] if "--no-skip-traps" in rest else ["--skip-traps"]
    rest = [x for x in rest if x != "--no-skip-traps"]
    print(f"recording to {out}: play in the xemu window; close xemu or press Ctrl-C here to stop", flush=True)
    return xemurun.run(rest + extra + ["--record", out])


if __name__ == "__main__":
    sys.exit(main())
