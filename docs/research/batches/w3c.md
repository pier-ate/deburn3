# w3c: game/game_010, app/boottask, traffic/traffic_003, vehicle/vehicle_001

Result: harness matches unchanged (traffic_003 5/8, vehicle_001 15/19, game_010 2/8, boottask 18/20), 0 lost
(tuscore --cmp on all four TUs). No new MATCH; three NONMATCHING scores improved. ~105 tool calls.
All 14 NONMATCHING functions in these TUs were far from a match (lowest score/size 0.044), so the wave went to
the permuter on the best ratios plus hand follow-up.

## Functions

| va | name | size | before -> after | status |
|---|---|---|---|---|
| 0x1A6B40 | CB3TrafficVehicle::Update | 1737 | 76 -> 35 | NONMATCHING (permuter lead, hand-reduced) |
| 0x1A7910 | CB3TrafficVehicle::Drive | 2319 | 255 -> 237 | NONMATCHING (one parenthesised statement) |
| 0x105340 | CPlayerCar::Func_105340 | 1878 | 122 -> 120 | NONMATCHING |
| 0x1A8640 | CB3TrafficVehicle::UpdateTrailerPosition | 1511 | 103 (permuter 400 s: 96, not applied) | NONMATCHING |
| 0x5DD40 | DrawFadeQuads | 655 | 199 (function-scope `colour` local: 200, reverted) | NONMATCHING |
| 0x134D0 | CBootTask::Render | 1524 | 281 | not attempted beyond a diff read (frame 0x1054 vs ours 0x1044: four extra slots, 53 stack-slot rows) |
| 0x104E20, 0x105BD0, 0x12AC0, 0x5C380, 0x5AC20, 0x5B670, 0x5CA10, 0x5DFD0 | | | | not attempted (long notes, score/size >= 0.2) |

## What worked (rules for ltcg-matching.md / RULES.md)

1. **A named product splits the register copy (0x1A6B40 76 -> 35).** The game does `movaps xmm5,xmm0; mulss xmm5,xmm1; cvttss2si`
   (m_blinkTime stays in XMM0 for the later subtract). With `phase = (m_blinkTime - ((int)(m_blinkTime * k) * 0.6f)) * k`
   ours multiplies in place and reloads (`mulss xmm0,xmm1` ... `movss xmm0,[edi+0x140]`). Writing `float t6 = m_blinkTime * k;
   phase = (m_blinkTime - (((int)t6) * 0.6f)) * k;` gives the copy form (50 -> 35). A `float blink = m_blinkTime` local
   instead CSEs the later `m_blinkTime + g_frameTime` into a hoisted add (68), the opposite of what the game does
   (it re-reads memory for the add, 0x1A6EFC). Same family as w2b rule 1: explicit parentheses `(a - ((int)x * c)) * k`
   scored 50 where the unparenthesised/(float)-cast form scored 76.
2. **Redundant parentheses / dropped `(unsigned char)` casts also moved the near-racer loop** (the `0 != (((d2 < K) || (m_174 & 4)) && (!(m_174 & 2)))` form and plain `m_17b |= (1 << i)` took 0x1A6B40 from 58 to 50; the `while`-loop form of the second racer loop was neutral).
3. **Parenthesise the first multiply of a sum-of-products: `step = ((m_speed + g) * g_frameTime)`** (Drive 255 -> 237; the original `g_frameTime * (m_speed + g)` loaded g_frameTime first). Parenthesising the later 225/2250/10 expressions undid the gain (255): apply parentheses per statement and measure each.
4. **Permuter safety (again):** the 0x1A6B40 run's best.cpp (54) moved `m_blinkTime += g_frameTime` after the arms (the game adds it before them: 0x1A6E8B..0x1A6EFC, i.e. before the -1.0 stores) and added a `m_blink = 0;` store in the `if (m_link)` block. Neither was caught by the semantic guard. Read the diff of every best.cpp against the disassembly before taking a structural result; I applied only the parts that were behaviour-neutral (the blink local removal, parentheses, test forms).

## Findings without a fix

- 0x1A6B40 (35): left rows are the zero/0.5 constants' XMM homes (game zero = XMM2, 0.5 = XMM3; ours the reverse) and the trailer test at the end: the game does `cmp [g_trafficFrozen],bl; mov ecx,[m_trailer]; je A; cmp ecx,ebx; je skip; jmp call; A: cmp ecx,ebx; je skip; test [m_174],2; jne skip; call` (trailer test duplicated per arm); `m_trailer && (frozen || !(m_174 & 2))` gives `cmp ecx` first (35), `(frozen || !(m_174 & 2)) && m_trailer` gives frozen/174 test first then the trailer (40). A permuter run from the 35 base (400 s) found nothing.
- 0x1A7910 Drive: ours keeps g_frameTime in XMM7 for the whole body; the game keeps `step` there and re-loads g_frameTime from memory in the 2250 arm. `ft` local: 244 (used in the step and the 225 test) / 260 (step only).
- 0x1A8640 (permuter 103 -> 96, not applied): the lead is `if (m_174 & 2) return;` ahead of the racer loop with the `follow` negation after it, the `m_type != 8 && m_type != 9` flag chain inverted, and `at2` declared before the `at` block; behaviour-neutral but a structural rewrite for 7 points, left in build/permuter/traffic__traffic_003__0x1a8640/best.cpp.
- 0x105340: the tests `2 != drv->m_23F8`, swapped sum operands and a `float sf = sign.f` local changed nothing or added a stack-slot row; remaining rows as in its note (the game's `cmp [edx+0x23f8],2` memory compare vs ours `mov eax,..; cmp eax,2` with esi hoisted; the 1404/1400/1414 zero-store order; the `sign` ecx/eax pick). The function is a wrapper over two `static __forceinline` helpers, so tools/permuter.py cannot mutate its body.
- 0x5DD40: a function-scope CVec4 for the loop Lerp result did not change the frame (0x94 vs the game's 0xA4).
- 0x134D0 Render: conv is DIFF(regs) at the entry (game regs[ecx(fwd 0x244c10)]) and the frame is 0x10 larger in the game; a hand pass was not attempted.

## Merge items

None (no shared header or harness edited).

## Files changed

- src/traffic/traffic_003.cpp (Update 0x1A6B40: blink phase / test forms; Drive 0x1A7910: `step`; both annotations)
- src/vehicle/vehicle_001.cpp (0x105340: two parenthesised sums, annotation)
- build/agent_w3c/ (scratch: logs, tuscore baselines t003/v001/g010/boot .json; permuter logs)

## Behaviour

No behaviour changes: every edit is a rewrite of pure code (named temporaries, parentheses, dropped casts on a byte `|=`/`&=` whose destination is `unsigned char`).

## Follow-ups

- 0x1A6B40 at 35: try the trailer-test layouts (a `bool` computed first, `if (g_trafficFrozen) {if (m_trailer) ..} else ..` with a shared call) and the constant-home swap (reorder the `0.0f >= route->m_18` / `0.5f > m_speed` tests relative to the brake block).
- Apply rule 1 (named product to force `movaps` copy) wherever a diff shows game `movaps xmmN,xmm0; mulss xmmN,..` where ours multiplies in place and reloads.
- 0x1A8640: permuter's restructure (96) as a starting point for a hand pass.

## Proposed config/symbols.csv rows

None.
