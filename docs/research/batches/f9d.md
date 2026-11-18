# f9d: offline front-end near misses (scores 26-60)

12 functions assigned, 12 attempted, 0 MATCH, 1 improved (0x77DC0 56 -> 23), 0 lost. About 110 variant builds
(`tools/tryfn.py --variants`). No change adds or removes a call to a helper; no shared header changed (one header
experiment in `include/audio/musicplayer.h` was reverted to the same text).

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x871D0 | 1031 | 43 -> 43 | NONMATCHING | 1 | Only SetMode(0)'s old-mode copy (`mov esi,eax` .. `lea eax,[esi-1]`) is left. The out-of-line SetMode 0x154110 re-reads m_mode in its compare (`cmp eax,[esi+0x5F8]`), but `if (m_mode == mode)` in the inline adds a second load into ECX here and keeps `dec eax`: reverted. |
| 0xF9850 | 941 | 40 -> 40 | NONMATCHING | 13 | x-column registers (left XMM3/XMM2, x6 = mid's register as destination). Operand order of either sum, running `mid +=`, declaration/assignment order of left/right, a `bottom` local: all 40; other statement orders 56-114. |
| 0x636D0 | 920 | 44 -> 44 | NONMATCHING | 12 | dt read at the top gives the game's frame (0x10) but dt in XMM1 and the scale temps in XMM0 (118) in every form tried; float-typed Slot0 view 130/135; named bool for the 0x4D5380 store 55. |
| 0x615D0 | 500 | 60 -> 60 | NONMATCHING | 0 (read) | Ours also uses EBP for the racer loop's load but saves it around the loop only; the game saves it at entry because fmt lives in EBP too (ours: EBX). No new form tried. |
| 0x77DC0 | 760 | 56 -> 23 | NONMATCHING | 19 | Item fill fixed (see below). Left: the dead `mov al,[0x57BD1E]` before Func_D4700's pushes; 14 forms of a volatile read tried, none gives AL. |
| 0xC1BD0 | 653 | 38 -> 38 | NONMATCHING | 4 | Stores in the game's literal order 40, `widths` pointer forms 42-47. |
| 0xC3E90 | 560 | 39 -> 39 | NONMATCHING | 6 | h/strings EAX/EDX swap and the text load position do not react to declaration order, inline h, bank/spr locals (39); no locals 66. |
| 0x72810 | 529 | 27 -> 27 | NONMATCHING | 5 | Pure home swap (regwebs: same webs; `this` ESI in the game, EBP in ours). Five local/ordering forms 27-61. |
| 0x776D0 | 485 | 57 -> 57 | NONMATCHING | 12 | EBX = 1. A compare with 1 in the m_chosen test pins EBX (16; `(m_chosen & 1) == 0` 13) but changes the test (`cmp al,bl` / `test bl,al`, game `test al,al`): not kept. |
| 0xED6C0 | 476 | 56 -> 56 | NONMATCHING | 13 | k*19 / k*38 homes and the missing `movzx edi,al`; 13 forms, none below 56. |
| 0x76110 | 351 | 36 -> 36 | NONMATCHING | 0 (read) | Frame only (`and esp,-16; sub esp,8` vs `push ecx`); esc649 covered the alignment levers, nothing new tried. |
| 0xBDD90 | 317 | 46 -> 46 | NONMATCHING | 6 | `pos` local 59, Ease helper by reference 46 / by value 109, s1/s locals 46. |

## What worked

- **0x77DC0 (main menu start), 56 -> 23.** The game loads an item's text and its enabled flag before it stores
  either (text chain in ESI, flag in DL, then the two stores). Reading both into locals before the stores through
  the `CMenuItem *it` pointer gives exactly that:

  ```
  CMenuItem *it = &v->items[i];
  const unsigned short *text = g_textBank->strings[str];
  bool enabled = v->enabled[i];
  it->text = text;
  it->enabled = enabled;
  it->highlight = false;
  ```

  The same locals without the `it` pointer score 79; a whole `CMenuItem` temp copied in scores 161. This is one
  more form for the f6/f7 menu-item rule: where the game's flag load sits before the text store, read both values
  first.

## Findings that did not match

- **0x77DC0, dead `mov al,[0x57BD1E]`.** The byte is referenced nowhere else in the XBE and Func_D4700 0xD4700 reads
  only EDX and its stack arguments. A MATCH_VOLATILE read in any position (statement, local, `if`, comma or ternary
  in either argument, in the object expression, uchar cast, forceinline helper taking it) loads into CL, not AL, and
  renames the text chains (47; ternary object 32); a helper returning it is dropped. The game also has `mov edx,3`
  before `push this` at this call, unlike D4700's other callers. AL without a step in the EAX/ECX/EDX rotation looks
  like a register argument, not a discarded read. Nothing was kept (the driver is back to its original text).
- **0x776D0, EBX = 1.** Both sides have the same six uses of 1. The game's `mov ebx,1` is at the end of the m_chosen
  test block, after `test al,al` and the register pushes: a definition hoisted to the common dominator of its uses,
  not one placed for a use in that block. So the earlier "an entry-block use pins it" probe reproduces the register
  but not the cause.
- **0x636D0.** The game pushes dt for the widget ticks from its stack slot (`mov ebx,[ebp-4]` hoisted out of the
  loop, `mov eax,[ebp-4]; push eax`). Our `*(int *)&dt` gives the same code; a float-typed parameter is worse.
- **0x615D0.** VC saves a callee-saved register around a loop (push after the guard, pop at the exit) when the loop
  holds its only use; the game's entry save of EBP is therefore a sign that a second value lives in EBP (fmt).
- **0x871D0 / 0x787C0.** The out-of-line SetMode re-reads m_mode in the compare; the inlined copies in these two
  callers keep the old mode in ESI. The re-read form does not produce that copy.

## Rules

No new rule. One addition to the f6/f7 line (RULES.md): "where the game loads the flag before the text store, read
text and flag into locals first, then store both through the item pointer (0x77DC0 56 -> 23)".

## Merge items

- docs/RULES.md (f6/f7): the addition above.
- config/symbols.csv: no new rows. 0x0057BD1E (a byte read once by 0x77DC0, purpose unknown) is not named anywhere;
  proposed row if wanted:
  `0x0057BD1E,g_fe_57BD1E,data,,low,f9d,byte read into AL by Func_77DC0 0x77F6F before the Func_D4700 call and never used; only reference in the XBE`

## Files changed

- src/frontend/screens/screens_011.cpp: MAIN_MENU_ITEM reads text and enabled into locals (code); note.
- Notes only (no code change): src/frontend/screens/C_vt_003AC06C.cpp, src/frontend/render/render_008.cpp,
  src/frontend/loadscreen.cpp, src/frontend/widgets/C_vt_003AB540.cpp, src/frontend/widgets/C_vt_003AB518.cpp,
  src/frontend/screens/C_vt_003ABEDC.cpp, src/frontend/screens/headdu.cpp, src/frontend/widgets/widgets_009.cpp,
  src/frontend/widgets/C_vt_003AB4E0.cpp.
- Unchanged: src/frontend/screens/C_vt_003ABE6C.cpp, every harness file, every header.

## Follow-ups

- 0x77DC0: find what passes AL at the Func_D4700 call (compare with the other D4700 callers that load a byte
  before the call, if any; `tools/xbedis.py --callers 0xD4700`).
- 0x776D0: what makes VC hoist a six-use constant to the dominator here; a toy with two successor blocks using 1
  as push / byte store / dword store would tell whether the use kinds or the block shape decide.
- 0x72810, 0x615D0, 0xF9850, 0xBDD90: home swaps with identical webs; candidates for the permuter, not for more
  hand forms.
