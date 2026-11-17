# w7d: ai/ai_014 (AIAddSweptBox 0x16D420, backup GenerateTarget 0x16C4B0)

Harness: `src/ai/ai_014.cpp` + `harness/ai/ai_014.*.cpp`. tools/tuscore before/after: `better 0x16D420 1719 -> 1431`,
1 changed, 0 gained, 0 lost (13/20 in the TU, unchanged). Backup 0x16C4B0 (836) not touched (budget).

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0x16D420 AIAddSweptBox | 4540 | NONMATCHING | 1719 -> 1431 | three source changes, below |
| 0x16C4B0 GenerateTarget | 3407 | NONMATCHING | 836 -> 836 | not attempted |

## What changed (0x16D420)

1. **Arm layout of the lane-side test (1719 -> 1493).** The game's `comiss s, 0.5*m_444; jbe` falls through into the
   *s > half* arm (AILanePoint side 1, Point, cross, Normalise, then the AILaneLength pair) and jumps to the s <= half arm
   at +0xB7C. Ours had `if (s <= half) {arm1} else {arm2}`, which makes arm 1 the fall-through. Written as
   `if (s > map->m_444 * 0.5f) {arm2} else {arm1}` the layout is the game's and the 458/1148 "moved" rows collapse.
   Rule: when a game block order shows `jbe/jb` skipping the *else-looking* arm, swap the source arms and flip the
   comparison (NaN semantics are not what the compiler used to choose the layout).
2. **A is computed early in the Common path (1493 -> 1431).** The game evaluates `A = (acc + t0) - m_44c` immediately
   after the accumulate loop (`addss/subss [ecx+0x44c]`, stored to a stack slot, before the Point/AILaneRight calls).
   The draft read `c0 = m_44c` early and computed A at the very end (after E1).
3. `s = d.Dot(cr)` straight on `cr` instead of the `__m128 dirA` copy (no score change; the game keeps the normalised
   cr in memory [esp+0x30] and a register copy in XMM7, which is what plain `cr` gives).

Harness: `AILanePoint` stand-in (harness/ai/ai_014.drv.cpp) now clobbers XMM0 only (`XmmBusy1`; xmmclobber.py: the game's
0x175390 writes XMM0 and EAX/ECX/EDX); no score change anywhere in the TU, kept because it is the game's set.

## Block map of the game's AIAddSweptBox (for the next attempt)

| game offset | block |
|---|---|
| +0x00..+0x8C | entry: map in EDI, lane (seg) in EBX and [esp+0x10], dir ESI, iter [esp+0x1C], node [esp+0xC] (32-bit slot) |
| +0x8C..+0x242 | walk loop: `call KeyNodeFlags` at +0x92 is entered by every arm with its own arg set-up (`push ctx; ecx = [esp+0xC]; edx = [esp+0x14]`) then `jmp +0x92`; arms f&4 +0xB8, f&8 +0x102, f&1 +0x168, f&2 +0x1C8 |
| +0x242 | post-loop `KeyNodeFlags(node)` (`neg/sbb/inc` bool, stored to [esp+0x1C]) |
| +0x266..+0x3CB | racer-lane vs seg chain walks (link 0 then link 1, ClearAhead expanded inline, done-flag loops) |
| +0x3D7..+0x7E2 | Common: pt, Func1746F0, Normalise (call 0x11640), SegLength x2, acc loop (t0 XMM3, acc XMM5, zero XMM4 survive the SegLength calls), Point/AILaneRight/Normalise x2, E0/s/B/E1 |
| +0x7E2..+0x91F | `ClearAhead(seg,node,1)` then the up-to-16-step side walk (calls 0x173C60 at +0x7F4/+0x8B1/+0x8F1) |
| +0x91F..+0xE35 | AILanePoint(2) + Point + inline Normalise (cr at [esp+0x30], XMM7), s, the half test (item 1), arm 1 / arm 2, then b, c, E0, B, E1 |
| +0xE35..+0x11BC | Fill: cover/dist blend, `A <= B` two copies of the channel loop (map reloaded from [ebp+8] every iteration in the game, hoisted in ours) |

## Findings that did not pay (all measured)

