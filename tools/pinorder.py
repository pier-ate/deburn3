"""Drop the CONV_STACK pins of a callee and look for the parameter order that gives the game's convention without them.

    python tools/pinorder.py TU FUNC [--mode last|insert|all] [--time 200] [--jobs 2] [--keep NAME,..] [--orders 0123,..]

TU is the caller's file (vehicle/hullcollision), FUNC the callee's plain name. Every order is built in a scratch copy under
build/pinorder/ (repo files untouched): FUNC's parameters are reordered in the TU, its harness files and every header
under include/ that names it (tools/reorderargs.py's rewrite), all CONV_* pins inside FUNC's body are removed (--keep:
leave those on the named parameters), and the whole TU is scored with tuscore.py. A pinned pointer parameter makes the callers' locals
escape and moves their stack slots although the callee itself matches (0x10B400: 0x10B500 112 -> 6; ltcg-matching.md).
Modes: last = the pinned parameters first in their order, the others behind them in every order; insert (default) = the
others at every place; all = every permutation. Prints the orders whose change is not neutral, best first; "=" on FUNC
means that the callee still has its old score in this TU. Orders are written as reorderargs.py wants them."""
import argparse
import itertools
import os
import re
import shutil
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import harness  # noqa: E402
import reorderargs  # noqa: E402
import tsweep  # noqa: E402
import tuscore  # noqa: E402

FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
PIN = re.compile(r"[ \t]*CONV_(?:STACK|STACK_ASM|EXPOSE|EXPOSE_BYTE)\((\w+)\);?")


def read(p):
    with open(p, encoding="utf-8", errors="replace") as f:
        return f.read()


def body_span(text, func):
    """(start of the parameter list's bracket, end of the body) of FUNC's definition in text, or None."""
    for m in re.finditer(r"(?<![A-Za-z0-9_])" + re.escape(func) + r"\(", text):
        args, end = reorderargs.split_args(text, m.end() - 1)
        if args is None:
            continue
        k = re.match(r"\s*(?:const\s*)?(?://[^\n]*\s*)?\{", text[end + 1:])
        if not k or "\n" in text[m.start():end] and ";" in text[m.start():end]:
            continue
        i = end + k.end()
        depth = 0
        for j in range(i, len(text)):
            if text[j] == "{":
                depth += 1
            elif text[j] == "}":
                depth -= 1
                if depth == 0:
                    return m.end() - 1, j + 1, args
    return None


