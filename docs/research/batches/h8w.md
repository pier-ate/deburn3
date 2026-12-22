h8w (Opus): front-end widgets, sixth pass
Scores are harness scores (0 = MATCH). Every changed TU was rebuilt at the end with progress.py --force --no-map: no ERROR or DRIFT line,
0 lost against the baselines taken before the first edit.

va | size | status (old -> new) | attempts | note
0xE6320 (AB500) | - | 52 -> MATCH | 38 builds | driver links the real SetPromptText (8); then the last block reads through item->m_00 / item->m_10[0], no sprite / label locals
0xE68F0 (AB500) | - | 6 -> MATCH | 1 | driver only: real SetPromptText / MeasurePromptText (it already matched in the whole-program snapshot)
0xB8BC0 (AB478) | 339 insns | NONMATCHING 346 -> 53 | driver + ~5 climbs + 90 forms | real callee bodies linked; the switch arms' common stores written once after the if; left: v1 (EDI) against the sprite's register in the second prompt block
0xC4AC0 (AB480) | 715 insns | NONMATCHING 148 -> 127 | driver + 287 forms | real prompt bodies, g_fe_5A3759 escaped; equals the whole-program score now. Left: the game has one zero web in EBX, ours two (EBX, EDI)
0xB7E60 (widgets_002) | - | NONMATCHING 225 -> 210 | 1 | driver: real SetPromptText
0xE0740 (AB4D0) | 184 insns | NONMATCHING 27 -> 21 | driver + 71 forms | driver: real EventKindText. Left: ours jumps from the -1 arm of the status test past the second -1 test; [esi+ecx] order. A `(short)entry == -1` test scored 26 from 27; a stand-in form, not kept
0xCC080 (AB5A0) | 244 insns | NONMATCHING 13 -> 8 | 526 | mode read before the top sum, anchor first
0xDAED0 (AB4D0) | - | NONMATCHING 51 -> 47 | 1 | side effect of the CVec2 declarations
0xEB5E0 (widgets_007) | - | NONMATCHING 72 -> 70 | 1 | side effect of the CVec2 declarations
0xE8BC0 (AB500) | 715 insns | NONMATCHING 53, no change | 137 | one missing row (second jbe of the fade arm); most other rows are its displacements
0xE84E0 (AB500) | - | NONMATCHING 49, no change | 118 | dt stays in XMM2, the game reloads the parameter slot
0xBEC10 (AB578) | - | NONMATCHING 18, no change | 260 | operand ties
0xD8530 (AB4D0) | 1190 insns | NONMATCHING 783, no change | escadd (152 symbols) + object links | whole program 646: see leads
Read only (diff and source, no builds): 0xE3980 (90), 0xEE490 (52), 0xCE080 (73), 0xCE140 (50), 0xCD7F0 (69), 0xD3060 (26), 0xCA8F0 (16), 0xD0860 (27), 0xE7A70 (20), 0xE6200 (14).
Not attempted: 0xE33B0, 0xD5AD0, 0xCCC90, 0xE0080, 0xD2020, 0xE2D80, 0xBAB00, 0xEBE20, 0xC6720. 0xECB60 (8): its harness context was looked for with real
objects (none of those that link changes it); render2d_005 / render2d_006 / net_004 could not be linked beside the harness (duplicate COMDATs), so it is still open.
The parameter-order sweep was not run: tools/mixconv.py shows one NONMATCHING widget target with a differing mixed convention, already tried.

New rules
1. A prompt widget's driver must link the real CHudSprite::SetPromptText (0x5AA60) and MeasurePromptText (0x5DFD0): include src/game/game_010.cpp in a
   <tu>.prompt.cpp, define g_hudPromptTable and g_uiFadeTable, link with /FORCE:UNRESOLVED. Evidence: 0xE68F0 6 -> 0, 0xE6320 52 -> 8, 0xC4AC0 148 -> 127,
   0xB7E60 225 -> 210, 0xB8BC0. Tested as a real object in front of the harness objects, no effect: AB490, AB4B0, AB4C0, AB518, AB538, AB558, AB570,
   AB578, AB580, AB498, AB4B8, AB4E0, AB540, widgets_010, widgets_011.
