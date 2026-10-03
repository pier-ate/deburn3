"""Where a subagent's inference cost went, from its transcript.

usage: python tools/costreport.py <agent-id | path/to/agent-<id>.jsonl> [--turns]

Transcripts live in ~/.claude/projects/<project>/<session>/subagents/agent-<id>.jsonl.

What is measured (from each assistant message's `usage`):
- **cache read**: the context re-read on that turn. It is the dominant cost; each turn re-reads everything
  before it, so cost ~ turns x context size.
- **cache write**: new context added since the previous turn (tool results, the turn's own output).
- **output**: tokens the model generated.

Each turn is attributed to the tool call it made, classified into an activity (reading docs, running
the harness, editing source, ...). Context added by a tool result is attributed to the call that
produced it, measured as the result's character length / 4. "Tail cost" is the cache-read cost that
the added text causes in every later turn: (size of the addition) x (number of turns remaining). That
shows which additions were expensive because they sat in the context for a long time.
"""
import collections
import glob
import json
import os
import re
import sys

ACTIVITIES = [
    ("read-docs", lambda n, i: n == "Read" and re.search(r"(CLAUDE|\.md$|docs[/\\])", str(i.get("file_path", "")))),
    ("read-decomp", lambda n, i: n == "Read" and "decomp" in str(i.get("file_path", ""))),
    ("read-src", lambda n, i: n == "Read" and re.search(r"[/\\](src|include)[/\\]", str(i.get("file_path", "")))),
    ("read-harness", lambda n, i: n == "Read" and "harness" in str(i.get("file_path", ""))),
    ("read-other", lambda n, i: n == "Read"),
    ("edit-src", lambda n, i: n in ("Edit", "Write") and re.search(r"[/\\]src[/\\]", str(i.get("file_path", "")))),
    ("edit-header", lambda n, i: n in ("Edit", "Write") and re.search(r"[/\\]include[/\\]", str(i.get("file_path", "")))),
    ("edit-harness", lambda n, i: n in ("Edit", "Write") and "harness" in str(i.get("file_path", ""))),
    ("edit-other", lambda n, i: n in ("Edit", "Write")),
    # scripted edits (python heredocs that write files, sed -i, cat > file) are edits, not searches: agents
    # often edit through the shell, and counting those as "search" made searching look 2x bigger than it was
    ("edit-scripted", lambda n, i: n in ("Bash", "PowerShell") and re.search(r"\.write\(|sed -i|cat > |>\s*\S+\.(cpp|h)", i.get("command", ""))),
    ("run-harness", lambda n, i: n in ("Bash", "PowerShell") and re.search(r"harness\.py|tryfn\.py|run\.sh|variants\.py", i.get("command", ""))),
    ("run-progress", lambda n, i: n in ("Bash", "PowerShell") and "progress.py" in i.get("command", "")),
    ("disasm/probe", lambda n, i: n in ("Bash", "PowerShell") and re.search(r"xbedis|convprobe|xbedata|objdump|dumpbin", i.get("command", ""))),
    ("search", lambda n, i: n in ("Grep", "Glob") or (n in ("Bash", "PowerShell") and re.search(r"\b(grep|rg|find|ls|cat|head|tail|sed -n)\b", i.get("command", "")))),
    ("shell-other", lambda n, i: n in ("Bash", "PowerShell")),
]


def classify(name, inp):
    for act, f in ACTIVITIES:
        if f(name, inp or {}):
            return act
    return name or "text"


def find(arg):
    if os.path.exists(arg):
        return arg
    hits = glob.glob(os.path.expanduser(f"~/.claude/projects/*/*/subagents/agent-{arg}*.jsonl"))
    if not hits:
        sys.exit(f"no transcript for {arg}")
    return hits[0]


def result_len(content):
    if isinstance(content, str):
        return len(content)
    if isinstance(content, list):
        return sum(len(b.get("text", "")) if isinstance(b, dict) else len(str(b)) for b in content)
    return len(str(content))


