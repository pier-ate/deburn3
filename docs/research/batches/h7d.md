h7d: HUD, in-game text sprites, menu screens, 2D library (Opus escalation, 2026-12-23)

1 new harness MATCH, 6 worked functions closer, 0 matches lost, 1 worse nonmatching side effect (0x5B670 626 -> 642).
The call budget ran out: 23 of the 31 targets were not attempted (last block of the table).

TABLE
va | size | status (old -> new) | forms built (approx.) | note
0x58AD0 | 302 insn | MATCH (225 -> 0) | 1,150 | CB3HUDScoreList::Init; harness fault + source
0x4FCA0 | 293 insn | NONMATCHING 122 -> 12 | 3,300 | HudDrawBoostIcon; harness fault + source. Left: fade pointer / row offset in each other's spill slot, ECX/EDX at the loop end
0x4E450 | 288 insn | NONMATCHING 187 -> 57 (42 with merge item 1) | 150 | HudDrawPopupBar; harness fault + source. Left: add esp,8 right after FormatScoreLine, corner loop's own guard, size.x before pos.x, two loop pads
0x50A70 | 278 insn | NONMATCHING 102 -> 43 | 3,300 | CLetterboxWidget::Rebuild; source. Left: only the clear colour (one variable at +0x50 read by both arms in the game)
0x15F10 | 373 insn | NONMATCHING 53 -> 34 (0 in scratch with merge item 2) | 20 | CB3Game::LoadStep; harness fault; CONV_ALIGN_NEED removed from the source
0x5C380 | 352 insn | NONMATCHING 232 -> 193 | 1,500 | StrikeSpriteDraw; harness only. Left: our frame is 4 slots smaller, ex's two loads are folded into mulss
0x57FA0 | 239 insn | NONMATCHING 161 -> 152 | 230 | ShowBarEntry; run-out test is slide < 0 with the free first
0x5AC20 | 666 -> 645 | NONMATCHING | - | side effect of 0x5C380's harness fix (not worked on)
0x5B670 | 626 -> 642 | NONMATCHING | - | side effect of the same fix; both numbers are now the whole-program link's (645 / 642)
0x58F80 | 656 -> 651 | NONMATCHING | - | side effect in hud_013 (not a target)
0x759F0 | - | NONMATCHING 55 unchanged | 375 | LayoutResultCells; 41 in the snapshot. Real Func_ECB60 95; real FormatInt etc. no gain or do not link
not-attempted: 0x50F60 (diff read only), 0x5A010, 0x59D20, 0x55150, 0x54700 (diff read only), 0x56570, 0x4E960, 0x5F0A0, 0x5F7B0,
  0x5DD40, 0x5B670, 0x5AC20, 0x7F1E0, 0x73490, 0x82010, 0x78DD0, 0x774B0, 0x1C28E0, 0x1C2D90, 0x1C2790, 0x1C1060, 0x1C4FA0, 0x1C59A0.
  0x54700 scores 246 in the snapshot against 270 in the harness, so its harness context is still wrong: start there.

RULES
1. A score that is better in the whole-program link means a harness fault. Five of six such functions were fixed that way:
   pointer-storing stand-ins (0x58AD0, 0x4E450), a call-free D3DDevice_SetPalette under a real render2d_006 body
   (0x4FCA0 184 against 52; 0x5C380 232 against 193: LTCG keeps XMM values live over a leaf), and a stand-in without the
   real body's 8-aligned local (0x15F10: Func_63590 holds a CVec2, so LoadStep's frame is 8, not 4). The sixth is 0x759F0.
