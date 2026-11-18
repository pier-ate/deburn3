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
import multiprocessing as mp
import queue
import signal
import sys
import time

from .cparse import ParseError, all_tokens, render_body, walk, decl_parts
from .check import problem
from .mutate import MUTATORS, Ctx, TypeDB
from .semantics import compare as semantic_compare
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

    def attach(self):
        """Optional: called in each worker process after the adapter was pickled into it and after the parent's
        setup() ran; rebuild anything setup() produced that doesn't pickle (the shared files are already built)."""

    def evaluate(self, text, workdir, show=False):
        """Required: build the full source `text` in the private `workdir` and score the function.
        Returns (score, timings, diff) or (score, timings, diff, sig): score 0 = match, lower is better; timings a
        dict of seconds per phase; diff a human-readable comparison when show is set, else None; sig (optional,
        esc587) the semantic signature of the built function (semantics.signature) that the score masks: a
        variant whose sig differs from the base build's is rejected or flagged. Raises BuildFailed."""
        raise NotImplementedError

    def apply(self, text, say):
        """Optional: write a matching full source back to the project; returns True if kept."""
        say("this adapter has no apply step")
        return False

    def dp_header(self):
        """Optional (perm2, --gen dp|mix): the declarations decomp-permuter must read before the function (the
        headers the source includes, then the source without bodies); None = no decomp-permuter variants."""
        return None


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
        # restart base: probability of restarting a stale worker from the original body instead of the best pool
        # (decompdecomp's permute alternates best/start: climbing from the best alone stuck 9 near misses at 45,
        # alternating matched them all in 12 s)
        self.restart_orig = kw.get("restart_orig", 0.5)
        # sideways acceptance: probability of accepting a strictly worse variant as the worker's current one
        self.sideways = kw.get("sideways", 0.02)
        # variant source (perm2): "own" = our mutators only, "dp" = decomp-permuter's randomizer only (our
        # mutators when it can't read the function), "mix" = alternate batches of dp_batch variants of each
        self.gen = kw.get("gen", "own")
        self.dp_batch = kw.get("dp_batch", 64)
        # mix: consecutive decomp-permuter batches in one worker that give no built variant before it switches to
        # our mutators for the rest of the phase (esc587: 0x154800 pre-rejected every dp variant, 8 builds in 600 s)
        self.dp_fail_batches = kw.get("dp_fail_batches", 3)
        # semantic guard (esc587, semantics.py): reject variants whose call order / data references differ from
        # the base build's (the score masks them); flagged ones are searched but never applied
        self.semantic = kw.get("semantic", True)


SYNC_EVERY = 1.0        # seconds between a worker's statistics reports to the coordinator
POOL_MAX = 16


def new_delta():
    return dict(iters=0, fails=0, dups=0, rejected=0, timed=0, times={}, mut={}, fail_kinds={}, seen={},
                equal=[], skips=0, misses=0, dp={}, sem_rej=0, sem_flag=0, sem_kinds={}, sem_sample={})


DP_STATS = ("batches", "variants", "unspliced", "unparsed", "empty", "errors", "prerejected", "fallback")


MASK_RE = re.compile(r"0[xX][fF]{2}(?:[fF]{2})*[uUlLiI0-9]*$")


def mask_count(root):
    """How many `& 0xFF..` (all-ones) masks a statement tree has (semantic guard: a new one may truncate)."""
    toks = all_tokens(root)
    return sum(1 for k in range(len(toks) - 1) if toks[k] in ("&", "&=") and MASK_RE.match(toks[k + 1]))


def eval4(r):
    """(score, timings, diff, sig) from an Adapter.evaluate result (sig None for a 3-tuple adapter)."""
    return (r[0], r[1], r[2], r[3] if len(r) > 3 else None)


def mut_row(table, u):
    return table.setdefault(u, dict(proposed=0, failed=0, accepted=0, improved=0, rejected=0))


def accept(sc, cur_score, rng, opts):
    """Hill-climb acceptance: an equal or better score, or (sideways acceptance, opts.sideways) a strictly
    worse one with a small probability, so a worker can leave a plateau it has exhausted."""
    if sc <= cur_score:
        return True
    p = getattr(opts, "sideways", 0.0)
    return p > 0 and rng.random() < p


def _exit_with_parent():
    """End this worker when the coordinator process goes away. `daemon=True` only covers a normal parent exit; on
    Windows a terminated parent (an agent's shell ended, a kill of the main process) left the workers compiling for
    hours (2026-11-18: six orphaned pools, 34 workers). A watchdog thread waits on the parent's sentinel and exits."""
    import threading
    parent = mp.parent_process()
    if parent is None:
        return

    def watch():
        parent.join()
        os._exit(0)
    threading.Thread(target=watch, name="parent-watch", daemon=True).start()


