"""Put one source file into another one of the same folder, harness included, and keep it only when nothing is lost (q2x).

usage: python tools/filemerge.py src/game/game_003.cpp src/input/menuinput.cpp [--try] [-v]
       python tools/filemerge.py --move src/hud/awardmessage.cpp src/hud/hudscore.cpp 0x56DB0 [-v]     # functions of a file that stays go to one that exists
       python tools/filemerge.py --plan [high|medium] [--only TEXT] [--try] [--limit N]    # the merges of config/xcu/file_moves.csv whose whole
                                                                                         # file goes to one other file (a dry run without --try)

Source: B gets A's includes it does not have, then A's other items (tools/funcsort.py), before B's first function when A's functions come first,
else behind its last item; an item both files have word for word stands once. Functions that interleave are sorted (funcsort.resort).
Harness: `A.x.cpp` becomes `B.A_x.cpp`, its HarnessEntry gets the name HarnessEntry_A. A definition of a function or an object that B's side has too
is left out of A's part; a stand-in for a function that is now in the merged source goes from both. References to the old paths follow in
harness/, config/symbols.csv and config/inobject_keep.txt.
--try: writes, builds B and every harness that includes one of the two sources (tools/progress.py --no-map, one after another), and puts every file
back as it was unless all functions match. Three ways are tried: one driver of both (1), A's driver files beside B's, double stand-ins taken from A's
(2) or from B's side (3); tools/harnessrepair.py takes the double definitions out. --mode N: that way only. --keep: a failed merge stays on disk for
work by hand, the old files are kept in build/filemerge_back/<A>.json; --undo A puts them back. Log: build/reports/filemerge.tsv.
Tests: tools/test_filesplit.py.
"""
import base64
import collections
import csv
import glob
import json
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import harnessrepair  # noqa: E402
from filesplit import ANN, Refused, kind, pieces, prototype, rd, stem, wr  # noqa: E402
from funcsort import declares, resort, strip  # noqa: E402

LOG = os.path.join(ROOT, "build", "reports", "filemerge.tsv")
BACK = os.path.join(ROOT, "build", "filemerge_back")
MOVED = {}              # scratch file name -> where its functions came from (--move)
LEAN = []               # not empty: B gets none of A's includes (--move tries that first)


FAMILY = (("FE_STANDIN_PLAY", "SS_PLAY"), ("FE_STANDIN_FADE", "SS_FADE"), ("FE_DEFINE_SCREEN_GLOBALS", "SS_GLOBALS"), ("FE_STANDIN_MENUACCEPT", "SS_MENUACCEPT"))


def norm(item):
    return " ".join(strip(re.sub(r"#[^\n]*?//[^\n]*", lambda m: m.group(0).split("//")[0], item)).split())


def defines(item):
    """names a definition gives to the linker: qualified function names, objects"""
    if kind(item) not in ("function", "object") or re.search(r"\bHarnessEntry\s*\(", item):       # each part keeps its entry
        return set()
    s = " ".join(x for x in strip(item).split("\n") if not x.strip().startswith("#"))
    if kind(item) == "function":
        head = re.sub(r"__declspec\s*\([^)]*\)|CONV_\w+\([^)]*\)", "", s.split("{")[0])
        m = re.search(r"((?:\w+::)*~?\w+|(?:\w+::)*operator\s*\S+)\s*\(([^)]*)", head)
        return {"%s/%d" % (m.group(1), 0 if m.group(2).strip() in ("", "void") else m.group(2).count(",") + 1)} if m else set()
    d = s.split("=")[0]
    return set(re.findall(r"(\w+)\s*(?:\[[^\]]*\]\s*)*(?:$|;|,)", d.strip()))


