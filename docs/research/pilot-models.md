# Model pilot: Sonnet vs Opus for first-pass decompilation (2026-10-03)

Both agents got the same instructions and the same budget (8 compile-and-compare attempts per
function), on functions from TUs that were already set up. The Sonnet batch was somewhat larger
(median 0x111 bytes, against 0xC7). The samples are small, so read this as a direction, not a
measurement.

| | Sonnet | Opus |
|---|---|---|
| Assigned | 30 | 16 |
| Attempted | 21 | 15 |
| Matched | 8 (38% of attempted) | 10 (67%) |
| Under 0x100 bytes | 6 of 15 matched | 9 of 10 matched |
| 0x100-0x3FF bytes | 2 of 15 matched | 0 of 6 matched |
| Attempts used | about 76 | 61 |
| Tokens (subagent total) | 599k | 456k |
| **Tokens per match** | **about 75k** | **about 46k** |

Wave 4 confirms the pattern. The Sonnet agents (8 of them, on harder level-12+ TUs) matched
123 of 207 attempted, at about 31k tokens per match. Every one ran out of context at 450-530k
tokens with most of its list untouched. The Opus wave-3 agents matched about 306 of about 400,
at about 16k tokens per match, on easier TUs.

## Reading it

- **Per match, Sonnet is not cheaper.** It used about 1.6x the tokens per match. At a per-token
  usage weight of roughly 1.7x for Opus, the cost per match comes out about even. Sonnet also
  leaves twice as many NONMATCHING functions, which then need an Opus escalation pass, so Sonnet
  first costs more overall.
- **Sonnet's failures are mostly at the "find the cause" step:** register homing, frames, store
  scheduling. That is the step that matters in matching decompilation. On the mechanical parts
  (writing source, drivers and stand-ins) the two did equally well.
- **Agent size is a bigger lever than the model.** Every agent in both waves ran until its context
  was 450-600k tokens. Each turn re-reads the whole context, so the late turns cost far more than
  the early ones. Fresh agents with small batches (about 10-15 functions) should cut cost per match
  whatever the model.

## Recommendation

1. Use Opus (decomp-escalation, or decomp-worker with an Opus model override) for decompilation,
   in **small batches of about 10-15 functions per fresh agent**.
2. Use Sonnet for genuinely mechanical work: symbol harvesting, retyping, applying a known recipe
   across many sites, writing drivers for already-decompiled code, and tiny boilerplate under 0x40
   bytes.
3. Re-measure after one round of small-batch agents.
