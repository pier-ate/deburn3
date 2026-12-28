"""The plan for src/: one file per source file of the game (q2x). Called by `python tools/filerows.py --write`; docs/research/header-constants.md "Rows and files".

config/xcu/row_functions.csv   one line per row: range of code, confidence of its start, evidence, classes, our files, PS2 file, target file
config/xcu/link_order.csv      the target files in the game's link order; then our files that hold no function of the game
config/xcu/file_moves.csv      one line per function whose file changes: va, name, from, to, row, confidence (the lower of the two ends of its group)
config/xcu/file_sort.csv       our files whose functions are not in address order (tools/funcsort.py puts them in order)
config/tu_split.csv            the present file of every range of code, one line per row and file (tools/tusplit.py)
"""
import collections
import csv
import glob
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
CFG = os.path.join(ROOT, "config", "xcu")
RANK = {"high": 2, "medium": 1, "low": 0}
GROUPS = [("component", r"^B3\w+Component$"), ("2dobject", r"^B32?\w*2dObject\w*$"), ("hud", r"^B3HUD(?!\w*2dObject)\w+$"), ("sound", r"^B3Sound\w+$"),
          ("hardcoded", r"^B3HardCoded\w+$"), ("logic", r"^B3\w+Logic$")]


def ps2_files():
    import repo_paths
    p = os.path.join(repo_paths.INPUT_ROOT, "build", "ps2", "files.csv")
    if not os.path.exists(p):
        return []
    with open(p, encoding="utf-8", errors="replace") as f:
        return [q["file"][:-4] for q in csv.DictReader(f) if q["file"].endswith(".cpp")]


def names(m):
    """row -> (PS2 file, confidence): high = most named functions of the row, medium = the only alphabetical candidate between two such rows"""
    out, files = {}, ps2_files()
    seen = collections.Counter()
    for r, L in m.byrow.items():
        c = collections.Counter(m.info[f]["ps2"][:-4] for f in L if m.info[f]["ps2"])
        if c and c.most_common(1)[0][1] >= max(1, .3 * len(L)):
            n, k = c.most_common(1)[0]
            out[r] = (n, "high" if k >= 2 or len(L) <= 3 else "medium")
            seen[n] += 1
    for n in [n for n, k in seen.items() if k > 1]:           # one file name for several rows: the row with most of its functions keeps it
        rs = sorted((r for r in out if out[r][0] == n), key=lambda r: -sum(m.info[f]["ps2"] == n + ".cpp" for f in m.byrow[r]))
        for r in rs[1:]:
            del out[r]
    for _, pat in GROUPS:
        al = sorted((n for n in files if re.match(pat, n)), key=str.lower)
        an = sorted((r, al.index(n)) for r, (n, c) in out.items() if n in al)
        for (r1, i1), (r2, i2) in zip(an, an[1:]):
            if i2 - i1 == r2 - r1 > 1:
                for k in range(1, r2 - r1):
                    out.setdefault(r1 + k, (al[i1 + k], "medium"))
    return out


