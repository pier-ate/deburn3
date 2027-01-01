"""Where the untracked inputs (orig/, sdk/, build/map/) live, so a git worktree needs no junctions.

A worktree (e.g. tools/driftbisect.py's build/bisect/wt<n>) has its own src/, harness/, config/ and build/
outputs, but reads the large untracked inputs from the main checkout. Junctions to them are dangerous:
`git worktree remove --force` follows a junction and deletes the real files (it emptied orig/ and build/map/
once, 2026-10-06).

ROOT (the tree whose src/, include/, harness/, config/ are used and whose build/ gets the outputs): $B3_SRC_ROOT,
else the checkout this file is in. $B3_SRC_ROOT lets the current tools run against an old commit's sources
(driftbisect does this: an old commit's own tools predate this module).
INPUT_ROOT: $B3_INPUT_ROOT; else, when ROOT is a worktree, its main checkout (read from the worktree's .git
file, no git call); else ROOT.

usage (from a tool):  import repo_paths;  repo_paths.orig("default.xbe");  repo_paths.sdk("xdk5849", "XDK")

RULE: new tools read orig/, sdk/ and build/map/ only through repo_paths (orig(), sdk(), build_map()), never
os.path.join(ROOT, "orig", ...); outputs and caches under build/ stay relative to ROOT (a worktree writes its own
build/). tools/inputpaths_fix.py rewrites the old form (dry run by default; 0 sites expected).
"""
import os

ROOT = os.path.abspath(os.environ.get("B3_SRC_ROOT") or os.path.join(os.path.dirname(__file__), ".."))


def _main_checkout():
    dot_git = os.path.join(ROOT, ".git")
    if os.path.isfile(dot_git):                 # a worktree: "gitdir: <main>/.git/worktrees/<name>"
        with open(dot_git, encoding="utf-8") as f:
            line = f.read().strip()
        if line.startswith("gitdir:"):
            gitdir = os.path.abspath(os.path.join(ROOT, line[7:].strip()))
            parts = os.path.normpath(gitdir).split(os.sep)
            if len(parts) >= 3 and parts[-2] == "worktrees":
                return os.sep.join(parts[:-3])
    return ROOT


INPUT_ROOT = os.path.abspath(os.environ.get("B3_INPUT_ROOT") or _main_checkout())


def orig(*p):
    return os.path.join(INPUT_ROOT, "orig", *p)


def sdk(*p):
    return os.path.join(INPUT_ROOT, "sdk", *p)


def build_map(*p):
    return os.path.join(INPUT_ROOT, "build", "map", *p)


def disc_images(*folders):
    """The disc images in these folders (INPUT_ROOT without one). The tools work with the USA release, so when the European one
    is there too, the images with "USA" in their names come first."""
    import glob
    found = [p for d in folders or (INPUT_ROOT,) for p in sorted(glob.glob(os.path.join(glob.escape(d), "*.iso")))]
    return sorted(found, key=lambda p: "USA" not in os.path.basename(p).upper())


def disc_image():
    """$B3_ISO, else the first of disc_images(), else None"""
    return os.environ.get("B3_ISO") or next(iter(disc_images()), None)


if __name__ == "__main__":
    print("ROOT", ROOT)
    print("INPUT_ROOT", INPUT_ROOT)