def unpin(text, func, keep):
    s = body_span(text, func)
    if not s:
        return text, []
    pins = []

    def cut(m):
        if m.group(1) in keep:
            return m.group(0)
        pins.append(m.group(1))
        return ""
    return text[:s[0]] + PIN.sub(cut, text[s[0]:s[1]]) + text[s[1]:], pins


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tu")
    ap.add_argument("func")
    ap.add_argument("--mode", default="insert", choices=("last", "insert", "all"))
    ap.add_argument("--time", type=float, default=200)
    ap.add_argument("--jobs", type=int, default=2)
    ap.add_argument("--keep", default="")
    ap.add_argument("--orders", default="")
    a = ap.parse_args()
    t0 = time.time()
    src = tsweep.find_tu(a.tu)
    rel, cases = tsweep.tu_cases(src)
    lflags = harness.link_flags(cases)
    keep = [k for k in a.keep.split(",") if k]
    rx = re.compile(r"(?<![A-Za-z0-9_])" + re.escape(a.func) + r"\(")
    texts = {c: read(c) for c in cases}
    incs = {}                       # real bodies that a harness file includes, and headers
    for p, r in list(reorderargs.files("include")):
        t = read(p)
        if rx.search(t):
            incs[p] = t
    for c, t in list(texts.items()):
        for m in re.finditer(r'#include "([^"]+\.cpp)"', t):
            p = os.path.normpath(os.path.join(os.path.dirname(c), m.group(1)))
            if not os.path.exists(p):
                p = os.path.join(ROOT, "src", m.group(1))
            if os.path.exists(p) and rx.search(read(p)):
                incs[p] = read(p)
    where, params, pins = None, None, []
    for p, t in list(texts.items()) + list(incs.items()):
        s = body_span(t, a.func)
        if s and (where is None or PIN.search(t[s[0]:s[1]])):
            where, params = p, [x.strip() for x in s[2]]
            pins = PIN.findall(t[s[0]:s[1]])
    if not where:
        sys.exit("no body of %s in this TU's harness" % a.func)
    names = [re.findall(r"\w+", p)[-1] for p in params]
    pinned = [i for i, n in enumerate(names) if n in pins]
    n = len(params)
    print(f"{a.func}({', '.join(params)}) in {os.path.relpath(where, ROOT)}; pinned {pins}")
    rest = [i for i in range(n) if i not in pinned]
    if a.orders:
        orders = [tuple(int(c, 16) for c in o) for o in a.orders.split(",")]
    elif a.mode == "last":
        orders = [tuple(pinned) + p for p in itertools.permutations(rest)]
    elif a.mode == "all":
        orders = list(itertools.permutations(range(n)))
    else:
        orders = [p for p in itertools.permutations(range(n)) if [i for i in p if i in pinned] == pinned]
        orders.sort(key=lambda p: sum(abs(x - i) for i, x in enumerate(p)))
    work = os.path.join(ROOT, "build", "pinorder", f"{a.tu.replace('/', '__')}__{a.func}")
    os.makedirs(work, exist_ok=True)
    support = harness.build_support(work)
    lock = threading.Lock()
    cache = {}                      # objects of case files that the order does not change

    def build(tag, order, drop=True):
        d = os.path.join(work, tag)
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
        try:
            inc = os.path.join(d, "inc")
            repl = {}
            for p, t in incs.items():
                t = reorderargs.reorder(t, a.func, order)[0]
                t = unpin(t, a.func, keep)[0] if drop else t
                r = os.path.relpath(p, os.path.join(ROOT, "include"))
                q = os.path.join(inc, r) if not r.startswith("..") else os.path.join(inc, "body_" + os.path.basename(p))
                os.makedirs(os.path.dirname(q), exist_ok=True)
                with open(q, "w", encoding="utf-8") as f:
                    f.write(t)
                if r.startswith(".."):
                    repl[p] = q
            objs = []
            for i, c in enumerate(cases):
                t = reorderargs.reorder(texts[c], a.func, order)[0]
                t = unpin(t, a.func, keep)[0] if drop else t
                for m in set(re.findall(r'#include "([^"]+\.cpp)"', t)):
                    for base in (os.path.dirname(c), os.path.join(ROOT, "src")):
                        p = os.path.normpath(os.path.join(base, m))
                        if p in repl:
                            t = t.replace(f'#include "{m}"', '#include "%s"' % repl[p].replace("\\", "/"))
                o = os.path.join(d, f"o{i}")
                os.makedirs(o)
                q = os.path.join(o, os.path.basename(c))
                with open(q, "w", encoding="utf-8") as f:
                    f.write(t)
                fl = FLAGS.replace("/GL", "") if ".nogl." in os.path.basename(c) else FLAGS
                objs.append(harness.compile_obj(q, fl, os.path.join(o, "v.obj"), extra_includes=(inc, os.path.dirname(c))))
            harness.link_dll(objs, support, FLAGS, d, lflags)
            with lock:
                return {va: x for va, x, _ in tuscore.scores(a.tu, d)}, ""
        except harness.BuildError as e:
            return None, "; ".join(x for x in str(e).splitlines() if "error" in x)[:160]
        finally:
            shutil.rmtree(d, ignore_errors=True)

    base, err = build("base", tuple(range(n)), drop=False)
    if base is None:
        sys.exit("base does not build: " + err)

    def job(k_o):
        k, o = k_o
        if time.time() - t0 > a.time:
            return o, None, "time"
        return (o,) + build(f"v{k}", o)
    rows, skipped = [], 0
    with ThreadPoolExecutor(a.jobs) as ex:
        for o, sc, err in ex.map(job, enumerate(orders)):
            if err == "time":
                skipped += 1
                continue
            if sc is None:
                rows.append((9e9, o, "FAIL " + err))
                continue
            lost = sum(1 for v, x in sc.items() if base.get(v) == 0 and x != 0)
            total = sum((x if x is not None else 9999) - (base.get(v) or 0) for v, x in sc.items())
            ch = " ".join(f"{v:#x}:{base.get(v)}->{x}" for v, x in sorted(sc.items()) if x != base.get(v))
            rows.append((lost * 1000 + total, o, f"lost {lost} total {total:+d}  {ch}"))
    rows.sort(key=lambda r: r[0])
    print(f"{len(rows)} of {len(orders)} orders built, {skipped} skipped (time), {time.time() - t0:.0f} s")
    seen = {}
    for s, o, t in rows:
        seen.setdefault(t, []).append("".join(f"{i:x}" for i in o))
    for t, os_ in list(seen.items())[:12]:
        print(f"  {' '.join(os_[:8])}{' ..+%d' % (len(os_) - 8) if len(os_) > 8 else ''}\n      {t[:400]}")


if __name__ == "__main__":
    main()
