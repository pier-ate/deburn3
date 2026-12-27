"""Run short headless matching sessions without a coordinating model (after decomp.wtf's agent runner).

usage:
  python tools/supervisor.py --round NAME --scores 17-40 [--count 8] [--slots 2] [--model opus] [--soft-turns 14] [--land]
  python tools/supervisor.py --round NAME --vas 0x6aac0,0x983e0 [...]
  python tools/supervisor.py --report NAME          (cost summary of a round)
  options: --per-session N (functions per session, same TU; default 1)  --max-turns 45  --timeout 1500 (s)
           --effort low|medium|high|xhigh|max  --dry (print the plan and the first prompt, launch nothing)

Why: a long agent session's cost is turns x context, and context grows every turn (esc90: 112 turns, 17k -> 216k
tokens, 14.4M cache reads, 87% of them from growth). decomp.wtf gives each agent 2 functions and starts a fresh one;
its runner is plain code, so no model tokens go to coordination. Here each session gets 1 function (--per-session)
and starts from the attempt log (tools/tryfn.py keeps the best attempt and the scores), so nothing is lost between
sessions.

Per session (build/supervisor/<round>/):
  1. writes build/batch_<session>.json and builds the context pack (tools/ctxpack.py);
  2. runs `claude -p --agent decomp-session --model M --permission-mode auto --output-format stream-json` in the repo
     (hooks apply) with the prompt on stdin: the task, the worker rules (tools/rules.py) and the pack. The stream
     goes to <session>.jsonl; the session is stopped after --max-turns turns or --timeout seconds;
  3. checks the result itself with `tryfn.py --quiet` (the agent's RESULT line is a claim, not evidence); if the TU
     doesn't build any more, the session's src/harness edits to that TU are reverted;
  4. writes build/reports/<session>.txt from the RESULT/RULE/MERGE/SYMBOL lines and the check, and with --land runs
     tools/landbatch.py (gate, progress, commit; one landing at a time). A landing that fails is left for a person;
  5. appends a row to sessions.csv: turns, seconds, cache read/write, output tokens, peak context, result.
Sessions never share a TU within a round, so slots don't edit the same files.
"""
import argparse
import collections
import csv
import glob
import json
import os
import re
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(__file__))
import tryfn  # noqa: E402
from rules import session_rules  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
LAND_LOCK = threading.Lock()
LIMIT = threading.Event()   # set when a session hits the account's usage limit: the round starts nothing more
FIELDS = ["session", "vas", "tu", "model", "start_score", "final", "status", "turns", "seconds", "cache_read",
          "cache_write", "write_1h", "output", "input", "peak_context", "cost_usd", "stopped", "landed", "note"]


