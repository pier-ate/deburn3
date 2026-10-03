---
name: subagent-cost-audit
description: Measure where a Claude Code subagent's tokens went (context re-read vs output, per activity) from its transcript, and apply the measured levers that cut cost 5-20x. Use it when fan-out agent work is burning through session limits, or before scaling a multi-agent pipeline.
---

# Subagent cost audit

## The finding that drives everything

**Cost ≈ API calls × average context size.** Output tokens are negligible. Every API call re-reads the whole context, so a long agent's cost grows roughly with the square of its length. Measured on a matching-decompilation project:

| Agent shape | Context re-read per agent | Re-read per success |
|---|---|---|
| Long-running agent (300–470 turns) | 75–147M | high |
| Small fresh batch (10–15 items, 50–100 calls) | 1–10M | **5–20× lower** |

## Measure

```sh
python costreport.py <agent-id | path/to/agent-<id>.jsonl> [--turns]
```

- **Transcripts:** `~/.claude/projects/<project>/<session>/subagents/agent-<id>.jsonl`.
- **What it reports:** cache read, cache write and output per agent, with each turn attributed to an activity (reading docs, searching, editing, running the build/test loop, ...).
- **Tail cost:** what each added tool result cost by sitting in the context for every later turn.
- **Adapting it:** edit the `ACTIVITIES` regexes to match your own tools.
- **Check the model:** the report prints the model each agent actually ran on. Editing an agent definition's `model:` mid-session does not affect running sessions; definitions load when the session starts.

## Levers, in order of measured effect

1. **Small, fresh batches.** Give each agent a fixed list of 10–15 items and a strict per-item retry budget, and start a new agent for the next batch. Don't hand a long-running agent a queue.
2. **A lean agent definition.** Restrict `tools:` to what the job needs (for example `Bash, Read, Edit, Write, Grep, Glob`). That drops unused MCP and tool schemas: starting context went from 37k to 12k tokens, which is saved on *every* call.
3. **A generated context pack.** Agents spent about 40% of their cost orienting themselves: grepping for types, callers, conventions and examples. A script that writes a per-batch pack replaces that with one read. Put the rules sheet at the top of the pack and tell the agent to read it in ONE Read call.
4. **One short rules sheet** (about 3k tokens) instead of several long docs.
5. **Script anything mechanical.** Search loops over source variants (a permuter), stub and driver generation, and validation have no inference cost.
6. **Quiet tool output.** Cap grep and cat output and give compact diffs; an early large result is re-read on every later turn.
7. **Route by measured cost.** Use the cheap model for first passes. Escalate to the strong model only for shared root causes, with a tool-call cap (about 120) so a stuck agent can't run for hours.

## Loop

After every batch, run costreport and read the agent's "pack gaps" notes. Fix the biggest bucket in the tooling, not in the prompt.
