"""(i5v/i6v) Which real objects does a function need? Halves the whole-program link's object list.

Some functions score better in the whole-program link (tools/ltcgfull.py) than in their harness, because the link has
real bodies the harness lacks. This tool links a finished run's objects again and again, dropping chunks (halves, then
quarters, ..), and keeps a chunk out while the function still scores what the full link gives. What is left is the set
of translation units to add to the function's harness. tools/subscan.py adds ONE object at a time to the function's own
TU; this one also finds sets of several objects.

    python tools/objset.py DIR 0xVA MAPNAME CORE[,CORE..] [--time 1500] [--out DIR2] [--link-timeout 600]
    python tools/objset.py DIR 0xVA MAPNAME --sets A,B/A,C [--norest]

DIR      a finished ltcgfull output dir with link.rsp and its objects (only read)
MAPNAME  a substring of the function's symbol in the link's map (SetupGame, Func_10DD20)
CORE     object names (as in link.rsp: the src path with `__` for `/`) that are always kept: the function's own TU first
--time   wall-clock budget in seconds for the whole search (default 1500). The best set so far is in keep.txt when it
         runs out; one link takes 5-70 s, so give a background run its own poll
--sets   score the given object sets (`/` between sets) and stop: a check of a set, or of a guess
--norest with --sets: leave out the /EXPORT lines and the native / library objects as well (nearer to a harness link)

Output: one line per link (objects kept, score), `RESULT` with the names left, and keep.txt in the output dir
(default build/objset/<va>/). Scores are harness scores (0 = MATCH), so they compare with tuscore.py's.
A score equal to the core's own means that the link has nothing the function lacks: stop there.
Memory: one Link.Exe with the whole object list takes about 1.3 GB; run one at a time.
"""
import argparse
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import harness  # noqa: E402
import repo_paths  # noqa: E402
import tsweep  # noqa: E402


def is_obj(line):
    return line.strip().strip('"').lower().endswith(".obj") and not line.startswith("/")


def base(line):
    """Object name of a link.rsp line: `"D:\\..\\obj\\world__props.obj"` -> world__props."""
    return line.strip().strip('"').replace("\\", "/").rsplit("/", 1)[-1][:-4]


def is_src(line):
    """An object compiled from src/ (ltcgfull puts those in its obj\\ dir), not a stand-in, native or library one."""
    return is_obj(line) and "/obj/" in line.replace("\\", "/")


def filter_rsp(lines, keep, outdir):
    """link.rsp's lines with only the `keep` source objects, and the output names moved to outdir."""
    k = set(keep)
    out = []
    for l in lines:
        if is_src(l) and l not in k:
            continue
        u = l.upper()
        for opt, ext in (("/OUT:", "dll"), ("/MAP:", "map"), ("/IMPLIB:", "lib")):
            if u.startswith(opt):
                l = '%s"%s"' % (opt, os.path.join(outdir, "game." + ext))
        out.append(l)
    return out


def dead_exports(lines, output):
    """The /EXPORT lines of `lines` whose symbol the linker's output calls unresolved."""
    names = {n.lstrip("_") for n in re.findall(r"unresolved external symbol (?:\"[^\"]*\" \()?([^\s)]+)", output)}
    return {l for l in lines if l.startswith("/EXPORT:") and l[8:].split(",")[0].split("=")[0].strip('"').lstrip("_") in names}


