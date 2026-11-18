# Batch f3d: near misses in savedevice / C_vt_003AD188 / profile_002

Finishing round f3 (brief: build/f2_brief.txt). 1 MATCH, 0 lost; three functions stay NONMATCHING at their old
scores with new evidence in their notes. No calls to helpers were added or removed in src/ (nothing for the full
link to re-check beyond the one new MATCH).

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x1B4CF0 CSaveDevice::Poll | 475 | 6 -> 0 | MATCH | 1 | SAVESTATE_READING and SAVESTATE_WRITING written as two case arms with the same body |
| 0x13FA60 C_vt_003AD188::Reset | 199 | 2 -> 2 | NONMATCHING | 20 forms | replay arm's listener pointer in ECX, game EDX |
| 0x1EDB0 SubmitEventResult | 150 | 4 -> 4 | NONMATCHING | 23 forms | racer pointer / sum in EDX/ECX, game ECX/EDX |
| 0x1EFE0 ResetEventRecords | 1134 | 10 -> 10 | NONMATCHING | 15 forms + 14 diagnostic builds | EBX/EBP switch after time row 3, game after row 5 |

No other NONMATCHING function of the three TUs scores <= 12 (next: 0x13FB30 46, 0x1F450 51).

Per-TU check (tools/tuscore.py --cmp against the saved baselines): savedevice 11/12 -> 12/12 (1 gained, 0 lost),
C_vt_003AD188 45/50 (0 changed), profile_002 13/19 (0 changed).

## What worked

**0x1B4CF0 (rule candidate).** The only difference was an ECX/EDX swap on `wait` (5 regalloc rows + the jump-table
index). The earlier note listed ~20 forms and a 600 s permuter run, all at 6, and classed it as a pure
scratch-register tie. The cause is a use count: the game's source has `case SAVESTATE_READING:` and
`case SAVESTATE_WRITING:` as two separate arms, each `m_state = WaitIO(wait); return m_state;`. The register
allocator sees two uses of `wait` and gives it ECX; the two identical arms are merged afterwards, so the emitted
code and the jump table are the same as for one shared `case 7: case 8:` arm (which leaves `wait` in EDX).
Behaviour is unchanged.

Proposed RULES line (f3): *identical case arms (or branch tails) that the game shows as ONE block may have been
written as separate arms: the merge happens after register allocation, so the duplicated uses still weigh on the
allocator. A lone ECX/EDX swap on a value used in a `case A: case B:` arm: write the arm twice (0x1B4CF0 6 -> MATCH).*
The reverse holds too: it only works where the compiler does merge the copies; in 0x13FA60 duplicated tails stayed
separate (score 29).

## What did not move (details are in each FUNCTION note)

**0x13FA60.** Still one `!i`/`!r` pair. Tried: `zero.x`, `(float)0` and a shared level local as the replay value;
m_flags70 as a bit-field (one arm, both arms, m_flags6c too); `f = f | 0x20` with two CurrentListener() reads;
pointer + flags locals; level setters as free inlines in both argument orders and as a member (one or both arms):
all 2. Duplicated tails 29, switch on the bool 11, `= m_04` 10, m_18 store between the flag load and store 13.

**0x1EDB0.** Every reordering of the index / own score / other score locals, pointer locals, shared score local and
inline helpers returning the index or the racer pointer gives the same 4 rows; the optimiser canonicalises them.
Worse: own score loaded above the mode test 38, switch on mode 105, bool index helper 35.

**0x1EFE0.** New evidence: the game uses EBX (dst - src) / BP (char) in all five time rows and EBP / BX in the five
result rows. Ours switches after time row 3. Scratch builds with other row counts (5+6, 6+5, 3+6: after 3; 5+7,
8+5, 5+8: after 4) show the switch position follows the total number of rows, whatever the mix of time and result
rows. So it is a function-wide allocation balance, not something one row's source decides; a fix has to change the
weight of the whole function (the game behaves as if it had ~15 units where ours has 10). CopyName with a size
parameter, returning the end, result row built on the time-row helper, typed `events[e]` rows and the function
moved above ResetTrackRecords all stay at 10; the exact WStrNCpy body 212, float value store 295, hand-expanded
name2 copy 359, five-row table helpers 501.

## Merge items

- docs/RULES.md: the (f3) line above, citing 0x1B4CF0.
- docs/research/ltcg-matching.md: a short section "f3d: duplicated case arms weigh on the allocator" with the
  0x1B4CF0 evidence (shared arm: `wait` in EDX, score 6; two arms: ECX, MATCH; same jump table and block layout),
  and the 0x1EFE0 row-count measurement as an open question.
- config/symbols.csv: no new rows (0x001B4CF0 is already `matched`).
- No shared header was changed.

## Files changed

- src/cg1/fs/savedevice.cpp (0x1B4CF0: the two case arms; note replaced)
- src/audio/C_vt_003AD188.cpp (0x13FA60: note only)
- src/profile/profile_002.cpp (0x1EDB0, 0x1EFE0: notes only)

Scratch: build/agent_f3d/ (variant bodies, generator scripts, logs); nothing running.

## Follow-ups

- Sweep for the new lever: NONMATCHING functions whose diff is only EAX/ECX/EDX `!r` rows (tools/regswap.py class
  `pure`) and whose source has a `case A: case B:` arm or an `a || b` branch using the swapped value; write the arm
  twice and score. 0x1F450 ResetTrackRecords (51) is the reverse case (the game keeps two identical loops apart).
- 0x1EFE0: find what gives the game's function more allocation weight per row (a second look at the result rows'
  name2 copy, which already has another loop shape than the first copy in both builds).
- The gate reports 5 errors in --all-src, none from this batch (C_vt_003AD188.cpp:675 placeholder, corona.cpp:122,
  water.cpp pragmas).
