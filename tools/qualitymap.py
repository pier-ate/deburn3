"""How readable the sources are: a map of every file under src/ and include/, coloured by the number of lines that a reader would stumble over.

usage: python tools/qualitymap.py                     write docs/images/quality.svg and build/reports/quality.tsv, print the sums;
                                                      reads the files as staged (git add first), not other work in the tree
       python tools/qualitymap.py --show FILE ..      the flagged lines of files
       python tools/qualitymap.py --against REV       files with more flagged lines than at REV, per check (exit code 1 if there are any)

The checks are text searches (CHECKS below; docs/CONTRIBUTING.md says what to do about each). They find names nobody has given yet; they do not find a
wrong or a poor name, so a file without a flag is "nothing found", not "good".
Tests: tools/test_srctext.py."""
import collections
import csv
import datetime
import html
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import constalias  # noqa: E402
import srctext  # noqa: E402

SVG, TSV = "docs/images/quality.svg", "build/reports/quality.tsv"
PLACEHOLDER_FILE = re.compile(r"(?:^|/)[^/]*(?:C_vt_[0-9A-F]{8}|_r?\d{3})[^/]*$")
CHECKS = collections.OrderedDict([                      # name: (what the reader meets, pattern in the code or None)
    ("file name", ("a number or an address for a name", None)),
    ("names", ("functions, classes and globals named by address or slot",
               re.compile(r"\b(?:[A-Za-z]\w*_)?(?:[Ff]unc|sub|vt|Mvp\w*)_[0-9A-Fa-f]{4,8}\w*|\bg_\w*?[0-9A-F]{6}\w*\b|::(?:V|Slot)\d+\b|\b(?:V|Slot)\d+\s*\("))),
    ("members", ("fields named by offset", re.compile(r"\bm_(?!(?:def|dead|face|fade[AB]?)\b)[0-9A-Fa-f]{2,5}\b(?!\s*\()|\b(?:field|unk)_?[0-9A-Fa-f]{1,5}\b"))),
    ("raw offsets", ("memory read through a cast and a number", re.compile(
        r"\*\s*\(\s*(?:const\s+)?[\w:]+(?:\s+\w+)?\s*\*+\s*\)\s*\(+[^;\n]{0,80}\+\s*(?:0x[0-9A-Fa-f]+|\d+)"
        r"|\(\s*(?:const\s+)?(?:unsigned\s+)?(?:char|BYTE)\s*\*\s*\)[^;\n]{1,80}\+\s*(?:0x[0-9A-Fa-f]+|\d+)\b"
        # our own accessors for the same thing: RawAt<int>(p, 0x40), Raw<int>(0x40), NET_FIELD(int, 0x5dc), RAWF(p, 0x40) ..
        r"|(?<!define )\b(?:FAT|N?RAWF?|\w+_(?:AT|FIELD|RAW)|\w*Raw(?:At)?|(?:Traf|Float|Int|Byte)?At)(?:<[^>]*>)?\([^;\n]{0,60}?(?:0x[0-9A-Fa-f]+|\b\d+)"))),
    ("work notes", ("the matching diary in a comment", None)),
])
AREAS = {"cg1": "Criterion engine", "eaonline": "EA online SDK", "renderware": "RenderWare", "ai": "AI drivers", "hud": "HUD", "fx": "Effects", "net": "Network play",
         "gamemodes": "Game modes", "app": "Application", "render": "Rendering", "vehicle": "Vehicles", "frontend": "Front end", "camera": "Cameras", "score": "Scoring",
         "profile": "Profiles"}
COLOURS = [(0, "#4f9cf0", "nothing found"), (1, "#8a93a3", "1 to 9 lines"), (10, "#d9a13b", "10 to 49 lines"), (50, "#d9534f", "50 lines or more")]


