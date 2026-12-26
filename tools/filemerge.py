"""Put one source file into another one of the same folder, harness included, and keep it only when nothing is lost (q2x).

usage: python tools/filemerge.py src/game/game_003.cpp src/game/game_002.cpp [--try] [-v]
       python tools/filemerge.py --plan [high|medium] [--only TEXT] [--try] [--limit N]    # the merges of config/xcu/file_moves.csv whose whole
                                                                                         # file goes to one other file (a dry run without --try)

Source: B gets A's includes it does not have, then A's other items (tools/funcsort.py), before B's first function when A's functions come first,
else behind its last item; an item both files have word for word stands once. Functions that interleave are sorted (funcsort.resort).
Harness: `A.x.cpp` becomes `B.A_x.cpp`, its HarnessEntry gets the name HarnessEntry_A. A definition of a function or an object that B's side has too
is left out of A's part; a stand-in for a function that is now in the merged source goes from both. References to the old paths follow in
harness/, config/symbols.csv and config/inobject_keep.txt.
--try: writes, builds B and every harness that includes one of the two sources (tools/progress.py --no-map, one after another), and puts every file
back as it was unless all functions match. Log: build/reports/filemerge.tsv. Tests: tools/test_filesplit.py.
"""
import collections
import csv
import glob
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from filesplit import ANN, Refused, kind, pieces, prototype, rd, stem, wr  # noqa: E402
from funcsort import declares, resort, strip  # noqa: E402

LOG = os.path.join(ROOT, "build", "reports", "filemerge.tsv")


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
                if m and m.group(1) not in inc:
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
    part = "\n// ---- %s.cpp until q2x (tools/filemerge.py) ----\n" % na + "".join(body).strip("\n") + "\n"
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
    if os.path.dirname(sa) != os.path.dirname(sb):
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
    names, got = {}, set()
    for p in fb:
        t = lf(p)
        its = pieces(t)
        keep = [x for x in its if not defines(x) or not defines(x) <= real]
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
            + "\n\n// ---- the driver of %s.cpp until q2x (tools/filemerge.py) ----\n" % na + "".join(rest).strip("\n") + "\n"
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
        if any(kind(x) not in ("include", "comment", "copy", "directive") for x in its) or any("src/" in x or ".cpp" in x for x in its if kind(x) == "include"):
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
                    if not new:
                        raise Refused("a harness includes %s, which gives nothing any more" % old)
                    n = re.sub(r'(include\s+"[^"\n]*)%s"' % re.escape(old), r'\1%s"' % new, n)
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


def attempt(a, b, do, verbose):
    k, s = attempt_(a, b, do, verbose, 1)
    if k == "BACK":
        k, t = attempt_(a, b, do, verbose, 2)
        s = t if k != "BACK" else "%s || separate: %s" % (s, t)
    return k, s


def attempt_(a, b, do, verbose, mode):
    try:
        out, hosts = plan(a, b, mode)
    except Refused as e:
        return "REFUSED", str(e)
    if not do:
        return "PLAN", "%d files, hosts %s" % (len(out), " ".join(hosts))
    for p in (a, b):
        r = subprocess.run(["git", "-C", ROOT, "status", "--short", p], capture_output=True, text=True).stdout
        cut = glob.glob(os.path.join(ROOT, "harness", stem(p)) + ".*_src.cpp")          # tools/filesplit.py changed it
        if r.startswith(" M") and "q2x" not in rd(os.path.join(ROOT, p)) and not cut:
            return "REFUSED", "changed by somebody else: " + p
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
    try:
        put(out)
        for n in range(12):                                 # one name defined twice: A's copy goes
            t = harness(stem(b))
            x = repair(out, a, b, t)
            if not x:
                break
            put(x)
        for tu in [stem(b)] + hosts:
            ok, s = build(tu)
            say.append(s.strip())
            if not ok:
                if verbose:
                    print("\n".join("    " + e[:210] for e in list(dict.fromkeys(re.findall(r"error (?:C|LNK)\d+:? ?.*|^DIFF.*|.*not found.*", harness(tu), re.M)))[:7]))
                put(before, True)
                return "BACK", " | ".join(say[-1:])
    except BaseException:
        put(before, True)
        raise
    return "MERGED", " | ".join(say)


def harness(tu):
    import progress
    fs = progress.tu_files(os.path.normpath(os.path.join(ROOT, "src", tu + ".cpp")))[1]
    r = subprocess.run([sys.executable, os.path.join(HERE, "harness.py"), *fs, "--flags", progress.FLAGS], cwd=ROOT, capture_output=True, text=True, timeout=600)
    return r.stdout + r.stderr


def repair(out, a, b, text):
    """{path: text} with the later definition of a name that is defined twice left out (an object: declared instead)"""
    names = re.findall(r"error C2(?:086|370|371|374|011): '([^']+)'", text) + re.findall(r"error C2084: function '([^']+)'", text) + re.findall(r'error LNK2005: "?([^"\n]+?)"? ?(?:\(\?|already)', text)
    na, nb = os.path.basename(stem(a)), os.path.basename(stem(b))
    new = {}
    for full in dict.fromkeys(names):
        m = re.search(r"((?:\w+::)*~?\w+)\s*\(", full) if "(" in full and "(__" not in full else re.search(r"::\* (\w+)\)", full) or re.search(r"(\w+)\s*(?:\[[^\]]*\])*\s*$", full)
        if not m:
            continue
        nm = m.group(1).lstrip("_") if full.startswith("_") else m.group(1)
        for p in sorted((p for p, t in out.items() if t and (os.sep + "harness" + os.sep) in p and os.path.basename(p).startswith(nb + ".")), key=lambda p: "." + na + "_" not in p):
            its = pieces(out[p])
            hit = [i for i, x in enumerate(its) if nm in {d.split("/")[0] for d in defines(x)}
                   or re.match(r"const\b[^=;(]*\b%s\s*\[[^=;]*=" % re.escape(nm), " ".join(strip(x).split()))]
            if not hit:                                     # A's first, else B's own against a stand-in header that now defines it
                continue
            i = hit[-1]
            keep = "".join(x + "\n" for x in its[i].split("\n") if x.startswith("// ----"))
            its[i] = keep + (prototype(its[i]) if kind(its[i]) == "object" else "")
            out[p] = new[p] = "".join(its)
            break
    return new


def main(argv):
    do, verbose = "--try" in argv, "-v" in argv
    a = [x for x in argv if not x.startswith("-")]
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
        k, s = attempt(fr, to, do, verbose)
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