def reduce_set(cur, test, full, stop, found=None):
    """Delta debugging: drops chunks of `cur` while test(kept) == full. `stop()` ends the search early."""
    n = 2
    while len(cur) > 1 and not stop():
        size = max(1, len(cur) // n)
        hit = False
        for i in range(0, len(cur), size):
            if stop():
                break
            k = cur[:i] + cur[i + size:]
            if test(k) == full:
                cur, hit = k, True
                n = max(2, n - 1)
                if found:
                    found(cur)
                break
        if not hit:
            if size == 1:
                break
            n = min(len(cur), n * 2)
    return cur


class Linker:
    def __init__(self, lines, va, name, out, link_timeout, deadline=None):
        self.lines, self.va, self.name, self.out, self.lt = lines, va, name, os.path.abspath(out), link_timeout
        self.deadline = deadline
        self.sc = tsweep.Scorer()
        self.t0 = time.time()
        self.links = 0
        os.makedirs(self.out, exist_ok=True)

    def score(self, keep):
        """The function's score in a link of `keep` + every other line of link.rsp; None if there is no link / symbol."""
        self.links += 1
        p = lambda f: os.path.join(self.out, f)
        t = time.time()
        r = self._link(keep, p)
        for _ in range(4):
            # an /EXPORT whose function sat in a dropped object fails the link in spite of /FORCE: leave those out
            gone = set() if r is None or os.path.exists(p("game.map")) else dead_exports(self.lines, r)
            if not gone:
                break
            keep_l = [l for l in filter_rsp(self.lines, keep, self.out) if l not in gone]
            r = self._link(keep, p, keep_l)
        return self._read(keep, p, r, t)

    def _link(self, keep, p, lines=None):
        """One link; the program's output, or None after a timeout."""
        with open(p("link.rsp"), "w") as f:
            f.write("\n".join(lines or filter_rsp(self.lines, keep, self.out)) + "\n")
        for f in ("game.dll", "game.map"):
            if os.path.exists(p(f)):
                os.remove(p(f))
        # ltcgfull's own flags are not in link.rsp's first lines for every run: give them again (repeats are harmless)
        cmd = [sys.executable, os.path.join(ROOT, "tools", "xdk.py"), "link", "/nologo", "/DLL", "/NOENTRY",
               "/NODEFAULTLIB", "/OPT:NOREF", "/LTCG", "/FORCE:UNRESOLVED", "/FORCE:MULTIPLE", "/MAP:" + p("game.map"),
               "/OUT:" + p("game.dll"), "@" + p("link.rsp")]
        limit = self.lt
        if self.deadline:
            limit = max(5, min(limit, self.deadline - time.time()))
        try:
            r = subprocess.run(cmd, capture_output=True, text=True, timeout=limit, cwd=ROOT,
                               env=dict(os.environ, MSYS_NO_PATHCONV="1"))
        except subprocess.TimeoutExpired:
            print("  %d objects: link stopped after %.0f s" % (len(keep), limit), flush=True)
            return None
        return r.stdout + r.stderr

    def _read(self, keep, p, r, t):
        if r is None:
            return None
        if not os.path.exists(p("game.map")):
            print("  %d objects: link failed: %s" % (len(keep), r[-300:]), flush=True)
            return None
        b, tva, text = harness.pe_text(p("game.dll"))
        syms = harness.map_symbols(p("game.map"))
        hit = [s for s in syms if self.name in s]
        if not hit:
            print("  %d objects: no symbol with %r in the map" % (len(keep), self.name), flush=True)
            return None
        if len(hit) > 1 and self.links == 1:
            print("  note: %d symbols contain %r, using %s" % (len(hit), self.name, hit[0]), flush=True)
        a = syms[hit[0]]
        end = min((x for x in syms.values() if x > a), default=None)
        v = harness.score(self.sc.orig_ins(self.va), harness.func_insns(text[a - tva:], a, end), self.sc.oimg,
                          (b, b + 0x1000000))
        print("  %d objects: %s  (%.0f s, total %.0f)" % (len(keep), v, time.time() - t, time.time() - self.t0), flush=True)
        return v


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir")
    ap.add_argument("va", type=lambda s: int(s, 16))
    ap.add_argument("name")
    ap.add_argument("core", nargs="?", default="")
    ap.add_argument("--sets")
    ap.add_argument("--norest", action="store_true")
    ap.add_argument("--time", type=float, default=1500)
    ap.add_argument("--link-timeout", type=float, default=600)
    ap.add_argument("--out")
    a = ap.parse_args()
    if not os.path.exists(repo_paths.orig("default.xbe")):
        sys.exit("objset: no %s" % repo_paths.orig("default.xbe"))
    rsp = os.path.join(a.dir, "link.rsp")
    if not os.path.exists(rsp):
        sys.exit("objset: no %s: give a finished ltcgfull output dir" % rsp)
    if not a.core and not a.sets:
        ap.error("give CORE object names, or --sets")
    with open(rsp) as f:
        lines = [l.rstrip("\n") for l in f if l.strip()]
    if a.norest:
        lines = [l for l in lines if not l.startswith("/EXPORT") and (is_src(l) or not is_obj(l))]
    src = [l for l in lines if is_src(l)]
    names = {base(l) for l in src}
    want = set((a.core or "").split(",")) | {n for s in (a.sets or "").split("/") for n in s.split(",")}
    bad = sorted(n for n in want if n and n not in names)
    if bad:
        sys.exit("objset: not in link.rsp: %s (%d source objects, e.g. %s)" % (", ".join(bad), len(src), base(src[0]) if src else "-"))
    end = time.time() + a.time
    lk = Linker(lines, a.va, a.name, a.out or os.path.join(ROOT, "build", "objset", "%x" % a.va), a.link_timeout, end)
    pick = lambda ns: [l for l in src if base(l) in ns]
    stop = lambda: time.time() > end
    if a.sets:
        for s in a.sets.split("/"):
            if stop():
                sys.exit("objset: time budget used up")
            print(s)
            lk.score(pick(set(s.split(","))))
        return
    core = pick(set(a.core.split(",")))
    cs = set(core)
    print("%d source objects; core %s" % (len(src), [base(l) for l in core]), flush=True)
    s0, full = lk.score(core), lk.score(src)
    if full is None:
        sys.exit("objset: the full link gives no score (see above)")
    if s0 == full:
        print("RESULT 0: the core alone scores %s, as the full link does" % full)
        return

    def found(cur):
        with open(os.path.join(lk.out, "keep.txt"), "w") as f:
            f.write("\n".join(base(l) for l in cur) + "\n")

    test = lambda k: lk.score([l for l in src if l in cs or l in set(k)])
    cur = reduce_set([l for l in src if l not in cs], test, full, stop, found)
    print("RESULT %d%s: %s  (core %s, full link %s, %d links)" % (
        len(cur), " (time budget used up: not minimal)" if stop() else "", " ".join(base(l) for l in cur[:80]), s0, full, lk.links))


if __name__ == "__main__":
    main()