def flags(path, text):
    """{check: [line numbers]}"""
    code = srctext.code(text)
    lines = {k: code.split("\n") for k in CHECKS}
    # a constant named by address keeps that name for the linker and the tools: its declaration and its readable alias are no fault, a use is
    for rx in (constalias.DECLARATION, constalias.DEFINE):
        code = rx.sub(lambda m: "\n" * m[0].count("\n"), code)
    lines["names"] = code.split("\n")
    out = {k: [i + 1 for i, x in enumerate(lines[k]) if r and r.search(x)] for k, (_w, r) in CHECKS.items()}
    if PLACEHOLDER_FILE.search(path.rsplit(".", 1)[0]):
        out["file name"] = [1]
    at = [0]
    for x in text.split("\n"):
        at.append(at[-1] + len(x) + 1)
    seen = set()
    for c in srctext.comments(text):
        first = text.count("\n", 0, c.start) + 1
        seen |= {first + i for i, x in enumerate(c.text.split("\n")) if srctext.WORK_NOTE.search(x)}
    out["work notes"] = sorted(seen)
    return out


def staged():
    """[(path, text)] of the sources as git add has them: the map belongs to a commit, and others may be editing the same tree"""
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    r = subprocess.run(["git", "ls-files", "src", "include"], capture_output=True, encoding="utf-8", timeout=60, check=True, cwd=root)
    ps = sorted(p for p in r.stdout.split("\n") if p.endswith((".cpp", ".c", ".h")))
    data = subprocess.run(["git", "cat-file", "--batch"], input="".join(f":{p}\n" for p in ps).encode(), capture_output=True, timeout=120, check=True, cwd=root).stdout
    out, i = [], 0
    for p in ps:
        j = data.index(b"\n", i)
        n = int(data[i:j].split()[-1])
        out.append((p, data[j + 1:j + 1 + n].decode("utf-8", "replace").replace("\r\n", "\n")))
        i = j + n + 2
    return out


def read(p):
    with open(p, encoding="utf-8", errors="replace") as f:
        return f.read().replace("\r\n", "\n")


def area(p):
    d = p.split("/")[1]
    return AREAS.get(d, d.capitalize()) if "/" in p[p.index("/") + 1:] else "Other"


