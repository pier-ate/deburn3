# Batch f7d (finishing round f7, offline frontend near misses)

Fable, 2026-11-19. 10 functions assigned, 3 MATCH + 1 bonus MATCH in an assigned TU, 0 lost
(tuscore.py --save/--cmp per TU, all ten TUs: 0 lost). Harness evidence only; no ltcgfull run (brief).

## Functions

| va | size | before -> after | status | note |
|----|------|-----------------|--------|------|
| 0x80290 | 546 | 13 -> 0 | MATCH | menu array through a `CMenuItem *items = v->items;` local, used for item 0's stores and as Setup's argument (f6c lever of 0x7B970) |
| 0x7BE00 | 600 | 52 -> 0 | MATCH (bonus: not assigned, same TU as 0x7C060) | all seven entries through their own CMenuItem pointers (1 pointer 51, 3: 42, 5: 35, 6: 27, 7: 9), then the help string read into a local stored between list.pos and list.count (9 -> 0) |
| 0xC2DF0 | 211 | 14 -> 0 | MATCH | `pad` = the player's pad or -1 for an inactive player (`if (m_b3b[i] == 0) pad = -1; else pad = padOfPlayer[i];`), tested `pad != -1`; cp formed from padOfPlayer[i] before it |
| 0x72600 | 516 | 25 -> 0 | MATCH | heading texId read into a local before its layer; fader layers as lo/hi locals read from g_widgetMgr.m_w0000.m_layer itself |
| 0xC07E0 | 382 | 12 -> 12 | NONMATCHING | XMM home tie only (row 0 XMM0 vs XMM1); 5 more forms of `row3 -= row0 * k`, all 12 |
| 0x774B0 | 502 | 14 -> 14 | NONMATCHING | l2 index EDI / layers base EDX swapped; 15 forms of OpenBackdrop's index and texId statements, none better |
| 0x7C060 | 426 | 15 -> 15 | NONMATCHING | per-arm `lea esi` of the list; 5 arm-local forms 21-30 |
| 0x82FC0 | 673 | 18 -> 18 | NONMATCHING | loop store order (items before style with &style as base) and the Open block's layer in ECX; 7 forms 18-115 |
| 0x6C410 | 638 | 17 -> 17 | NONMATCHING | block layout: ours cross-jumps all three FlowStepD tails, the game only two; 5 forms 17-244 |
| 0x89DC0 | 276 | 21 -> 21 | NONMATCHING | `this` register ESI vs EDI; 9 forms 21-48 |
| 0x6AAC0 | 303 | 17 -> 17 | not-attempted | note read (about 20 forms already recorded: the ECX zero for m_sent comes with the byte loop, which loses the EBX zero register); no new idea inside the time box |

Every NONMATCHING function has an `f7d` paragraph under its FUNCTION note listing the forms and scores.

## What worked

1. **Menu entries through their own pointers (generalises f6c's 0x7B970).** In a screen's menu builder, each
   `CMenuItem *p = &m_items[k]; p->text = ..; p->enabled = ..; p->highlight = ..;` moves the Setup call's
   `&list` / `items` leas and its pushes one entry later. The number of pointer locals needed differs per function:
   0x80290 (4 entries) needs only `items` (entry 0 + the Setup argument); 0x7BE00 (7 entries) needs all seven.
   Sweep 0, 1, 2, .. N pointers and read the score trend (52, 51, 50, 42, 42, 35, 27, 9).
2. **Help line: string into a local, stored between pos and count.** `const unsigned short *help =
   g_textBank->strings[..]; g_fe_46889C.list.pos = 0; g_fe_46889C.text = help; g_fe_46889C.list.count = 1;`
   (0x80290's matched form) took 0x7BE00 from 9 to MATCH; text first, text last and a `CFeHelpText *` pointer did not.
3. **"Pad of player, or -1 when inactive" is one value.** The game's `mov [slot],cl` after `cmp cl,0xff` is the
   else-arm assignment of `if (m_b3b[i] == 0) pad = -1; else pad = padOfPlayer[i];` followed by `if (pad != -1)`.
   The same test appears in 0x82FC0 (`pad`), so it is probably an inline accessor of CInput. A `?:` gives 6, not 0.
4. **Expanded CB3BackgroundComponent::Open block: the layer read decides the shape.** `int lo = g_widgetMgr.m_w0000.m_layer
   + 1; int hi = g_widgetMgr.m_w0000.m_layer + 2;` (two reads of the member through the global) gives `movsx esi;
   lea eax,[esi+1]; add esi,2` (0x72600). Through a `CB3BackgroundComponent &fader` reference the same two lines give
   two word loads; a single `fl` local with fl + 1 / fl + 2 gives `lea edx,[eax+2]; inc eax`.
5. A value read into a named local ahead of another read swaps their scratch registers (0x72600: texId before layer
   = ECX then EAX), as in f5.

## Helper calls added or removed

None. No call to any helper (inline or out of line) was added or removed; all four fixes are locals and statement
forms inside the functions (ShowBuildMenu in C_vt_003ABF44.cpp is the same `static __forceinline`, one expansion).

## Merge items / follow-ups (for cheap batch agents)

- RULES.md line (f7): "Menu builders: sweep the number of entries written through their own `CMenuItem *` locals
  (0x80290: 1 = MATCH; 0x7BE00: 7 + help string local = MATCH). `pad or -1 when inactive` as an if/else-assigned
  char before `pad != -1` (0xC2DF0). Open's expanded block: lo/hi read from g_widgetMgr.m_w0000.m_layer itself
  (0x72600)."
- Other menu builders that still write `m_items[k].text / .enabled / .highlight` directly and are worth the same
  sweep where NONMATCHING: src/frontend/screens/C_vt_003ABEBC.cpp, C_vt_003ABEEC.cpp, screens_027.cpp, and (lowprio)
  src/frontend/online/C_vt_003ABDEC.cpp, C_vt_003ABE04.cpp, C_vt_003ABE34.cpp, C_vt_003ABFAC.cpp, online_003.cpp,
  online_005.cpp.
- Other expanded Open blocks (`m_layers[.. + 2].mode = 16`): C_vt_003ABFB4.cpp:107, C_vt_003AC044.cpp:355 use the
  single `layer` local form; if those functions are NONMATCHING in that block, try the lo/hi form of point 4.
- CInput: a candidate inline `char ActivePad(int player)` (m_b3b[player] ? padOfPlayer[player] : -1 written as
  if/else) for 0xC2DF0 and 0x82FC0; not added to the header (shared header, merge item only).
- ltcgfull was not run (brief); no helper call sites changed, so no COMDAT call-count risk is expected.

## Files changed

- src/frontend/screens/C_vt_003ABF44.cpp (0x80290)
- src/frontend/screens/C_vt_003ABEE4.cpp (0x7BE00; note for 0x7C060)
- src/frontend/widgets/C_vt_003AB4B8.cpp (0xC2DF0)
- src/frontend/screens/screens_004.cpp (0x72600)
- notes only: src/frontend/widgets/carstats.cpp, src/frontend/screens/headdu.cpp, src/frontend/screens/screens_022.cpp,
  src/frontend/screens/screens_027.cpp, src/frontend/flow/flow_018.cpp
- No harness, header, tool or doc file changed. No symbols.csv rows, no split corrections.
