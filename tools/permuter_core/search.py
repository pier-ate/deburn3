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
import shutil
import threading
import time

from .cparse import ParseError, all_tokens, render_body, walk, decl_parts
from .mutate import MUTATORS, Ctx, TypeDB
from .source import Func, parse_body


# Mutator weights for the cleanup phase (only token-reducing results are kept).
CLEAN_WEIGHTS = {"inline_local": 10, "drop_unused": 6, "access_simplify": 6, "cast_toggle": 3, "split_decl": 2,
                 "chain_assign": 2, "const_toggle": 2, "compound_assign": 2, "bool_return": 1, "loop_form": 1,
                 "guard_wrap": 1, "and_split": 1, "ternary_if": 1}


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


class Search:
    def __init__(self, adapter, outdir, opts):
        self.ad, self.opts, self.outdir = adapter, opts, outdir
        if os.path.isdir(outdir):
            for d in os.listdir(outdir):
                if d.startswith("w") and os.path.isdir(os.path.join(outdir, d)):
                    shutil.rmtree(os.path.join(outdir, d), ignore_errors=True)
        os.makedirs(outdir, exist_ok=True)
        self.text = adapter.source()
        self.func = Func(self.text, adapter.anchor(self.text))
        params, ret, cls = self.func.signature()
        self.root0 = None
        try:
            self.root0 = parse_body(self.func.body)
        except (ParseError, RecursionError, IndexError) as e:
            self.parse_error = str(e) or type(e).__name__
        locals_ = {p[1] for s in walk(self.root0) for v in ([s.toks] if s.kind == "decl" else [])
                   if (p := decl_parts(v))} if self.root0 else set()
        self.ctx = Ctx(params, ret, TypeDB(adapter.type_sources()), cls, adapter.fixed_statements, locals_)
        self.lock = threading.Lock()
        self.seen = {}
        self.iters = self.fails = self.dups = 0
        self.times = {}
        self.timed = 0
        self.history = []
        self.stop = threading.Event()
        self.mut_stats = {k: [0, 0] for k in MUTATORS}   # accepted-into-search, improved best
        self.start_score = self.best_score = None
        self.log = []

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
        self.wts = [weights[k] for k in self.names]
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
                         f"  compile-fail {self.fails}  dup {self.dups}")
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

    def finish(self, secs, error=None):
        o = self.opts
        res = dict(name=self.ad.name, start_score=self.start_score, best_score=self.best_score,
                   matched=self.best_score == 0, iterations=self.iters, compile_failures=self.fails,
                   duplicates=self.dups, seconds=round(secs, 1), jobs=o.jobs, error=error,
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
                     f"workers); one cycle {cyc}; compile failures {self.fails}, duplicates {self.dups}")
            self.say(f"score {self.start_score} -> {self.best_score}" +
                     ("  MATCH (harness evidence for this function only)" if self.best_score == 0 else ""))
            useful = sorted(((v[1], k) for k, v in self.mut_stats.items() if v[1]), reverse=True)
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

    def mutate(self, cur, rng, names=None, wts=None):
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

    def score_text(self, text, wdir):
        """Score of a variant text through the cache; None if it fails to build."""
        h = hashlib.sha1(text.encode()).hexdigest()
        with self.lock:
            known = self.seen.get(h)
            if known is not None:
                self.dups += 1
                return None if known < 0 else known
        try:
            sc, tm, _ = self.ad.evaluate(text, wdir)
        except BuildFailed:
            with self.lock:
                self.seen[h] = -1
                self.fails += 1
                self.iters += 1
            return None
        with self.lock:
            self.seen[h] = sc
            self.iters += 1
            self.timed += 1
            for k, v in tm.items():
                self.times[k] = self.times.get(k, 0.0) + v
        return sc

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
            sc = self.score_text(self.variant_text(cand), wdir)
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
            sc = self.score_text(text, wdir)
            if sc is None:
                continue
            with self.lock:
                if sc < self.best_score:
                    for u in used:
                        self.mut_stats[u][1] += 1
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
                    self.mut_stats[u][0] += 1
                stale = 0 if sc < cur_score else stale + 1
                cur, cur_score = cand, sc
            else:
                stale += 1
            if stale > o.restart or rng.random() < 0.01:
                with self.lock:
                    cur = copy.deepcopy(rng.choice(self.best_pool))
                    cur_score = self.best_score
                stale = 0
