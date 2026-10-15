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
from rules import worker_rules  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
LAND_LOCK = threading.Lock()
FIELDS = ["session", "vas", "tu", "model", "start_score", "final", "status", "turns", "seconds", "cache_read",
          "cache_write", "write_1h", "output", "input", "peak_context", "cost_usd", "stopped", "landed", "note"]


def git(*a):
    return subprocess.run(["git", *a], capture_output=True, text=True, cwd=ROOT).stdout


def progress_status():
    d = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    return {int(v, 16): r for f in d.values() for v, r in f["results"].items()}


def tried_before():
    """VAs named in earlier near-miss/score/close batch reports (attempted at least once by an escalation)."""
    out = set()
    for f in glob.glob(os.path.join(ROOT, "docs", "research", "batches", "*.md")):
        if re.search(r"close|near|score|^sv\d", os.path.basename(f)):
            out |= {int(v, 16) for v in re.findall(r"0x[0-9A-Fa-f]{4,8}", open(f, encoding="utf-8", errors="replace").read())}
    return out


def pick(a):
    """[(tu, [(va, size, score), ...])] sessions for the round, one TU per session."""
    rows = []
    for l in open(os.path.join(ROOT, "build", "reports", "scores.tsv"), encoding="utf-8"):
        p = l.rstrip("\n").split("\t")
        if p and p[0].isdigit():
            rows.append((int(p[1], 16), int(p[2]), int(p[0]), p[3].replace("\\", "/")))
    status = progress_status()
    # A TU whose subsystem directory holds anyone's uncommitted src/harness edits is skipped: the gate calls an
    # unowned edit next to a batch's TU "outside the fence" (sv1_05 failed to land on paused work in race_001.cpp).
    dirty = {l[3:].strip().replace("\\", "/") for l in git("status", "--porcelain", "--", "src", "harness").splitlines()}
    busy = {os.path.dirname(p.split("/", 1)[1]) for p in dirty if "/" in p}
    if a.vas:
        want = [int(v, 16) for v in a.vas.split(",")]
        by = {r[0]: r for r in rows}
        rows = [by[v] for v in want if v in by]
    else:
        lo, hi = (int(x) for x in a.scores.split("-"))
        seen = tried_before()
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


def prompt(name, tu, group, soft_turns):
    fns = "\n".join(f"- {va:#x} in src/{tu} (score {sc}, {size:#x} bytes)" for va, size, sc in group)
    pack = open(os.path.join(ROOT, "build", f"ctxpack_{name}.md"), encoding="utf-8").read()
    # The matching rules are not in here: they go in as a system-prompt file shared by every session of the round,
    # so after the first session they are a cache read instead of a ~26k-token cache write per session (sv2: cache
    # writes were half of a short session's cost).
    return (f"Session {name}. Make these functions match. Budget: about {soft_turns} turns in all; a SUPERVISOR "
            f"message tells you when to finish, so spend the turns on the most promising changes first:\n{fns}\n\n"
            f"Scratch: build/agent_{name}/. The matching rules are in your system prompt; the context pack follows. "
            f"End with the RESULT lines your agent definition describes.\n\n{pack}")


def user_msg(text):
    return json.dumps({"type": "user", "message": {"role": "user", "content": text}}) + "\n"


STOP = ("SUPERVISOR: the turn budget for this session is spent. Finish now, in as few calls as you can: leave the best "
        "attempt in the file (`python tools/tryfn.py --best 0x<va>` prints it if the file holds a worse one), make sure "
        "the TU builds, update the NONMATCHING annotation (what differs; tried; suspect; best score), and end with the "
        "RESULT lines.")


def run_claude(name, text, a, outdir):
    """Run one headless session; return (final text, usage stats, stopped reason or '').
    The prompt goes in as a stream-json user message and stdin stays open: at --soft-turns the supervisor sends STOP
    (sv1: two of six sessions ran to the hard limit; the try budget in the prompt didn't hold, because the agent
    iterated through harness.py and variants.py as well as tryfn), and closes stdin when the result arrives."""
    cmd = ["claude", "-p", "--agent", "decomp-session", "--model", a.model, "--permission-mode", "auto",
           "--append-system-prompt-file", os.path.join(outdir, "rules.txt"),
           "--input-format", "stream-json", "--output-format", "stream-json", "--verbose", "--no-session-persistence"]
    if a.effort:
        cmd += ["--effort", a.effort]
    log = open(os.path.join(outdir, f"{name}.jsonl"), "w", encoding="utf-8")
    # Headless sessions write their cache with a 1 h TTL (2x input price; subagents use 5 min, 1.25x). A session's
    # turns are seconds apart and the shared prefix is reused within minutes, so 5 min is enough (2026-10-15: the
    # per-agent `cacheTtl` key is not honoured by `claude -p --agent`; this variable is).
    env = dict(os.environ, CLAUDE_CODE_PROMPT_CACHE_TTL="5m")
    p = subprocess.Popen(cmd, cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         text=True, encoding="utf-8", errors="replace", env=env)
    p.stdin.write(user_msg(text))
    p.stdin.flush()
    soft_sent = False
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
            if o.get("type") == "assistant":
                m = o["message"]
                msgs[m.get("id")] = m.get("usage") or {}
                if len(msgs) >= a.soft_turns and not soft_sent and res is None:
                    soft_sent = True
                    stopped = f"soft stop at turn {len(msgs)}"
                    try:
                        p.stdin.write(user_msg(STOP))
                        p.stdin.flush()
                    except OSError:
                        pass
                if len(msgs) > a.max_turns and not stopped.startswith("max-turns"):
                    stopped = f"max-turns {a.max_turns}"
                    kill(p)
            elif o.get("type") == "result":
                res, final = o, o.get("result") or ""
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