def source(a, b, na):
    """the merged text of B"""
    ia, ib = pieces(a), pieces(b)
    fa = [int(x, 16) for x in ANN.findall(a)]
    fb = [int(x, 16) for x in ANN.findall(b)]
    if not fa or not fb:
        raise Refused("a file without functions")
    inc = set()
    for t in ib:
        if kind(t) == "include":
            inc |= set(re.findall(r'#\s*include\s*([<"][^>"]+)', t))
    first = fa[-1] < fb[0] and max(fa) < min(fb)
    have = {norm(t) for t in ib if not ANN.search(t) and norm(t)}
    new_inc, body, twice = [], [], set()
    for i, t in enumerate(ia):
        if kind(t) == "include" and not ANN.search(t):
            for x in t.split("\n"):
                m = re.match(r'\s*#\s*include\s*([<"][^>"]+)', x)
                if m and m.group(1).startswith(('"core/consts/', '"core/hconst')) and any(i.startswith(('"core/consts/', '"core/hconst')) for i in inc):
                    continue                    # the header constants are B's row's own list
                if m and m.group(1) not in inc and not LEAN:
                    new_inc.append(x + "\n")
                    inc.add(m.group(1))
            continue
        n = norm(t)
        if n and not ANN.search(t) and n in have:
            if first:
                twice.add(n)        # stands in A's part now
            else:
                continue
        body.append(re.sub(r"\A(?:[ \t]*//[^\n]*\n)+(?=\s*\n)", "", t) if i == 0 else t)
    last_inc = max([i for i, t in enumerate(ib) if kind(t) == "include" and not any(ANN.search(x) for x in ib[:i])], default=-1)
    part = "\n// ---- %s ----\n" % (MOVED.get(na) or na + ".cpp before the merge (tools/filemerge.py)") + "".join(body).strip("\n") + "\n"
    if first:
        rest = [t for t in ib[last_inc + 1:] if ANN.search(t) or norm(t) not in twice or not norm(t)]
        out = "".join(ib[:last_inc + 1]) + "".join(new_inc) + part + "// ---- end of it ----\n" + "".join(rest)
    else:
        out = "".join(ib[:last_inc + 1]) + "".join(new_inc) + "".join(ib[last_inc + 1:]).rstrip("\n") + "\n" + part
        if min(fa) < max(fb):
            out, _ = resort(out)
    return re.sub(r"\n{4,}", "\n\n\n", out)