def draw(rows):
    """rows = [(path, {check: count}, lines flagged)]"""
    w, sq, gap = 1100, 11, 3
    o, y = [], 0
    esc = html.escape

    def text(x, yy, s, size=13, fill="#e6e9ef", weight=400, anchor="start"):
        o.append(f'<text x="{x}" y="{yy}" font-size="{size}" fill="{fill}" font-weight="{weight}" text-anchor="{anchor}">{esc(s)}</text>')
    text(33, 52, "Source quality", 26, "#ffffff", 700)
    text(1067, 52, f"Updated {datetime.date.today().isoformat()}", 13, "#9aa3b2", anchor="end")
    clear = sum(1 for r in rows if not r[2])
    text(33, 78, f"{len(rows):,} source files and headers. In {clear:,} of them ({100 * clear / len(rows):.0f}%) none of five text checks finds a line to improve.", 13, "#9aa3b2")
    y = 100
    cw = (w - 66 - 4 * 12) / 5
    for i, (k, (what, _r)) in enumerate(CHECKS.items()):
        x = 33 + i * (cw + 12)
        n = sum(1 for r in rows if r[1][k])
        o.append(f'<rect x="{x:.0f}" y="{y}" width="{cw:.0f}" height="104" rx="8" fill="#1a212b" stroke="#2c3542"/>')
        text(x + 14, y + 25, k[0].upper() + k[1:], 13, "#c5ccd8")
        text(x + 14, y + 58, f"{100 * (len(rows) - n) / len(rows):.0f}%", 26, "#ffffff", 700)
        text(x + cw - 14, y + 58, f"{n:,} files to do", 12, "#9aa3b2", anchor="end")
        words, line, yy = what.split(), "", y + 78
        for word in words + [None]:
            if word is None or len(line) + len(word) > 31:
                text(x + 14, yy, line.strip(), 11, "#7f8999")
                line, yy = "", yy + 14
            line += (word or "") + " "
    y += 132
    x = 33
    for _n, c, label in COLOURS:
        o.append(f'<rect x="{x}" y="{y - 10}" width="12" height="12" rx="2" fill="{c}"/>')
        text(x + 19, y, label, 13, "#c5ccd8")
        x += 165
    y += 22
    groups = collections.defaultdict(list)
    for r in rows:
        groups[area(r[0])].append(r)
    cols, bw = 3, (w - 66 - 2 * 14) / 3
    per, tops = int((bw - 28 + gap) // (sq + gap)), [y] * cols
    for name, rs in sorted(groups.items(), key=lambda q: -len(q[1])):
        c = tops.index(min(tops))
        x, yy = 33 + c * (bw + 14), tops[c]
        h = 48 + ((len(rs) - 1) // per + 1) * (sq + gap)
        o.append(f'<rect x="{x:.0f}" y="{yy}" width="{bw:.0f}" height="{h}" rx="8" fill="#1a212b" stroke="#2c3542"/>')
        text(x + 14, yy + 24, name, 14, "#e6e9ef", 600)
        text(x + bw - 14, yy + 24, f"{sum(1 for r in rs if not r[2])} of {len(rs)} clear", 12, "#9aa3b2", anchor="end")
        for i, (p, k, n) in enumerate(sorted(rs)):
            colour = [col for least, col, _l in COLOURS if n >= least][-1]
            tip = p + (": " + ", ".join(f"{v} {q}" for q, v in k.items() if v) if n else ": nothing found")
            o.append(f'<rect x="{x + 14 + i % per * (sq + gap):.0f}" y="{yy + 36 + i // per * (sq + gap)}" width="{sq}" height="{sq}" rx="2" fill="{colour}"><title>{esc(tip)}</title></rect>')
        tops[c] = yy + h + 12
    y = max(tops) + 16
    text(33, y, "One square is one file, in the order of its name. A text check cannot see a wrong or a poor name: blue means nothing was found, not that the file has been read.", 12, "#7f8999")
    y += 24
    with open(SVG, "w", encoding="utf-8", newline="\n") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {y}" width="{w}" height="{y}" font-family="Segoe UI, Helvetica, Arial, sans-serif">'
                f'<rect width="{w}" height="{y}" rx="12" fill="#0f141b"/>' + "\n".join(o) + "</svg>\n")


def main():
    args = sys.argv[1:]
    if args and args[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    if args[:1] == ["--show"]:
        for p in args[1:]:
            t = read(p).split("\n")
            for k, v in flags(p.replace("\\", "/"), "\n".join(t)).items():
                for i in v:
                    print(f"{p}:{i}: [{k}] {t[i - 1].strip()[:150]}")
        return 0
    if args[:1] == ["--against"]:
        more = 0
        changed = subprocess.run(["git", "diff", "--name-only", args[1], "--", "src", "include"], capture_output=True, encoding="utf-8", timeout=60, check=True).stdout.split("\n")
        for p in (q for q in changed if q.endswith((".cpp", ".c", ".h")) and os.path.exists(q)):
            r = subprocess.run(["git", "show", f"{args[1]}:{p}"], capture_output=True, encoding="utf-8", errors="replace", timeout=60)
            a, b = flags(p, r.stdout if r.returncode == 0 else ""), flags(p, read(p))
            up = [f"{k} {len(a[k])} -> {len(b[k])}" for k in CHECKS if len(b[k]) > len(a[k])]
            if up:
                more += 1
                print(f"{p}: {', '.join(up)}")
        print(f"{more} files have more flagged lines than at {args[1]}")
        return 1 if more else 0
    rows = []
    for p, text in staged():
        f = flags(p, text)
        rows.append((p, {k: len(v) for k, v in f.items()}, len(set().union(*map(set, f.values())))))
    draw(rows)
    os.makedirs(os.path.dirname(TSV), exist_ok=True)
    with open(TSV, "w", newline="", encoding="utf-8") as h:
        w = csv.writer(h, delimiter="\t")
        w.writerow(["file", "lines", *CHECKS])
        w.writerows([p, n, *k.values()] for p, k, n in sorted(rows, key=lambda r: -r[2]))
    for k in CHECKS:
        print(f"{k:12} {sum(r[1][k] for r in rows):6} lines in {sum(1 for r in rows if r[1][k]):4} of {len(rows)} files")
    print(f"nothing found in {sum(1 for r in rows if not r[2])} files; wrote {SVG} and {TSV}")
    import readmestatus                     # the numbers in README.md follow the map
    readmestatus.main()
    return 0


if __name__ == "__main__":
    sys.exit(main())