class Live:
    """build/supervisor/<round>/live.json: the round's state for a live view (the supervisor-pane mod in
    tools/claude-mods/supervisor-pane shows every round updated recently). Written whole and atomically (temp file +
    replace), at most once a second unless a session changes state. map.json beside it: the overview map."""
    EVENTS = 14   # plain-English steps kept per session

    def __init__(self, a, plan):
        self.PATH = os.path.join(ROOT, "build", "supervisor", a.round, "live.json")
        self.MAP = os.path.join(ROOT, "build", "supervisor", a.round, "map.json")
        self.lock, self.last = threading.Lock(), 0.0
        self.doc = dict(round=a.round, model=a.model + (f"→{a.escalate}" if a.escalate else ""), slots=a.slots, soft_turns=a.soft_turns, started=time.time(),
                        updated=time.time(), done=False, sessions={})
        for k, (tu, group) in enumerate(plan, 1):
            name = f"{a.round}_{k:02d}"
            self.doc["sessions"][name] = dict(name=name, tu=tu, vas=[f"{v:#x}" for v, _, _ in group],
                                              start_score=group[0][2], score=None, best=None, state="queued",
                                              turns=0, last="", status="", cache_read=0, seconds=0, stopped="",
                                              landed="", started=None, events=[], scores=[])
        self.write(force=True)
        # the overview map: every game function in address order, one status letter each (M matching,
        # N NONMATCHING, . not attempted), from build/progress.json
        import lookalike
        st = statuses_letters()
        self.map_vas = lookalike.game_starts()
        self.map_status = [st.get(v, ".") for v in self.map_vas]
        self.write_map()

    def write_map(self):
        tmp = self.MAP + ".tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            json.dump(dict(updated=time.time(), vas=[f"{v:#x}" for v in self.map_vas], status="".join(self.map_status)), f)
        try:
            os.replace(tmp, self.MAP)
        except OSError:
            pass

    def mark(self, va, letter):
        with self.lock:
            try:
                self.map_status[self.map_vas.index(va)] = letter
            except ValueError:
                return
            self.write_map()

    def set(self, name, force=False, **kw):
        with self.lock:
            self.doc["sessions"][name].update(kw)
            self.write(force or "state" in kw)

    def score(self, name, new):
        """Record a compile-and-compare result and say what it means, against the session's previous and best."""
        with self.lock:
            s = self.doc["sessions"][name]
            prev = s["scores"][-1] if s["scores"] else s["start_score"]
            best = min(s["scores"] + [s["start_score"]])
            s["scores"] = (s["scores"] + [new])[-40:]
            s["score"] = new
        if new == 0:
            text = "MATCH: the function now compiles to exactly the original's instructions"
        elif new < best:
            text = f"Result: score {new}, down from {prev}: a new best (lower is closer; 0 is a match)"
        elif new == prev:
            text = f"Result: score {new}, no change"
        elif new > best:
            text = f"Result: score {new}, worse than its best ({best}); that change goes back out"
        else:
            text = f"Result: score {new}, back to its best"
        self.event(name, text, "result")

    def event(self, name, text, kind="step"):
        """Append a plain-English step to a session's history (a repeat of the last step is not added again)."""
        with self.lock:
            ev = self.doc["sessions"][name]["events"]
            if ev and ev[-1]["text"] == text:
                ev[-1]["t"] = time.time()
            else:
                ev.append(dict(t=time.time(), text=text, kind=kind))
                del ev[:-self.EVENTS]
            self.write(kind != "step")

    def finish(self):
        with self.lock:
            self.doc["done"] = True
            self.write(force=True)

    def write(self, force=False):
        now = time.time()
        if not force and now - self.last < 1.0:
            return
        self.last = self.doc["updated"] = now
        tmp = self.PATH + ".tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            json.dump(self.doc, f)
        try:
            os.replace(tmp, self.PATH)
        except OSError:   # (a reader holding the file on Windows: the next write lands)
            pass


def tool_brief(block):
    """One line for the live view: the tool and its command, path or pattern."""
    i = block.get("input") or {}
    s = i.get("command") or i.get("file_path") or i.get("pattern") or ""
    s = s.split("&&")[-1].strip().replace(ROOT.replace("\\", "/") + "/", "").replace(ROOT + "\\", "")
    return f"{block.get('name')}: {s}"[:120]


_STATUS = re.compile(r"^\s*(0x[0-9a-fA-F]+) \S+: (MATCH|differs)")
_ATTEMPT = re.compile(r"(0x[0-9a-fA-F]+) attempt \d+: (?:score (\d+)|MATCH)")
_DIFF = re.compile(r"diff: score (\d+)")


def session_scores(text, vas):
    """The scores a tool result reports for the session's own functions, in order (0 = MATCH).

    A harness or tryfn listing can hold every function of the TU: each `diff: score N` line belongs to the status
    line (`0x<va> sym: MATCH|differs`) that follows it, and tryfn's `0x<va> attempt N: score S` line names its
    function. Anything about another function is left out (sv6_01, 2026-10-15: a sibling's `diff: score 0` in a
    whole-TU listing the agent read back showed as the session's score)."""
    want = {int(v) for v in vas}
    out, pending = [], None
    for line in text.splitlines():
        m = _DIFF.search(line)
        if m:
            pending = int(m.group(1))
            continue
        m = _ATTEMPT.search(line)
        if m:
            if int(m.group(1), 16) in want:
                out.append(int(m.group(2)) if m.group(2) else 0)
            continue
        m = _STATUS.match(line)
        if m:
            if int(m.group(1), 16) in want:
                if m.group(2) == "MATCH":
                    out.append(0)
                elif pending is not None:
                    out.append(pending)
            pending = None
    return out


def _rel(p):
    p = (p or "").replace("\\", "/")
    root = ROOT.replace("\\", "/")
    return p[len(root) + 1:] if p.lower().startswith(root.lower() + "/") else p


# (pattern in a Bash command, plain-English step); the first match wins
_STEPS = [
    (r"tryfn\.py\s+--best", "Fetching its best attempt so far"),
    (r"tryfn\.py", "Compiling the file and comparing the function with the original"),
    (r"harness\.py.*--dump", "Looking at the code the compiler generated for a stand-in or caller"),
    (r"harness\.py", "Building the whole file's harness and diffing it"),
    (r"progress\.py", "Checking that nothing else in the file stopped matching"),
    (r"convprobe\.py", "Checking how the original passes arguments (calling convention)"),
    (r"xbedis\.py", "Reading the original machine code"),
    (r"xbedata\.py", "Reading the original's data (constants, tables)"),
    (r"variants\.py", "Trying a batch of source variants in one go"),
    (r"lookalike\.py", "Looking for similar functions that already match"),
    (r"standinaudit\.py", "Auditing the stand-ins around the function"),
    (r"alignscan\.py|alignaudit\.py", "Checking the original's stack alignment"),
    (r"permuter\.py", "Running the permuter"),
]


def narrate(block):
    """A tool call as a plain-English step for the live view."""
    name, i = block.get("name"), block.get("input") or {}
    if name == "Bash":
        cmd = (i.get("command") or "").split("&&")[-1].strip()
        for pat, text in _STEPS:
            if re.search(pat, cmd):
                return text
        m = re.search(r"\b(?:grep|rg)\b.*?(?:-[A-Za-z]+\s+)*[\"']([^\"']{2,60})[\"']", cmd)
        if m:
            return f"Searching the code for “{m.group(1)}”"
        m = re.search(r"\b(?:sed -n|cat|head|tail)\b.*?((?:src|include|harness|build)/\S+)", cmd)
        if m:
            return f"Reading {m.group(1)}"
        return f"Running {cmd.split()[0] if cmd.split() else 'a command'}"
    path = _rel(i.get("file_path") or i.get("path") or "")
    if name == "Read":
        if path.startswith("src/"):
            return f"Reading the source: {path[4:]}"
        if path.startswith("include/"):
            return f"Reading a header: {path[8:]}"
        if path.startswith("harness/"):
            return f"Reading the harness: {path[8:]}"
        if "build/decomp" in path:
            return "Reading Ghidra's pseudo-C for the function"
        return f"Reading {path}"
    if name in ("Edit", "Write"):
        if path.startswith("src/"):
            return f"Changing the source: {path[4:]}"
        if path.startswith("include/"):
            return f"Changing a shared header: {path[8:]}"
        if path.startswith("harness/"):
            return f"Adjusting the harness (stand-ins, callers): {path[8:]}"
        if path.startswith("build/"):
            return "Writing a scratch file"
        return f"Writing {path}"
    if name == "Grep":
        return f"Searching the code for “{(i.get('pattern') or '')[:60]}”"
    if name == "Glob":
        return f"Looking for files named {i.get('pattern')}"
    return f"Using {name}"


def git(*a):
    return subprocess.run(["git", *a], capture_output=True, text=True, cwd=ROOT).stdout


def statuses_letters():
    return {v: ("M" if r == "MATCH" else "N") for v, r in progress_status().items()}


def progress_status():
    d = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    return {int(v, 16): r for f in d.values() for v, r in f["results"].items()}


FRESH = 9999   # the start "score" of a --fresh function, which has no source to score yet


def tried_before():
    """VAs named in earlier near-miss/score/close batch reports (attempted at least once by an escalation)."""
    out = set()
    for f in glob.glob(os.path.join(ROOT, "docs", "research", "batches", "*.md")):
        if re.search(r"close|near|score|^sv\d", os.path.basename(f)):
            out |= {int(v, 16) for v in re.findall(r"0x[0-9A-Fa-f]{4,8}", open(f, encoding="utf-8", errors="replace").read())}
    return out


def tried_by_sessions(max_tries=1):
    """VAs a supervisor session has worked on (sessions.csv rows, not LIMIT ones). --retry skips only these, so the
    near-misses that the long escalation agents (esc*/p* reports) tried once with older tools get a session: on
    2026-10-16 the untried 1-45 pool was down to 2, with 229 such functions left, 187 of them at 20 or below."""
    out = collections.Counter()
    for f in glob.glob(os.path.join(ROOT, "build", "supervisor", "*", "sessions.csv")):
        for r in csv.DictReader(open(f, encoding="utf-8")):
            if r.get("status") != "LIMIT":
                out.update(int(v, 16) for v in (r.get("vas") or "").split())
    return {va for va, k in out.items() if k >= max_tries}


def latest_score(va, default):
    """The score of the function's last logged attempt (tools/tryfn.py's log), else `default`."""
    rows = [r for r in tryfn.read_log(va) if r["score"] not in ("", "?")]
    if not rows:
        return default
    s = rows[-1]["score"]
    return 0 if str(s).upper() == "MATCH" else int(s)


def pick(a):
    """[(tu, [(va, size, score), ...])] sessions for the round, one TU per session."""
    rows = []
    for l in open(os.path.join(ROOT, "build", "reports", "scores.tsv"), encoding="utf-8"):
        p = l.rstrip("\n").split("\t")
        if p and p[0].isdigit():
            rows.append((int(p[1], 16), int(p[2]), int(p[0]), p[3].replace("\\", "/")))
    # scores.tsv is a snapshot: a later attempt's score wins (hk3 picked a function listed at 51 that scored 2)
    rows = [(va, size, latest_score(va, sc), tu) for va, size, sc, tu in rows]
    status = progress_status()
    # A TU whose subsystem directory holds anyone's uncommitted src/harness edits is skipped: the gate calls an
    # unowned edit next to a batch's TU "outside the fence" (sv1_05 failed to land on paused work in crashcamera.cpp).
    dirty = {l[3:].strip().replace("\\", "/") for l in git("status", "--porcelain", "--", "src", "harness").splitlines()}
    busy = {os.path.dirname(p.split("/", 1)[1]) for p in dirty if "/" in p}
    # TUs held by in-flight batches (cut in the last 12 h, no filed report: tools/mkbatch.py's rule), including another
    # supervisor's whole plan, which it writes before its first session (2026-10-15: two sessions ran rounds named sv4
    # at once and worked in one TU)
    for f in glob.glob(os.path.join(ROOT, "build", "batch_*.json")):
        b = os.path.basename(f)[len("batch_"):-len(".json")]
        if (time.time() - os.path.getmtime(f) < 12 * 3600
                and not os.path.exists(os.path.join(ROOT, "docs", "research", "batches", f"{b}.md"))):
            try:
                busy |= {os.path.dirname(r["tu"][len("src/"):]) for r in json.load(open(f))}
            except (ValueError, KeyError, TypeError):
                pass
    if a.fresh:
        # functions nobody has written yet (no `// FUNCTION:` anywhere in src/): tools/workqueue.py's list, with its
        # TU from config/tu_split.csv; no score yet (FRESH stands in for one), smallest first
        out = os.path.join(ROOT, "build", "supervisor", "fresh.csv")
        subprocess.run([sys.executable, os.path.join(ROOT, "tools", "workqueue.py"), "--csv", out],
                       capture_output=True, cwd=ROOT)
        rows = [(int(r["va"], 16), int(r["size"]), FRESH, r["tu"].replace("\\", "/")[len("src/"):])
                for r in csv.DictReader(open(out, encoding="utf-8")) if r["tu"].replace("\\", "/").startswith("src/")]
        if a.vas:
            want = {int(v, 16) for v in a.vas.split(",")}
            rows = [r for r in rows if r[0] in want]
    elif a.vas:
        want = [int(v, 16) for v in a.vas.split(",")]
        by = {r[0]: r for r in rows}
        rows = [by[v] for v in want if v in by]
    else:
        lo, hi = (int(x) for x in a.scores.split("-"))
        seen = tried_by_sessions(a.max_tries) if a.retry else tried_before()
        rows = [r for r in rows if lo <= r[2] <= hi and status.get(r[0]) not in (None, "MATCH") and r[0] not in seen]
    sessions, used = [], set()
    for va, size, sc, tu in sorted(rows, key=lambda r: (r[2], r[1])):
        if tu in used or os.path.dirname(tu) in busy:
            continue
        group = [(va, size, sc)] + [(v, s, c) for v, s, c, t in rows if t == tu and v != va][:a.per_session - 1]
        sessions.append((tu, group))
        used.add(tu)
        if len(sessions) >= a.count:
            break
    return sessions


def current_diffs(tu, group):
    """The functions' current tryfn diffs (40 rows each), run by the supervisor before the session starts: a
    session spent its first one or two turns getting this (2026-10-16), and it points the first hypothesis."""
    out = []
    for va, _, sc in group:
        if sc == FRESH:
            continue
        r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "tryfn.py"), f"{va:#x}", "--src",
                            os.path.join(ROOT, "src", tu), "--no-log"], capture_output=True, text=True, cwd=ROOT,
                           env=dict(os.environ, HARNESS_MAX_ROWS="40"))
        lines = [l for l in (r.stdout + r.stderr).splitlines() if l.strip()]
        out.append(f"### Current diff of {va:#x} (`python tools/tryfn.py {va:#x}`, run before this session)\n```\n"
                   + "\n".join(lines[:120]) + "\n```")
    return "\n\n".join(out)