def plan(a, b, mode=1):
    """{path: new text or None}, hosts; mode 1: one driver of both, 2: A's driver as a file of its own"""
    sa, sb = stem(a), stem(b)
    na, nb = os.path.basename(sa), os.path.basename(sb)
    if os.path.dirname(sa) != os.path.dirname(sb) and "--folders" not in sys.argv:      # q13x: --folders allows it (the includes name whole paths)
        raise Refused("two folders")
    lf = lambda p: rd(p).replace("\r\n", "\n")
    out = {os.path.join(ROOT, a): None}
    merged = source(lf(os.path.join(ROOT, a)), lf(os.path.join(ROOT, b)), na)
    out[os.path.join(ROOT, b)] = merged
    real = set()
    for t in pieces(merged):
        if ANN.search(t):
            c = strip(re.sub(r"\A\s*//.*?\n", "", t)).split("{")[0]
            m = re.search(r"((?:\w+::)*~?\w+)\s*\(([^)]*)", re.sub(r"__declspec\s*\([^)]*\)|CONV_\w+\([^)]*\)|HEADER_INLINE\(", "", c))
            if m:
                real.add("%s/%d" % (m.group(1), 0 if m.group(2).strip() in ("", "void") else m.group(2).count(",") + 1))
        else:
            real |= defines(t)
    ha, hb = os.path.normpath(os.path.join(ROOT, "harness", sa)), os.path.normpath(os.path.join(ROOT, "harness", sb))
    fa, fb = sorted(glob.glob(ha + ".*.cpp")), sorted(glob.glob(hb + ".*.cpp"))
    got, first = set(), set()
    if mode == 3:                       # A's stand-ins stay, B's go
        first = {d for p in fa for x in pieces(lf(p)) for d in defines(x)}
    for p in fb:
        t = lf(p)
        its = pieces(t)
        keep = [x for x in its if not defines(x) or not defines(x) <= real | first]
        if mode == 3:
            keep = [x if not defines(x) or not defines(x) <= real | first else prototype(x) if kind(x) == "object" else "" for x in its]
        for x in keep:
            got |= defines(x)
        if len(keep) != len(its):
            out[p] = "".join(keep)
    mv = {}
    da, db = ha + ".drv.cpp", hb + ".drv.cpp"
    if mode == 1 and da in fa and db in fb:                 # one driver: macros of both, includes of both, then A's items B does not have
        tb = pieces(out.get(db) or lf(db))
        k = next((i for i, x in enumerate(tb) if kind(x) == "include"), 0)
        have, inc = {norm(x) for x in tb}, {q for x in tb if kind(x) == "include" for q in re.findall(r'include\s*([<"][^>"]+)', x)}
        top, incs, rest, head = [], [], [], True
        for x in pieces(lf(da)):
            if kind(x) == "include":
                for y in x.split("\n"):
                    m = re.match(r'\s*#\s*include\s*([<"][^>"]+)', y)
                    if m and "fe_standins.h" in m.group(1) and any("screen_standins.h" in q for q in inc):
                        continue                        # the second family of screen stand-ins: its switches have twins there (FAMILY)
                    if m and m.group(1) not in inc:
                        incs.append(y + "\n")
            elif norm(x) not in have and not (defines(x) & (real | got)):
                head = head and kind(x) in ("directive", "comment")
                if head and kind(x) == "directive":
                    x = re.sub(r"\A(?:[ \t]*//[^\n]*\n)+", "", x)
                    if any("screen_standins.h" in q for q in inc):
                        for u, v in FAMILY:
                            x = re.sub(r"\b%s\b" % u, v, x)
                    if norm(x) not in have:
                        top.append(x)
                else:
                    if any("screen_standins.h" in q for q in inc) and "screen_standins.h" not in lf(da):
                        x = re.sub(r"\bg_feSink\b", "g_ssSink", re.sub(r"\bg_feClob\d*\b", "g_ssClob", x))
                    rest.append(re.sub(r"\bHarnessEntry\b", "HarnessEntry_" + na, x))
            elif defines(x) and kind(x) == "object" and norm(x) not in have:
                rest.append("")
        last = max([i for i, x in enumerate(tb) if kind(x) == "include"], default=-1)
        marks = [x.strip() + "\n" for x in lf(da).split("\n") if re.match(r"\s*//\s*HARNESS-", x) and x.strip() not in lf(db)]
        out[db] = "".join(marks) + "".join(tb[:k]) + "".join(top) + "".join(tb[k:last + 1]) + "".join(incs) + "".join(tb[last + 1:]).rstrip("\n") \
            + "\n\n// ---- the driver of %s ----\n" % (MOVED.get(na) or na + ".cpp before the merge (tools/filemerge.py)") + "".join(rest).strip("\n") + "\n"
        out[da] = None
        mv[na + ".drv.cpp"] = nb + ".drv.cpp"
        fa.remove(da)
        for x in rest:
            got |= defines(x)
    for p in fa:
        q = hb + ".%s_%s" % (na, os.path.basename(p)[len(na) + 1:])
        if re.search(r"src/%s\.cpp" % re.escape(sb), rd(p)) or os.path.exists(q):
            its = [x for x in pieces(lf(p)) if not re.search(r'include\s+"[./]*src/%s\.cpp"' % re.escape(sb), x)]
        else:
            its = pieces(lf(p))
        its = [x if not defines(x) or not defines(x) & (real | got) else prototype(x) if kind(x) == "object" else "" for x in its]
        out[p] = None
        if any(kind(x) not in ("include", "comment", "copy", "directive") for x in its) or any("src/" in x or ".cpp" in x or any((os.sep + "harness" + os.sep) in (harnessrepair.resolve(p, i) or "")
                                                            for i in harnessrepair.INC.findall(x)) for x in its if kind(x) == "include"):
            out[q] = re.sub(r"\bHarnessEntry\b", "HarnessEntry_" + na, "".join(its))
            mv[os.path.basename(p)] = os.path.basename(q)
        else:
            mv[os.path.basename(p)] = ""
    hosts = set()
    for p in glob.glob(os.path.join(ROOT, "harness", "**", "*.*"), recursive=True):
        if p in out and out[p] is None or not p.endswith((".cpp", ".h")):
            continue
        t = out.get(p) or lf(p)
        n = t
        for old, new in mv.items():
            if re.search(r'include\s+"[^"\n]*%s"' % re.escape(old), n):
                d = os.path.normpath(os.path.join(os.path.dirname(p), re.search(r'include\s+"([^"\n]*%s)"' % re.escape(old), n).group(1)))
                if d == os.path.normpath(os.path.join(os.path.dirname(ha), old)):
                    if not new:                         # nothing of it is left in B's harness: its text goes into the one that includes it
                        line = re.search(r'[^\n]*include\s+"[^"\n]*%s"[^\n]*\n' % re.escape(old), n).group(0)
                        n = n.replace(line, harnessrepair.inlined(os.path.normpath(os.path.join(os.path.dirname(ha), old)), p))
                        continue
                    n =re.sub(r'(include\s+"[^"\n]*)%s"' % re.escape(old), r'\1%s"' % new, n)
        if re.search(r'include\s+"[./]*src/%s\.cpp"' % re.escape(sa), n):
            n = n.replace("src/%s.cpp" % sa, "src/%s.cpp" % sb)
        if re.search(r'include\s+"[./]*src/%s\.cpp"' % re.escape(sb), n):
            h = os.path.relpath(os.path.join(os.path.dirname(p), os.path.basename(p).split(".")[0]), os.path.join(ROOT, "harness")).replace("\\", "/")
            if h != sb:
                hosts.add(h)
            else:
                n = re.sub(r'#\s*include\s+"[./]*src/%s\.cpp"[^\n]*\n' % re.escape(sb), "", n)
        if n != t:
            out[p] = n
    for h in hosts:                                         # one harness that had both sources needs the merged one once
        fs = [p for p in glob.glob(os.path.normpath(os.path.join(ROOT, "harness", h)) + ".*.cpp") if re.search(r'include\s+"[./]*src/%s\.cpp"' % re.escape(sb), out.get(p) or lf(p))]
        for p in sorted(fs)[1:]:
            t = re.sub(r'#\s*include\s+"[./]*src/%s\.cpp"[^\n]*\n' % re.escape(sb), "", out.get(p) or lf(p))
            out[p] = t if strip(t).strip() else None
        t = out.get(fs[0]) if fs else None
        if t:
            pat = re.compile(r'#\s*include\s+"[./]*src/%s\.cpp"[^\n]*\n' % re.escape(sb))
            ms = list(pat.finditer(t))
            for m in reversed(ms[1:]):
                t = t[:m.start()] + t[m.end():]
            out[fs[0]] = t
    p = os.path.join(ROOT, "config", "symbols.csv")
    t = rd(p)
    if "," + a + "," in t:
        out[p] = t.replace("," + a + ",", "," + b + ",")
    p = os.path.join(ROOT, "config", "inobject_keep.txt")
    t = rd(p)
    n = re.sub(r"(?<=\s)%s(?=\s)" % re.escape(sa), sb, t)
    if n != t:
        out[p] = n
    return out, sorted(hosts)


