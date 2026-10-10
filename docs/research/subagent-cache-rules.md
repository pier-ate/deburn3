# Keeping Claude Code subagents' prompt cache warm

This note is written to be shared: it describes two rules we added to our decompilation project's agent
instructions, why they help, and what they measurably saved. Nothing in it is specific to Burnout 3 or to Xbox. It
applies to any Claude Code setup that runs subagents on long-running work, such as builds, emulator runs, test
suites or permuters.

## The problem in one paragraph

Every model turn re-reads the agent's whole context. Claude Code caches that context (the "prompt cache"), so a
turn normally pays the cheap cache-read price for everything it has seen before. **Subagents get a 5-minute cache
lifetime** (the main session gets 1 hour; the transcripts' `cache_creation.ephemeral_5m/1h_input_tokens` fields show
which). If a subagent's next turn comes more than 5 minutes after its previous one, the cache has expired and the
whole context is written again. Relative prices, as multiples of the base input price:

| What | Cost per token |
|---|---|
| Cache read | 0.1 |
| Cache write (5-minute TTL) | 1.25 |
| Cache write (1-hour TTL) | 2.0 |

So one expiry costs about **12.5 times** what the same turn would have cost with a warm cache, on the agent's entire
context. That is often 100k+ tokens by the middle of a task.

## What was causing expiries

We replayed 720 subagent transcripts (58.7k API calls). 96% of calls came within a minute of the previous one, and
only 0.6% came 5-60 minutes later. Almost all of those late calls followed a **single tool call that ran for 5-10
minutes**:

- a full build or test run (ours: a whole-tree progress run of about 10 minutes);
- emulator or smoke-test runs;
- `sleep`/poll loops whose cap was above 5 minutes.

While a tool call runs, the model is idle, and the clock on the cache keeps ticking.

## The two rules

We put these in the global CLAUDE.md and in every subagent definition, and repeat them in every subagent prompt:

> **No single tool call may block for more than 4 minutes.** Run anything longer (full builds, emulator or smoke
> runs, permuters, long test suites) with `run_in_background`, then check on it with bounded foreground polls of at
> most 4 minutes each, e.g. `for i in $(seq 24); do grep -q done log && break; sleep 10; done`, repeating until it
> finishes or its own timeout hits.

> **Every wait has a timeout.** No unbounded `until`/`while true` loops; every polling loop has an iteration or time
> cap. Check that the thing being waited on is still alive before waiting on it.

The second rule existed first, to stop overnight runs from hanging forever. The first rule is the cache rule; the
two work together, because a bounded poll is exactly what keeps an agent waking up inside the 5-minute window.

Why polling is cheaper than waiting: each poll is a normal turn that reads the cached prefix at 0.1x. A 10-minute job
polled every 4 minutes costs about 0.3x the context in polls, against about 1.15x for one expiry and rewrite. Don't
poll much more often than every 3-4 minutes, though: every poll is a full-context call.

## Why not just switch subagents to the 1-hour TTL?

There is a setting for it (`CLAUDE_CODE_SUBAGENT_PROMPT_CACHE_TTL=1h`). We priced it against the same 720
transcripts: it would have made input costs about **6% higher overall**, because every cache write then costs 2.0
instead of 1.25, and most agents almost never idle past 5 minutes anyway. Only our long-running escalation agents
came out ahead with 1 hour (-7.8%), and the polling rule beat that (about -12% on those agents) without taxing every
other agent's writes.

## Measured result

The rules went in on the evening of 10 October; these are the same kinds of agents (emulator-driven bug-fixing
rounds and matching rounds, all doing long builds and emulator runs) on the day before and the night after. One usage
record is counted per API request.

| | Before (10 Oct) | After (11 Oct) |
|---|---|---|
| Emulator / bug-fix rounds | 21 agents, 2,440 calls | 9 agents, 1,086 calls |
| Cache expiries (gap over 5 min between turns) | 36 | **0** |
| Full-context rewrites | 26 (4.3M tokens, 48% of all cache writes) | **0** |
| Matching rounds | 27 agents, 3,043 calls | 5 agents, 472 calls |
| Cache expiries | 43 | **0** |
| Full-context rewrites | 44 (5.9M tokens, 54% of all cache writes) | **0** |
| Tool calls over 4 minutes | 121 (longest about 10 min) | 20, all 4.0-4.2 min (polls ending at their cap) |

So about half of everything these agents spent on cache writes had been pure waste from expiries, and it is now gone.
Across all agent types overnight (34 agents), there was one expiry in total. The few remaining rewrites are the large
first read of a task's context pack, which is a real write, not an expiry.

## How to check your own agents

`tools/cacheaudit.py` (single file, standard library only) reads Claude Code's subagent transcripts and prints, per
agent: turns, the longest tool call, calls over 4 minutes, gaps over 5 minutes, and full-context rewrites.

```sh
python tools/cacheaudit.py "~/.claude/projects/<project>/*/subagents" 2026-10-11T00:00:00+11:00 [UNTIL] [--match "agent description text"]
```

A healthy agent shows `gaps>5min 0`. If you see gaps, look at that agent's longest calls: they are almost always a
build, a test run or a sleep loop that should have been backgrounded.

## Things to watch

- **Say it in the subagent prompt, not only in a definitions file.** Agents follow the rule much more reliably when
  the prompt repeats it, together with a concrete bounded-poll example.
- **Background jobs need their own timeout**, e.g. `timeout 3600 make ...`, so a hung job can't be polled forever.
- **Expiries you can't avoid:** a coordinator resuming a finished agent much later always pays one rewrite. They are
  rare, so they aren't worth the 1-hour TTL.
- **Re-measure before changing the TTL.** The trade-off depends on how often your agents idle; the audit script
  answers that in seconds.

Background and the full replay method: docs/research/inference-cost.md section 9 in this repository.