2. A plain sprite set-up (pos = at - size * CVec2(0,0), size, colour, draw) that re-stores its colour for every sprite in ONE
   stack slot is an inlined setter taking `const CVec4 &`, called with a by-value MakeColour(..) temporary (0x50A70 102 -> 58,
   with the edge lines' colours as block locals and the prompt through the same setter 43). w51r tried a similar helper with
   the lines still sharing function-level colours: 210.
3. The bar block is an inlined SetSplitBar taking CVec2 temporaries, the sprite re-read from its member array (0x58AD0 185 -> 69).
4. Loops whose counters sit in different slots in the game use separate counters (69 -> 50); a small array cleared by a do-while
   over an int counter gives its zero its own register (50 -> 0; five stores, for / while, memset do not).
5. The reverse in 0x4FCA0: one function-level vector and counter shared by two loops (52 -> 34), one pointer local per row used
   twice (34 -> 12).
6. A width stored in its own variable before the next factor (66 -> 61), a midpoint in two floats before the scale (61 -> 48): 0x4E450.
7. A store of `&object` right after a call that took `&object` in a register comes out as an immediate when the store goes to a
   member of the same object, and as the register when it goes to another global (0x15F10, 34 -> 0).
8. `comiss zero,x; jbe` is `if (x < 0) {..} else {..}`; `0 <= x` gives `comiss x,zero; jae` (0x57FA0).

MERGE ITEMS
1. FormatScoreLine 0x4ED40 -> (UTF16 *buf, int size, int index, const CScoreMessage *msg): include/hud/hud3ab32cwidget.h:33,
   src/hud/C_vt_003AB32C.cpp (body + FormatScoreLineW's call), harness/hud/C_vt_003AB32C.drv.cpp:60. 0x4E450 57 -> 42, 0 lost in
   the TU (scratch). `python build/agent_h5h/apply_order.py FormatScoreLine 4 1203 --apply`
2. 0x44CB20 (record) and g_profile 0x44CFBC (= record + 0x49C) as ONE object, e.g. struct { SProfileRecord record;
   SProfileRecord *current; }. 0x15F10 then scores 0 in scratch (build/agent_h7d/g2.py "feM", g3.py "mmix"): the store must go to that
   object's member. Do NOT land only the gameobj.cpp half: g_profileBuf44CB20 and g_profile are separate storage in our builds, so
   the store would miss g_profile and the port would run with a null profile. 51 files name g_profile (include/game/savegame.h:169,
   harness definitions, port/). Storing the value as g_saveJob + 0x78 scores 2 but is a second name for one address: not used.

BEHAVIOUR DIFFERENCES: none found. (0x57FA0's compare differs from the old one only for a NaN.)
FORMS NOT USED: 0x50A70's last arm builds its clear colour a second time (4 stores the game shares with the other arm); same values.

SPLIT CORRECTIONS: none.  SYMBOLS ROWS: none.  NEW XDK FUNCTIONS CALLED: none.

CHECKS (progress.py --force --no-map --jobs 2; tuscore.py --cmp against the start of the batch)
No DRIFT / ERROR, 0 lost: hud_003, hud_012, hud_013, C_vt_003AB32C, C_vt_003AB374, gameobj, game_010, screens_008.
Users of the edited hud_standins.h, no DRIFT / ERROR: hud_001 hud_002 hud_004 hud_005 hud_006 hud_007 hud_009 hud_010 hud_014 hud_016
  hudsigns awards, app/C_vt_003A939C, audio_004, audio_016, flow_002, gamemodes_007, track_006. Not re-checked:
  frontend/online users that include it through online_standins.h (the edit does nothing without HUD_REAL_RENDER2D006).
annbind.py: 0 rows. No whole-program link was run. No background job is left.

FILES CHANGED (nothing deleted)
src/hud/hud_003.cpp
src/hud/hud_012.cpp
src/hud/hud_013.cpp
src/hud/C_vt_003AB32C.cpp
src/hud/C_vt_003AB374.cpp
src/game/gameobj.cpp
src/game/game_010.cpp                      (annotation only)
src/frontend/screens/screens_008.cpp       (annotation only)
harness/hud/hud_standins.h
harness/hud/hud_003.standins.cpp
harness/hud/hud_003.r2d6.cpp               (new)
harness/hud/hud_013.drv.cpp
harness/hud/hud_013.settext.cpp            (new)
harness/hud/hud_013.r2d6.cpp               (new)
harness/hud/C_vt_003AB32C.standins.cpp
harness/hud/C_vt_003AB32C.r2d6.cpp         (new)
harness/game/game_010.drv.cpp
harness/game/gameobj.callees.cpp
Untouched (user's): harness/hud/hud_001.drv.cpp, harness/frontend/screens/C_vt_003AC014.drv.cpp, harness/frontend/flow/flow_019.drv.cpp,
docs/research/frontend-widgets-questions.md. src/hud/hud_001.cpp and src/frontend/screens/C_vt_003AC014.cpp were not edited.