def build(tu):
    r = subprocess.run([sys.executable, os.path.join(HERE, "progress.py"), "--no-map", tu + ".cpp"], cwd=ROOT, capture_output=True, text=True, timeout=600)
    t = (r.stdout + r.stderr).replace("\\", "/")
    ls = [x for x in t.split("\n") if tu + ".cpp" in x]
    m = next((re.search(r"(\d+)/(\d+)", x) for x in ls if re.search(r"(\d+)/(\d+)", x)), None)
    ok = bool(m) and m.group(1) == m.group(2) and int(m.group(1)) > 0 and "ERROR" not in " ".join(ls) and "DRIFT" not in t
    e = re.search(r"(error \w+:.*|DRIFT.*)", t)
    return ok, "%s %s %s" % (tu, m.group(0) if m else "?", e.group(1)[:170] if e and not ok else "")


def attempt(a, b, do, verbose, only=0, keep=False):
    say, best = [], (-1, 0)
    for mode in (only,) if only else (1, 2, 3):
        k, s = attempt_(a, b, do, verbose, mode)
        if k != "BACK":
            return k, "%s%s" % ("way %d: " % mode if k == "MERGED" else "", s)
        m = re.search(r" (\d+)/\d+", s)
        best = max(best, (int(m.group(1)) if m else 0, -mode))
        say.append("%d: %s" % (mode, s))
    if keep:
        attempt_(a, b, do, False, -best[1], True)
        say.append("KEPT way %d" % -best[1])
    return "BACK", " || ".join(say)


