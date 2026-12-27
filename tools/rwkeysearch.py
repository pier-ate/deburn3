"""which changed ranks bring a function nearer to the game's code: every value's rank raised and lowered (tools/rwtrace.py --keys), the best kept, and again
usage: python tools/rwkeysearch.py <file.c> <0xva> [--choice ".."] [--steps 2] [--deltas 3000,-3000,300,-300] [--start "name/no+n,.."] [--time 200] [--jobs 10] [--top 12] [--only a,b]
The answer says which value the original coloured earlier or later, not which source does it."""
import argparse
import concurrent.futures as cf
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import regorder as G  # noqa: E402
import rwmatch as R  # noqa: E402
import rwtrace as T  # noqa: E402


def one(file, va, choice, keys):
    job = T.Job(file, va, choice)
    try:
        ranks, _ = T.changed(job, T.parse_keys(keys))
        r, f = job.result()
        return keys, (0 if r["ok"] else R.diff(r, f)[1]), r["size"], len(ranks)
    except (SystemExit, Exception) as e:
        return keys, 9999, 0, str(e)[:80]
    finally:
        job.close()


def values(file, va, choice):
    job = T.Job(file, va, choice)
    try:
        t = G.trace(job.command(), "_" + job.name, limit=100)
        out = []
        for i, r in enumerate(G.walk(t)):
            for e in r["pick"]:
                w = e[1] if len(e) > 1 and isinstance(e[1], dict) else None
                if w and "no" in w:
                    n = T.label(w)
                    if n not in out and not n.startswith("7:") and " " not in n:
                        out.append(n)
        for line in T.all_ranks(t, job.line0):
            n = line.split()[0]
            if n not in out and not n.startswith("7:"):
                out.append(n)
        return out
    finally:
        job.close()


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("file")
    ap.add_argument("va")
    ap.add_argument("--choice", default="")
    ap.add_argument("--steps", type=int, default=2)
    ap.add_argument("--deltas", default="3000,-3000,300,-300")
    ap.add_argument("--start", default="")
    ap.add_argument("--time", type=int, default=200)
    ap.add_argument("--jobs", type=int, default=10)
    ap.add_argument("--top", type=int, default=12)
    ap.add_argument("--only", default="")
    ap.add_argument("--beam", type=int, default=1)
    a = ap.parse_args()
    end = time.time() + a.time
    choice = [int(x) for x in a.choice.replace(",", " ").split()]
    vals = [v for v in a.only.split(",") if v] or values(a.file, a.va, choice)
    deltas = [int(x) for x in a.deltas.split(",")]
    print(len(vals), "values", flush=True)
    base = [a.start]
    seen = {}
    with cf.ProcessPoolExecutor(a.jobs) as ex:
        for step in range(a.steps):
            todo = []
            for b in base:
                if step == 0:
                    todo.append(b)
                have = {k.rsplit("+", 1)[0].rsplit("-", 1)[0] for k in b.split(",") if k}
                todo += [(b + "," if b else "") + v + "%+d" % d for v in vals for d in deltas if v not in have]
            todo = [t for t in dict.fromkeys(todo) if t not in seen]
            fut = [ex.submit(one, a.file, a.va, choice, k) for k in todo]
            got = []
            for f in fut:
                left = end - time.time()
                if left <= 0:
                    f.cancel()
                    continue
                try:
                    k, rows, size, n = f.result(timeout=left)
                except cf.TimeoutError:
                    continue
                seen[k] = (rows, size, n)
                got.append((rows, k, size, n))
            got.sort(key=lambda t: (t[0], len(t[1])))
            print("step", step + 1, len(got), "of", len(todo), "runs, %d s left" % (end - time.time()), flush=True)
            last = None
            shown = 0
            for rows, k, size, n in got:
                if (rows, size) == last and shown >= a.top // 2:
                    continue
                print("  %5d rows %5d bytes  %s   (%s changed)" % (rows, size, k or "-", n), flush=True)
                last = (rows, size)
                shown += 1
                if shown >= a.top:
                    break
            if not got or got[0][0] == 0 or time.time() > end:
                break
            base = [k for rows, k, size, n in got[:a.beam]]
        ex.shutdown(wait=False, cancel_futures=True)