TASKS = {}   # va -> the lever an audit tool named for it (--tasks FILE: va<TAB>text lines)


def prompt(name, tu, group, soft_turns, diffs=""):
    pack = open(os.path.join(ROOT, "build", f"ctxpack_{name}.md"), encoding="utf-8").read()
    if all(sc == FRESH for _, _, sc in group):   # --fresh: nothing written yet
        fns = "\n".join(f"- {va:#x}, {size:#x} bytes, to go in src/{tu}" for va, size, _ in group)
        return (f"Session {name}. These functions have no source yet: write each one, then make it match. Budget: "
                f"about {soft_turns} turns in all; a SUPERVISOR message tells you when to finish:\n{fns}\n\n"
                f"Write the function in its TU in address order, annotated `// FUNCTION: 0x<va> <name>`, from the "
                f"original's disassembly (`python tools/xbedis.py orig/default.xbe 0x<va> N`) and the Ghidra pseudo-C "
                f"(build/decomp/), reusing the TU's types and its callees' declarations. Make the TU's harness call it "
                f"the way the original's call sites do (`python tools/xbedis.py orig/default.xbe --callers 0x<va>`, "
                f"`python tools/convprobe.py xbe 0x<va> --callers 3`; docs/DECOMP_WORKFLOW.md). Get it building with "
                f"`python tools/tryfn.py 0x<va>` first, then follow the loop. A draft that builds and is annotated "
                f"NONMATCHING is a good result; one that doesn't build is reverted.\n\n"
                f"Scratch: build/agent_{name}/. The matching rules are in your system prompt; the context pack follows. "
                f"End with the RESULT lines your agent definition describes (start score: new).\n\n{pack}")
    fns = "\n".join(f"- {va:#x} in src/{tu} (score {sc}, {size:#x} bytes)" for va, size, sc in group)
    if any(va in TASKS for va, _, _ in group):
        # --tasks: an audit tool already named the lever; the session applies it first, measures, keeps it if better
        fns += ("\n\nAn audit tool has found a specific cause in these functions. Apply this fix first (a few close "
                "variants of it in one --variants file), keep it only if the score drops, then go on as usual:\n"
                + "\n".join(f"- {va:#x}: {TASKS[va]}" for va, _, _ in group if va in TASKS))
    # The matching rules are not in here: they go in as a system-prompt file shared by every session of the round,
    # so after the first session they are a cache read instead of a ~26k-token cache write per session (sv2: cache
    # writes were half of a short session's cost).
    return (f"Session {name}. Make these functions match. Budget: about {soft_turns} turns in all; a SUPERVISOR "
            f"message tells you when to finish, so spend the turns on the most promising changes first:\n{fns}\n\n"
            f"Scratch: build/agent_{name}/. The matching rules are in your system prompt; the current diff and the "
            f"context pack follow. Test several hypotheses per turn with `python tools/tryfn.py 0x<va> --variants "
            f"build/agent_{name}/v.txt --apply-best` (your agent definition says how). "
            f"End with the RESULT lines your agent definition describes.\n\n" + (diffs + "\n\n" if diffs else "") + pack)


def user_msg(text):
    return json.dumps({"type": "user", "message": {"role": "user", "content": text}}) + "\n"


STOP = ("SUPERVISOR: the turn budget for this session is spent. Finish now, in as few calls as you can: leave the best "
        "attempt in the file (`python tools/tryfn.py --best 0x<va>` prints it if the file holds a worse one), make sure "
        "the TU builds, update the NONMATCHING annotation (what differs; tried; suspect; best score), and end with the "
        "RESULT lines.")


NUDGE = ("SUPERVISOR: you stopped at turn {turn} of a budget of about {budget} turns, and the function does not match "
         "yet. Keep going: try a different hypothesis than the ones you tried (the matching rules in your system prompt "
         "list the common causes: conventions R1-R7, stand-ins, declaration order, inline versus out-of-line, struct "
         "copies, alignment). Change one thing at a time with tryfn. End with the RESULT lines as before.")


