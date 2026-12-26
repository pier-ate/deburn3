"""config/tu_split.csv from config/xcu/row_functions.csv and the annotations in src/ (q5x). Called by `python tools/filerows.py --write`.

usage: python tools/tusplit.py [--check]        # --check: exit 1 if the file differs from what src/ says now

One line per run of functions that one source file of ours holds inside one row (= one source file of the game). The first line of a row's main
file has the row's start-up segment (config/xcu/header_profiles.csv), which is how datadefs.py finds the owner of a start-up constant, and no other
line has it. provisional_path is the file that holds the functions NOW, not the target name. Header-inline copies (tools/filerows.py's "inline
copy") do not cut a run. TU 0 (the compiler's vector constructor iterator) has no source. subsystem and vtables are carried over from the line
that covered the address before. Readers: datadefs.py, finallink.py, integrate.py, ctxpack.py, workqueue.py, twins.py, hdrconsts.py.
"""
import bisect
import collections
import csv
import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
OUT = os.path.join(ROOT, "config", "tu_split.csv")
XCU = os.path.join(ROOT, "config", "xcu")
FIELDS = "tu_index,provisional_path,start_va,end_va,n_funcs,code_bytes,xcu_segment,vtables,subsystem,confidence,evidence".split(",")
GAME_END = 0x1CF05E
ANN = re.compile(r"^// FUNCTION: (0x[0-9A-Fa-f]+)[^\n]*\n((?://[^\n]*\n|\s*\n)*)([^\n]*)", re.M)


def table(p):
    with open(p, encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def functions():
    """{va: (file, it is a header-inline copy)}"""
    out = {}
    for d, _, fs in os.walk(os.path.join(ROOT, "src")):
        if "eaonline" in d:
            continue
        for f in fs:
            if f.endswith(".cpp") and "_variant_" not in f:
                p = os.path.join(d, f)
                with open(p, encoding="utf-8", errors="replace", newline="") as h:
                    t = h.read().replace("\r\n", "\n")
                for m in ANN.finditer(t):
                    out[int(m.group(1), 16)] = (os.path.relpath(p, ROOT).replace("\\", "/"), "HEADER_INLINE" in m.group(3))
    return out


def ends(vas):
    """end of each function's code without the padding behind it"""
    import repo_paths
    from xbe import Xbe
    x = Xbe(repo_paths.orig("default.xbe"))
    out = {}
    for a, b in zip(vas, vas[1:] + [GAME_END]):
        b = min(b, GAME_END)
        out[a] = a + len(x.read_va(a, b - a).rstrip(b"\xcc\x90"))
    return out


def build():
    fs = {v: q for v, q in functions().items() if 0x11030 <= v < GAME_END}
    vas = sorted(fs)
    end = ends(vas)
    old = table(OUT)
    ost = [int(q["start_va"], 16) for q in old]
    at = lambda v: old[max(0, bisect.bisect_right(ost, v) - 1)]
    seg = {int(q["row"]): q["segment"] for q in table(os.path.join(XCU, "header_profiles.csv"))}
    rows = [dict(tu_index=0, provisional_path=old[0]["provisional_path"], start_va="0x011000", end_va="0x011030", n_funcs=1, code_bytes=48, xcu_segment="",
                 vtables="", subsystem="compiler", confidence="high", evidence=old[0]["evidence"])]
    for q in table(os.path.join(XCU, "row_functions.csv")):
        if not q["first_va"]:
            continue
        lo, hi, r = int(q["first_va"], 16), int(q["last_va"], 16), int(q["row"])
        L = [v for v in vas if lo <= v <= hi]
        if not L:
            continue
        runs = []
        for v in L:
            p, inl = fs[v]
            if runs and (inl or runs[-1][0] == p):
                runs[-1][1].append(v)
                runs[-1][2] = runs[-1][2] and inl
            elif runs and runs[-1][2]:              # only inline copies so far: they stand in front of the file's own functions
                runs[-1][0], runs[-1][2] = p, False
                runs[-1][1].append(v)
            else:
                runs.append([p, [v], inl])
        size = collections.Counter()
        for p, vs, _ in runs:
            size[p] += sum(not fs[v][1] for v in vs)
        main = max(size, key=lambda p: size[p])
        for p, vs, _ in runs:
            first = p == main and seg.get(r, "") != "" and not any(z["xcu_segment"] == seg[r] for z in rows)
            ev = ["row %d" % r]
            if p == q["target"] and len(runs) == 1:
                ev.append("a file of the game")
            elif p != q["target"]:
                ev.append("goes to %s" % q["target"])
            if q["ps2_file"]:
                ev.append("PS2 %s (%s)" % (q["ps2_file"], q["ps2"]))
            if vs[0] == L[0]:
                ev.append("start %s %s%s" % (q["start"], q["start_p"], ": " + q["why"] if q["why"] else ""))
            rows.append(dict(tu_index=len(rows), provisional_path=p, start_va="0x%06X" % vs[0], end_va="", n_funcs=len(vs), code_bytes=sum(end[v] - v for v in vs),
                             xcu_segment=seg[r] if first else "", vtables="", subsystem=at(vs[0])["subsystem"], confidence=q["start"] or "low", evidence="; ".join(ev)))
    st = [int(q["start_va"], 16) for q in rows]
    for q, e in zip(rows, st[1:] + [GAME_END]):
        q["end_va"] = "0x%06X" % e
    vt = collections.defaultdict(list)
    for q in old:
        vt[bisect.bisect_right(st, int(q["start_va"], 16)) - 1] += q["vtables"].split()
    for i, v in vt.items():
        rows[i]["vtables"] = " ".join(dict.fromkeys(v))
    f = io.StringIO()
    w = csv.DictWriter(f, FIELDS, lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
    return f.getvalue(), rows


def write():
    t, rows = build()
    with open(OUT, "w", encoding="utf-8", newline="") as f:
        f.write(t)
    print("config/tu_split.csv: %d lines, %d files, %d with a start-up segment" % (len(rows), len({q["provisional_path"] for q in rows}), sum(q["xcu_segment"] != "" for q in rows)))


if __name__ == "__main__":
    if "--check" in sys.argv:
        with open(OUT, encoding="utf-8", newline="") as f:
            same = f.read().replace("\r\n", "\n") == build()[0]
        print("config/tu_split.csv " + ("is up to date" if same else "is stale: python tools/filerows.py --write"))
        sys.exit(not same)
    write()
