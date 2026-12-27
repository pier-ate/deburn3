"""Frame-shape audit: original vs harness build, per annotated function (esc34).

For every `// FUNCTION:` target of the given src/ TUs, classifies the prologue of the original and of
our latest harness build (build/harness/src__<tu>/case.dll, as left by progress.py / tryfn.py / harness.py;
pass --build to rebuild first) and lists the functions whose *frame shape* differs:

    realign16 / realign8   push ebp; mov ebp,esp; and esp,-16/-8  (a realigning function, R7b)
    ebp                    EBP frame without `and esp`
    plain                  no EBP frame
plus the `sub esp,N` frame size and a dead `push ecx` pad (aligned-entry callee, R7b).

    python tools/alignaudit.py src/ai/aiplanner.cpp [src/... ...]   # mismatching frames only
    python tools/alignaudit.py --list build/esc/align.txt         # lines "0x<va> src/<tu>.cpp"
    python tools/alignaudit.py src/x.cpp --all                     # every target, also equal frames
    python tools/alignaudit.py src/x.cpp --build                   # rebuild the TU harness first

Classes printed (see docs/research/ltcg-matching.md "esc34"):
    AND-MISSING   game realigns, ours does not       -> missing aligned local/temporary (W) or provider shape
    AND-EXTRA     ours realigns, game does not       -> an aligned object in our body / a driver context
    AND-WIDTH     both realign, -8 vs -16            -> CVec2 (8) vs CVec4/__m128 (16) object
    PAD           same kind, push-ecx pad or sub esp differs (aligned entry vs not: caller context)
    SIZE          same kind and pad, only the frame size differs (locals / temporaries)
"""
import argparse
import glob
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import harness  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"


def frame(ins):
    """Prologue shape from the first instructions (up to the first call/branch)."""
    kind, sub, pad, pushes = "plain", 0, False, []
    for i in ins[:16]:
        m, op = i.mnemonic, i.op_str
        if m == "call" or m.startswith("j") or m == "ret":
            break
        if m == "push" and op == "ebp":
            kind = "ebp"
        elif m == "and" and op.startswith("esp,"):
            v = int(op.split(",")[1].strip(), 16) & 0xFFFFFFFF
            kind = "realign%d" % ((-v) & 0xFFFFFFFF)
        elif m == "sub" and op.startswith("esp,"):
            sub += int(op.split(",")[1].strip(), 0)
        elif m == "push":
            pushes.append(op)
    # a `push ecx` in the prologue that is not a saved register = alignment pad / 4-byte slot
    pad = "ecx" in pushes
    return {"kind": kind, "sub": sub, "pad": pad}


def fmt(f):
    return "%s%s sub=%#x" % (f["kind"], "+pad" if f["pad"] else "", f["sub"])


def classify(o, n):
    if o == n:
        return None
    ok, nk = o["kind"], n["kind"]
    if ok.startswith("realign") and not nk.startswith("realign"):
        return "AND-MISSING"
    if nk.startswith("realign") and not ok.startswith("realign"):
        return "AND-EXTRA"
    if ok != nk:
        return "AND-WIDTH" if ok.startswith("realign") else "EBP"
    if o["pad"] != n["pad"]:
        return "PAD"
    return "SIZE"


def audit(tu, want=None, show_all=False, build=False):
    tu = tu.replace("\\", "/")
    rel = os.path.relpath(os.path.join(ROOT, tu), os.path.join(ROOT, "src"))
    base = os.path.join(ROOT, "harness", os.path.splitext(rel)[0])
    outdir = os.path.join(ROOT, "build", "harness", os.path.splitext(tu)[0].replace("/", "__"))
    if build:
        extras = sorted(glob.glob(base + ".*.cpp"))
        drv = base + ".drv.cpp"
        files = [tu] + ([drv] if os.path.exists(drv) else []) + [e for e in extras if e != drv]
        subprocess.run([sys.executable, os.path.join(ROOT, "tools", "harness.py"), *files, "--flags", FLAGS],
                       capture_output=True, cwd=ROOT)
    dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
    if not os.path.exists(dll):
        print("%s: no harness build (run progress.py on it or pass --build)" % tu)
        return []
    src = open(os.path.join(ROOT, tu), encoding="utf-8", errors="replace").read()
    nonm = {int(v, 16) for v in re.findall(r"FUNCTION:\s*(0x[0-9a-fA-F]+)[^\n]*NONMATCHING", src)}
    tbase, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    new_starts = sorted(set(syms.values()))
    orig = audit.orig = getattr(audit, "orig", None) or Xbe(repo_paths.orig("default.xbe"))
    ostarts = audit.ostarts = getattr(audit, "ostarts", None) or harness.original_function_starts()
    rows = []
    for va_s, name in harness.find_targets([os.path.join(ROOT, tu)]):
        va = int(va_s, 16)
        if want and va not in want:
            continue
        cand = [s for s in syms if name in s]
        if len(cand) > 1 and name in syms:
            cand = [name]
        if len(cand) != 1:
            rows.append((va, tu, "NOSYM", "", ""))
            continue
        sva = syms[cand[0]]
        o_end = next((f for f in ostarts if f > va), None)
        o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
        n = harness.func_insns(text[sva - tva:], sva, next((v for v in new_starts if v > sva), None))
        fo, fn = frame(o), frame(n)
        c = classify(fo, fn)
        if c or show_all:
            rows.append((va, tu, c or "same", fmt(fo), fmt(fn), "NM" if va in nonm else "ok"))
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("tus", nargs="*")
    ap.add_argument("--list", help="file of 'va tu' lines")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--build", action="store_true")
    a = ap.parse_args()
    jobs = {}
    for t in a.tus:
        jobs.setdefault(t, None)
    if a.list:
        for line in open(a.list, encoding="utf-8").read().splitlines():
            p = line.split()
            if len(p) >= 2:
                s = jobs.setdefault(p[1], set())
                if s is not None:
                    s.add(int(p[0], 16))
    for tu, want in jobs.items():
        for r in audit(tu, want, a.all, a.build):
            print("%#08x %-12s game=%-24s ours=%-24s %s  %s" % (r[0], r[2], r[3], r[4],
                                                              r[5] if len(r) > 5 else "", r[1]))


if __name__ == "__main__":
    main()