def run_claude(name, text, a, outdir, live=None, vas=(), model=None, log_name=None):
    """Run one headless session; return (final text, usage stats, stopped reason or '').
    The prompt goes in as a stream-json user message and stdin stays open: at --soft-turns the supervisor sends STOP
    (sv1: two of six sessions ran to the hard limit; the try budget in the prompt didn't hold, because the agent
    iterated through harness.py and variants.py as well as tryfn), and closes stdin when the result arrives."""
    cmd = ["claude", "-p", "--agent", "decomp-session", "--model", model or a.model, "--permission-mode", "auto",
           "--append-system-prompt-file", os.path.join(outdir, "rules.txt"),
           "--input-format", "stream-json", "--output-format", "stream-json", "--verbose", "--no-session-persistence"]
    if a.effort:
        cmd += ["--effort", a.effort]
    log = open(os.path.join(outdir, f"{log_name or name}.jsonl"), "w", encoding="utf-8")
    # Headless sessions write their cache with a 1 h TTL (2x input price; subagents use 5 min, 1.25x). A session's
    # turns are seconds apart and the shared prefix is reused within minutes, so 5 min is enough (2026-10-15: the
    # per-agent `cacheTtl` key is not honoured by `claude -p --agent`; this variable is).
    # HARNESS_MAX_ROWS: tryfn/harness diffs stop at 40 rows (80 by default): every printed row is re-read on each
    # later turn, and a session fixes the first mismatches first anyway
    env = dict(os.environ, CLAUDE_CODE_PROMPT_CACHE_TTL="5m", HARNESS_MAX_ROWS="40")
    p = subprocess.Popen(cmd, cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         text=True, encoding="utf-8", errors="replace", env=env)
    p.stdin.write(user_msg(text))
    p.stdin.flush()
    soft_sent = nudged = False
    last_sc = None   # the latest score of the session's own function (0 = MATCH)
    msgs, final, stopped, t0, res = {}, "", "", time.time(), None
    timer = threading.Timer(a.timeout, lambda: kill(p))
    timer.start()
    try:
        for line in p.stdout:
            log.write(line)
            try:
                o = json.loads(line)
            except ValueError:
                continue
            if o.get("type") == "user":
                # tool results: the latest score of the session's own function (live view, early-quit nudge)
                for c in (o.get("message") or {}).get("content") or []:
                    body = c.get("content") if isinstance(c, dict) else None
                    body = " ".join(x.get("text", "") for x in body if isinstance(x, dict)) if isinstance(body, list) else (body or "")
                    sc = session_scores(body, vas)
                    if sc:
                        last_sc = sc[-1]
                        if live:
                            live.score(name, sc[-1])
            if o.get("type") == "assistant":
                m = o["message"]
                msgs[m.get("id")] = m.get("usage") or {}
                if live:
                    tools_ = [c for c in m.get("content") or [] if c.get("type") == "tool_use"]
                    for c in tools_:
                        live.event(name, narrate(c))
                    for c in m.get("content") or []:
                        t_ = (c.get("text") or "").strip() if c.get("type") == "text" else ""
                        if t_ and not t_.startswith("RESULT"):
                            live.event(name, "Says: " + t_.splitlines()[0][:160], "say")
                    u_ = lambda k: sum(int(x.get(k) or 0) for x in msgs.values())
                    live.set(name, turns=len(msgs), seconds=round(time.time() - t0), cache_read=u_("cache_read_input_tokens"),
                             **({"last": tool_brief(tools_[-1])} if tools_ else {}))
                if len(msgs) >= a.soft_turns and not soft_sent and res is None:
                    soft_sent = True
                    stopped = f"soft stop at turn {len(msgs)}"
                    if live:
                        live.set(name, stopped=stopped)
                        live.event(name, f"Turn budget spent ({len(msgs)} turns): told to wrap up and leave its best attempt", "info")
                    try:
                        p.stdin.write(user_msg(STOP))
                        p.stdin.flush()
                    except OSError:
                        pass
                if len(msgs) > a.max_turns and not stopped.startswith("max-turns"):
                    stopped = f"max-turns {a.max_turns}"
                    kill(p)
            elif o.get("type") == "result":
                final = o.get("result") or ""
                if o.get("api_error") == "usage_limit_reached" or o.get("api_error_status") == 429:
                    stopped = "usage limit"   # (no nudge: it would only hit the limit again)
                    LIMIT.set()
                    res = o
                    try:
                        p.stdin.close()
                    except OSError:
                        pass
                    continue
                # A session that calls it done well inside its budget without a match gets one nudge to keep going
                # (sv7_02, 2026-10-15: a sonnet session gave up after 4 turns and 2 tries, so the escalation to opus
                # came before the cheap tier had really tried).
                if (not nudged and not soft_sent and len(msgs) < a.min_turns and last_sc != 0
                        and time.time() - t0 < a.timeout - 60):
                    nudged = True
                    if live:
                        live.event(name, f"Stopped early (turn {len(msgs)} of ~{a.soft_turns}) without a match: "
                                         f"told to keep going with another hypothesis", "info")
                    try:
                        p.stdin.write(user_msg(NUDGE.format(turn=len(msgs), budget=a.soft_turns)))
                        p.stdin.flush()
                        continue
                    except OSError:
                        pass
                res = o
                try:
                    p.stdin.close()
                except OSError:
                    pass
    finally:
        timer.cancel()
        p.wait()
        log.close()
    if not res and not stopped.startswith("max-turns") and time.time() - t0 >= a.timeout - 1:
        stopped = f"timeout {a.timeout}s"
    u = lambda k: sum(int(x.get(k) or 0) for x in msgs.values())
    peak = max((int(x.get("input_tokens") or 0) + int(x.get("cache_read_input_tokens") or 0)
                + int(x.get("cache_creation_input_tokens") or 0) for x in msgs.values()), default=0)
    w1h = sum(int((x.get("cache_creation") or {}).get("ephemeral_1h_input_tokens") or 0) for x in msgs.values())
    stats = dict(turns=len(msgs), seconds=round(time.time() - t0), cache_read=u("cache_read_input_tokens"),
                 cache_write=u("cache_creation_input_tokens"), write_1h=w1h, output=u("output_tokens"), input=u("input_tokens"),
                 peak_context=peak, cost_usd=round(float((res or {}).get("total_cost_usd") or 0), 3))
    return final, stats, stopped


def kill(p):
    if p.poll() is None:
        subprocess.run(["taskkill", "/T", "/F", "/PID", str(p.pid)] if os.name == "nt" else ["kill", str(p.pid)],
                       capture_output=True)


def check(tu, vas):
    """{va: 'MATCH'|'differs'|None (no result: build failed)} from tryfn --quiet."""
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "tryfn.py"), *[f"{v:#x}" for v in vas],
                        "--src", os.path.join(ROOT, "src", tu), "--quiet"], capture_output=True, text=True, cwd=ROOT)
    out = {}
    for v in vas:
        m = re.search(r"^\s*0x0*%x \S+: (MATCH|differs)" % v, r.stdout, re.M | re.I)
        out[v] = m.group(1) if m else None
    return out


def current_score(tu, va):
    """The function's score as the src file stands now (0 = MATCH, None = no result): runs tryfn, which logs it."""
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "tryfn.py"), f"{va:#x}", "--src",
                    os.path.join(ROOT, "src", tu)], capture_output=True, text=True, cwd=ROOT)
    rows = [r for r in tryfn.read_log(va) if r["score"] not in ("", "?")]
    if not rows:
        return None
    s = rows[-1]["score"]
    return 0 if str(s).upper() == "MATCH" else int(s)