def undo(name):
    p = os.path.join(BACK, name + ".json")
    with open(p, encoding="utf-8") as f:
        d = json.load(f)
    for q in glob.glob(os.path.join(ROOT, "harness", os.path.dirname(d["b"]), os.path.basename(d["b"]) + ".*.cpp")):
        if os.path.relpath(q, ROOT).replace("\\", "/") not in d["files"]:
            print("a file this merge did not write, look at it: " + q)
    for q, t in d["files"].items():
        q = os.path.join(ROOT, q)
        if t is not None:
            with open(q, "wb") as f:
                f.write(base64.b64decode(t))
        elif os.path.exists(q):
            os.remove(q)
    os.remove(p)
    print("put back: %d files" % len(d["files"]))


def attempt_(a, b, do, verbose, mode, keep=False):
    try:
        out, hosts = plan(a, b, mode)
    except Refused as e:
        return "REFUSED", str(e)
    if not do:
        return "PLAN", "%d files, hosts %s" % (len(out), " ".join(hosts))
    na = os.path.basename(stem(a))
    loses = lambda p: ("." + na + "_" in os.path.basename(p)) == (mode != 3)
    before = {p: open(p, "rb").read() if os.path.exists(p) else None for p in out}
    wrote = {}

    def put1(p, t):
        if t is None:
            if os.path.exists(p):
                os.remove(p)
        elif isinstance(t, bytes):
            with open(p, "wb") as f:
                f.write(t)
        else:
            old = before.get(p)
            wr(p, t.replace("\n", "\r\n") if old and b"\r\n" in old and "\r\n" not in t else t)

    def put(d, back=False):
        for p, t in d.items():
            before.setdefault(p, open(p, "rb").read() if os.path.exists(p) else None)
            if back and p in wrote and wrote[p] is not None and os.path.exists(p) and open(p, "rb").read() != wrote[p]:
                print("    NOT put back, somebody wrote it meanwhile: " + p)
                continue
            for k in range(20):                             # a scanner may hold the file for a moment
                try:
                    put1(p, t)
                    break
                except PermissionError:
                    if k == 19:
                        raise
                    time.sleep(.5)
            wrote[p] = open(p, "rb").read() if os.path.exists(p) else None
    say = []

    def save():                                             # for --keep, and for a run that is killed: --undo puts the files back
        os.makedirs(BACK, exist_ok=True)
        with open(os.path.join(BACK, na + ".json"), "w", encoding="utf-8") as f:
            json.dump({"b": stem(b), "files": {os.path.relpath(p, ROOT).replace("\\", "/"): None if t is None else base64.b64encode(t).decode() for p, t in before.items()}}, f)
    save()
    try:
        put(out)
        for tu in [stem(b)] + hosts:
            put(harnessrepair.dedupe(tu, loses))            # each .cpp file once in the link
            ok = False
            for n in range(25):                             # one name defined twice: one copy goes
                ok, s = build(tu)
                if ok or not re.search(r" 0/0 |\?", s):
                    break
                t = harnessrepair.harness(tu)
                x = harnessrepair.repair(tu, t, loses) or harnessrepair.unresolved(tu, t)
                if not x:
                    break
                put(x)
            say.append(s.strip())
            if not ok:
                if verbose:
                    print("\n".join("    %d %s: %s" % (mode, tu, e) for e in harnessrepair.errors(harnessrepair.harness(tu))), flush=True)
                if keep:
                    save()
                    return "KEPT", say[-1]
                put(before, True)
                os.remove(os.path.join(BACK, na + ".json"))
                return "BACK", " | ".join(say[-1:])
    except BaseException:
        put(before, True)
        raise
    os.remove(os.path.join(BACK, na + ".json"))
    return "MERGED", " | ".join(say)


