"""Hill-climbing search over mutated function bodies, driven through an Adapter.

The core knows C/C++ source text and nothing about the project, compiler or target. An Adapter supplies:
the source text and where the function is, how to build and score a variant, and (optionally) how to write a
match back. See tools/permuter.py for the Burnout 3 / MSVC 7.1 LTCG adapter.
"""
import copy
import hashlib
import json
import os
import random
import re
import shutil
import threading
import time

from .cparse import ParseError, all_tokens, render_body, walk, decl_parts
from .check import problem
from .mutate import MUTATORS, Ctx, TypeDB
from .source import Func, parse_body
from .tidy import tidy_body


# Mutator weights for the cleanup phase (only token-reducing results are kept).
CLEAN_WEIGHTS = {"inline_local": 10, "drop_unused": 6, "access_simplify": 6, "cast_toggle": 3, "split_decl": 2,
                 "chain_assign": 2, "const_toggle": 2, "compound_assign": 2, "bool_return": 1, "loop_form": 1,
                 "guard_wrap": 1, "and_split": 1, "ternary_if": 1}


ERR_RE = re.compile(r"\((\d+)\)\s*:\s*(?:fatal )?error (\w+)")


def first_error(msg, text):
    """(error code, offending source line) of the first compiler error in a build log, as far as it can tell."""
    m = ERR_RE.search(msg)
    if not m:
        return "link", ""
    lines = text.splitlines()
    n = int(m.group(1))
    return m.group(2), (lines[n - 1].strip()[:160] if 0 < n <= len(lines) else "")


class BuildFailed(Exception):
    """A variant didn't compile or link (the adapter raises it; the search counts and discards the variant)."""


class Adapter:
    """Project/compiler-specific side of the permuter. Override the methods marked required."""

    #: short name used for the output directory
    name = "target"
    #: regexes for statements that must never move (matched against the rendered statement text)
    fixed_statements = ()

    def source(self):
        """Required: the full text of the source file holding the function."""
        raise NotImplementedError

    def anchor(self, text):
        """Required: an index in `text` from which the function's definition is the next one."""
        raise NotImplementedError

    def type_sources(self):
        """Files to grep for field/global/function types (used to type new temporaries). Optional."""
        return []

    def setup(self, outdir):
        """Build anything shared by all workers (once, before the search). Optional."""

    def evaluate(self, text, workdir, show=False):
        """Required: build the full source `text` in the private `workdir` and score the function.
        Returns (score, timings, diff): score 0 = match, lower is better; timings a dict of seconds per phase;
        diff a human-readable comparison when show is set, else None. Raises BuildFailed."""
        raise NotImplementedError

    def apply(self, text, say):
        """Optional: write a matching full source back to the project; returns True if kept."""
        say("this adapter has no apply step")
        return False


class Options:
    def __init__(self, **kw):
        self.time = kw.get("time", 600)
        self.iters = kw.get("iters", 0)
        self.jobs = kw.get("jobs", os.cpu_count() or 4)
        self.seed = kw.get("seed")
        self.restart = kw.get("restart", 40)
        self.weights = kw.get("weights")
        self.report_every = kw.get("report_every", 30)
        self.apply = kw.get("apply", False)
        self.max_growth = kw.get("max_growth", 1.6)
        self.cleanup = kw.get("cleanup", -1)      # seconds; -1 = automatic, 0 = off
        self.precheck = kw.get("precheck", True)  # static checks before building (check.py)
        self.adapt = kw.get("adapt", True)        # adaptive mutator weights from build failures and improvements
        self.tidy = kw.get("tidy", True)          # tidy pass on an exact match (tidy.py)


