"""State of every RenderWare function for the progress map: docs/images/renderware.json (tracked, so that a clean tree draws the same map).

  python tools/rwstatus.py            # runs tools/rwmatch.py over src/renderware/ and writes the file; prints the totals per area

Functions and sizes come from config/renderware_functions.csv (graphics) and config/renderware_audio_functions.csv (audio), the results from
build/reports/rwmatch.json. States: MATCH, NONMATCHING (written, differs), unattempted. A match is a function on its own, not the final link.
"""
import csv
import json
import os
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "docs", "images", "renderware.json")
MAPS = ("renderware_functions.csv", "renderware_audio_functions.csv")
AREAS = [("audio/stream", "Audio streams"), ("audio/xbox", "Audio on Xbox"), ("audio/convert", "Audio formats"), ("audio", "Audio core"),
         ("driver/xbox", "Xbox driver"), ("driver", "Xbox driver"), ("world", "World and models"), ("src/pipe", "Pipeline"), ("", "Core")]


def area(path):
    return next(label for prefix, label in AREAS if path.startswith(prefix))


def table():
    """{va: (size, file, name)}: a function that both maps name counts once."""
    out = {}
    for m in MAPS:
        p = os.path.join(ROOT, "config", m)
        if os.path.exists(p):
            for r in csv.DictReader(open(p, encoding="utf-8")):
                out.setdefault(int(r["address"], 16), (int(r["size"]), r["file"], r["name"]))
    return out


def join(funcs, results):
    """[[va, size, file, name, state]]: functions of the maps with the matcher's result for them."""
    res = {int(r["va"], 16): r for r in results}
    out = []
    for va in sorted(funcs):
        size, f, name = funcs[va]
        r = res.get(va)
        out.append([va, size, r["file"] if r else f, r["name"] if r else name, "unattempted" if not r else "MATCH" if r["match"] else "NONMATCHING"])
    return out


def counts(rows):
    """{area: {state: bytes}}"""
    c = {}
    for _va, size, f, _n, s in rows:
        a = c.setdefault(area(f), {})
        a[s] = a.get(s, 0) + size
    return c


def load():
    try:
        return json.load(open(OUT, encoding="utf-8"))
    except (OSError, ValueError):
        return None


def main():
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "rwmatch.py"), "--quiet"], stdout=subprocess.DEVNULL, timeout=600)
    rows = join(table(), json.load(open(os.path.join(ROOT, "build", "reports", "rwmatch.json"), encoding="utf-8"))["functions"])
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("[\n" + ",\n".join(json.dumps(r) for r in rows) + "\n]\n")
    for a, c in sorted(counts(rows).items()):
        n = [r for r in rows if area(r[2]) == a]
        print("%-18s %4d / %4d functions, %7d / %7d bytes match" % (a, sum(r[4] == "MATCH" for r in n), len(n), c.get("MATCH", 0), sum(c.values())))
    print("all                %4d / %4d functions, %7d / %7d bytes match" % (
        sum(r[4] == "MATCH" for r in rows), len(rows), sum(r[1] for r in rows if r[4] == "MATCH"), sum(r[1] for r in rows)))


if __name__ == "__main__":
    main()
