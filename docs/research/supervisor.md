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
   (sv1_05 failed to land on paused work in crashcamera.cpp). `--vas` gives an explicit list.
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

## Live view

While a round runs, the supervisor writes `build/supervisor/<round>/live.json` (atomically, at most once a second
plus on every state change). Per session it holds the state (queued, running, checking, landing, done, error), turns,
the score trail, and the last 14 steps in plain English: each tool call is narrated by `narrate()` ("Compiling the
file and comparing the function with the original", "Changing a shared header: cg1/twod.h", "Checking how the
original passes arguments"), each tryfn result is phrased against the session's previous and best scores ("Result:
score 17, down from 18: a new best"), and the supervisor's own steps are added (soft stop, independent check,
restore, landing). No model writes any of it. `map.json` beside it lists every game function in address order with
its status letter, and is updated when a session lands a MATCH.

`tools/claude-mods/supervisor-pane` is a Claude Code mod that shows it, like decomp.wtf's live view:
- an **overview map** (terminal): every game function as a half-cell of a `Raster`, in address order, coloured
  matching / partly / not yet / untried, with the functions being worked on now in pink, this round's matches bright
  green and queued ones purple;
- a **card per running session**: function, file, turn of the budget, time, the score trail, what it is doing now,
  and the previous steps with how long ago;
