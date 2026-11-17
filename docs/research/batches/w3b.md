# w3b: C_vt_003AB5A8 / C_vt_003AB5D0 / C_vt_003ABED4 (screens + widgets) / screens_026

Result: harness 3449 -> 3450 matched, 0 lost (progress.py per TU: screens_026 19/24 -> 20/24; the other three unchanged;
tuscore --cmp on C_vt_003AB5D0: 0 lost, 0xD5180 42 -> 38). ~100 tool calls.
Method: every near-miss got one 300-400 s per-function permuter run (one at a time, chained in the background), the
best.cpp of each was read for the idea and only behaviour-preserving parts were kept; a few hand variants via tryfn.

## Functions

| va | size | before -> after | status | note |
|---|---|---|---|---|
| 0x87DE0 C_vt_003ABE3C::Slot0 | 347 | 28 -> 0 | MATCH | permuter, 43 s (see below) |
| 0xD5180 CB3PromptsComponent::Slot0 | 2356 | 42 -> 38 | NONMATCHING | permuter: slideOut merged into `lit`, pivot declared between the colour stores |
| 0x84BA0 NextSoundtrack | 325 | 25 -> 25 (permuter 11 rejected) | NONMATCHING | the 11 needs `new_var = *(int *)(screen + 0x938)` read BEFORE the `m_938 = 0` store: RestartSongPreview would get the old value, the game reads it after (0x84C26 `mov ecx,[ebp+0x938]` after the call to 0x84B10). Not applied |
| 0xCFA90 Func_CFA90 | 451 | 29 -> 29 (permuter 25 rejected) | NONMATCHING | the 25 rests on `end = end++; *end = key;` (undefined order, would drop the key store position): rejected |
| 0x87600 Func_87600 | 418 | 55 -> 55 (permuter 50 rejected) | NONMATCHING | the 50 adds `m_pad2c[count] = 8;` after RefreshButtons (an extra write): rejected. Hand variants: count before the early return 62, bit/count signed 63, while loop 167 |
| 0x87F40 Func_87F40 | 536 | 25 -> 25 | NONMATCHING | permuter 300 s nothing; hand: backStarted read into a local between the flag store and the shared stores (the game's order) 38 (same as earlier note) |
| 0xD4080 BuildPromptLabelAlt | 248 | 9 -> 9 | NONMATCHING | permuter 211 s nothing; the game loads layoutPos.x into xmm1 first, ours into xmm0 (allocation priority of x vs half) |
| 0x84CF0 ApplySoundtrackFlags | 216 | 8 -> 8 | NONMATCHING | permuter 300 s nothing |
| 0x84B10 SelectSoundtrack | 140 | 4 -> 4 | NONMATCHING | permuter 300 s nothing; remaining rows: the game's dead spill, the reload of m_9B8 for the +0x4E4 add |
| 0x84570 Func_84570 | 805 | 17 -> 17 | NONMATCHING | cause is the IntToWStr stand-in (value=EDX, game ECX); `if (0) { __asm mov ecx, value }` in the stand-in sends value to the stack (30); permuter 300 s nothing |
| 0xCE080, 0xCE140, 0xCF2E0, 0xCF820, 0xD5AD0, 0x89330, 0x88CF0, 0xCE2B0, 0x837F0, 0xD4C80 | | unchanged | not attempted beyond a diff read | long notes, large structural differences |

## What worked

1. **A dead local assigned from a pointer the code reads anyway shapes the schedule (0x87DE0 28 -> 0).** In the help arm
   `bank = g_textBank->strings;` (never used; `const unsigned short **bank;` declared at function top) before
   `help = g_textBank->strings[0xC1]`, plus the store order `list.pos = 0; text = help; list.count = 1` (the text store after list.pos).
   Neither alone was found by the earlier hand variants (esc538: m_28 through a local, a Release stand-in with a store); the
   permuter's `new_var` (a dead `introduce_temp`) made the game's register/store layout: the else arm then loads m_28 into EAX
   and `mov ecx,this` comes before the store. Candidate rule: when the game's load schedule differs by one early pointer load
   and the allocation is otherwise the same, try a dead local assigned from the global/pointer the next statements read.
2. **Permuter results that must be rejected by reading best.cpp** (three of four improvements this batch): the semantic
   guard accepts a hoisted read of a field that a store in between changes (0x84BA0 `new_var = m_938` before `m_938 = 0`),
   undefined-order `end = end++` (0xCFA90), and an extra out-of-range store `m_pad2c[count] = 8;` (0x87600). Check each
   hunk of best.cpp against the game's disassembly (the game reads m_938 after the call: 0x84C26).
3. Slot0 0xD5180: reusing the dead `lit` flag as the slide flag (merge_locals) and declaring the pivot between colour.x and
   colour.y took 42 -> 38; declaring colour last (pivot, size, pos, colour) is 69.

## Findings without a fix

- 0x84570: the harness IntToWStr stand-in (harness/frontend/screens/C_vt_003ABED4.widgets.cpp) keeps `value` in EDX; a dead
  `__asm mov ecx, value` pushes it to the stack (score 30, conv line `regs[eax] stack[+4,+8,+c]`). Reverted. Shift-count forms were tried in esc411.
- 0x87600: ECX/EDX swap through the whole function (count = EDX, switch scratch = ECX in the game) with identical text otherwise;
  moving `count` before the early return, signed bit, while loop: no help.
- 0xD4080: x (layoutPos.x) is loaded first by both, but the game gives it xmm1 and the button size xmm0; 8 statement orders were all 9 (esc325), permuter nothing.
- 0xD5180 Slot0 left rows: the game's `movss xmm0,[3b168c]` (1.0) is loaded after `xorps xmm1,xmm1 / mov edx,[esi+0x58]` and the colour's four stores come after the pushes of the texture and &colour; ours loads xmm0 first and the colour slots sit 4 bytes lower (3 stack-slot rows).

## Merge items

None (no shared headers touched).

## Files changed

- src/frontend/screens/screens_026.cpp (0x87DE0: `bank` dead local, store order; annotation now says history)
- src/frontend/widgets/C_vt_003AB5D0.cpp (0xD5180: `lit` reuse for the slide flag, pivot/colour declaration order; annotation text not updated, note here)
- build/agent_w3b/ (scratch: permuter logs, variant files, chain scripts)
- harness/frontend/screens/C_vt_003ABED4.widgets.cpp: touched and restored (no net change)

## Follow-ups

- 0xD5180 (38, 8 moved + 3 stack-slot): a second permuter pass from the new base; 0x84B10 (4), 0x84CF0 (8), 0xD4080 (9) remain register-tie class with 10+ recorded hand attempts each.
- Try the dead-pointer-local lever (rule 1) on other NONMATCHING functions whose diff is one early load moved: candidates are those with `moved`/`temp` classes in regswap.tsv.

## Proposed config/symbols.csv rows

none.