class Search:
    def __init__(self, adapter, outdir, opts):
        self.ad, self.opts, self.outdir = adapter, opts, outdir
        if os.path.isdir(outdir):
            for d in os.listdir(outdir):
                if d.startswith("w") and os.path.isdir(os.path.join(outdir, d)):
                    shutil.rmtree(os.path.join(outdir, d), ignore_errors=True)
        os.makedirs(outdir, exist_ok=True)
        self.text = adapter.source()
        self.anchor_pos = adapter.anchor(self.text)
        self.func = Func(self.text, self.anchor_pos)
        params, ret, cls = self.func.signature()
        self.root0 = None
        try:
            self.root0 = parse_body(self.func.body)
        except (ParseError, RecursionError, IndexError) as e:
            self.parse_error = str(e) or type(e).__name__
        locals_ = {p[1] for s in walk(self.root0) for v in ([s.toks] if s.kind == "decl" else [])
                   if (p := decl_parts(v))} if self.root0 else set()
        db = TypeDB(adapter.type_sources())
        self.ctx = Ctx(params, ret, db, cls, adapter.fixed_statements, locals_)
        # names visible from outside the body, which a local may shadow (for the use-before-declaration check)
        pre = re.sub(r"//[^\n]*|/\*.*?\*/", " ", self.text[:self.func.body_start], flags=re.S)
        self.outer = (db.globals | set(db.funcs) | set(re.findall(r"[A-Za-z_]\w*", pre))
                      | {n for c in self._class_chain(db, cls) for n in db.members.get(c, {})})
        self.precheck = opts.precheck
        if self.root0 is not None and self.precheck and (why := problem(self.root0, self.ctx, self.outer)):
            self.precheck = False       # the checks must accept the original; if not, they are wrong here
            self.precheck_off = why
        self.lock = threading.Lock()
        self.seen = {}
        self.iters = self.fails = self.dups = 0
        self.times = {}
        self.timed = 0
        self.history = []
        self.stop = threading.Event()
        # per mutator: proposed (built), failed to build, accepted by its worker, improved the global best
        self.mut_stats = {k: dict(proposed=0, failed=0, accepted=0, improved=0, rejected=0) for k in MUTATORS}
        self.rejected = 0          # variants the static checks refused (never built)
        self.adapted = 0           # iteration of the last weight update
        self.fail_kinds = {}       # (mutator, first error code) -> [count, sample line]
        self.start_score = self.best_score = None
        self.log = []

    @staticmethod
    def _class_chain(db, cls):
        out, todo = [], [cls] if cls else []
        while todo:
            c = todo.pop(0)
            if c not in out:
                out.append(c)
                todo += db.bases.get(c, [])
        return out

    def say(self, msg):
        print(msg, flush=True)
        self.log.append(msg)

    def variant_text(self, root):
        return self.func.with_body(render_body(root))

    def run(self):
        o = self.opts
        t_start = time.time()
        self.ad.setup(self.outdir)
        try:
            self.start_score = self.ad.evaluate(self.text, os.path.join(self.outdir, "w_orig"))[0]
        except BuildFailed as e:
            self.say(f"the source as it is fails to build:\n{str(e)[-1500:]}")
            return self.finish(time.time() - t_start, error="build")
        if self.start_score == 0:
            self.say("already scores 0 in the harness (a NONMATCHING note may describe a whole-program difference); "
                     "nothing to search")
            self.best_score = 0
            return self.finish(time.time() - t_start, error="already-matches")
        if self.root0 is None:
            self.say(f"cannot parse the body ({self.parse_error})")
            self.best_score = self.start_score
            return self.finish(time.time() - t_start, error="parse")
        root = self.root0
        try:
            base_score = self.ad.evaluate(self.variant_text(root), os.path.join(self.outdir, "w_base"))[0]
        except BuildFailed as e:
            self.say(f"the re-rendered body fails to build (parser limitation):\n{str(e)[-800:]}")
            self.best_score = self.start_score
            return self.finish(time.time() - t_start, error="render")
        self.say(f"{self.ad.name}: start score {self.start_score}" +
                 (f" (re-rendered body: {base_score})" if base_score != self.start_score else "") +
                 f"; {o.jobs} workers, {o.time:.0f}s")
        self.best_score = base_score
        self.best_pool = [root]
        self.best_text = self.variant_text(root)
        self.base_tokens = len(all_tokens(root))
        self.history.append((0.0, 0, base_score))
        self.t0 = time.time()
        if base_score == 0:
            self.stop.set()
        weights = {k: v[1] for k, v in MUTATORS.items()}
        for kv in (o.weights or "").split(","):
            if "=" in kv:
                k, v = kv.split("=")
                if k not in weights:
                    raise SystemExit(f"unknown mutation {k}")
                weights[k] = float(v)
        self.names = [k for k in weights if weights[k] > 0]
        self.base_wts = [weights[k] for k in self.names]
        self.wts = list(self.base_wts)
        if getattr(self, "precheck_off", None):
            self.say(f"static checks off: they reject the original body ({self.precheck_off})")
        threads = [threading.Thread(target=self.worker, args=(w,), daemon=True) for w in range(o.jobs)]
        for t in threads:
            t.start()
        last = time.time()
        while any(t.is_alive() for t in threads):
            time.sleep(0.25)
            el = time.time() - self.t0
            if el > o.time or (o.iters and self.iters >= o.iters):
                self.stop.set()
            if time.time() - last > o.report_every:
                last = time.time()
                self.say(f"  {el:6.0f}s  iters {self.iters:6}  ({self.iters / max(el, 1e-9):5.1f}/s)  best {self.best_score}"
                         f"  compile-fail {self.fails}  dup {self.dups}  pre-rejected {self.rejected}")
        secs = time.time() - self.t0
        if self.best_score < base_score and o.cleanup:
            self.cleanup(o.cleanup if o.cleanup > 0 else min(120.0, max(20.0, 0.25 * o.time)))
        return self.finish(secs)

    def cleanup(self, limit):
        """Shrink the best variant: accept only mutations that keep its score and remove tokens. Undoes most of
        the neutral drift the search accumulates (temporaries, copies, casts) without changing the score."""
        self.best_tree = min(self.best_pool, key=lambda r: len(all_tokens(r)))
        self.best_text = self.variant_text(self.best_tree)
        self.best_tokens = len(all_tokens(self.best_tree))
        start = self.best_tokens
        self.clean_names = [k for k in CLEAN_WEIGHTS if k in MUTATORS]
        self.clean_wts = [CLEAN_WEIGHTS[k] for k in self.clean_names]
        self.stop = threading.Event()
        self.clean_misses = self.clean_skips = 0
        t0 = time.time()
        threads = [threading.Thread(target=self.worker, args=(w, self._cleaner), daemon=True) for w in range(self.opts.jobs)]
        for t in threads:
            t.start()
        while any(t.is_alive() for t in threads):
            time.sleep(0.25)
            if time.time() - t0 > limit or self.clean_misses > 12 * self.opts.jobs or self.clean_skips > 200000:
                self.stop.set()
        self.say(f"cleanup: {start} -> {self.best_tokens} tokens in {time.time() - t0:.0f}s at score {self.best_score}")

    def tidy_text(self, raw, orig_body, wdir=None):
        """The tidy pass (tidy.py) over the matching full source `raw`; returns (text, report). The original body
        is the reference for the reverts (None = the generic normalisations only)."""
        rf = Func(raw, self.anchor_pos)
        wdir = wdir or os.path.join(self.outdir, "w_tidy")

        def score(body):
            try:
                return self.ad.evaluate(rf.with_body(body), wdir)[0]
            except BuildFailed:
                return None
        body, rep = tidy_body(rf.body, orig_body, self.ctx, score, self.say)
        return rf.with_body(body), rep

    def tidy_match(self):
        """Replace best_text by its tidied form (the raw match stays in match.raw.cpp)."""
        t0 = time.time()
        raw = self.best_text
        try:
            text, rep = self.tidy_text(raw, self.func.body)
        except Exception as e:  # noqa: BLE001 - a tidy failure must never lose the match
            self.say(f"tidy: failed ({type(e).__name__}: {e}); keeping the raw match")
            return
        self.write("match.raw.cpp", raw)
        self.say(f"tidy: {rep['status']}, {len(rep['edits'])} edits, {rep['builds']} builds, {time.time() - t0:.0f}s")
        for kind, d in rep["edits"]:
            self.say(f"  tidy {kind}: {d}")
        self.best_text = text

    def finish(self, secs, error=None):
        o = self.opts
        if error is None and self.best_score == 0 and o.tidy:
            self.tidy_match()
        res = dict(name=self.ad.name, start_score=self.start_score, best_score=self.best_score,
                   matched=self.best_score == 0, iterations=self.iters, compile_failures=self.fails,
                   duplicates=self.dups, prechecked_out=self.rejected, seconds=round(secs, 1), jobs=o.jobs, error=error,
                   cycle={k: round(v / max(self.timed, 1), 4) for k, v in self.times.items()})
        if error is None:
            diff = None
            try:
                diff = self.ad.evaluate(self.best_text, os.path.join(self.outdir, "w_best"), show=True)[2]
            except BuildFailed:
                pass
            self.write("best.cpp", self.best_text)
            if diff:
                self.write("best.diff.txt", diff)
            if self.best_score == 0:
                self.write("match.cpp", self.best_text)
            self.write("history.csv", "seconds,iteration,best_score\n" +
                       "".join(f"{t:.1f},{i},{s}\n" for t, i, s in self.history))
            cyc = " + ".join(f"{k} {v:.2f}s" for k, v in res["cycle"].items())
            self.say(f"done: {self.iters} variants in {secs:.0f}s ({self.iters / max(secs, 1e-9):.1f}/s with {o.jobs} "
                     f"workers); one cycle {cyc}; compile failures {self.fails}, duplicates {self.dups}, "
                     f"refused by the static checks {self.rejected}")
            self.say(f"score {self.start_score} -> {self.best_score}" +
                     ("  MATCH (harness evidence for this function only)" if self.best_score == 0 else ""))
            self.write_mut_stats()
            useful = sorted(((v["improved"], k) for k, v in self.mut_stats.items() if v["improved"]), reverse=True)
            if useful:
                self.say("mutations that improved the best: " + ", ".join(f"{k} {c}" for c, k in useful))
            if self.best_score == 0 and o.apply:
                res["applied"] = self.ad.apply(self.best_text, self.say)
        self.write("log.txt", "\n".join(self.log) + "\n")
        with open(os.path.join(self.outdir, "result.json"), "w") as f:
            json.dump(res, f, indent=1)
        return res

    def write(self, name, text):
        with open(os.path.join(self.outdir, name), "w", encoding="utf-8", newline="") as f:
            f.write(text)

    def adapt(self):
        """Re-weight the mutators from their record (call with the lock held): weight = base x the build success
        rate (Laplace-smoothed, floor 0.1) x a bonus for improving the best. Variants refused by the static
        checks cost no build and don't count."""
        new = []
        for k, w in zip(self.names, self.base_wts):
            st = self.mut_stats[k]
            n = st["proposed"]
            ok = (n - st["failed"] + 2) / (n + 4)
            bonus = 1 + 30 * st["improved"] / (n + 10)
            new.append(w * max(0.1, ok) * min(bonus, 3.0))
        self.wts = new

    def mutate(self, cur, rng, names=None, wts=None):
        """1-3 weighted random mutations of a copy of `cur`; with the static checks on, a variant they refuse is
        thrown away and the mutation retried (up to 8 times) without building."""
        for _ in range(8):
            cand, used = self._mutate(cur, rng, names, wts)
            if not used or not self.precheck:
                return cand, used
            why = problem(cand, self.ctx, self.outer)
            if why is None:
                return cand, used
            with self.lock:
                self.rejected += 1
                for u in used:
                    self.mut_stats[u]["rejected"] += 1
        return cand, []

    def _mutate(self, cur, rng, names=None, wts=None):
        names, wts = names or self.names, wts or self.wts
        cand = copy.deepcopy(cur)
        nmut = 1 + (rng.random() < 0.35) + (rng.random() < 0.12)
        used = []
        for _ in range(nmut * 4):
            name = rng.choices(names, wts)[0]
            try:
                ok = MUTATORS[name][0](cand, self.ctx, rng)
            except (IndexError, ValueError, KeyError, StopIteration, AttributeError, TypeError, RecursionError):
                ok = False
            if ok:
                used.append(name)
                if len(used) >= nmut:
                    break
        return cand, used

    def worker(self, wid, fn=None):
        """Run the search loop; an unexpected error (e.g. a file locked by a scanner) is reported and the
        worker restarts from the best pool instead of dying."""
        errors = 0
        while not self.stop.is_set() and errors < 20:
            try:
                (fn or self._worker)(wid)
            except Exception as e:  # noqa: BLE001
                errors += 1
                with self.lock:
                    self.fails += 1
                if errors == 1:
                    self.say(f"  w{wid}: {type(e).__name__}: {e} (restarting the worker)")
                time.sleep(0.5)

    def score_text(self, text, wdir, used=()):
        """Score of a variant text through the cache; None if it fails to build. `used` names the mutators
        that produced it (for the per-mutator statistics)."""
        h = hashlib.sha1(text.encode()).hexdigest()
        with self.lock:
            known = self.seen.get(h)
            if known is not None:
                self.dups += 1
                return None if known < 0 else known
        try:
            sc, tm, _ = self.ad.evaluate(text, wdir)
        except BuildFailed as e:
            code, line = first_error(str(e), text)
            with self.lock:
                self.seen[h] = -1
                self.fails += 1
                self.iters += 1
                for u in used:
                    self.mut_stats[u]["proposed"] += 1
                    self.mut_stats[u]["failed"] += 1
                    fk = self.fail_kinds.setdefault((u, code), [0, line])
                    fk[0] += 1
            return None
        with self.lock:
            self.seen[h] = sc
            self.iters += 1
            self.timed += 1
            for u in used:
                self.mut_stats[u]["proposed"] += 1
            if self.opts.adapt and used and self.iters >= self.adapted + 32 and getattr(self, "base_wts", None):
                self.adapted = self.iters
                self.adapt()
            for k, v in tm.items():
                self.times[k] = self.times.get(k, 0.0) + v
        return sc

    def write_mut_stats(self):
        """mutators.csv (per-mutator proposed / failed / accepted / improved) and failures.txt (the most common
        build-error kinds per mutator, with one sample source line each)."""
        rows = sorted(self.mut_stats.items(), key=lambda kv: -kv[1]["failed"])
        nl = "\n"
        wt = dict(zip(getattr(self, "names", []), getattr(self, "wts", [])))
        self.write("mutators.csv", "mutator,proposed,failed,fail_rate,refused_by_checks,accepted,improved,final_weight" + nl
                   + "".join(f"{k},{v['proposed']},{v['failed']},{v['failed'] / max(v['proposed'], 1):.3f},{v['rejected']},"
                             f"{v['accepted']},{v['improved']},{wt.get(k, 0):.2f}" + nl
                             for k, v in rows if v["proposed"] or v["rejected"]))
        kinds = sorted(self.fail_kinds.items(), key=lambda kv: -kv[1][0])
        self.write("failures.txt", "".join(f"{n:5}  {u:16} {c:8} {line}" + nl for (u, c), (n, line) in kinds[:80]))
        tot = sum(v["proposed"] for v in self.mut_stats.values())
        if tot and any(v["failed"] for v in self.mut_stats.values()):
            worst = [f"{k} {v['failed']}/{v['proposed']}" for k, v in rows[:5] if v["failed"]]
            self.say("most build failures (mutator failed/proposed): " + ", ".join(worst))

    def _cleaner(self, wid):
        rng = random.Random((self.opts.seed if self.opts.seed is not None else time.time_ns()) * 1000 + 500 + wid)
        wdir = os.path.join(self.outdir, f"w{wid}")
        while not self.stop.is_set():
            with self.lock:
                cur, cur_tokens = copy.deepcopy(self.best_tree), self.best_tokens
            cand, used = self.mutate(cur, rng, self.clean_names, self.clean_wts)
            ntok = len(all_tokens(cand))
            if not used or ntok >= cur_tokens:
                with self.lock:
                    self.clean_skips += 1
                continue
            sc = self.score_text(self.variant_text(cand), wdir, used)
            with self.lock:
                if sc is not None and sc <= self.best_score and ntok < self.best_tokens:
                    self.best_tree, self.best_tokens, self.best_score = cand, ntok, sc
                    self.best_text = self.variant_text(cand)
                    self.write("best.cpp", self.best_text)
                    self.clean_misses = 0
                else:
                    self.clean_misses += 1

    def _worker(self, wid):
        o = self.opts
        rng = random.Random((o.seed if o.seed is not None else time.time_ns()) * 1000 + wid)
        wdir = os.path.join(self.outdir, f"w{wid}")
        with self.lock:
            cur = copy.deepcopy(rng.choice(self.best_pool))
            cur_score = self.best_score
        stale = 0
        while not self.stop.is_set():
            cand, used = self.mutate(cur, rng)
            if not used or len(all_tokens(cand)) > self.base_tokens * o.max_growth + 30:
                continue
            text = self.variant_text(cand)
            sc = self.score_text(text, wdir, used)
            if sc is None:
                continue
            with self.lock:
                if sc < self.best_score:
                    for u in used:
                        self.mut_stats[u]["improved"] += 1
                    self.best_score = sc
                    self.best_pool = [cand]
                    self.best_text = text
                    self.history.append((time.time() - self.t0, self.iters, sc))
                    self.say(f"  [{time.time() - self.t0:6.0f}s] w{wid} new best {sc} ({'+'.join(used)})")
                    self.write("best.cpp", text)
                    if sc == 0:
                        self.stop.set()
                elif sc == self.best_score and len(self.best_pool) < 16:
                    self.best_pool.append(cand)
            if sc <= cur_score:
                for u in used:
                    self.mut_stats[u]["accepted"] += 1
                stale = 0 if sc < cur_score else stale + 1
                cur, cur_score = cand, sc
            else:
                stale += 1
            if stale > o.restart or rng.random() < 0.01:
                with self.lock:
                    cur = copy.deepcopy(rng.choice(self.best_pool))
                    cur_score = self.best_score
                stale = 0