- a one-line **outcome per finished session** ("MATCH (21 -> 0) in 6 turns, 44s", "improved 22 -> 1 in 16 turns,
  budget spent") and the queue;
- every round updated in the last half hour (several supervisors at once), else the latest;
- a **status line** (`sv5 2/4 · 1 MATCH · sv5_03 t9 17`) while a round is live, and a **toast** per new MATCH.

Two views of the same data, switched any time: `/supervisor` or `/supervisor pane` (vertical: docked beside the
transcript in the fullscreen layout, inline otherwise; a mod cannot choose the dock side), `/supervisor band` (a
horizontal strip above the prompt: a one-line summary with `[pane]` and `[hide]` buttons, a 1-3-row map, running
sessions as cards side by side, and a one-line done/queued list, sized to the band's `maxRows`), `/supervisor switch`
and `/supervisor off`; the pane has a button for the band too. Closing the pane with its close mark hides the view.

Rounds can be started and configured from the session too:
- `/supervisor config` shows the round settings, `/supervisor config model=sonnet escalate=opus count=4 land=true`
  changes them (keys: model, escalate (or none), escalate_max, scores, count, slots, soft_turns, min_turns, max_turns,
  land). They are saved in `build/supervisor/config.json` (per machine, untracked), which `tools/supervisor.py` reads as
  its defaults, so the command line and the band agree; flags still win.
- `/supervisor start [key=value …]` runs `tools/supervisor.py --round auto --detach` with the overrides for that round
  only: `--round auto` takes the next free `svN` (both sessions' rounds counted), and `--detach` re-launches the
  supervisor as its own background process (log `build/supervisor/<round>.run.log`) and returns at once, so the round
  outlives the mod's reloads and the Claude session. The view switches to the band if it was off.

Load it with `claude --plugin-dir tools/claude-mods/supervisor-pane` (or `CLAUDE_CODE_PLUGIN_DIRS`), then
`/supervisor`. While editing it live in a session's hot-reload folder, `python tools/claude-mods/sync.py
<dev-mods folder>/supervisor-pane` copies the source back into the repo (`--to-dev` the other way). It polls every 2 s from `session.start`, so any session started in the repo shows the rounds, whichever
terminal launched them. Tests: `claude plugin test tools/claude-mods/supervisor-pane` (10, terminal and desktop).
Type-check with Node's `npx -p typescript tsc -p <tsconfig>`, a tsconfig outside the mod naming the engine's
`claude-code.d.ts` (the plugin-authoring skill's header gives it).

**Two supervisors at once (2026-10-15).** Another session ran a round also named `sv4` at the same time: both wrote
`build/batch_sv4_0N.json`, the reports and one live file, two sessions worked in one TU, and this side's four
landings failed the gate (re-filed and landed as `sv4b_01`-`04`, no regression). Since then a round name is refused
once anything carries it, the whole plan's batch files are written before the first session, and `pick()` treats the
directories of in-flight batches (cut in the last 12 h, no filed report) as busy, as `mkbatch.py` does.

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

### Sonnet first, Opus on a miss (sv7, sv8; 2026-10-15)

`--model sonnet --escalate opus` on near-misses scoring 17-45, against all-Opus rounds on the same kind of work
(sv5: 3/3 MATCH; sv6: 1/4):

| Round | Sonnet phase | Opus phase | MATCH |
|---|---|---|---|
| sv7 (no nudge) | 2-10 turns, 0.08-0.49M read each | 16-18 turns, ~1M each | 2/4, both from Opus |
| sv8 (nudge below 7 turns) | 7-11 turns, 0.32-0.55M read each | 16 turns, ~0.9-1M each | 1/4, from Opus |

- Without the nudge, three of four Sonnet sessions declared themselves done after 2-4 turns, so the escalation came
  before the cheap tier had tried. The nudge (`--min-turns`, default half the soft budget: one "keep going" message
  when a session ends early without a match) fixed that: 7-11 turns in sv8.
- With its budget used, Sonnet still matched none of 8 near-misses, so every Sonnet phase was overhead before an
  Opus phase that cost what an all-Opus session costs. (The price-weighted units here do not weight models, which
  flatters nothing: Sonnet's tokens are cheaper, but they bought no match.)
- So near-miss rounds stay all-Opus (the saved default). Escalation is kept for work where the first tier can match
  on its own (fresh code, look-alikes), where its misses then go to Opus without anyone sorting them.

### Soft stop, Sonnet on far-misses, fresh functions (sv4, sv9, sv11, sv13, sv14; 2026-10-15)

| Round | Work | Model | Functions | MATCH | Units/fn | Units/match |
|---|---|---|---|---|---|---|
| sv4 | near-misses, `--soft-turns 10` | opus | 10 | 1 | 0.112M | 1.12M |
| sv9 | near-misses, soft stop 14 | opus | 8 | 3 | 0.123M | 0.33M |
| sv11 | scores 46-48 | sonnet | 12 | 0 | 0.109M | - |
| sv13 | scores 46-49 | sonnet | 12 | 0 | 0.111M | - |

- **Soft stop 10 is too early:** 9 of 10 sv4 sessions hit it; sv9 at 14 matched at turns 8, 11 and 12.
- **Sonnet on far-misses matches nothing (0/24) but moves scores into Opus's range:** 47 -> 22, 46 -> 31 (sv11),
  47 -> 20, 49 -> 20, 49 -> 25 (sv13). Treat it as preparation for a later Opus round, not a matching tier.
- **`--fresh` (sv14):** the 20 "unattempted" functions from `workqueue.py` were mostly not functions. Sonnet
  sessions spent 4-6 turns each (0.2-0.3M) to show that 7 of 8 were tails of the function before them. A scan
  (fall-through into the start, no call/jmp target, no pointer anywhere in the XBE) found 14 such false starts, all
  right after an SSE `..., xmm4` instruction; they were dropped from `config/function_starts_vtable_agent.csv`
  (6bb5f133). Their parents had been compared only up to the false start, so their scores now cover their tails.
  That left 5 real unwritten game functions.
- **Two rounds at once** (one Opus near-miss, one Sonnet) pick disjoint directories (each reads the other's batch
  files), but their landings raced on git's `index.lock` (sv14_01). Landings now take a lock file across processes
  (`build/supervisor/land.lock`) and retry on `index.lock`.

## Other findings on the way

- A paused or stopped session can kill `progress.py` mid-run. A harness killed with no output was cached as a
  clean empty result, which wiped 198 TUs' results (2621 -> 1733 matched until rebuilt with `--force`).
  `progress.py` now refuses to cache a run that printed nothing.
- Edit and `tryfn` go out in one message, so an iteration is one turn already; a compound edit-build-diff tool
  would not save turns.
- A headless `--agent` session starts at about 15k tokens (6 tools) against about 35k for a plain `claude -p`
  (29 tools).

## Next

- ~~Try `--soft-turns 10`~~ (sv4: too early; keep 14).
- Keep the long escalation agent for root-cause work that needs judgement across functions; route single
  near-misses through the supervisor.