def restore_best(tu, va):
    """Score what the session left (tryfn logs it); if the attempt log has a better body built in the same context
    (driver, stand-ins, other functions unchanged), put that body back. Returns a note or ''."""
    src = os.path.join(ROOT, "src", tu)
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "tryfn.py"), f"{va:#x}", "--src", src],
                   capture_output=True, text=True, cwd=ROOT)
    rows = [r for r in tryfn.read_log(va) if r["score"] not in ("", "?")]
    best = tryfn.best_attempt(va)
    if not rows or not best:
        return ""
    last = rows[-1]
    if int(last["score"]) <= best[0] or last["context"] != best[1]["context"]:
        return ""
    body, _, _ = tryfn.function_body(src, va)
    good = open(os.path.join(tryfn.ATTEMPTS, f"{va:#x}", f"{best[1]['body']}.cpp"), encoding="utf-8").read().rstrip("\n")
    text = open(src, encoding="utf-8").read()
    if not body or body not in text:
        return ""
    open(src, "w", encoding="utf-8").write(text.replace(body, good, 1))
    if check(tu, [va])[va] is None:
        open(src, "w", encoding="utf-8").write(text)
        return f"{va:#x}: the best attempt (score {best[0]}) no longer builds; left the session's version ({last['score']})"
    return f"{va:#x}: put back the best attempt (score {best[0]}; the session left {last['score']})"


def annotate_match(tu, va):
    """A session that matched but left `(NONMATCHING ...)` on the annotation (sv21_04, sv21_08) makes the ledger and
    the batch note disagree with the check: strip the note to the end of the line. True if the file changed."""
    src = os.path.join(ROOT, "src", tu)
    text = open(src, encoding="utf-8", newline="").read()   # (keeps CRLF files CRLF)
    new = re.sub(r"(//\s*FUNCTION:\s*0x0*%x\b[^\r\n(]*?)[ \t]*\(NONMATCHING[^\r\n]*" % va, r"\1", text, count=1, flags=re.I)
    if new == text:
        return False
    open(src, "w", encoding="utf-8", newline="").write(new)
    return True


def annotate_nonmatch(tu, va):
    """The reverse of annotate_match: a session that rewrote the annotation without its `(NONMATCHING ...)` while the
    function still differs fails the gate (sv30_10). Put a minimal note back; True if the file changed."""
    src = os.path.join(ROOT, "src", tu)
    text = open(src, encoding="utf-8", newline="").read()
    m = re.search(r"//\s*FUNCTION:\s*0x0*%x\b[^\r\n]*" % va, text, re.I)
    if not m or "NONMATCHING" in m.group(0):
        return False
    best = tryfn.best_attempt(va)
    tag = f" (NONMATCHING see build/attempts/{va:#x}" + (f"; best score {best[0]}" if best else "") + ")"
    open(src, "w", encoding="utf-8", newline="").write(text[:m.end()] + tag + text[m.end():])
    return True


def session_headers(outdir, name):
    """Shared headers (include/, harness/*.h) a session edited that still differ from HEAD. landbatch stages only
    the batch's TU files, so an additive header edit a match depends on stayed uncommitted (sv63_03 used externs it
    added to rdataconst.h; HEAD then had the use without the declaration). Passed to landbatch as extra paths; the
    gate still judges them (a changed existing line is a merge item)."""
    edited = set()
    for log in glob.glob(os.path.join(outdir, f"{name}*.jsonl")):
        for line in open(log, encoding="utf-8", errors="replace"):
            if '"tool_use"' not in line:
                continue
            try:
                o = json.loads(line)
            except ValueError:
                continue
            for c in (o.get("message") or {}).get("content") or []:
                if c.get("type") == "tool_use" and c.get("name") in ("Edit", "Write", "MultiEdit"):
                    p = (c.get("input") or {}).get("file_path") or ""
                    p = os.path.relpath(os.path.abspath(p), ROOT).replace("\\", "/") if p else ""
                    if p.startswith("include/") or (p.startswith("harness/") and p.endswith(".h")):
                        edited.add(p)
    changed = set(git("diff", "--name-only", "--", "include", "harness").split())
    return sorted(edited & changed)


def undo_whitespace_headers():
    """Put back any changed header (include/, harness/) that differs from HEAD only in whitespace or line breaks.
    Sessions that try a header edit and undo it by hand leave such damage (two declarations joined on one line,
    a member pushed into a comment: sv17_13 enginedsp.h, sv43/sv44 widgetmgr.h and series.h); it is never a real
    change, and the gate then holds the next landing as a merge item. Returns the paths put back."""
    out = []
    for p in git("diff", "--name-only", "--", "include", "harness").split():
        if not p.endswith((".h", ".hpp", ".inl")):
            continue
        try:
            head = subprocess.run(["git", "show", f"HEAD:{p}"], capture_output=True, cwd=ROOT).stdout
            now = open(os.path.join(ROOT, p), "rb").read()
        except OSError:
            continue
        if head and re.sub(rb"\s+", b"", head) == re.sub(rb"\s+", b"", now):
            git("checkout", "--", p)
            out.append(p)
    return out


def revert_tu(tu):
    base = os.path.splitext(tu)[0]
    harness = [os.path.relpath(p, ROOT).replace("\\", "/") for p in glob.glob(os.path.join(ROOT, "harness", base + ".*"))]
    tracked = set(git("ls-files", "--", f"src/{tu}", *harness).split())
    if tracked:
        git("checkout", "--", *sorted(tracked))


