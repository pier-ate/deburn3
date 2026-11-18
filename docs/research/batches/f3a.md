# f3a (finishing round f3, near misses): 0 MATCH of 7, 0 lost

Seven near misses, each already worked in 8-15 earlier batches. 86 new source forms were built (variants.py for six
functions, a scratch copy of include/core/matrix.h for GetQuat); none lowered a score, so no code changed. The
FUNCTION notes of six functions now list what was tried. No helper calls were added or removed: nothing for the
full link to re-check.

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x11B10 | 634 | 6 -> 6 | NONMATCHING | 34 | CMatrix::GetQuat. Only case 1's `m00 + m22` operand order. Game sums: m11+m22, m00+m22, m00+m11 (offsets ascending); ours: m11+m22, m22+m00, m00+m11 (cyclic). Compare direction (`a > b` / `b < a`, 8 combinations), ternaries: 6. Swapped arms 35-46, flat `m[i][i]` 71, case 1 rewrites 8-26, diagonal locals 33-72. |
| 0x56300 | 581 | 6 -> 6 | NONMATCHING | 10 | StrikeIconSpinIn. Reload order after SinCosVec2 (game 0.5, t, 1.0; ours t, 0.5, 1.0). The reloads sit in the middle of the call block, after the k product, so they are scheduled like ordinary instructions and keep their insertion order. A later-created variable for t (copy, __forceinline (pos, t) helper) does not move it: 6. Other forms 13-26. |
| 0x186D50 | 274 | 6 -> 6 | NONMATCHING | 8 | FxCrashSparks. Order of the vel / pos movaps loads. A def-pointer local with vel between it and the pos copy is forwarded (vel loads before the def pointer, 26); `__m128` locals, newPos reuse: 6. |
| 0x1A6A30 | 265 | 6 -> 6 | NONMATCHING | 8 | CRoadNode::FlushLink. `events + off` load order. Every change to how the type is read (no c0 local, ternary mask, uchar / bool locals, no ev local) is 92-136: the current two-access-path form is the only one near the game. |
| 0x197040 | 316 | 7 -> 7 | NONMATCHING | 13 | CalculateScoreForTakedowns. Racer offset formed against p (`(racers - 0x4D8) - p`) where ours subtracts the times register. `times` as a __forceinline helper's parameter 27, from an inline getter 7 (per use 74), per-entry helpers 67; 8 source pointer walkers 67-88 (the victim becomes `[ebx*4 + racers]`). |
| 0x26C20 | 115 | 7 -> 7 | NONMATCHING | 9 | C_vt_003A9170::Func_26C20. g_session's register (game EDX, ours EAX). `bool quit = !flag`, session at the top, else form, `self` copy: 7; mode-slot reference / pointer locals, g_session in place or by reference: 9. |
| 0x2AEA0 | 98 | 1 -> 1 | NONMATCHING | 0 | ReceiveSnapshot. Read only: about 70 recorded forms and three permuter runs. The one idea left (a pointer-typed base makes it the lea's base register) is already covered by esc560's `*(char **)` views and the char* casts of esc271. |

Matched 0 / attempted 6 / assigned 7.

## What was learned

- 0x197040: the game's times walker is VC's strength reduction of an indexed `times[i]`, not a pointer the source
  steps. Every source walker reads the victim as `[ebx*4 + racers]`; only an indexed form ties the racer read to
  the walker (`[ecx + eax]`).
- 0x56300: the three post-call reloads are not block-end compensation code. They sit after the k product
  (`movss xmm0,[0.7]; subss; mulss; movaps xmm1,[eax]`, then the reloads, then the k store), so the scheduler
  handled them and their mutual order is the order the allocator inserted them in. No source statement order
  reaches that.
- 0x11B10: the direction a float compare is written in (`a > b` or `b < a`) does not change the order of a later
  sum of the same two loads.
- 0x1A6A30: the `sch->events[i].type` second access path is load-bearing; every simpler form is 90+.

No new rule for docs/RULES.md.

## Merge items

None. include/core/matrix.h is unchanged (GetQuat variants were built from a scratch copy under build/agent_f3a/).

## Files changed

Comments only (FUNCTION notes):
- src/core/vec4.cpp (0x11B10)
- src/hud/strikeout.cpp (0x56300)
- src/physics/corona.cpp (0x186D50)
- src/world/trafficmodels.cpp (0x1A6A30)
- src/score/score.cpp (0x197040)
- src/gamemodes/gamemodes_007.cpp (0x26C20)

src/gamemodes/gamemodes_013.cpp and all harness files are untouched.

## Verification

Per-TU scores before the batch are in build/agent_f3a/before_*.json (tools/tuscore.py --save). After the comment
edits the six TUs were rebuilt with `python tools/progress.py --no-map <tu>` and compared with tuscore.py --cmp:
see the last section.

## Follow-ups

- All seven are scratch-register, load-order or operand-order ties with long histories; none is FULL-BETTER
  material. They are better left to the permuter than to another hand round.
- 0x26C20: the one data point not yet explained is that the two inlined copies of the same statements
  (0x25271, 0x26F51) take session EAX / vtable EDX while the out-of-line copy takes session EDX / vtable EAX.
  The difference between the contexts is the two `true` byte stores in front (AL) in the out-of-line copy.

## Result of the rebuild

All six edited TUs compile and build; tuscore.py --cmp against the baseline, per TU:

| TU | score 0 | changed | gained | lost |
|---|---|---|---|---|
| core/vec4 | 16/19 | 0 | 0 | 0 |
| hud/strikeout | 17/23 | 0 | 0 | 0 |
| physics/corona | 23/54 | 0 | 0 | 0 |
| world/trafficmodels | 45/66 | 0 | 0 | 0 |
| score/score | 61/73 | 0 | 0 | 0 |
| gamemodes/gamemodes_007 | 72/76 | 0 | 0 | 0 |
| gamemodes/gamemodes_013 (untouched) | 66/75 | 0 | 0 | 0 |

Tree total after the rebuilds: 3470 matched / 4250 attempted (unchanged). progress.py was run with --no-map, so
the progress map was not regenerated. Scratch: build/agent_f3a/ (variant generators, baseline jsons, logs); the
GetQuat scratch builds were deleted.