2. Identical constant stores in both arms of an if, or a `v1 = v0 + 1` left unfolded after `v0 = const`, mean the statements stand once after the if:
   VC copies the tail into both arms (0xB8BC0 cases 7 / 11).
3. When the last block's loads come late by a few rows, drop the pointer locals and read through the owner each time (0xE6320 8 -> 0).
4. For a globals pair read as CVec2, declare it CVec2: see the behaviour fixes.

Behaviour fixes (hidden by the harness's address masking; seen in the symbol spacing of build/ltcgfull_h5/game.map; not re-checked in a new whole-program link, none was run)
- AB4D0 0x571740 and 0x571750: declared as separate floats but written as CVec2; the y half landed on a neighbouring global. Now CVec2.
- widgets_007 0x4084C0 and 0x4084C8 (goal arrow): y was read from another global. Now CVec2.
- AB4C8 0x408A28 (item size, 256 x 24): y was read from another global. Now CVec2.
- AB560 0x406780, 0x406788, 0x406790: same. Now CVec2.

Merge items / leads
- g_feArrowTexture (0x464654, include/frontend/C_vt_003AB5D8.h:18) is one pointer but indexed (&g_feArrowTexture)[n], n up to 0x11, in C_vt_003AB480.cpp,
  C_vt_003AB490.cpp and widgets_007.cpp: make it an array. Scalar users outside this batch: online/C_vt_003ABF94.cpp, online/C_vt_003ABFAC.cpp, screens/C_vt_003ABEBC.cpp.
- The same kind of too-small declaration in others' files (candidates, not verified): C_vt_003ABF34.cpp (g_fe_56EBB8, g_fe_405490), profile_002 (g_73B938),
  corona.cpp (g_fx7547D8), surfaces.cpp (g_netStampLead8), render_006 (g_playerCar), users of g_hudHidden and g_raceViewReset. List: build/agent_h8w/small.txt.
- AB4D0 driver, not applied: the real assets_011 + assets_010 objects give 0xD8530 783 -> 761 but 0xD6D20 1182 -> 1185; render2d_004 on top 750, but 0xDAED0 47 -> 116.
  Escaping single globals there: build/agent_h8w/ea4d0.tsv.
- symbols.csv: 0x00571744 (g_fe57173C_8) and 0x00571754 (g_fe57173C_18) are only the y halves of the CVec2s at 0x571740 / 0x571750; the 0x00406788 row says float, it is a CVec2 (536, 272).

symbols.csv rows: none new.

Changed files
include/frontend/C_vt_003AB560.h
src/frontend/widgets/C_vt_003AB478.cpp
src/frontend/widgets/C_vt_003AB480.cpp (annotation only)
src/frontend/widgets/C_vt_003AB4C8.cpp
src/frontend/widgets/C_vt_003AB4D0.cpp
src/frontend/widgets/C_vt_003AB500.cpp
src/frontend/widgets/C_vt_003AB560.cpp
src/frontend/widgets/C_vt_003AB578.cpp (annotation only)
src/frontend/widgets/C_vt_003AB5A0.cpp
src/frontend/widgets/widgets_002.cpp (annotation only)
src/frontend/widgets/widgets_007.cpp
harness/frontend/widgets/C_vt_003AB478.drv.cpp
harness/frontend/widgets/C_vt_003AB478.prompt.cpp
harness/frontend/widgets/C_vt_003AB478.text.cpp (new)
harness/frontend/widgets/C_vt_003AB480.callees.cpp
harness/frontend/widgets/C_vt_003AB480.drv.cpp
harness/frontend/widgets/C_vt_003AB480.prompt.cpp (new)
harness/frontend/widgets/C_vt_003AB480.show.cpp
harness/frontend/widgets/C_vt_003AB4C8.drv.cpp
harness/frontend/widgets/C_vt_003AB4D0.drv.cpp
harness/frontend/widgets/C_vt_003AB4D0.e0740.cpp
harness/frontend/widgets/C_vt_003AB500.prompt.cpp
harness/frontend/widgets/C_vt_003AB500.stubs.cpp
harness/frontend/widgets/C_vt_003AB560.standins.cpp
harness/frontend/widgets/widgets_002.drv.cpp
harness/frontend/widgets/widgets_002.prompt.cpp (new)
harness/frontend/widgets/widgets_007.drv.cpp
