"""Source sets with their own build rules (ea1, 2026-11-28).

The game's own code is /GL LTCG code; src/ also holds code from third-party libraries the game linked as ordinary
(non-/GL) objects. ea1 found EA's online SDK (DirtySock family, .text 0x210710-0x2276E9) to be plain `/O2 /Ob1 /G6`
code WITHOUT /GL: compiled with /GL the pilot functions take register arguments and none matches, without it 8/8
match first time (docs/research/ltcg-matching.md "ea1: the EA online SDK is non-/GL code"). Such TUs live under the
folders below and:
  - tools/harness.py compiles them without /GL (like a `*.nogl.cpp` stand-in); their harness driver stays /GL;
  - tools/progress.py counts their functions per region, never in the game totals;
  - the whole-program links (tools/ltcgfull.py, finallink.py, mvplink.py) leave them out: the final link still takes
    0x210710-0x2276E9 from the XBE as the b3ea.lib code blob (finallink.BLOB_LIBS). Replacing blob functions by src
    objects needs per-function EA blobs and a non-/GL object at b3ea.lib's library position (not done yet;
    docs/research/batches/ea1.md "Final link").
"""
import os

# src/ sub-folder -> (.text range of the library, label)
NOGL_DIRS = {
    "eaonline": ((0x210710, 0x2276E9), "EA online SDK"),
}


def _rel(path):
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    p = os.path.abspath(path)
    try:
        return os.path.relpath(p, root).replace("\\", "/")
    except ValueError:
        return p.replace("\\", "/")


def nogl_dir(path):
    """The NOGL_DIRS key of a src/ file (also a B3_SRC_ROOT tree or a scratch copy whose path holds
    `/src/<dir>/`), else None."""
    r = "/" + _rel(path)
    for d in NOGL_DIRS:
        if f"/src/{d}/" in r:
            return d
    return None


def is_nogl_src(path):
    return nogl_dir(path) is not None


def whole_program(srcs):
    """The src TUs the whole-program LTCG links compile (every src file outside NOGL_DIRS)."""
    return [s for s in srcs if not is_nogl_src(s)]


def regions():
    """[(label, lo, hi)] of the non-/GL library regions."""
    return [(label, lo, hi) for (lo, hi), label in NOGL_DIRS.values()]