def session(k, tu, group, a, outdir, live=None):
    name = f"{a.round}_{k:02d}"
    vas = [va for va, _, _ in group]
    if a.dry:   # (a real round wrote every batch file before its first session: main())
        batch = [{"tu": f"src/{tu}", "va": f"0x{va:08X}", "size": size, "name": ""} for va, size, _ in group]
        json.dump(batch, open(os.path.join(ROOT, "build", f"batch_{name}.json"), "w"), indent=1)
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "ctxpack.py"), name], capture_output=True, cwd=ROOT)
    text = prompt(name, tu, group, a.soft_turns, "" if a.dry else current_diffs(tu, group))
    if a.dry:
        open(os.path.join(outdir, f"{name}.prompt.txt"), "w", encoding="utf-8").write(text)
        os.remove(os.path.join(ROOT, "build", f"batch_{name}.json"))   # a dry run claims nothing
        print(f"{name}: {tu} {[hex(v) for v in vas]} prompt {len(text)} chars (~{len(text) // 4} tokens)")
        return None
    print(f"[{time.strftime('%H:%M:%S')}] {name} start: {tu} {[hex(v) for v in vas]}", flush=True)
    # The real starting score of each function, measured now (the pick list comes from build/reports/blockscan.tsv,
    # which can be hours old: hk2 reported 0x100440 as 207 -> 0 when it was at 6). The run also logs the current body
    # as an attempt, so restore_best can put it back if the session makes things worse.
    start = {va: current_score(tu, va) for va in vas}
    if live:
        live.set(name, state="running", started=time.time())
    # One phase per model: the round's model, then (--escalate) a stronger one if the first did not match. The second
    # starts from the attempt log's best body and the first's NONMATCHING notes, so it does not repeat the first.
    phases = [a.model] + ([a.escalate] if a.escalate and a.escalate != a.model else [])
    used, stats, stopped, final, note = [], None, "", "", ""
    got = {}
    for i, model in enumerate(phases):
        ptext = text
        if i:
            bests = [b[0] for b in (tryfn.best_attempt(v) for v in vas) if b]
            best = min(bests) if bests else None
            if a.escalate_max is not None and (best is None or best > a.escalate_max):
                if live:
                    live.event(name, f"Not escalating: best score {best} is above --escalate-max {a.escalate_max}", "info")
                break
            if live:
                live.event(name, f"{phases[i - 1]} did not match (best score {best}); escalating to {model}, starting "
                                 f"from its best attempt and notes", "info")
            ptext = (text + f"\n\n---\n\nEscalation: a {phases[i - 1]} session already spent one turn budget on this and "
                     f"did not match (best score {best}). Its best attempt is logged (`python tools/tryfn.py --best "
                     f"0x<va>`) and its NONMATCHING annotation says what it tried and what it suspects. Don't repeat "
                     f"those; start from the best attempt and go after the cause.")
        if live:
            # each phase is a fresh session with its own turn budget (soft stop, hard stop, nudge): the card's turn
            # count and clock restart with it
            live.set(name, state="running", model=model, turns=0, stopped="", started=time.time())
            live.event(name, f"Started a fresh {model} session with the context pack for {tu}", "info")
        final, st, stopped = run_claude(name, ptext, a, outdir, live, vas, model=model,
                                        log_name=name if not i else f"{name}.{model}")
        if stopped == "usage limit":
            # The account's usage limit, not the function: no report, no landing, so the function is not counted as
            # tried (sv34_06-10 and sv35 were, 2026-10-16), and its claim is released for the next round
            revert_tu(tu)
            try:
                os.remove(os.path.join(ROOT, "build", f"batch_{name}.json"))
            except OSError:
                pass
            if live:
                live.set(name, state="done", status="LIMIT", stopped=stopped)
            print(f"[{time.strftime('%H:%M:%S')}] {name}: usage limit reached; not counted, round stops", flush=True)
            return dict(session=name, vas=" ".join(hex(v) for v in vas), tu=tu, model=model, status="LIMIT",
                        stopped=stopped, **st)
        used.append(model)
        stats = st if stats is None else {k_: (max(stats[k_], st[k_]) if k_ == "peak_context" else stats[k_] + st[k_])
                                          for k_ in st}
        if live:
            live.set(name, state="checking", stopped=stopped, **{k_: stats[k_] for k_ in ("seconds", "cache_read")},
                     turns=st["turns"])
            live.event(name, f"{model} session ended after {st['turns']} turns; the supervisor checks the result itself", "info")
        ws = undo_whitespace_headers()
        if ws:
            note += " put back whitespace-only header damage: " + ", ".join(ws)
        got = check(tu, vas)
        if any(v is None for v in got.values()):
            revert_tu(tu)
            note += " TU no longer built after the session: its src/harness edits were reverted"
            got = check(tu, vas)
        restored = False
        for va in vas:
            if got.get(va) == "differs":
                r = restore_best(tu, va)
                if r:
                    note += " " + r
                    restored = True
        got = check(tu, vas) if restored else got
        if all(v == "MATCH" for v in got.values()):
            break
    # Never land a worse result (hk2_12: 0x53ED0 206 -> 276 was committed): if a function still differs and now scores
    # above where it started, put the TU's src/harness files back to HEAD.
    worse = [va for va in vas if got.get(va) != "MATCH" and start.get(va) is not None
             and (current_score(tu, va) or 0) > start[va]]
    if worse:
        revert_tu(tu)
        note += " scored worse than at the start (" + ", ".join(f"{va:#x}" for va in worse) + "): reverted to HEAD"
        got = check(tu, vas)
    for va in vas:
        if got.get(va) == "MATCH" and annotate_match(tu, va):
            note += f" {va:#x}: dropped the stale NONMATCHING note from its annotation"
        elif got.get(va) == "differs" and annotate_nonmatch(tu, va):
            note += f" {va:#x}: the session left it annotated as matching; marked NONMATCHING"
    model_used = "→".join(used)
    claims = {int(m.group(1), 16): m for m in re.finditer(
        r"^RESULT\s+(0x[0-9A-Fa-f]+)\s+(\S+)\s+(\S+)\s*->\s*(\S+)\s*\|?\s*(.*)$", final, re.M)}
    extra = [l for l in final.splitlines() if re.match(r"^(RULE|MERGE|SYMBOL)\s", l)]
    rows = []
    for va, size, sc in group:
        best = tryfn.best_attempt(va)
        status = "MATCH" if got.get(va) == "MATCH" else "NONMATCHING"
        c = claims.get(va)
        if c and (c.group(2).upper() == "MATCH") != (status == "MATCH"):
            note += f" (the session claimed {c.group(2)} for {va:#x}; the check says {status})"
        final_sc = 0 if status == "MATCH" else (best[0] if best else "?")
        sc = start.get(va) if start.get(va) is not None else sc
        rows.append((va, size, "new" if sc == FRESH else sc, status, final_sc, len(tryfn.read_log(va)), c.group(5).strip() if c else "no RESULT line"))
    rep = [f"{name} (supervisor session, {model_used}; {stats['turns']} turns, {stats['seconds']} s, cache read "
           f"{stats['cache_read'] / 1e6:.2f}M, peak context {stats['peak_context'] // 1000}k"
           + (f"; stopped: {stopped}" if stopped else "") + ")", "",
           "va | size | status | attempts | note"]
    rep += [f"{va:#X} | {size} | {st} ({sc} -> {fs}) | {n} | {nt}".replace("0X", "0x") for va, size, sc, st, fs, n, nt in rows]
    if note:
        rep += ["", "supervisor: " + note.strip()]
    rules_ = [l[5:] for l in extra if l.startswith("RULE ")]
    merges = [l[6:] for l in extra if l.startswith("MERGE ")]
    syms = [l[7:].strip() for l in extra if l.startswith("SYMBOL ")]
    if rules_:
        rep += ["", "New matching rules:"] + [f"- {r}" for r in rules_]
    if merges:
        rep += ["", "Merge items:"] + [f"- {m}" for m in merges]
    if syms:
        rep += ["", "Proposed config/symbols.csv rows:"] + syms
    os.makedirs(os.path.join(ROOT, "build", "reports"), exist_ok=True)
    # shared headers the session edited: the gate fences a batch to its TUs plus the files its report names, so
    # passing them to landbatch alone still failed as "outside the fence" (sv83: soundcore.standins.h blocked all 5)
    headers = session_headers(outdir, name)
    if headers:
        rep += ["", "Files changed:"] + headers
    open(os.path.join(ROOT, "build", "reports", f"{name}.txt"), "w", encoding="utf-8").write("\n".join(rep) + "\n")
    landed = ""
    if live:
        if note:
            live.event(name, note.strip()[:200], "info")
        for r in rows:
            if r[3] == "MATCH":
                live.mark(r[0], "M")
        verdict = ", ".join(f"{r[0]:#x} " + ("MATCH" if r[3] == "MATCH" else f"still differs (best score {r[4]})") for r in rows)
        live.event(name, f"Checked: {verdict}", "result")
        live.set(name, state="landing" if a.land else "done", status=" ".join(r[3] for r in rows),
                 score=rows[0][4] if isinstance(rows[0][4], int) else None,
                 best=(tryfn.best_attempt(vas[0]) or [None])[0])
        if a.land:
            live.event(name, "Landing: merge gate, regression check of the file, commit", "info")
    if a.land:
        matched = [r[0] for r in rows if r[3] == "MATCH"]
        msg = (f"{name} ({model_used}, supervisor session): " + (f"+{len(matched)} MATCH: " + ", ".join(hex(v) for v in matched)
               if matched else "no match: " + ", ".join(hex(v) for v in vas) + " notes") + f" ({tu})")
        with LAND_LOCK:   # (landbatch.py takes the cross-process lock itself: tools/landlock.py)
            for attempt in range(3):
                r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "landbatch.py"), name, "-m", msg,
                                    *headers], capture_output=True, text=True, cwd=ROOT)
                out = r.stdout + r.stderr
                # a git commit from outside the supervisors (a person, another session) still holds the index; or the
                # gate's progress run raced another build ("missing from results", "annotated as matching but ...
                # differs": sv23_04, sv38_04, sv47_05 all landed unchanged on a second try). A real regression fails
                # the retry too.
                if r.returncode == 0 or attempt == 2 or not ("index.lock" in out or "missing from results" in out
                                                             or "progress.json says it differs" in out):
                    break
                time.sleep(30)
        open(os.path.join(outdir, f"{name}.land.log"), "w", encoding="utf-8").write(r.stdout + r.stderr)
        landed = "yes" if r.returncode == 0 else f"FAILED (exit {r.returncode}, {name}.land.log)"
    if live:
        if a.land:
            live.event(name, "Landed: committed" if landed == "yes" else f"Landing failed: {landed}; left for a person",
                       "result" if landed == "yes" else "error")
        live.set(name, state="done", landed=landed)
    row = dict(session=name, vas=" ".join(hex(v) for v in vas), tu=tu, model=model_used,
               start_score=" ".join(str(r[2]) for r in rows), final=" ".join(str(r[4]) for r in rows),
               status=" ".join(r[3] for r in rows), stopped=stopped, landed=landed, note=note.strip(), **stats)
    print(f"[{time.strftime('%H:%M:%S')}] {name} done: {row['status']} ({row['start_score']} -> {row['final']}); "
          f"{stats['turns']} turns, {stats['seconds']} s, cache read {stats['cache_read'] / 1e6:.2f}M"
          + (f", stopped: {stopped}" if stopped else "") + (f", landed: {landed}" if landed else ""), flush=True)
    return row