def _child_main(adapter, outdir, text, opts, wid, inbox, outq, stop):
    """Entry point of a worker process (spawned; everything here is rebuilt from the pickled arguments)."""
    try:
        signal.signal(signal.SIGINT, signal.SIG_IGN)    # the coordinator handles ^C and ends the workers
        _exit_with_parent()
        adapter.attach()
        srch = Search(adapter, outdir, opts, child=True, text=text)
        outq.put(("ready", wid))
        while True:
            cmd = inbox.get()
            if cmd[0] == "exit":
                return
            if cmd[0] in ("search", "cleanup"):
                srch.run_phase(wid, cmd, inbox, outq, stop)
                outq.put(("idle", wid))
                if srch.exiting:
                    return
    except BaseException as e:  # noqa: BLE001
        import traceback
        outq.put(("dead", wid, f"{type(e).__name__}: {e}\n{traceback.format_exc()[-1500:]}"))


class Search:
    """The coordinator (the parent process) plus, with child=True, the per-process worker state.

    The parent owns the best score / pool / dedupe set / statistics. Each worker process runs the hill-climb on
    its own copies and reports to the parent: improvements at once, statistics and equal-score variants every
    SYNC_EVERY seconds; the parent answers with the current best, pool, weights and the hashes others have seen.
    Worker processes are spawned (Windows) and rebuild their Search from the pickled (adapter, options, text)."""

    def __init__(self, adapter, outdir, opts, child=False, text=None):
        self.ad, self.opts, self.outdir = adapter, opts, outdir
        self.child = child
        if not child:
            if os.path.isdir(outdir):
                for d in os.listdir(outdir):
                    if d.startswith("w") and os.path.isdir(os.path.join(outdir, d)):
                        shutil.rmtree(os.path.join(outdir, d), ignore_errors=True)
            os.makedirs(outdir, exist_ok=True)
        self.text = text if text is not None else adapter.source()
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
        self.seen = {}
        self.iters = self.fails = self.dups = 0
        self.times = {}
        self.timed = 0
        self.history = []
        self.stop = None
        # per mutator: proposed (built), failed to build, accepted by its worker, improved the global best
        self.mut_stats = {k: dict(proposed=0, failed=0, accepted=0, improved=0, rejected=0) for k in [*MUTATORS, "dp"]}
        self.dp = None              # (decomp-permuter dir, job template) when its variants are on (perm2)
        self.dp_status = "off"
        self.dp_stats = dict.fromkeys(DP_STATS, 0)
        self.dp_pending, self.dp_gen, self.dp_empty, self.dp_batches = None, None, False, 0
        self.rejected = 0          # variants the static checks refused (never built)
        self.base_sig = None       # semantic signature of the base build (esc587)
        self.sem_rej = self.sem_flag = 0
        self.sem_kinds = {}        # "reject call-order" etc. -> count
        self.sem_sample = {}       # same key -> one reason text
        self.adapted = 0           # iteration of the last weight update
        self.fail_kinds = {}       # (mutator, first error code) -> [count, sample line]
        self.start_score = self.best_score = None
        self.log = []
        self.delta = new_delta()
        self.phase = "search"
        self.clean_misses = self.clean_skips = 0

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

    # ---- coordinator -------------------------------------------------------------------------------------

    def _weights(self):
        o = self.opts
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

    def _spawn(self):
        o = self.opts
        ctx = mp.get_context("spawn")
        self.stop = ctx.Event()
        self.outq = ctx.Queue()
        self.inboxes = [ctx.Queue() for _ in range(o.jobs)]
        self.seen_log = []          # (hash, score) in arrival order; seen_pos[w] = how much worker w has been sent
        self.seen_pos = [0] * o.jobs
        self.pool_ver = 0
        self.dead = set()
        self.procs = [ctx.Process(target=_child_main, daemon=True, name=f"permuter-w{w}",
                                  args=(self.ad, self.outdir, self.text, o, w, self.inboxes[w], self.outq, self.stop))
                      for w in range(o.jobs)]
        for p in self.procs:
            p.start()

    def _wait_all(self, kind, limit=300.0):
        """Handle messages until every live worker reported `kind` ('ready' / 'idle'); returns how many did."""
        got = set()
        t0 = time.time()
        while len(got | self.dead) < self.opts.jobs and time.time() - t0 < limit:
            m = self._get(0.25)
            if m is None:
                self._check_alive()
            elif m[0] == kind:
                got.add(m[1])
            else:
                self._handle(m)
        return len(got)

    def _get(self, timeout):
        try:
            return self.outq.get(timeout=timeout)
        except queue.Empty:
            return None

    def _check_alive(self):
        for w, p in enumerate(self.procs):
            if w not in self.dead and not p.is_alive():
                self.dead.add(w)
                self.say(f"  w{w}: process exited unexpectedly (code {p.exitcode})")

    def _send(self, w, msg):
        if w not in self.dead:
            self.inboxes[w].put(msg)

    def _state_msg(self, w, with_pool=True):
        i = self.seen_pos[w]
        self.seen_pos[w] = len(self.seen_log)
        return ("state", self.best_score, self.best_pool if with_pool else None, self.pool_ver, list(self.wts),
                dict(self.seen_log[i:]))

    def _merge(self, d):
        self.iters += d["iters"]
        self.fails += d["fails"]
        self.dups += d["dups"]
        self.rejected += d["rejected"]
        self.timed += d["timed"]
        self.clean_skips += d["skips"]
        self.clean_misses += d["misses"]
        self.sem_rej += d.get("sem_rej", 0)
        self.sem_flag += d.get("sem_flag", 0)
        self.stuck = getattr(self, "stuck", 0) + d.get("stuck", 0)
        for k, v in d.get("sem_kinds", {}).items():
            self.sem_kinds[k] = self.sem_kinds.get(k, 0) + v
        for k, v in d.get("sem_sample", {}).items():
            self.sem_sample.setdefault(k, v)
        for k, v in d["times"].items():
            self.times[k] = self.times.get(k, 0.0) + v
        for u, row in d["mut"].items():
            tgt = self.mut_stats[u]
            for k, v in row.items():
                tgt[k] += v
        for k, v in d.get("dp", {}).items():
            self.dp_stats[k] = self.dp_stats.get(k, 0) + v
        for key, (n, line) in d["fail_kinds"].items():
            fk = self.fail_kinds.setdefault(key, [0, line])
            fk[0] += n
        for h, sc in d["seen"].items():
            if h not in self.seen:
                self.seen[h] = sc
                self.seen_log.append((h, sc))
        if self.phase == "search":
            for sc, tree in d["equal"]:
                if sc == self.best_score and len(self.best_pool) < POOL_MAX:
                    self.best_pool.append(tree)
                    self.pool_ver += 1
            if (self.opts.adapt and self.iters >= self.adapted + 32 and getattr(self, "base_wts", None)):
                self.adapted = self.iters
                self.adapt()

    def _handle(self, m):
        kind = m[0]
        if kind == "sync":
            _, w, d, ver = m
            self._merge(d)
            self._send(w, self._state_msg(w, with_pool=ver != self.pool_ver))
        elif kind == "best":
            _, w, sc, tree, text, used = m
            if self.phase == "search" and sc < self.best_score:
                for u in used:
                    self.mut_stats[u]["improved"] += 1
                self.best_score, self.best_pool, self.best_text = sc, [tree], text
                self.pool_ver += 1
                self.history.append((time.time() - self.t0, self.iters, sc))
                self.say(f"  [{time.time() - self.t0:6.0f}s] w{w} new best {sc} ({'+'.join(used)})")
                self.write("best.cpp", text)
                if sc == 0:
                    self.stop.set()
                for x in range(self.opts.jobs):
                    self._send(x, self._state_msg(x))
            else:
                self._send(w, self._state_msg(w))
        elif kind == "clean":
            _, w, tree, ntok, sc, text = m
            if self.phase == "cleanup" and sc <= self.best_score and ntok < self.best_tokens:
                self.best_tree, self.best_tokens, self.best_score = tree, ntok, sc
                self.best_text = text
                self.write("best.cpp", text)
                self.clean_misses = 0
                for x in range(self.opts.jobs):
                    self._send(x, ("cstate", tree, ntok, sc))
            else:
                self.clean_misses += 1
                if self.phase == "cleanup":
                    self._send(w, ("cstate", self.best_tree, self.best_tokens, self.best_score))
        elif kind == "warn":
            self.say(f"  w{m[1]}: {m[2]}")
        elif kind == "dead":
            self.dead.add(m[1])
            self.say(f"  w{m[1]}: worker process failed: {m[2]}")

    def _wait_idle(self):
        self.stop.set()
        self._wait_all("idle", 120.0)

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
            base_score, _, _, self.base_sig = eval4(self.ad.evaluate(self.variant_text(root),
                                                                       os.path.join(self.outdir, "w_base")))
            if not o.semantic:
                self.base_sig = None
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
        self._weights()
        if getattr(self, "precheck_off", None):
            self.say(f"static checks off: they reject the original body ({self.precheck_off})")
        if base_score == 0:
            return self.finish(0.0)
        if o.gen != "own":
            self.dp_setup(render_body(root))
        self._spawn()
        secs = 0.0
        try:
            ready = self._wait_all("ready")
            if not ready:
                self.say("no worker process started")
                return self.finish(time.time() - t_start, error="workers")
            self.say(f"  {ready} worker processes ready after {time.time() - t_start:.0f}s")
            self.t0 = time.time()
            for w in range(o.jobs):
                self._send(w, ("search", self.best_score, self.best_pool, self.pool_ver, list(self.wts),
                               self.base_tokens, self.names, base_score, self.dp, self.base_sig))
            last = time.time()
            while len(self.dead) < o.jobs and not self.stop.is_set():
                m = self._get(0.25)
                if m is not None:
                    self._handle(m)
                else:
                    self._check_alive()
                el = time.time() - self.t0
                if el > o.time or (o.iters and self.iters >= o.iters):
                    self.stop.set()
                if time.time() - last > o.report_every:
                    last = time.time()
                    self.say(f"  {el:6.0f}s  iters {self.iters:6}  ({self.iters / max(el, 1e-9):5.1f}/s)  best {self.best_score}"
                             f"  compile-fail {self.fails}  dup {self.dups}  pre-rejected {self.rejected}"
                             f"  semantic-reject {self.sem_rej}  flagged {self.sem_flag}"
                             + (f"  dp-built {self.mut_stats['dp']['proposed']}" if self.dp is not None else ""))
            secs = time.time() - self.t0
            self._wait_idle()
            if self.best_score < base_score and o.cleanup and len(self.dead) < o.jobs:
                self.cleanup(o.cleanup if o.cleanup > 0 else min(120.0, max(20.0, 0.25 * o.time)))
        finally:
            self._shutdown()
        return self.finish(secs)

    def dp_setup(self, body):
        """perm2: switch decomp-permuter's variants on when it is installed and reads this function: one probe job
        on the start body. Otherwise (silently but for a log line) our own mutators only."""
        try:
            import permuter_dp as dp       # tools/permuter_dp.py (on sys.path: tools/permuter.py runs from tools/)
        except ImportError as e:
            self.dp_status = f"unavailable ({e})"
            return
        d = dp.dp_dir()
        hdr = self.ad.dp_header()
        if d is None or hdr is None:
            self.dp_status = "unavailable" if d is None else "no header"
            self.say(f"dp: decomp-permuter {self.dp_status}; our own mutators only")
            return
        name = dp.func_name(self.func.decl)
        if not name:
            self.dp_status = "error: no function name in the definition"
            self.say(f"dp: {self.dp_status}; our own mutators only")
            return
        cls = name.split("::")[-2] if "::" in name else ""
        t0 = time.time()
        job = dict(header=dp.trimmed_header(hdr, self.func.decl + "\n" + body, cls), function=name, family="base")
        gen = dp.Generator(d)
        try:
            vs, err = gen.batch(dict(job, source=self.func.decl + "\n" + body, seed=1, count=4))
        finally:
            gen.close()
        if vs is None:
            self.dp_status = f"error: {err}"
            self.say(f"dp: decomp-permuter can't read {name} ({str(err)[:200]}); our own mutators only")
            return
        self.dp_status = "ok"
        self.dp = (d, job)
        self.say(f"dp: decomp-permuter reads {name} (header {len(job['header'])} chars, probe {time.time() - t0:.1f}s); "
                 f"variants: {self.opts.gen}")

    def _shutdown(self):
        for q in getattr(self, "inboxes", []):
            try:
                q.put(("exit",))
            except Exception:  # noqa: BLE001
                pass
        t0 = time.time()
        for p in getattr(self, "procs", []):
            p.join(max(0.1, 10 - (time.time() - t0)))
            if p.is_alive():
                p.terminate()
        self.procs = []

    def cleanup(self, limit):
        """Shrink the best variant: accept only mutations that keep its score and remove tokens. Undoes most of
        the neutral drift the search accumulates (temporaries, copies, casts) without changing the score."""
        self.best_tree = min(self.best_pool, key=lambda r: len(all_tokens(r)))
        self.best_text = self.variant_text(self.best_tree)
        self.best_tokens = len(all_tokens(self.best_tree))
        start = self.best_tokens
        names = [k for k in CLEAN_WEIGHTS if k in MUTATORS]
        wts = [CLEAN_WEIGHTS[k] for k in names]
        self.phase = "cleanup"
        self.clean_misses = self.clean_skips = 0
        self.stop.clear()
        t0 = time.time()
        for w in range(self.opts.jobs):
            self._send(w, ("cleanup", self.best_tree, self.best_tokens, self.best_score, names, wts))
        while len(self.dead) < self.opts.jobs:
            m = self._get(0.25)
            if m is not None:
                self._handle(m)
            else:
                self._check_alive()
            if time.time() - t0 > limit or self.clean_misses > 12 * self.opts.jobs or self.clean_skips > 200000:
                break
        self._wait_idle()
        self.say(f"cleanup: {start} -> {self.best_tokens} tokens in {time.time() - t0:.0f}s at score {self.best_score}")

    def tidy_text(self, raw, orig_body, wdir=None):
        """The tidy pass (tidy.py) over the matching full source `raw`; returns (text, report). The original body
        is the reference for the reverts (None = the generic normalisations only)."""
        rf = Func(raw, self.anchor_pos)
        wdir = wdir or os.path.join(self.outdir, "w_tidy")

        def score(body):
            try:
                sc, _, _, sig = eval4(self.ad.evaluate(rf.with_body(body), wdir))
            except BuildFailed:
                return None
            v = semantic_compare(self.base_sig, sig) if self.base_sig is not None else None
            return None if v is not None and v[0] == "reject" else sc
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
                   cycle={k: round(v / max(self.timed, 1), 4) for k, v in self.times.items()},
                   gen=getattr(o, "gen", "own"), dp=self.dp_status, dp_stats=self.dp_stats,
                   dp_built=self.mut_stats["dp"]["proposed"], dp_failed=self.mut_stats["dp"]["failed"],
                   dp_improved=self.mut_stats["dp"]["improved"],
                   semantic_rejects=self.sem_rej, semantic_flags=self.sem_flag, semantic_kinds=self.sem_kinds,
                   semantic="", stuck_restarts=getattr(self, "stuck", 0))
        if error is None and self.dp_status == "ok":
            st = self.dp_stats
            self.say(f"dp: {st['batches']} batches, {st['variants']} variants ({st['unspliced']} with a changed "
                     f"signature or a helper, {st['unparsed']} unparsed, {st.get('prerejected', 0)} refused by the "
                     f"static checks), {res['dp_built']} built, {res['dp_failed']} failed to build, "
                     f"{res['dp_improved']} improved the best"
                     + (f"; {st['fallback']} worker(s) fell back to our mutators" if st.get("fallback") else ""))
        if error is None:
            diff = None
            try:
                _, _, diff, best_sig = eval4(self.ad.evaluate(self.best_text, os.path.join(self.outdir, "w_best"),
                                                              show=True))
                v = semantic_compare(self.base_sig, best_sig) if self.base_sig is not None else None
                if v is not None:
                    # (re-checked here, not carried from the worker: dedupe races, cleanup and tidy all end here)
                    res["semantic"] = f"{v[0]} {v[1]}: {v[2]}"
                    res["matched"] = False      # (summary.csv / turns.csv: not a match to apply or stop on)
            except BuildFailed:
                pass
            if self.sem_rej or self.sem_flag:
                kinds = ", ".join(f"{k} {n}" for k, n in sorted(self.sem_kinds.items(), key=lambda kv: -kv[1]))
                self.say(f"semantic guard: {self.sem_rej} rejected, {self.sem_flag} flagged ({kinds})")
                for k, s in sorted(self.sem_sample.items()):
                    self.say(f"  e.g. {k}: {s}")
            if res["semantic"]:
                self.say(f"semantic guard: the best variant is {res['semantic']} against the base build; "
                         "never applied, review it by hand")
            self.write("best.cpp", self.best_text)
            if diff:
                self.write("best.diff.txt", diff)
            if self.best_score == 0:
                # a semantically suspicious match goes to match.suspect.cpp, never match.cpp (--apply-matches reads it)
                self.write("match.suspect.cpp" if res["semantic"] else "match.cpp", self.best_text)
            self.write("history.csv", "seconds,iteration,best_score\n" +
                       "".join(f"{t:.1f},{i},{s}\n" for t, i, s in self.history))
            cyc = " + ".join(f"{k} {v:.2f}s" for k, v in res["cycle"].items())
            self.say(f"done: {self.iters} variants in {secs:.0f}s ({self.iters / max(secs, 1e-9):.1f}/s with {o.jobs} "
                     f"workers); one cycle {cyc}; compile failures {self.fails}, duplicates {self.dups}, "
                     f"refused by the static checks {self.rejected}, semantic-reject {self.sem_rej}, "
                     f"flagged {self.sem_flag}" + (f", stuck restarts {self.stuck}" if getattr(self, "stuck", 0) else ""))
            self.say(f"score {self.start_score} -> {self.best_score}" +
                     (f"  MATCH-SUSPECT ({res['semantic']})" if self.best_score == 0 and res["semantic"] else
                      "  MATCH (harness evidence for this function only)" if self.best_score == 0 else ""))
            self.write_mut_stats()
            useful = sorted(((v["improved"], k) for k, v in self.mut_stats.items() if v["improved"]), reverse=True)
            if useful:
                self.say("mutations that improved the best: " + ", ".join(f"{k} {c}" for c, k in useful))
            if self.best_score == 0 and o.apply:
                if res["semantic"]:
                    self.say("--apply: refused (semantic guard)")
                    res["applied"] = False
                else:
                    res["applied"] = self.ad.apply(self.best_text, self.say)
        self.write("log.txt", "\n".join(self.log) + "\n")
        self.write("result.json", json.dumps(res, indent=1))
        return res

    def write(self, name, text):
        # A locked file (a worker of an earlier, killed run still holding it on Windows) used to raise
        # PermissionError and kill the whole unattended batch on its first function (batch 9, 2026-10-04).
        # Retry briefly, then fall back to a sibling name: an output file is never worth the batch.
        path = os.path.join(self.outdir, name)
        for attempt in range(5):
            try:
                with open(path, "w", encoding="utf-8", newline="") as f:
                    f.write(text)
                return
            except PermissionError:
                time.sleep(0.5)
        base, ext = os.path.splitext(path)
        try:
            with open(f"{base}.{os.getpid()}{ext}", "w", encoding="utf-8", newline="") as f:
                f.write(text)
        except OSError:
            pass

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

    # ---- worker process ----------------------------------------------------------------------------------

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
            self.delta["rejected"] += 1
            for u in used:
                mut_row(self.delta["mut"], u)["rejected"] += 1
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

    def score_text(self, text, wdir, used=()):
        """Score of a variant text through the cache; None if it fails to build. `used` names the mutators
        that produced it (for the per-mutator statistics)."""
        h = hashlib.sha1(text.encode()).hexdigest()
        d = self.delta
        known = self.seen.get(h)
        if known is not None:
            d["dups"] += 1
            return None if known < 0 else known
        try:
            sc, tm, _, sig = eval4(self.ad.evaluate(text, wdir))
        except BuildFailed as e:
            code, line = first_error(str(e), text)
            self.seen[h] = d["seen"][h] = -1
            d["fails"] += 1
            d["iters"] += 1
            for u in used:
                row = mut_row(d["mut"], u)
                row["proposed"] += 1
                row["failed"] += 1
                fk = d["fail_kinds"].setdefault((u, code), [0, line])
                fk[0] += 1
            return None
        d["iters"] += 1
        d["timed"] += 1
        for u in used:
            mut_row(d["mut"], u)["proposed"] += 1
        for k, v in tm.items():
            d["times"][k] = d["times"].get(k, 0.0) + v
        v = semantic_compare(self.base_sig, sig) if getattr(self, "base_sig", None) is not None else None
        if v is not None:
            key = f"{v[0]} {v[1]}"
            d["sem_kinds"][key] = d["sem_kinds"].get(key, 0) + 1
            d["sem_sample"].setdefault(key, v[2][:160])
            if v[0] == "reject":
                # never a score: -2 in the shared dedupe table, so no worker builds or accepts it again
                d["sem_rej"] += 1
                self.seen[h] = d["seen"][h] = -2
                return None
            d["sem_flag"] += 1
        self.seen[h] = d["seen"][h] = sc
        return sc

    def _drain(self, inbox):
        """Apply the coordinator's messages waiting in the inbox (non-blocking)."""
        while True:
            try:
                m = inbox.get_nowait()
            except queue.Empty:
                return
            if m[0] == "state":
                _, score, pool, self.pool_ver, wts, seen = m
                self.seen.update(seen)
                if self.mode == "search":       # (a late reply must not clobber the cleanup phase's state)
                    self.best_score = score
                    if pool is not None:
                        self.best_pool = pool
                    self.wts = wts
            elif m[0] == "cstate" and self.mode == "cleanup":
                _, self.best_tree, self.best_tokens, self.best_score = m[:4]
            elif m[0] == "exit":
                self.exiting = True

    def _sync(self, wid, outq, inbox):
        d, self.delta = self.delta, new_delta()
        outq.put(("sync", wid, d, self.pool_ver))
        self.last_sync = time.time()

    def run_phase(self, wid, cmd, inbox, outq, stop):
        """One search or cleanup phase in this process, until the coordinator sets `stop`. An unexpected error
        (e.g. a file locked by a scanner) is reported and the loop restarts from the best pool."""
        self.exiting = False
        self.mode = cmd[0]
        self.last_sync = time.time()
        self.delta = new_delta()
        if cmd[0] == "search":
            _, self.best_score, self.best_pool, self.pool_ver, self.wts, self.base_tokens, self.names = cmd[:7]
            self.orig_score = cmd[7] if len(cmd) > 7 else None     # score of the original body (restart base)
            self.dp = cmd[8] if len(cmd) > 8 else None              # (dir, job) for decomp-permuter variants
            self.base_sig = cmd[9] if len(cmd) > 9 else None        # semantic signature of the base (esc587)
            self.dp_dry = 0                                         # consecutive dp batches with nothing built
            self.base_masks = mask_count(self.root0) if self.root0 is not None else 0
            fn = self._worker
        else:
            _, self.best_tree, self.best_tokens, self.best_score, self.names, self.wts = cmd
            fn = self._cleaner
        errors = 0
        while not stop.is_set() and errors < 20:
            try:
                fn(wid, inbox, outq, stop)
            except Exception as e:  # noqa: BLE001
                errors += 1
                self.delta["fails"] += 1
                if errors == 1:
                    outq.put(("warn", wid, f"{type(e).__name__}: {e} (restarting the worker)"))
                time.sleep(0.5)
        self._sync(wid, outq, inbox)

    def _tick(self, wid, outq, inbox, stop):
        self._drain(inbox)
        if self.exiting:
            stop.set()
        if time.time() - self.last_sync > SYNC_EVERY:
            self._sync(wid, outq, inbox)

    def _cleaner(self, wid, inbox, outq, stop):
        rng = random.Random((self.opts.seed if self.opts.seed is not None else time.time_ns()) * 1000 + 500 + wid)
        wdir = os.path.join(self.outdir, f"w{wid}")
        while not stop.is_set():
            self._tick(wid, outq, inbox, stop)
            cand, used = self.mutate(self.best_tree, rng, self.names, self.wts)
            ntok = len(all_tokens(cand))
            if not used or ntok >= self.best_tokens:
                self.delta["skips"] += 1
                continue
            text = self.variant_text(cand)
            sc = self.score_text(text, wdir, used)
            if sc is not None and sc <= self.best_score and ntok < self.best_tokens:
                self.best_tree, self.best_tokens, self.best_score = cand, ntok, sc
                self._sync(wid, outq, inbox)
                outq.put(("clean", wid, cand, ntok, sc, text))
            else:
                self.delta["misses"] += 1

    def _worker(self, wid, inbox, outq, stop):
        o = self.opts
        rng = random.Random((o.seed if o.seed is not None else time.time_ns()) * 1000 + wid)
        wdir = os.path.join(self.outdir, f"w{wid}")
        cur = copy.deepcopy(rng.choice(self.best_pool))
        cur_score = self.best_score
        cur_tokens = len(all_tokens(cur))
        stale = skipped = 0
        own_left = 0 if getattr(o, "gen", "own") != "own" else -1   # own variants before the next dp batch
        while not stop.is_set():
            self._tick(wid, outq, inbox, stop)
            cand = None
            if self.dp is not None and own_left == 0:
                cand = self.dp_next(rng)
                if cand is None:
                    # batch used up: the next pass fetches another; dp off, or a batch with nothing new in it or
                    # nothing that built -> our own mutators for a while
                    if getattr(self, "dp_fallback_msg", None):
                        outq.put(("warn", wid, self.dp_fallback_msg))
                        self.dp_fallback_msg = None
                    own_left = (o.dp_batch if self.dp is None or self.dp_empty
                                or not getattr(self, "dp_batch_built", True) else 0)
                    continue
                # mix: one of ours after each dp variant. (Alternating whole batches, as decompdecomp does, left a
                # 30-60 s turn with dp variants only: a batch of 16 takes a worker ~50 s to judge here.)
                own_left = 1 if o.gen == "mix" else 0
                used = ["dp"]
            else:
                cand, used = self.mutate(cur, rng)
                ntok = len(all_tokens(cand)) if used else 0
                # the growth cap only refuses growth: a decomp-permuter tree (macros expanded, casts spelled out)
                # can be over the cap from the start, and refusing every mutation of it looped forever (esc587:
                # 0x154800's dp trees were 675-694 tokens against a cap of 638; 8 builds in 600 s)
                if not used or (ntok > self.base_tokens * o.max_growth + 30 and ntok > cur_tokens):
                    skipped += 1
                    if skipped >= 64:           # stuck on this tree: restart (and let dp have its turn again)
                        cur, cur_score = self.restart_base(rng)
                        cur_tokens = len(all_tokens(cur))
                        skipped, stale = 0, 0
                        own_left = own_left if own_left < 0 else 0
                        self.delta["stuck"] = self.delta.get("stuck", 0) + 1
                    continue
                if own_left > 0:
                    own_left -= 1
            skipped = 0
            if getattr(self, "base_sig", None) is not None and mask_count(cand) > self.base_masks:
                # a new `& 0xFF..` mask (decomp-permuter's add_mask) truncates whatever is wider than it: esc582's
                # 0xE2780 "improved" 19 -> 6 by `& 0xFFFFFFFF` on a 64-bit id (a register-relative high-word read the
                # binary-level guard can't tell from a field)
                d = self.delta
                d["sem_rej"] += 1
                d["sem_kinds"]["reject mask"] = d["sem_kinds"].get("reject mask", 0) + 1
                d["sem_sample"].setdefault("reject mask", "a new & 0xFF.. mask")
                stale += 1
                continue
            text = self.variant_text(cand)
            sc = self.score_text(text, wdir, used)
            if sc is None:
                # (a build failure, duplicate or semantic reject counts as a non-improving step: a tree whose every
                # mutation fails used to keep its worker forever)
                stale += 1
                if stale > o.restart:
                    cur, cur_score = self.restart_base(rng)
                    cur_tokens, stale = len(all_tokens(cur)), 0
                continue
            if used == ["dp"]:
                self.dp_batch_built = True
            if sc < self.best_score:
                self.best_score = sc            # corrected by the coordinator's reply if it has a better one
                self._sync(wid, outq, inbox)
                outq.put(("best", wid, sc, cand, text, used))
                if sc == 0:
                    stop.set()
            elif sc == self.best_score and len(self.delta["equal"]) < 4:
                self.delta["equal"].append((sc, cand))
            if accept(sc, cur_score, rng, o):
                for u in used:
                    mut_row(self.delta["mut"], u)["accepted"] += 1
                stale = 0 if sc < cur_score else stale + 1
                cur, cur_score = cand, sc
                cur_tokens = len(all_tokens(cur))
            else:
                stale += 1
            if stale > o.restart or rng.random() < 0.01:
                cur, cur_score = self.restart_base(rng)
                cur_tokens, stale = len(all_tokens(cur)), 0

    def dp_next(self, rng):
        """perm2: the next decomp-permuter variant as a statement tree, or None when the current batch is used up
        (the next call starts a new one) or decomp-permuter failed (self.dp is then None: our mutators only).
        Batches alternate between the start body and the best pool (decompdecomp's permute: from the best alone,
        rewrites piled on rewrites stalled one of nine near misses; taking turns matched all of them in 12 s)."""
        import permuter_dp as dp
        d = self.delta["dp"]
        if self.dp_pending is None:
            if self.dp_gen is None:
                try:
                    self.dp_gen = dp.Generator(self.dp[0])
                except OSError:
                    self.dp = None
                    return None
            base = self.root0 if self.dp_batches % 2 == 0 and self.root0 is not None else rng.choice(self.best_pool)
            self.dp_batches += 1
            job = dict(self.dp[1], source=self.func.decl + "\n" + render_body(base), seed=rng.randrange(1 << 31),
                       count=self.opts.dp_batch)
            vs, err = self.dp_gen.batch(job)
            d["batches"] = d.get("batches", 0) + 1
            if vs is None:
                d["errors"] = d.get("errors", 0) + 1
                self.dp_gen.close()
                self.dp_gen = None
                if d["errors"] >= 3 or "stopped" not in str(err):
                    self.dp = None
                return None
            self.dp_empty = not vs
            d["empty"] = d.get("empty", 0) + (not vs)
            self.dp_pending = vs
            self.dp_batch_built = False         # set by the worker when one of this batch's variants builds
        name = self.dp[1]["function"]
        while self.dp_pending:
            v = self.dp_pending.pop(0)
            d["variants"] = d.get("variants", 0) + 1
            body, why = dp.splice(v, name)
            if body is None:
                d["unspliced"] = d.get("unspliced", 0) + 1
                continue
            try:
                tree = parse_body(body)
            except (ParseError, RecursionError, IndexError, ValueError):
                d["unparsed"] = d.get("unparsed", 0) + 1
                continue
            if self.precheck and (why := problem(tree, self.ctx, self.outer)):
                self.delta["rejected"] += 1
                d["prerejected"] = d.get("prerejected", 0) + 1
                mut_row(self.delta["mut"], "dp")["rejected"] += 1
                self.dp_last_why = why
                continue
            return tree
        self.dp_pending = None
        # esc587: a worker whose dp batches never give a variant that builds (all unspliced, unparsed or refused
        # by the static checks: 0x154800 ran 8 builds in 600 s, fetching batch after batch) stops asking for them
        self.dp_dry = 0 if self.dp_batch_built else getattr(self, "dp_dry", 0) + 1
        if self.dp_dry >= max(1, getattr(self.opts, "dp_fail_batches", 3)):
            d["fallback"] = d.get("fallback", 0) + 1
            self.dp_fallback_msg = (f"dp: {self.dp_dry} batches in a row with no variant built (last refusal: "
                                    f"{getattr(self, 'dp_last_why', None) or 'none'}); our own mutators only from here")
            self.dp = None
        return None

    def restart_base(self, rng):
        """(tree, score) a stale worker restarts from: the original body with probability opts.restart_orig
        (when its score is known), else a tree from the best pool."""
        p = getattr(self.opts, "restart_orig", 0.0)
        orig = getattr(self, "root0", None)
        score0 = getattr(self, "orig_score", None)
        if orig is not None and score0 is not None and p > 0 and rng.random() < p:
            return copy.deepcopy(orig), score0
        return copy.deepcopy(rng.choice(self.best_pool)), self.best_score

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