def move(old, new, vas, verbose, only=0, keep=False):
    """functions of a file that stays go to a file that exists: cut into a scratch file beside `new`, then merged; all of it goes back when it fails"""
    import filesplit
    tmp = "%s/%s_%X.cpp" % (os.path.dirname(new), os.path.basename(old)[:-4], min(vas))
    MOVED[os.path.basename(tmp)[:-4]] = "from %s (tools/filemerge.py --move)" % os.path.basename(old)
    raw = rd(os.path.join(ROOT, old))
    try:
        o, n, _ = filesplit.split(raw.replace("\r\n", "\n"), set(vas), "")
    except Refused as e:
        return "REFUSED", str(e)
    h, _ = filesplit.harness_files(old, tmp, True)
    files = {os.path.join(ROOT, old): o.replace("\n", "\r\n") if "\r\n" in raw else o, os.path.join(ROOT, tmp): n, **h}
    files.update(filesplit.config_files(old, tmp, set(vas), o, n))
    before = {p: open(p, "rb").read() if os.path.exists(p) else None for p in files}
    k = ""
    try:
        for p, t in files.items():
            wr(p, t)
        LEAN[:] = [1]
        k, s = attempt(tmp, new, True, False, only)
        LEAN[:] = []
        if k != "MERGED":
            k, s = attempt(tmp, new, True, verbose, only, keep)
    finally:
        if k != "MERGED" and not keep:
            for p, t in before.items():
                if t is None:
                    if os.path.exists(p):
                        os.remove(p)
                else:
                    with open(p, "wb") as f:
                        f.write(t)
    return k, s


def main(argv):
    if "--move" in argv:                    # --move OLD NEW 0x.. ..
        a = [x for x in argv if not x.startswith("-") and not (x.isdigit() and len(x) == 1)]
        k, s = move(a[0], a[1], [int(x, 16) for x in a[2:]], "-v" in argv, int(argv[argv.index("--mode") + 1]) if "--mode" in argv else 0, "--keep" in argv)
        print("%-8s %s -> %s: %s" % (k, a[0][4:], a[1][4:], s))
        with open(LOG, "a", encoding="utf-8") as f:
            f.write("\t".join([k, " ".join([a[0]] + a[2:]), a[1], s]) + "\n")
        return 0
    do, verbose = "--try" in argv, "-v" in argv
    mode, keep = int(argv[argv.index("--mode") + 1]) if "--mode" in argv else 0, "--keep" in argv
    if "--undo" in argv:
        return undo(argv[argv.index("--undo") + 1])
    a = [x for x in argv if not x.startswith("-") and not x.isdigit()]
    if "--plan" not in argv:
        todo = [(a[0], a[1])]
    else:
        lv = ("high", "medium") if "medium" in a else ("high",)
        only = argv[argv.index("--only") + 1] if "--only" in argv else ""
        limit = int(argv[argv.index("--limit") + 1]) if "--limit" in argv else 999
        with open(os.path.join(ROOT, "config", "xcu", "file_moves.csv"), encoding="utf-8") as f:
            q = list(csv.DictReader(f))
        g = collections.OrderedDict()
        for x in q:
            g.setdefault(x["from"], []).append(x)
        todo = []
        for fr, xs in g.items():
            p = os.path.join(ROOT, fr)
            if len({x["to"] for x in xs}) != 1 or any(x["confidence"] not in lv for x in xs) or not os.path.exists(p) or not os.path.exists(os.path.join(ROOT, xs[0]["to"])):
                continue
            if {int(v, 16) for v in ANN.findall(rd(p))} != {int(x["va"], 16) for x in xs} or only not in fr + " " + xs[0]["to"]:
                continue
            todo.append((fr, xs[0]["to"]))
        todo = todo[:limit]
    n = collections.Counter()
    for fr, to in todo:
        k, s = attempt(fr, to, do, verbose, mode, keep)
        n[k] += 1
        print("%-8s %s -> %s: %s" % (k, fr[4:], to[4:], s), flush=True)
        if do:
            os.makedirs(os.path.dirname(LOG), exist_ok=True)
            with open(LOG, "a", encoding="utf-8") as f:
                f.write("\t".join([k, fr, to, s]) + "\n")
    print(dict(n), "done")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