def report(name):
    p = os.path.join(ROOT, "build", "supervisor", name, "sessions.csv")
    rows = list(csv.DictReader(open(p, encoding="utf-8")))
    m = sum(r["status"].split().count("MATCH") for r in rows)
    fns = sum(len(r["vas"].split()) for r in rows)
    cr = sum(int(r["cache_read"]) for r in rows)
    cw = sum(int(r["cache_write"]) for r in rows)
    out = sum(int(r["output"]) for r in rows)
    turns = sum(int(r["turns"]) for r in rows)
    # price-weighted, in units of one input token: cache read 0.1, 5-min write 1.25, 1-h write 2, output 5 (rows from
    # before write_1h was recorded count every write as 1 h: sv1 and sv2 ran with the headless default)
    w1h = sum(int(r.get("write_1h") or r["cache_write"]) for r in rows)
    units = 0.1 * cr + 1.25 * (cw - w1h) + 2 * w1h + 5 * out
    print(f"{name}: price-weighted {units / 1e6:.2f}M input-token units ({units / 1e6 / max(1, fns):.3f}M per function, "
          f"{units / 1e6 / max(1, m):.3f}M per match)")
    print(f"{name}: {len(rows)} sessions, {fns} functions, {m} MATCH; {turns} turns "
          f"({turns / max(1, len(rows)):.0f}/session); cache read {cr / 1e6:.2f}M ({cr / 1e6 / max(1, m):.2f}M per match, "
          f"{cr / 1e6 / max(1, fns):.2f}M per function), cache write {cw / 1e6:.2f}M, output {out / 1e3:.0f}k")
    for r in rows:
        print(f"  {r['session']:16} {r['vas']:22} {r['status']:24} {r['start_score']:>5} -> {r['final']:<5} "
              f"{r['turns']:>3} turns {int(r['cache_read']) / 1e6:5.2f}M peak {int(r['peak_context']) // 1000}k "
              f"{r['stopped']} {r['landed']}")


# Per-machine defaults (untracked): written by the supervisor-pane mod's `/supervisor config`, read here, so a round
# started from the band and one started on the command line use the same settings. Command-line flags win.
CONFIG = os.path.join(ROOT, "build", "supervisor", "config.json")
CONFIG_KEYS = ("model", "escalate", "escalate_max", "scores", "count", "slots", "soft_turns", "min_turns",
               "max_turns", "land")


def load_config():
    try:
        cfg = json.load(open(CONFIG, encoding="utf-8"))
    except (OSError, ValueError):
        return {}
    cfg = {k: v for k, v in cfg.items() if k in CONFIG_KEYS}
    if cfg.get("escalate") in ("", "none", "off"):
        cfg["escalate"] = None
    return cfg


def next_round_name():
    """sv<N+1> for the highest N any round has used (build/supervisor/, batch files, filed reports; both sessions')."""
    names = [os.path.basename(p) for p in glob.glob(os.path.join(ROOT, "build", "supervisor", "*"))]
    names += [os.path.basename(p)[len("batch_"):] for p in glob.glob(os.path.join(ROOT, "build", "batch_sv*"))]
    names += [os.path.basename(p) for p in glob.glob(os.path.join(ROOT, "docs", "research", "batches", "sv*"))]
    nums = [int(m.group(1)) for n in names if (m := re.match(r"sv(\d+)", n))]
    return f"sv{max(nums, default=0) + 1}"


