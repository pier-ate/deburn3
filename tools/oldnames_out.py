"""(q21x) Batch 4 of docs/research/header-constants.md: core/hconst out of the tree. Per file (all of src/, include/, harness/ and port/, or
the path prefixes given):
  - the placeholder names of core/hconst (kScreenWidth, kGridSpanX ..; NAMES below) become the header constants' names;
  - the lines #include "core/consts/oldnames.h" go;
  - #include "core/hconst.h" / "core/hconst/hN.h" lines go; a file of src/ with a row in config/xcu/link_order.csv and without include lines of
    its own gets those of its row (what tools/hdrlink.py gave it with /FI before), barrier.h first, in front of its first #include;
    any other file gets the headers of the names it uses;
  - a `#define old new` that has become `#define new new` goes.
Lines are only taken out or renamed; the rest of a file is untouched. After it: progress.py --no-map PREFIX and tuscore / progress.json compare.

usage: python tools/oldnames_out.py [PREFIX ..] [--apply]      dry run: one line per file that would change; exit 1 if a file defines an old
                                                               name itself (listed, skipped)
       python tools/oldnames_out.py --check                    exit 1 if anything in the tree still uses the old names, headers or a row
                                                               without include lines
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
NAMES = dict(l.split() for l in """
kRandScale krRandomIntToUnit
kH2_A krShortMovieSeconds
kH2_B krLongMovieLength
k50MphInMs kr50MilesPerHour
kH4_Five krInvMoveTime
kH4_Epsilon krOneOverFarDistance
kScreenWidth krScreenWidth
kScreenHeight krGameScreenHeightInLines
kScreenRight krScreenRight
kScreenBottom krScreenBottomY
kSafeMarginX krSafeBorderX
kSafeMarginY krOverscanMarginY
kHudTextHeight krSubtitleRowHeight
kHudTop krHudTextTop
kLetterboxTop krLetterboxTopBarHeight
kLetterboxBottom krLetterboxBottomBarTop
kLetterboxHeight krLetterboxBottomBarHeight
kLayoutWidth krMenuTotalWidth
kLayoutHeight krLayoutSizeY
kLayoutCentreX krMenuPageCentreX
kLayoutCentreY krLayoutCentreY
kLayoutRight krMenuPageRightEdge
kLayoutBottom krLayoutBottomEdge
kLayoutRightInner krMenuInnerMaxX
kLayoutH6_2_5a krInvFontScaleX
kLayoutH6_2_5b krInvFontScaleY
kGridSpanX krScrollPixelsX
kGridSpanY krTileGridSizeY
kGridCellsSpanX krBackdropColumns
kGridCellsSpanY krTileMapCellsY
kGridInvCell krOneOverTilePixels
kGridElemsX krTiledWidthU
kGridElemsY krGridHeightV
kGridCellsX krLayoutColumns
kGridCellsY krLayoutRows
kElemWidth krTitleBarHeight
kElemHeight krHelpBarRowHeight
kElemWidthCopy krBodyPosY
kElemTop krContentOuterHeight
kElemTop2 krContentHeight
kGridRowLast krBodyRows
kGridFour krBodyTopRow
kGridRowLast2 krContentTextRows
kH7_A krHighlightFadeTime
kH7_B krTransitionShortTime
""".strip().split("\n"))
OLD = re.compile(r"\b(%s)\b" % "|".join(sorted(NAMES, key=len, reverse=True)))
DEFINES = re.compile(r"^\s*(?:(?:static|const|extern)\s+)+(?:float|CVec2|CVec4)\s+(%s)\b|^\s*#\s*define\s+(%s)\b(?!\s+kr)" % (
    "|".join(NAMES), "|".join(NAMES)), re.M)
OLD_INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]+"core/(?:hconst(?:/h\d)?|consts/oldnames)\.h"[^\n]*\n', re.M)
OWN_INCLUDE = re.compile(r'^\s*#\s*include\s+"core/consts/(?!oldnames)', re.M)
SKIP = ("include/core/hconst", "include/core/consts/oldnames.h")


def header_of():
    """{constant: header of include/core/consts} for the new names."""
    out, d = {}, os.path.join(ROOT, "include", "core", "consts")
    for f in sorted(os.listdir(d)):
        with open(os.path.join(d, f), encoding="utf-8") as fh:
            for n in re.findall(r"^const float (kr\w+)", fh.read(), re.M):
                out.setdefault(n, f)
    return out


def convert(text, row_headers=None, where=None):
    """The new text of one file. row_headers: headers of its row (None: no row, or a file outside src/)."""
    own = bool(OWN_INCLUDE.search(text))
    had = bool(OLD_INCLUDE.search(text))
    new = OLD.sub(lambda m: NAMES[m.group(1)], text)
    new = re.sub(r"^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+\1[ \t]*(?://[^\n]*)?\n", "", new, flags=re.M)
    add = []
    if not own and row_headers:
        add = ["barrier"] + row_headers
    elif not own and (had or OLD.search(text)):
        where = where or header_of()
        used = {where[n] for n in set(NAMES.values()) if n in where and re.search(r"\b%s\b" % n, new)}
        add = [h[:-2] for h in sorted(used, key=lambda h: min(i for i, n in enumerate(NAMES.values()) if where.get(n) == h))]
    if add:
        m = re.search(r"^[ \t]*#[ \t]*include\b", new, re.M)
        at = m.start() if m else 0
        new = new[:at] + "".join('#include "core/consts/%s.h"\n' % h for h in add) + new[at:]
    return OLD_INCLUDE.sub("", new)


def files(prefixes):
    for base in ("src", "include", "harness", "port"):
        for d, _s, fs in os.walk(os.path.join(ROOT, base)):
            for f in sorted(fs):
                rel = os.path.relpath(os.path.join(d, f), ROOT).replace("\\", "/")
                if f.endswith((".cpp", ".h", ".inc", ".c")) and not rel.startswith(SKIP) and (
                        not prefixes or any(rel.startswith(p) for p in prefixes)):
                    yield rel


def main():
    a = [x for x in sys.argv[1:] if not x.startswith("--")]
    import hdrlink
    rows, bad, n, where = hdrlink.rows(), 0, 0, header_of()
    for rel in files(a):
        with open(os.path.join(ROOT, rel), encoding="utf-8", newline="") as f:
            raw = f.read()
        crlf = "\r\n" in raw
        text = raw.replace("\r\n", "\n")
        d = DEFINES.search(text)
        row = rows.get(rel[4:-4]) if rel.startswith("src/") else None
        new = convert(text, row["headers"].split() if row else None, where)
        if new == text:
            continue
        if d:
            bad += 1
            print("DEFINES %s itself: %s, skipped" % (d.group(1) or d.group(2), rel))
            continue
        n += 1
        print("%s%s: %d names, %+d lines%s" % (rel, " (row %s)" % row["row"] if row else "", len(OLD.findall(text)), new.count("\n") - text.count("\n"),
                                              "" if OWN_INCLUDE.search(text) or not row else ", include lines of the row"))
        if "--apply" in sys.argv:
            with open(os.path.join(ROOT, rel), "w", encoding="utf-8", newline="") as f:
                f.write(new.replace("\n", "\r\n") if crlf else new)
    print("%d files %s, %d skipped" % (n, "changed" if "--apply" in sys.argv else "to change", bad))
    return 1 if bad or ("--check" in sys.argv and n) else 0


if __name__ == "__main__":
    sys.exit(main())