def main():
    path = find(sys.argv[1])
    recs = [json.loads(l) for l in open(path, encoding="utf-8")]
    meta = path.replace(".jsonl", ".meta.json")
    desc = json.load(open(meta)).get("description", "") if os.path.exists(meta) else ""

    turns = []          # (usage, [(tool_use_id, activity)])
    results = {}        # tool_use_id -> chars
    inputs = {}         # tool_use_id -> chars of the call itself (e.g. a heredoc writing a file)
    byid = {}           # one API call is written as several records (thinking, tool_use) sharing an id
    for d in recs:
        if d.get("type") == "assistant":
            m = d["message"]
            calls = [(b["id"], classify(b.get("name"), b.get("input")), b.get("name"), b.get("input"))
                     for b in m.get("content", []) if b.get("type") == "tool_use"]
            for b in m.get("content", []):
                if b.get("type") == "tool_use":
                    inputs[b["id"]] = len(json.dumps(b.get("input")))
            if m.get("id") in byid:
                byid[m["id"]][1].extend(calls)
            else:
                byid[m.get("id")] = (m.get("usage", {}), calls, m.get("model"))
                turns.append(byid[m.get("id")])
        elif d.get("type") == "user" and isinstance(d["message"].get("content"), list):
            for b in d["message"]["content"]:
                if isinstance(b, dict) and b.get("type") == "tool_result":
                    results[b["tool_use_id"]] = result_len(b.get("content"))

    n = len(turns)
    tot = collections.Counter()
    by_act = collections.defaultdict(lambda: collections.Counter())
    for idx, (u, calls, _) in enumerate(turns):
        cr, cw, out = u.get("cache_read_input_tokens", 0), u.get("cache_creation_input_tokens", 0), u.get("output_tokens", 0)
        tot["cache_read"] += cr
        tot["cache_write"] += cw
        tot["output"] += out
        tot["input"] += u.get("input_tokens", 0)
        acts = [c[1] for c in calls] or ["(no tool)"]
        for a in acts:
            s = by_act[a]
            s["turns"] += 1 / len(acts)
            s["context_at_turn"] += (cr + cw) / len(acts)
        for tid, act, name, inp in calls:
            added = results.get(tid, 0) / 4
            s = by_act[act]
            s["result_tokens"] += added
            s["tail_cost"] += added * (n - idx - 1)

    # Context growth between turns = what the turn added: its tool calls, their results, and its thinking
    # (stored only as an opaque signature, so it's inferred as growth minus the visible parts).
    vis_in = sum(inputs.values()) / 4
    vis_res = sum(results.values()) / 4
    ctx0 = turns[0][0].get("cache_read_input_tokens", 0) + turns[0][0].get("cache_creation_input_tokens", 0) if turns else 0
    ctxN = turns[-1][0].get("cache_read_input_tokens", 0) + turns[-1][0].get("cache_creation_input_tokens", 0) if turns else 0
    growth = ctxN - ctx0
    models = collections.Counter(t[2] for t in turns)
    print(f"{os.path.basename(path)}  {desc}")
    print(f"models {dict(models)}; turns {n}")
    print(f"cache read {tot['cache_read']/1e6:.1f}M | cache write {tot['cache_write']/1e3:.0f}k | "
          f"output {tot['output']/1e3:.1f}k | uncached input {tot['input']}")
    first = turns[0][0] if turns else {}
    print(f"context at first turn {(first.get('cache_read_input_tokens',0)+first.get('cache_creation_input_tokens',0))/1e3:.0f}k; "
          f"at last turn {(turns[-1][0].get('cache_read_input_tokens',0)+turns[-1][0].get('cache_creation_input_tokens',0))/1e3:.0f}k")
    print(f"context growth {growth/1e3:.0f}k = tool results ~{vis_res/1e3:.0f}k + tool inputs ~{vis_in/1e3:.0f}k "
          f"+ thinking/other ~{max(growth-vis_res-vis_in,0)/1e3:.0f}k (inferred; chars/4 undercounts asm/hex)")
    print(f"starting context {ctx0/1e3:.0f}k is re-read on every turn: {ctx0*len(turns)/1e6:.1f}M of the cache reads")
    print()
    print(f"{'activity':16} {'turns':>6} {'%turns':>7} {'ctx re-read':>12} {'%reread':>8} {'added':>9} {'tail cost':>11} {'%tail':>6}")
    tr = sum(s["context_at_turn"] for s in by_act.values()) or 1
    tt = sum(s["tail_cost"] for s in by_act.values()) or 1
    for a, s in sorted(by_act.items(), key=lambda kv: -kv[1]["context_at_turn"]):
        print(f"{a:16} {s['turns']:6.0f} {100*s['turns']/n:6.1f}% {s['context_at_turn']/1e6:10.2f}M {100*s['context_at_turn']/tr:7.1f}% "
              f"{s['result_tokens']/1e3:8.1f}k {s['tail_cost']/1e6:9.2f}M {100*s['tail_cost']/tt:5.1f}%")
    if "--turns" in sys.argv:
        print()
        for idx, (u, calls, _) in enumerate(turns):
            ctx = u.get("cache_read_input_tokens", 0) + u.get("cache_creation_input_tokens", 0)
            for tid, act, name, inp in calls or [(None, "(no tool)", "", {})]:
                what = (inp or {}).get("command") or (inp or {}).get("file_path") or (inp or {}).get("pattern") or ""
                print(f"{idx:4} ctx {ctx/1e3:6.0f}k +{results.get(tid,0)/4/1e3:5.1f}k {act:14} {str(what)[:90]}")


if __name__ == "__main__":
    main()