def write(m):
    from filerows import level
    ps2 = names(m)
    n_in = collections.Counter(x["p"] for x in m.info.values())
    per = {r: collections.Counter(m.info[f]["p"] for f in L) for r, L in m.byrow.items()}
    main_of = {}              # a present file keeps its name for the row that holds most of its functions
    for p in n_in:
        main_of[p] = max((r for r in per if p in per[r]), key=lambda r: (per[r][p], -r))
    # tie break inside a row: the file with most functions gives the name
    target, used = {}, set()
    for r in sorted(per):
        own = [p for p in per[r] if main_of[p] == r and not p.startswith("src/core/vec4")]
        if own:
            target[r] = max(own, key=lambda p: per[r][p])
            used.add(target[r])
    for r in sorted(per):
        if r in target:
            continue
        folder = os.path.dirname(per[r].most_common(1)[0][0])
        vt = collections.Counter(m.lab[f] for f in m.byrow[r] if isinstance(m.lab.get(f), int))
        base = "C_vt_00%06X" % vt.most_common(1)[0][0] if vt else "%s_r%03d" % (folder.split("/")[-1], r)
        if "%s/%s.cpp" % (folder, base) in used or os.path.exists(os.path.join(ROOT, folder, base + ".cpp")):
            base = "%s_r%03d" % (folder.split("/")[-1], r)
        target[r] = "%s/%s.cpp" % (folder, base)
        used.add(target[r])
    P = {r: m.pcut[m.ix[L[0]]] for r, L in m.byrow.items()}
    order = sorted(m.byrow)
    after = {r: P[order[i + 1]] if i + 1 < len(order) else 1.0 for i, r in enumerate(order)}
    rowsum = {r: sum(m.P[m.ix[f], r] for f in L) / len(L) for r, L in m.byrow.items()}
    with open(os.path.join(CFG, "row_functions.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow("row,first_va,last_va,n_funcs,start,start_p,row_p,evidence,why,classes,present,ps2_file,ps2,target".split(","))
        for q in m.rows:
            r = q["row"]
            L = m.byrow.get(r, [])
            if not L:
                w.writerow([r, "", "", 0, "", "", "", "", "no function found: constants only or inlined", "", q["src"], "", "", ""])
                continue
            ev = collections.Counter(k for g in L for s, k, _, x in m.why[g] if s == r and x > .7)
            i, a = m.ix[L[0]], m.F[m.ix[L[0]] - 1] if m.ix[L[0]] else None
            why = []
            if a is not None:
                x, y = m.lab.get(a), m.lab.get(L[0])
                nx = next((m.lab[g] for g in L if isinstance(m.lab.get(g), int)), None)
                if isinstance(nx, int) and nx != x:
                    why.append("another vtable class (0x%06X)" % nx)
                elif x and y and x != y:
                    why.append("another class")
                if m.info[L[0]]["inl"] and not m.info[a]["inl"]:
                    why.append("header-inline copies start")
                if m.info[a]["ps2"] and m.info[L[0]]["ps2"] and m.info[a]["ps2"] != m.info[L[0]]["ps2"]:
                    why.append("another PS2 file")
                if m.aff[i] < 0 and not why:
                    why.append("no call or data joins the two sides")
            if L[0] in m.rule:
                why.append("rule: " + m.rule[L[0]])
            cs = []
            for g in L:
                z = m.lab.get(g)
                z = "0x%06X" % z if isinstance(z, int) else z
                if z and z not in cs:
                    cs.append(z)
            c = ps2.get(r, ("", ""))
            w.writerow([r, "0x%06X" % L[0], "0x%06X" % L[-1], len(L), level(P[r]), "%.2f" % P[r], "%.2f" % rowsum[r], " ".join("%s%d" % k for k in sorted(ev.items())), "; ".join(why),
                        " ".join(cs[:6]), " ".join("%s:%d" % (p[4:], k) for p, k in per[r].items()), c[0] and c[0] + ".cpp", c[1], target[r]])
    moves = []
    for r in order:
        c = min((level(P[r]), level(after[r])), key=RANK.get)
        for g in m.byrow[r]:
            x = m.info[g]
            if x["p"] != target[r]:
                moves.append(["0x%06X" % g, x["n"], x["p"], target[r], r, c, "inline copy" if x["inl"] else "split" if len([q for q in per if x["p"] in per[q]]) > 1 else "merge"])
    with open(os.path.join(CFG, "file_moves.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow("va,name,from,to,row,confidence,kind".split(","))
        w.writerows(moves)
    src = sorted(os.path.relpath(p, ROOT).replace("\\", "/") for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True) if "_variant_" not in p)
    left = [p for p in src if p not in n_in and not p.startswith("src/eaonline")]
    behind = {}
    named = {}                  # (q25x) rows without a function: the file name given by hand (gamemodes/headerconstants.cpp, panelconstants.cpp ..) stays
    with open(os.path.join(CFG, "link_order.csv"), encoding="utf-8") as f:
        for q in csv.DictReader(f):
            if q["row"] and q["src"] and q["note"].startswith("a file of the game without code"):
                named[q["row"]] = q["src"]
            m = re.match(r"start-up segment \d+, behind row (\d+)", q["note"])
            if m:                   # a file without a row: its line stays behind that row
                behind[m.group(1)] = q
    left = [p for p in left if p not in set(named.values()) | set(target.values()) | {q["src"] for q in behind.values()}]
    with open(os.path.join(CFG, "link_order.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow("order,row,src,present,note".split(","))
        k = 0
        for q in m.rows:
            r = q["row"]
            w.writerow([k, r, target.get(r, named.get(str(r), "")), " ".join(sorted(per.get(r, ()), key=lambda p: -per[r][p])) or named.get(str(r), ""), "" if r in target else "a file of the game without code of its own: header constants only"])
            if str(r) in behind:
                q = behind[str(r)]
                w.writerow(["%d.5" % k, "", q["src"], q["present"], q["note"]])
            k += 1
        for p in left:
            w.writerow([k, "", p, p, "no function of the game: place not known"])
            k += 1
    bad = []
    for p in sorted(n_in):
        with open(os.path.join(ROOT, p), encoding="utf-8", errors="replace") as f:
            v = [int(x, 16) for x in re.findall(r"^// FUNCTION: (0x[0-9A-Fa-f]+)", f.read(), re.M)]
        s = sorted(v)
        if v != s:
            t = []                      # functions that must move: all but the longest rising run
            import bisect
            for x in v:
                i = bisect.bisect_left(t, x)
                t[i:i + 1] = [x]
            bad.append([p, len(v), len(v) - len(t), "0x%06X" % next(a for a, b in zip(v, s) if a != b)])
    with open(os.path.join(CFG, "file_sort.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow("file,functions,to_move,first_wrong".split(","))
        w.writerows(bad)
    import tusplit
    tusplit.write()
    k = collections.Counter(x[6] for x in moves)
    print("targets %d (new names %d) | moves %d: %s, by confidence %s | our files that end empty %d | PS2 names %s | not in address order: %d files, %d functions" % (
        len(target), len(set(target.values()) - set(n_in)), len(moves), dict(k), dict(collections.Counter(x[5] for x in moves)), len(set(n_in) - set(target.values())),
        dict(collections.Counter(c for _, c in ps2.values())), len(bad), sum(b[2] for b in bad)))