- **node/seg/rn are address-taken memory objects in the game.** Evidence: node at [esp+0xC] with 32-bit stores and
  `movzx eax, word [esp+0xC]` reads, seg at [esp+0x10], rn at [esp+0x14]; a reload right after each store
  (`mov [esp+0xC],eax; mov ecx,[esp+0xC]`; `mov [esp+0x10],ecx; mov edx,[esp+0x14]`); `cmp word [esp+0xC],0`; frame 0x64
  with 5 CVec4 slots against ours 0x94 with 7. A natural source for it: the f&1/f&2 arms are
  `CRoadSeg::StepLink(link, &node)` (0x175020 body: id 0xFF -> null, ClearAhead(next,1) fails -> null, `*node = next`
  only on success; the game CALLS 0x173C60 here) and the whole walk is the body of `KeyLookupSeg` 0x1756E0
  (ai_016.cpp) inlined, which takes `(unsigned short *)&node`.
  - A `static __forceinline` StepLink copy with `unsigned node` and `(unsigned short *)&node` puts node at [esp+0xC]
    exactly like the game and gives the game-like store/reload arms, but the whole function scores 1463 (vs 1431
    without), because the frame is then 0x84 and the other slots move. Kept out.
  - Same with `&seg` through a bool helper: 1481. `unsigned node` alone with 16-bit casts: 1755. A volatile escape of
    `&node`: 1830 (extra stores). `if (iter < 0) Esc(&node,&seg,&rn)`: 1658.
- The frame difference (0x94 vs 0x64) is 2 extra CVec4 slots (ours 7: pt, b, c, d, cr, + Vec4Cross temporaries; the game
  5). tools/slotrefs.py tables were taken (game vs ours); the temporaries are `c.v = Vec4Cross(c, g_vecUp).v`
  (the game builds the cross in registers and stores once).
- In the Common path the game keeps t0 (XMM3), acc (XMM5) and the zero (XMM4) in registers across the SegLength calls and
  also writes acc to [esp+0x1C] each iteration; ours keeps t0 and acc only in memory ([esp+0x28]/[esp+0x24]). The
  xmmclobber write sets of the SegLength stand-in and 0x1748D0 are equal, so this is allocator pressure, not a stand-in
  difference. Next lever: reduce what is live there (the pt/cr/d temporaries) or find the source form that makes t0/acc
  one web.

## Behaviour fixes
None (the arm swap and the early A are evaluation-order neutral: A reads m_44c, which no call in between writes).

## New matching rules
- (w7d, 0x16D420) A game `comiss a,b; jbe/jb X` that jumps over what reads as the *else* arm means the source was
  `if (a > b) {that arm} else {other}`: write the arms in the game's physical order and negate the compare (the
  `<=` form puts the other arm in the fall-through, which shifted 458 rows in a 1148-instruction function: 1719 -> 1493).
- (w7d) Evaluate a value where the game stores it: `A = (acc + t0) - m_44c` right after the loop that produces acc
  (not carried as an early `c0` read and combined at the end): 1493 -> 1431.
- (w7d, lead) Locals that live in memory in the game with a reload after every store (`mov [esp+X],r; mov r2,[esp+X]`)
  are address-taken. In this AI code that happens through inlined helpers taking `unsigned short *node`
  (StepLink 0x175020, KeyLookupSeg 0x1756E0): try the inlined helper before volatile/escape tricks.

Suggested RULES.md line: `(w7d) game jbe/jb jumping over the else-looking arm = source arms in the game's order with the compare negated (0x16D420 AILanePoint arms 1719 -> 1493); compute a derived value (A = (acc+t0)-m_44c) where the game stores it (1493 -> 1431)`.

## Merge items
- None for headers or symbols. (The StepLink-inline experiment is described above; no header change.)
- docs/RULES.md / ltcg-matching.md: the two rules above.

## Files changed
- src/ai/ai_014.cpp (AIAddSweptBox: arm order of the half test, early A, `s = d.Dot(cr)`, annotation).
- harness/ai/ai_014.drv.cpp (AILanePoint stand-in clobbers XMM0 only).
- docs/research/batches/w7d.md.

## Follow-ups
- 0x16D420: the unrotated walk loop with per-arm call set-up needs node/seg in memory; the StepLink-inline form gets node to
  [esp+0xC]; combine it with a lower CVec4 slot count (cross products in registers) and re-measure: the two together
  may beat 1431 where each alone does not.
- 0x16C4B0: apply the arm-order rule (the four scan loops' exits), not tried.
