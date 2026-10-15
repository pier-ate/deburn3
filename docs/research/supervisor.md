# Supervisor: short headless sessions without a coordinating model (2026-10-15)

`tools/supervisor.py` runs matching work the way decomp.wtf runs its agents (docs/research/decomp-wtf.md): plain
code picks the work, starts a fresh `claude -p --agent decomp-session` per function, checks and lands the result,
and moves on. No model tokens go to coordination, and no session carries another function's context.

```sh
python tools/supervisor.py --round sv4 --scores 17-45 --count 8 --slots 2 --model opus --land
python tools/supervisor.py --report sv4
```

## How a session runs

1. **Work:** near-misses from `build/reports/scores.tsv` (`build/scoreall.py`) in a score range, still NONMATCHING,
   never named in an earlier near-miss/close/score/supervisor report, one TU per session. A TU whose `src/<dir>/`
   or `harness/<dir>/` holds anyone's uncommitted edits is skipped: the gate calls such an edit "outside the fence"
   (sv1_05 failed to land on paused work in race_001.cpp). `--vas` gives an explicit list.
2. **Context:** `build/batch_<session>.json` and `tools/ctxpack.py` as for a worker batch. The prompt is the task
   plus the pack. The worker rules (`tools/rules.py`) go in as `--append-system-prompt-file`, identical for every
   session of the round, so after the first session they are a cache read, not a write.
3. **Session:** `claude -p --agent decomp-session --model M --permission-mode auto --input-format stream-json
   --output-format stream-json` in the repo (the shell-guard hook applies), with `CLAUDE_CODE_PROMPT_CACHE_TTL=5m`.
   The stream is logged to `build/supervisor/<round>/<session>.jsonl`.
4. **Soft stop:** at `--soft-turns` (14) the supervisor writes a user message on the open stdin: the budget is spent,
   leave the best attempt, annotate, give the RESULT lines. stdin closes when the result arrives. `--max-turns` (24)
   and `--timeout` (1500 s) kill the process.
5. **Check:** `tryfn.py --quiet` decides MATCH, not the agent's RESULT line. A TU that no longer builds has its
   src/harness edits reverted. If the file holds a worse attempt than the attempt log's best (same driver and
   stand-ins), the best body is put back.
6. **Land:** the report (`build/reports/<session>.txt`, from the RESULT/RULE/MERGE/SYMBOL lines and the check) goes
   through `tools/landbatch.py` (gate, progress, commit), one landing at a time. A failed landing is left for a
   person, never forced.

## Measurements

Opus, near-misses scoring 17-45, 2 slots. "Units" weight tokens by price, in input tokens: cache read 0.1, 5-minute
cache write 1.25, 1-hour write 2, output 5.

| Round | Change | Functions | MATCH | Turns/fn | Units/turn | Units/fn | Units/match |
|---|---|---|---|---|---|---|---|
| sv1 | 10-try budget in the prompt only | 6 | 1 | 30 | 12.9k | 0.388M | 2.33M |
| sv2 | soft stop at turn 14 | 6 | 2 | 13 | 14.7k | 0.192M | 0.58M |
| sv3 | rules as shared system prompt, 5-min TTL | 8 | 3 | 15 | 10.0k | 0.146M | 0.39M |
| esc84-90 | long Opus escalation agents (baseline) | 81 | 16 | 9.4 | 12.5k | 0.117M | 0.59M |

What each round showed:
- **sv1:** a try budget written in the prompt doesn't hold. Two sessions ran to the 45-turn kill: they iterated
  with `harness.py` and `variants.py` as well as tryfn, and one edited a shared header. The soft stop works, because
  the message lands in the agent's context.
- **sv2:** with sessions short, cache writes were half the cost. Each fresh session wrote its ~50k-token start, at
  the 1-hour TTL that headless sessions use by default (2x input price; subagents use 5 minutes, 1.25x). The
  per-agent `cacheTtl` frontmatter is not honoured by `claude -p --agent`; `CLAUDE_CODE_PROMPT_CACHE_TTL=5m` is.
- **sv3:** with the rules in the shared system prompt, a session after the first wrote 22-54k instead of ~60k
  (the first session of each slot still writes the rules, and the pack and each turn's additions are written once
  in any setup).

Reading the numbers:
- **Per turn, sessions are 20% cheaper** than long agents (10.0k against 12.5k units), because context never grows
  past ~70-85k.
- **Per function they cost more** (0.146M against 0.117M), because they spend more turns per function: the long
  agents spread about 120 calls over 12 functions and drop hopeless ones fast. Matches came at turns 5, 6, 9, 15 and
  16, so a lower `--soft-turns` trades cost per function for matches.
- **Per match they look cheaper**, but the samples differ: the baseline agents worked "leftovers" that earlier
  agents had already tried, while the supervisor takes untried functions. 5 of 14 (sv2+sv3) against 16 of 81 is
  not a like-for-like success rate.
- **Not in the baseline numbers:** the coordinator's own cost. Every spawn, result and integration step of an
  escalation round re-reads the main session's long context; the supervisor needs none of that until review.
- **Wall clock:** about 2-3 minutes per function (sv3: 8 functions in 14 minutes on 2 slots), against about an
  hour for a 12-function escalation agent.

## Other findings on the way

- A paused or stopped session can kill `progress.py` mid-run. A harness killed with no output was cached as a
  clean empty result, which wiped 198 TUs' results (2621 -> 1733 matched until rebuilt with `--force`).
  `progress.py` now refuses to cache a run that printed nothing.
- Edit and `tryfn` go out in one message, so an iteration is one turn already; a compound edit-build-diff tool
  would not save turns.
- A headless `--agent` session starts at about 15k tokens (6 tools) against about 35k for a plain `claude -p`
  (29 tools).

## Next

- Try `--soft-turns 10` and compare units per function and matches.
- Keep the long escalation agent for root-cause work that needs judgement across functions; route single
  near-misses through the supervisor.