def detach(a):
    """Run this round as its own background process and return at once (the mod's `/supervisor start` calls this;
    a child of the mod would die when the mod reloads or the Claude session ends)."""
    argv = [x for x in sys.argv[1:] if x != "--detach"]
    if "--round" in argv:
        argv[argv.index("--round") + 1] = a.round
    else:
        argv += ["--round", a.round]
    log = os.path.join(ROOT, "build", "supervisor", f"{a.round}.run.log")
    os.makedirs(os.path.dirname(log), exist_ok=True)
    # Windows: CREATE_NO_WINDOW gives the supervisor a hidden console that every child (claude, python, cl, link,
    # git) inherits. DETACHED_PROCESS (no console at all) made each of those children open a console window of its
    # own: windows flashing up all round long (2026-10-15). CREATE_NEW_PROCESS_GROUP keeps Ctrl+C in the launching
    # window away from it; CREATE_BREAKAWAY_FROM_JOB lets it outlive a Claude session that runs its tools in a job
    # object, where the job allows that (else it starts without).
    base = 0x08000000 | 0x00000200 if os.name == "nt" else 0   # CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP
    out = open(log, "w", encoding="utf-8")
    for flags in ((base | 0x01000000, base) if os.name == "nt" else (0,)):
        try:
            p = subprocess.Popen([sys.executable, os.path.abspath(__file__), *argv], cwd=ROOT, stdin=subprocess.DEVNULL,
                                 stdout=out, stderr=subprocess.STDOUT, creationflags=flags,
                                 start_new_session=os.name != "nt")
            break
        except OSError:   # (a job object that does not allow breakaway)
            continue
    esc = f", escalating to {a.escalate}" + (f" at score <= {a.escalate_max}" if a.escalate_max is not None else "") \
        if a.escalate else ""
    what = (f"{a.count} unwritten functions" if a.fresh else f"functions {a.vas}" if a.vas
            else f"{a.count} functions scoring {a.scores}")
    print(f"started round {a.round} (pid {p.pid}): {what}, {a.slots} at a time, "
          f"{a.model}{esc}, soft stop {a.soft_turns}, nudge below {a.min_turns}, "
          f"{'landing results' if a.land else 'not landing'}; log {os.path.relpath(log, ROOT)}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--round")
    ap.add_argument("--scores")
    ap.add_argument("--vas")
    ap.add_argument("--fresh", action="store_true",
                    help="functions nobody has written yet (tools/workqueue.py), smallest first; with --vas, only those")
    ap.add_argument("--retry", action="store_true",
                    help="with --scores: skip only functions a supervisor session has worked on, not those that "
                         "earlier escalation reports name")
    ap.add_argument("--max-tries", type=int, default=1,
                    help="with --retry: skip functions that have had this many supervisor sessions (2 = a second "
                         "pass; 2026-10-16: 97 functions tried once had come down to a score of 10 or less)")
    ap.add_argument("--tasks", metavar="FILE",
                    help="va<TAB>fix lines (e.g. from build/mktasks.py): work those functions, each prompt naming its "
                         "fix; implies --vas when --vas and --scores are not given")
    ap.add_argument("--count", type=int, default=8)
    ap.add_argument("--per-session", type=int, default=1)
    ap.add_argument("--slots", type=int, default=2)
    ap.add_argument("--model", default="opus")
    ap.add_argument("--rules", metavar="FILE", help="session rules file instead of the full worker rules "
                                                     "(e.g. docs/research/session-checklist.md for small models)")
    ap.add_argument("--escalate", metavar="MODEL",
                    help="if a function does not match, run a second session with MODEL on it (e.g. --model sonnet "
                         "--escalate opus); it starts from the first's best attempt and notes")
    ap.add_argument("--escalate-max", type=int, metavar="SCORE",
                    help="escalate only when the first session's best score is at most SCORE")
    ap.add_argument("--effort")
    ap.add_argument("--soft-turns", type=int, default=14,
                    help="turn at which the session is told to finish (sv1 baseline: long sessions spent 9.4 turns per function)")
    ap.add_argument("--max-turns", type=int, default=24, help="hard stop (the process is killed)")
    ap.add_argument("--min-turns", type=int, default=None,
                    help="a session that ends before this many turns without a match is told once to keep going "
                         "(default: half of --soft-turns; 0 turns the nudge off)")
    ap.add_argument("--timeout", type=int, default=1500)
    ap.add_argument("--land", action=argparse.BooleanOptionalAction, default=False,
                    help="land each result through landbatch (--no-land overrides a config default)")
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--detach", action="store_true", help="run the round as a background process and return at once")
    ap.add_argument("--report")
    ap.set_defaults(**load_config())
    a = ap.parse_args()
    if a.escalate in ("", "none", "off"):   # (--escalate none overrides a config default)
        a.escalate = None
    if a.min_turns is None:
        a.min_turns = a.soft_turns // 2
    if a.report:
        return report(a.report)
    if a.tasks:
        for l in open(a.tasks, encoding="utf-8"):
            p = l.rstrip("\n").split("\t", 1)
            if len(p) == 2 and p[0].startswith("0x"):
                TASKS[int(p[0], 16)] = p[1]
        if not (a.vas or a.scores):
            a.vas = ",".join(f"{v:#x}" for v in TASKS)
    if a.round == "auto":
        a.round = next_round_name()
    if not a.round or not (a.scores or a.vas or a.fresh):
        ap.error("--round (or --round auto) and --scores or --vas (or a scores default in build/supervisor/config.json)")
    outdir = os.path.join(ROOT, "build", "supervisor", a.round)
    # a round name is used once: batch files, reports and the live view are named after it
    used = (glob.glob(os.path.join(outdir, "sessions.csv")) + glob.glob(os.path.join(outdir, "live.json"))
            + glob.glob(os.path.join(ROOT, "build", f"batch_{a.round}_*.json"))
            + glob.glob(os.path.join(ROOT, "docs", "research", "batches", f"{a.round}_*.md")))
    if used and not a.dry:
        sys.exit(f"round name {a.round!r} is already used ({os.path.relpath(used[0], ROOT)}); pick another")
    if a.detach and not a.dry:
        return detach(a)
    os.makedirs(outdir, exist_ok=True)
    plan = pick(a)
    if not a.dry:
        # claim the whole plan at once, so another supervisor's pick() sees these TUs as busy
        for k, (tu, group) in enumerate(plan, 1):
            json.dump([{"tu": f"src/{tu}", "va": f"0x{va:08X}", "size": size, "name": ""} for va, size, _ in group],
                      open(os.path.join(ROOT, "build", f"batch_{a.round}_{k:02d}.json"), "w"), indent=1)
    with open(os.path.join(outdir, "rules.txt"), "w", encoding="utf-8") as f:
        # --rules FILE: a short checklist in place of the full worker rules (the 2026-10-18 Haiku pilot)
        f.write(open(a.rules, encoding="utf-8").read() if a.rules else session_rules())
    print(f"round {a.round}: {len(plan)} sessions, {a.slots} slots, model {a.model}"
          + (f", escalating to {a.escalate}" + (f" at score <= {a.escalate_max}" if a.escalate_max is not None else "")
             if a.escalate else ""), flush=True)
    path = os.path.join(outdir, "sessions.csv")
    lock = threading.Lock()
    live = None if a.dry else Live(a, plan)

    def one(args):
        k, (tu, group) = args
        if LIMIT.is_set():   # the account hit its usage limit: start nothing more, release the claim
            try:
                os.remove(os.path.join(ROOT, "build", f"batch_{a.round}_{k:02d}.json"))
            except OSError:
                pass
            return
        try:
            row = session(k, tu, group, a, outdir, live)
        except Exception as e:  # keep the other slots going; the row says what happened
            row = dict(session=f"{a.round}_{k:02d}", vas=" ".join(hex(v) for v, _, _ in group), tu=tu, model=a.model,
                       status="ERROR", note=f"{type(e).__name__}: {e}")
            print(f"{row['session']}: {row['note']}", flush=True)
            if live:
                live.set(row["session"], state="error", status="ERROR", last=row["note"][:120])
        if row:
            with lock:
                new = not os.path.exists(path)
                with open(path, "a", encoding="utf-8", newline="") as f:
                    w = csv.DictWriter(f, FIELDS, extrasaction="ignore")
                    if new:
                        w.writeheader()
                    w.writerow(row)

    with ThreadPoolExecutor(a.slots) as ex:
        list(ex.map(one, enumerate(plan, 1)))
    if live:
        live.finish()
    if not a.dry and os.path.exists(path):
        report(a.round)


if __name__ == "__main__":
    main()
