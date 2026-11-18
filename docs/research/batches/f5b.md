# f5b: five byte-heavy near misses (0x19B890, 0x194EE0, 0x195490, 0x1A0B70, 0x165FA0)

0 MATCH, 3 improved, 2 unchanged, 0 lost (tuscore --cmp per TU: world_008 6/7, score 61/73, trafficmodels 45/66,
race_001 32/41, all as before). No ltcgfull, no permuter. Harness evidence only.

| va | size | before -> after | status | note |
|---|---|---|---|---|
| 0x19B890 | 1685 | 29 -> 15 | NONMATCHING | world_008 CTrafficJunction::Update. `float dt` and `CTrafficCar *car` declared once at function scope; case 0's second car is `car = GetTrafficCar(m_16)` (gives the game's unfolded `add eax,base`). Left: XMM numbering only |
| 0x194EE0 | 1454 | 39 -> 33 | NONMATCHING | score DetectAndScoreNearMiss. MvpScoreStreakMessage stores +0x134 through a named `bool *posted` (the form of matched twin 0x196BE0); the +0x429 load now follows it as in the game. Left: 0x74 in EBP (game EBX), else-arm temps one step off |
| 0x195490 | 1283 | 39 -> 22 | NONMATCHING | score DetectAndScoreCrashEscape. The traffic car's matrix pointer is a local named before the DetectCrashNearMiss call and read again after it: argument temps take the game's ECX (box) / EAX (m). Left: `K + left` reload only |
| 0x1A0B70 | 977 | 29 -> 29 | NONMATCHING | trafficmodels TrafficCarLaneOffset. 4 forms tried, source unchanged, note rewritten (the old note described a diff that no longer exists) |
| 0x165FA0 | 759 | 30 -> 30 | NONMATCHING | race_001 CFlowPartState::Func_165FA0. 1 form tried, source unchanged, note extended |

## What worked

- **A value named before the call that uses it changes the EAX/ECX/EDX order of the argument temps** (0x195490):
  `const CMatrix *m = *(tc + 0x204); r = F(p, idx, m, *(tc + 0x13A0) + 0xE80);` gives the game's
  `mov ecx,[ebx+0x13a0]; mov eax,[ebx+0x204]; add ecx,0xe80; push ecx; push eax`; with both written inside the call
  the registers are swapped (same load order). The game then reads the pointer again after the call, so the source
  re-reads it (`m = ...`) rather than keeping the local alive. 39 -> 22.
- **Variable scope matters for GetTrafficCar's null arm** (0x19B890): with `float dt` block-local in cases 1 and 2,
  `GetTrafficCar(m_16)` after the `m_16 == NONE` return costs 67; with one function-scope `dt` and the car held in
  a `car` local (also assigned for the first car) it gives the game's code, 15. Both parts are needed (either
  alone: 67).
- **Twin's store form** (0x194EE0): the matched twin 0x196BE0 writes the "posted" flag as
  `bool *posted = (bool *)(p + 0x134); *posted = true;`. The same form in MvpScoreStreakMessage stops VC lifting
  the following `(signed char)p[0x429]` load above the +0x258/+0x25C stores. esc594 had tried `*(bool *)` without
  the named pointer (no change then).

## What did not work (recorded in the FUNCTION notes)

- 0x19B890: the game keeps `now` in XMM1 and 0.1f in XMM2 through case 0 and uses XMM0 for both `now - m_xx`
  differences; ours XMM0 / XMM1 with the differences in XMM2 / XMM1. JunctionAllClear 0x19C4A0 uses no XMM
  register in the game either, so it is not a callee clobber. No change: `dt` also holding the two case-0
  differences, an `Elapsed(now, since)` helper. `if (m_19) {..} else {..}`: 79.
- 0x194EE0: VC hoists the message id 0x74 into a callee-saved register even when it is a literal in a hand
  expansion of the helper, so the helper form is not the cause of EBP vs EBX. The else arm in the game has the
  twin's register pattern (racer ECX, flag AL, session EDX, mode ECX, vtable EAX); ours is EAX / CL / ECX / ECX /
  EDX. No change: bool / CRacer* typed reads, the session expression written out as in the twin.
- 0x195490: `K + left` (game `movss xmm0,[K]; addss xmm0,[ebx]`, ours reuses the compare's XMM0). Second read as
  `P_(float, 0x440 + i*4)`: 59. By-value `CrashTimeSet(left)` helper or `float t = left` for the compare: 42 each
  (still shared, and the boost tail's add form changes).
- 0x1A0B70: two differences. (1) the neighbour loop's hoisted loads: game `t` in ECX then `idx` in EAX, ours
  EAX / ECX; `idx` declared first gives the registers but loads idx first. (2) the last product: the game loads
  Abs(d2) into XMM2 right after the fstp, then builds the sign, then `subss xmm2,m2; mulss sign,xmm2`.
  `UnitSignOf(d2) * a2 * 0.15f`: same code; one expression without `a2`: 48; `ad` local: 29; named `sign`: 58.
- 0x165FA0: `char *cam = m_540` for the +0xB4 read and the +0x10 Apply: no change (game `lea ecx,[eax+0x10]`,
  ours `add ecx,0x10`). The m_2C != 5 block is one step off in the EAX/ECX/EDX order from its first load.

## Helper call changes (for the full-link check)

None. No call to any helper was added or removed; an `Elapsed` / `CrashTimeSet` helper and a hand expansion of
MvpScoreStreakMessage were tried and reverted. MvpScoreStreakMessage (score.cpp, `static __forceinline`, one
caller) changed its body only.

## Behaviour

No behaviour change. 0x19B890's `GetTrafficCar(m_16)` sits after the `m_16 == TRAFFICCAR_NONE` return, so its
null arm is unreachable.

## Merge items

- RULES.md (f5) line, suggested: "A pointer read named in a local BEFORE the call that takes it shifts the
  argument temps' EAX/ECX/EDX order (0x195490 39 -> 22: `m` named first, re-read after the call as the game
  does). A matched twin's exact store form is worth copying even when a cast form was already tried:
  `bool *posted = ..; *posted = true;` keeps a later byte load below the stores (0x194EE0 39 -> 33, twin
  0x196BE0). Local scope can decide GetTrafficCar's null arm: function-scope `dt` + a shared `car` local
  (0x19B890 29 -> 15)."
- No shared header, symbols.csv or split changes.

## Files changed

- src/world/world_008.cpp (0x19B890 body + note)
- src/score/score.cpp (MvpScoreStreakMessage body; 0x195490 body; notes of 0x194EE0 and 0x195490)
- src/world/trafficmodels.cpp (0x1A0B70 note only)
- src/race/race_001.cpp (0x165FA0 note only)

## Follow-ups

- 0x195490 (22) is one instruction pair from the game: find the form that makes VC load K and add `left` from
  memory after the `left >= 0.0f` compare. A permuter run is reasonable now.
- 0x19B890 (15): pure XMM numbering in case 0; candidates not tried: the two timers as a small struct with
  member functions, case 0's car tests as a shared helper.
- The "one step off" EAX/ECX/EDX order shows in 0x194EE0's else arm and 0x165FA0's m_2C block; 0x195490 says
  the lever is a value named earlier (or later) than its use. Worth a regswap.py pass over rows of class `pure`
  with that in mind.
- Scratch: build/agent_f5b/ (listings, backups of the four TUs as they were at the start in bak/).
