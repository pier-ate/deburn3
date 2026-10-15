esc84_close report (Opus escalation, near-miss round)

Before counts (progress.py per TU): flow_019 3/9, C_vt_003ABED4 5/12, C_vt_003AB580 0/3, C_vt_003ABE7C 8/14,
C_vt_003ABF9C 5/15, C_vt_003AB4C0 6/13, widgets_010 5/6, C_vt_003AB528 0/1, C_vt_003AB5D0 7/12, password 1/2,
C_vt_003AC0F0 12/17, widgets_002 10/20, C_vt_003AB478 2/6, C_vt_003AB568 3/5, C_vt_003AB560 3/7, render_007 7/15,
C_vt_003AC08C 1/4, C_vt_003ABE34 6/14, moviegains 1/3, C_vt_003AC0A4 5/8, C_vt_003AB490 5/13, widgets_006 2/3,
C_vt_003ABEE4 3/6

va | size | status | attempts | note
0x84DD0 | 0x50 | NONMATCHING (8 rows, unchanged) | 4 | game `mov dl,[saved+i]` early + late `movzx edx,dl` (count in ESI); inline SetSongFlags(entry, uchar), byte-returning helper, byte local + entry pointer, char->uchar cast: all identical diffs; source reverted, note extended
0xCD560 | 0x80 | NONMATCHING (7 rows, unchanged) | 1 | same cause as 0xEEFD0: the game hoists only layer*16 and adds the +4 (&layer.blocks) inside the loop (`lea edx,[edi+ecx+4]`); the harness Free already uses &m_layers[layer].blocks; not solved
0x9E880 | 0xF0 | NONMATCHING (6 rows, unchanged) | 2 | FormatWithText arg schedule (game: fmt chain, text[0] store, then dst load); fmt-first + assigned array = 18 rows; __forceinline FormatJoinText(screen, fmt, name) = same 6 rows; reverted, note extended
0xB0E50 | 0x2A0 | NONMATCHING (5 rows, unchanged) | 4 | 16-bit pos sum: the game loads [ef8] (start) first, ours [ef0] whatever the source operand order; store order total-first fixed only by an inline SetRankRows helper, which costs registers (15 rows); reverted, note extended
0xC9870 | 0x130 | NONMATCHING (8 rows, unchanged) | 3 | pivot*size temp: game stores folded y (14.0) first; size*0.5f, CVec2(x*.5,y*.5) temp (19 rows), y-first helper: no change; reverted, note extended
0xED960 | 0xF0 | NONMATCHING (8 rows, not edited) | 0 | the second call's index sum loads [+0x1c] then [+0x18] above the pos copy stores; ours [+0x18] first: same "operand order ignores the source" symptom as 0xB0E50 (open)
0xB4350 | 0x190 | MATCH (14 operand -> 0) | 3 | cause: the stand-in of Release 0xD5AD0 (a real leaf that never writes ECX) called out, so LTCG re-materialised the screen address instead of the game's `push ecx`; a leaf stand-in that uses `this` as a shift count keeps this=ECX and ECX intact (a plain leaf became this=EAX: 16 rows)
0xEEFD0, 0xD4080, 0x991F0, 0xAB850, 0xB6BB0, 0xB8A10, 0xCAEF0, 0xBC3E0, 0xF9240, 0xF9320, 0xA4BC0, 0xB2350, 0x714A0, 0x739F0, 0xC8BF0, 0xE2780, 0x7C060 | - | not-attempted (diff read only) | 0 | budget; current rows: EEFD0 8 (same cause as CD560), D4080 10 (XMM regalloc), 991F0 4 moved (add esi,0xc / spill placed later in the game), AB850 8 (movzx eax vs movzx cx byte->short store order), B6BB0 10 (bool in AL vs CL + extra mov eax,edi), BC3E0 10 (two CVec2 temps' stack slots swapped), F9240 8 / F9320 11 (the draw-callback store +0x3C is earlier in the game, and one movss spill later), A4BC0 9, B2350 15 (ours pushes an extra `push 2; xor al,al`), 714A0 7, 739F0 11 (constant in ECX vs ESI, pop esi early), C8BF0 8 (inverted branch with two extra stores in ours), E2780 14 (EAX/ECX swapped through a 64-bit table read), 7C060 12 (list pointer in ESI, much tried)
0x6DAC0 | - | NONMATCHING (5 stack-slot -> instructions agree, address map only) | 5 | frame: the game has `SLobbyGameInfo info; bool found = false;` as two locals (found at +7, info at +8, frame 0x44); harness pair g_fe_463B70/74 made adjacent (.hpair$a/$b data_seg) so (&g_fe_463B70)[slot*2+1] maps; remaining: the loop bound reloads g_fe_463B0C in the game, ours rematerialises m_numPlayers = 0x463B0C and the 0x463B70 pairs are one aggregate in the game (merge item 1)

Totals: 1 MATCH (0xB4350) / 7 attempted / 25 assigned; 0x6DAC0 down to address-map only.

New rules (docs/RULES.md esc84 line, docs/research/ltcg-matching.md "esc84_close"):
1. Game `push ecx` after `mov ecx,K; call leaf` (ours re-pushes K) = the stand-in clobbers ECX; write it as a leaf
   that uses `this` as a shift count (0xB4350 via Release 0xD5AD0). A plain leaf went to this=EAX.
2. Stack slots off by 4 with an unused hole = separate locals, not a padded struct (0x6DAC0).
3. Globals the game indexes as one array need adjacent harness storage (#pragma data_seg(".x$a")/(".x$b")).
Open symptom: the integer `a + b` operand order of two memory fields ignores the source (0xB0E50, 0xED960).

Merge items:
1. (include/frontend/toursetup.h, onlinefe.h, screens_C_vt_003ABF34.h owners) 0x463B0C (g_fe_463B0C),
   0x463B70/74 (g_fe_463B70/74 pairs, really a CgsID per player) and 0x463BB0 (g_tourRaceArgs) sit inside
   STourSetup's range (cls[45] at 0x463B2C overlaps 0x463B70 and 0x463BB0). 0x6DAC0 needs them as members of one
   aggregate so the loop bound reload of 0x463B0C matches. A consolidation for a batch agent: run progress before/after.
2. Batch agents: about 10 harnesses define a C_vt_003AB5D0::Release() stand-in (grep -rl "C_vt_003AB5D0::Release()" harness);
   where a NONMATCHING caller re-pushes the widget address after the call, apply the esc84 shift-count leaf form.

Split corrections: none. symbols.csv rows: none (no new addresses).

After counts (progress.py --force): flow_019 3/9, C_vt_003ABED4 5/12, C_vt_003ABE7C 8/14, C_vt_003ABF9C 5/15,
C_vt_003AB4C0 6/13, C_vt_003ABE34 7/14 (+1). Untouched TUs unchanged (no edits). No MATCH lost.

Files changed:
src/frontend/flow/flow_019.cpp
harness/frontend/flow/flow_019.drv.cpp
src/frontend/online/C_vt_003ABE34.cpp
harness/frontend/online/C_vt_003ABE34.drv.cpp
src/frontend/screens/C_vt_003ABED4.cpp (NONMATCHING note only)
src/frontend/online/C_vt_003ABE7C.cpp (NONMATCHING note only)
src/frontend/online/C_vt_003ABF9C.cpp (NONMATCHING note only)
src/frontend/widgets/C_vt_003AB4C0.cpp (NONMATCHING note only)
docs/RULES.md
docs/research/ltcg-matching.md