def revert_tu(tu):
    base = os.path.splitext(tu)[0]
    harness = [os.path.relpath(p, ROOT).replace("\\", "/") for p in glob.glob(os.path.join(ROOT, "harness", base + ".*"))]
    tracked = set(git("ls-files", "--", f"src/{tu}", *harness).split())
    if tracked:
        git("checkout", "--", *sorted(tracked))


def session(k, tu, group, a, outdir):
    name = f"{a.round}_{k:02d}"
    vas = [va for va, _, _ in group]
    batch = [{"tu": f"src/{tu}", "va": f"0x{va:08X}", "size": size, "name": ""} for va, size, _ in group]
    json.dump(batch, open(os.path.join(ROOT, "build", f"batch_{name}.json"), "w"), indent=1)
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "ctxpack.py"), name], capture_output=True, cwd=ROOT)
    text = prompt(name, tu, group, a.soft_turns)
    if a.dry:
        open(os.path.join(outdir, f"{name}.prompt.txt"), "w", encoding="utf-8").write(text)
        print(f"{name}: {tu} {[hex(v) for v in vas]} prompt {len(text)} chars (~{len(text) // 4} tokens)")
        return None
    print(f"[{time.strftime('%H:%M:%S')}] {name} start: {tu} {[hex(v) for v in vas]}", flush=True)
    final, stats, stopped = run_claude(name, text, a, outdir)
    got = check(tu, vas)
    note = ""
    if any(v is None for v in got.values()):
        revert_tu(tu)
        note = "TU no longer built after the session: its src/harness edits were reverted"
        got = check(tu, vas)
    for va in vas:
        if got.get(va) == "differs":
            r = restore_best(tu, va)
            if r:
                note += " " + r
    got = check(tu, vas) if "put back" in note else got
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
        rows.append((va, size, sc, status, final_sc, len(tryfn.read_log(va)), c.group(5).strip() if c else "no RESULT line"))
    rep = [f"{name} (supervisor session, {a.model}; {stats['turns']} turns, {stats['seconds']} s, cache read "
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
    open(os.path.join(ROOT, "build", "reports", f"{name}.txt"), "w", encoding="utf-8").write("\n".join(rep) + "\n")
    landed = ""
    if a.land:
        matched = [r[0] for r in rows if r[3] == "MATCH"]
        msg = (f"{name} ({a.model}, supervisor session): " + (f"+{len(matched)} MATCH: " + ", ".join(hex(v) for v in matched)
               if matched else "no match: " + ", ".join(hex(v) for v in vas) + " notes") + f" ({tu})")
        with LAND_LOCK:
            r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "landbatch.py"), name, "-m", msg],
                               capture_output=True, text=True, cwd=ROOT)
        open(os.path.join(outdir, f"{name}.land.log"), "w", encoding="utf-8").write(r.stdout + r.stderr)
        landed = "yes" if r.returncode == 0 else f"FAILED (exit {r.returncode}, {name}.land.log)"
    row = dict(session=name, vas=" ".join(hex(v) for v in vas), tu=tu, model=a.model,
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


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--round")
    ap.add_argument("--scores")
    ap.add_argument("--vas")
    ap.add_argument("--count", type=int, default=8)
    ap.add_argument("--per-session", type=int, default=1)
    ap.add_argument("--slots", type=int, default=2)
    ap.add_argument("--model", default="opus")
    ap.add_argument("--effort")
    ap.add_argument("--soft-turns", type=int, default=14,
                    help="turn at which the session is told to finish (sv1 baseline: long sessions spent 9.4 turns per function)")
    ap.add_argument("--max-turns", type=int, default=24, help="hard stop (the process is killed)")
    ap.add_argument("--timeout", type=int, default=1500)
    ap.add_argument("--land", action="store_true")
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--report")
    a = ap.parse_args()
    if a.report:
        return report(a.report)
    if not a.round or not (a.scores or a.vas):
        ap.error("--round and --scores or --vas")
    outdir = os.path.join(ROOT, "build", "supervisor", a.round)
    os.makedirs(outdir, exist_ok=True)
    plan = pick(a)
    with open(os.path.join(outdir, "rules.txt"), "w", encoding="utf-8") as f:
        f.write(worker_rules())
    print(f"round {a.round}: {len(plan)} sessions, {a.slots} slots, model {a.model}", flush=True)
    path = os.path.join(outdir, "sessions.csv")
    lock = threading.Lock()

    def one(args):
        k, (tu, group) = args
        try:
            row = session(k, tu, group, a, outdir)
        except Exception as e:  # keep the other slots going; the row says what happened
            row = dict(session=f"{a.round}_{k:02d}", vas=" ".join(hex(v) for v, _, _ in group), tu=tu, model=a.model,
                       status="ERROR", note=f"{type(e).__name__}: {e}")
            print(f"{row['session']}: {row['note']}", flush=True)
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
    if not a.dry and os.path.exists(path):
        report(a.round)


if __name__ == "__main__":
    main()
