"""The source permuter for RenderWare files (C without /GL), scored with rwmatch.py instead of the harness.

    python tools/rwperm.py src/renderware/driver/xbox/xbdevice.c 0x1DD7F0 --time 150
    python tools/rwperm.py src/renderware/src/pipe/p2/p2dep.c 0x1ECB20 --file build/x/draft.c --also _rxChaseDependencies

--file starts from a changed copy of the file (kept under build/), --also names functions that have to keep matching (+50 each if not).
Nothing in src/ is written: the finds are build/rwperm/<file>__<va>[_seed]/best.cpp and match.cpp. Read a find before taking it over: a
variant can leave out or change something that the score sees as one row only. A variant that reads an unset variable (C4700, C4701) is
refused. Every variant is a full compile of the file, about 15 to 40 a second with 8 to 14 workers.

Our own mutators declare variables between statements, which C does not allow, so most of their variants fail; decomp-permuter's (--gen dp)
do not. It reads `sizeof(A) * n + sizeof(B)` as a cast and then writes C that does not compile: put the numbers in the copy.
"""
import argparse
import copy
import glob
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rwmatch  # noqa: E402
from permuter_core.search import Adapter, BuildFailed, Options, Search  # noqa: E402

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
OUT = os.path.join(ROOT, "build", "rwperm")


class RwAdapter(Adapter):
    def __init__(self, src, va, start, also):
        self.src, self.va, self.start, self.also = src, va, start, also
        self.name = f"{os.path.basename(src)} {va:#x}"

    def source(self):
        return open(self.start, encoding="utf-8", newline="").read().replace("\r\n", "\n")

    def anchor(self, text):
        m = re.search(rf"//\s*FUNCTION:\s*0x0*{self.va:X}\b", text, re.I)
        if not m:
            raise SystemExit(f"no // FUNCTION: {self.va:#x} in {self.start}")
        return m.end()

    def type_sources(self):
        return glob.glob(os.path.join(ROOT, "include", "renderware", "**", "*.h"), recursive=True) + [self.src]

    def names(self):
        """the addresses of all names, read once per process (another writer can hold a source file for a moment)"""
        for _ in range(20):
            if hasattr(self, "_names"):
                break
            try:
                self._names = rwmatch.Names([])
            except (PermissionError, FileNotFoundError):
                time.sleep(1)
        return self._names

    def __getstate__(self):
        return {k: v for k, v in self.__dict__.items() if k != "_names"}

    def evaluate(self, text, workdir, show=False):
        os.makedirs(workdir, exist_ok=True)
        p = os.path.join(os.path.abspath(workdir), "variant")
        for attempt in range(20):
            try:
                with open(p + ".c", "w", encoding="utf-8", newline="") as f:
                    f.write(text)
                break
            except PermissionError:
                time.sleep(0.1)
        t0 = time.perf_counter()
        names = copy.copy(self.names())
        names.ours = dict(names.ours)
        f = rwmatch.File(p + ".c", names, None, p + ".obj")
        r = next((r for r in f.results if r["va"] == self.va), None)
        if r is None or "body" not in r or "C4700" in f.log or "C4701" in f.log:
            raise BuildFailed(f.log[:2000])
        score = 0 if r["ok"] else max(1, rwmatch.diff(r, f)[1])
        for name in self.also:
            if not any(x["name"] == name and x["ok"] for x in f.results):
                score += 50
        return score, {"compile": time.perf_counter() - t0}, ("" if show else None), None

    def dp_header(self):
        import permuter_dp
        return permuter_dp.tu_header(self.src, [os.path.join(ROOT, "include", "renderware"), os.path.join(ROOT, "include"), ROOT])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src")
    ap.add_argument("va")
    ap.add_argument("--time", type=float, default=150, help="seconds (150)")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--gen", default="mix", choices=("own", "dp", "mix"))
    ap.add_argument("--seed", type=int)
    ap.add_argument("--file", help="start from this copy")
    ap.add_argument("--also", action="append", default=[], help="a function that has to keep matching")
    ap.add_argument("--sideways", type=float, default=0.03)
    a = ap.parse_args()
    va = int(a.va, 16)
    ad = RwAdapter(os.path.abspath(a.src), va, os.path.abspath(a.file or a.src), a.also)
    out = os.path.join(OUT, f"{os.path.basename(a.src)}__{va:#x}" + (f"_{a.seed}" if a.seed else ""))
    r = Search(ad, out, Options(time=a.time, jobs=a.jobs, gen=a.gen, seed=a.seed, semantic=False, sideways=a.sideways)).run()
    sys.exit(0 if r.get("matched") else 1)


if __name__ == "__main__":
    main()
