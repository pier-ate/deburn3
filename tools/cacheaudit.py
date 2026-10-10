"""Did Claude Code subagents keep their prompt cache warm? Reads subagent transcripts and reports, per agent:
turns, the longest tool call, calls over 4 minutes, idle gaps over 5 minutes between model turns, and cache
rebuilds (a turn whose cache write is over half its context, i.e. the whole prefix was written again).

usage: python tools/cacheaudit.py SUBAGENTS_DIR SINCE [UNTIL] [--match TEXT]
  SUBAGENTS_DIR  ~/.claude/projects/<project>/<session>/subagents  (a glob like .../*/subagents works too)
  SINCE, UNTIL   ISO times, e.g. 2026-10-11T00:00:00+11:00 (agents are bucketed by their first message)

Subagents use a 5-minute prompt-cache TTL. A cache read costs 0.1x base input, a 5-minute write 1.25x, so a turn
that comes after an expired cache re-pays the whole context at 1.25x. Background on why and what to do about it:
docs/research/subagent-cache-rules.md. No dependencies beyond the standard library.
"""
import datetime as dt
import glob
import json
import os
import sys


def ts(d):
    return dt.datetime.fromisoformat(d["timestamp"].replace("Z", "+00:00"))


def main():
    match = None
    if "--match" in sys.argv:                   # only agents whose description contains this text
        i = sys.argv.index("--match")
        match = sys.argv[i + 1]
        del sys.argv[i:i + 2]
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    dirs = glob.glob(os.path.expanduser(sys.argv[1]))
    since = dt.datetime.fromisoformat(sys.argv[2]).astimezone(dt.timezone.utc)
    until = dt.datetime.fromisoformat(sys.argv[3]).astimezone(dt.timezone.utc) if len(sys.argv) > 3 else None
    tot = dict(agents=0, turns=0, long_calls=0, gaps=0, rebuilds=0, rebuild_tok=0, read_tok=0, write_tok=0)
    rows = []
    for f in (p for d in dirs for p in glob.glob(os.path.join(d, "agent-*.jsonl"))):
        ev = []
        for line in open(f, encoding="utf-8"):
            try:
                d = json.loads(line)
            except ValueError:
                continue
            if "timestamp" in d:
                ev.append(d)
        if not ev or ts(ev[0]) < since or (until and ts(ev[0]) > until):
            continue
        meta = f[:-6] + ".meta.json"
        desc = json.load(open(meta)).get("description", "") if os.path.exists(meta) else os.path.basename(f)
        if match and match not in desc:
            continue
        pending, seen = {}, set()
        longest = 0.0
        long_calls = gaps = rebuilds = turns = rb = rd = wr = 0
        last = None
        for d in ev:
            m = d.get("message") or {}
            if d.get("type") == "assistant":
                rid = d.get("requestId") or id(d)
                u = m.get("usage") or {}
                cr, cw = u.get("cache_read_input_tokens", 0), u.get("cache_creation_input_tokens", 0)
                if (cr or cw) and rid not in seen:      # one usage record per API request
                    seen.add(rid)
                    turns += 1
                    rd, wr = rd + cr, wr + cw
                    if cw > 20000 and cw > 0.5 * (cr + cw):
                        rebuilds, rb = rebuilds + 1, rb + cw
                    t = ts(d)
                    if last and (t - last).total_seconds() > 300:
                        gaps += 1
                    last = t
                for c in m.get("content") or []:
                    if isinstance(c, dict) and c.get("type") == "tool_use":
                        pending[c["id"]] = ts(d)
            elif d.get("type") == "user" and isinstance(m.get("content"), list):
                for c in m["content"]:
                    if isinstance(c, dict) and c.get("type") == "tool_result" and c.get("tool_use_id") in pending:
                        s = (ts(d) - pending.pop(c["tool_use_id"])).total_seconds()
                        longest = max(longest, s)
                        long_calls += s > 240
        rows.append((ts(ev[0]).astimezone().strftime("%m-%d %H:%M"), desc[:36], turns, longest, long_calls, gaps, rebuilds))
        for k, v in (("agents", 1), ("turns", turns), ("long_calls", long_calls), ("gaps", gaps),
                     ("rebuilds", rebuilds), ("rebuild_tok", rb), ("read_tok", rd), ("write_tok", wr)):
            tot[k] += v
    for r in sorted(rows):
        print(f"{r[0]}  {r[1]:<36} turns {r[2]:4d}  longest call {r[3] / 60:5.1f} min  >4min {r[4]:2d}  "
              f"gaps>5min {r[5]:2d}  rebuilds {r[6]:2d}")
    print(tot)
    if tot["write_tok"]:
        print(f"rebuild tokens: {100 * tot['rebuild_tok'] / tot['write_tok']:.0f}% of cache writes")


if __name__ == "__main__":
    main()
