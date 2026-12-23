j1x (Opus escalation): front-end menu widgets
=============================================
Result: 5 new harness MATCHes (0xF1DB0, 0xCE080, 0xCE140, 0xC5B20, 0xECB60), all 5 also match in the link, 0 lost;
2 improved (0xD6D20 111 -> 8, 0xDB4E0 314 -> 282). Two behaviour bugs fixed.

va | insns | status | attempts (builds) | note
0xF1DB0 | 180 | MATCH (53 -> 0; link 173 -> 0) | ~25 | Release's item loop STOPS at the first item without a sprite (0xF1E31 je 0xF1E99). Behaviour fix. FreeRootInline copy of FeFreeRootSprite for the link.
0xCE080 | 74 | MATCH (53 -> 0; link 0) | 34 | the arms only set m_page.index; ONE Func_CF0D0(true, m_page) at the end
0xCE140 | 75 | MATCH (34 -> 0; link 0) | 34 | the same
0xC5B20 | 689 | MATCH (109 -> 0; link 143 -> matches, raw score 8 = unresolved data) | 1 | the fade of the nine sprites belongs inside `if (!BLK[8])` (0xC656D jne 0xC667D). Behaviour fix. Two link-only escapes.
0xECB60 | - | MATCH (8 -> 0; link already 0) | harness repair | see "Harness repair"
0xD6D20 | 650 | NONMATCHING 111 -> 8 (link 119 -> 16) | 127 | the known-entry event arm sets `show`, clears it for a zero text, and stands in front of the vehicle arm. Left: two reloads one row off
0xDB4E0 | 867 | NONMATCHING 314 -> 282 (link 357 -> 337) | ~290 | `tt >= 0.5f` in every arm of both zoom chains. Left: frame 0x54 / 0x74 (result slots)
0xCCC90 | 218 | NONMATCHING 131 (link 148) | ~760 | no form better. Ours holds the zero for byte tests; without the re-open arm's flags pair the zero goes to EDI as in the game
0xEB5E0 | 536 | NONMATCHING 61 (link 61) | ~900 | left: column x loaded before the 1/w store in loops 2/3; pitch kept in its slot in loop 4
0xE5B90 | 473 | NONMATCHING 113 | ~700 | left: recB / id homes, result / t slots, position of case 0x40's fail block (three je to 0xE5FFA). As a member: 113
0xE5570 | 281 | NONMATCHING 115 | ~100 | as a member of CB3PostEventComponent (this on the stack) 113; head forms neutral
0xCF2E0 | 189 | NONMATCHING 133 | ~100 | one shared type / drop-shift tail 279; one by-value CFeIdPair parameter 130 (merge item)
0xCE2B0 | 551 | NONMATCHING 349 | ~180 | cell index written per arm / per store in every combination: none better
0xD8530 | 1190 | NONMATCHING 169 | 82 | left: scratch rotation from 0xD882D; the game copies the region before the count switch (0xD892A)
0xC4AC0 | 715 | NONMATCHING 82 | 134 | text[i]'s second read through helpers / an index copy: neutral
0xB5D80 | 945 | NONMATCHING 175 | read only | case 6's `imul i, 0x27E0` stays. escprune's 175 -> 169 (dropping &g_engineDuckTime) not taken: the source has a link escape for it
0xB6F90, 0xE8BC0, 0xDA0B0, 0xE33B0, 0xBDD90, 0xD4080, 0xE84E0, 0xF1410, 0xDC3E0 | - | NONMATCHING, unchanged | read only | diffs read, no named cause found.
   0xE8BC0 link 138 against harness 53: from 0xE8CF0 on the link swaps the homes of 0.4 and the cursor (XMM2 / XMM3); which callee causes it was not determined
0xC6720, 0xD4C80, 0xEAC60, 0xEBE20 and the other item-4 near misses | - | not attempted beyond the masked-diff survey and escprune

New rules
---------
1. The diff masks branch targets for NONMATCHING functions, so a branch to the wrong place is invisible: "only registers
   left" can hide a `break`, a statement outside its `if`, or a wrong arm order. build/agent_j1x/branchmap.py aligns the
   two listings (registers and slots masked) and compares every branch's target through the alignment. It listed 9 widget
   functions. Four of them match now (0xF1DB0, 0xC5B20, 0xCE080, 0xCE140) and two improved (0xD6D20, 0xDB4E0), after up to
   ~2,000 builds of register forms in earlier batches. Run it before climbing registers.
2. Arms that each end in the same short call + return in the game can be ONE call after the if / else chain: VC copies the
   short tail into every arm and shares the arms' constants (0xCE080: 1 in EAX; 0xCE140: 12 in EDX) over the function. The
   sign is a constant loaded once at the top for all arms. A longer tail is not copied (0xCF2E0: 279 against 133).
3. A loop counter kept counting up in its slot (`inc; cmp 9`) where ours counts down can mean a second exit from the loop.
   Look for the `break` before adding folded tests (0xF1DB0; the i7x stand-in `i < 9 ? a : a` is gone).
4. `x = true; if (!v) x = false;` and `if (v) x = true;` lay the arm out differently when x is tested right after the join:
   only the first gives the game's branches in 0xD6D20 (152 against 8, same arm order).
5. A widget that frees its root in the game's own code needs a TU-local copy that takes `block` before `list`
   (0xF1DB0: list first 24, block first 0).

Branch leads outside my files (branchmap.py, tree-wide, no compile; list in build/agent_j1x/branchmap_all.txt)
-------------------------------------------------------------------------------------------------------------
Unverified leads from an alignment heuristic: read each before acting (game target / our target).
0x16D420 AIAddSweptBox; 0x176290 UpdateCurrentSegment 1763DA je 176401 / 176504; 0x161DE0 KfsLoadStep (score 14) 161FA7
je 161FD8 / 161FAD; 0x1CC910 StartVoice (17) 1CCAB5; 0x6D4C0 C_vt_003AC1E4::OnMessage (79) 6D766, 6D885 jmp 6D8BF / 6D891;
0x5FD30 SetupOnlineRace (18) 5FE48 jmp 5FE06 / 5FEB5; 0x57FA0 ShowBarEntry 580DF; 0x58F80 592F8 jmp 59326 / 593C2;
0x118410 UpdatePlayerControls 118888 jbe 118986 / 11889A; 0x11AEF0 11BAD4 je 11BBB5 / 11BBCD; 0x11C7C0 11D33E;
0x195DD0 DetectNormalNearMiss; 0xF31E0 DrawGlobe; EA: 0x212B00, 0x21CB70, 0x21CCF0, 0x21F630, 0x225FD0, 0x21B860, 0x2190E0,
0x219F10, 0x213280, 0x2141D0, 0x2142B0. Some of these files were being edited by other agents when the list was made.

Harness repair (widgets_007)
----------------------------
New case files: widgets_007.r2d5.cpp (real render2d_005), .r2d6.cpp (real render2d_006), .texdict.cpp (CTexDict::Find,
track_006), .splitbar.cpp (render_026). The matching stand-ins are gone from .drv, .setup, .eb5e0 and .febar.inc. With them
no score changed; then g_feArrowsEnabled out of g_ecbEscape (the link does not export it) gave 0xECB60. 0xEAC60 (1) and
0xEBE20 (31) did not move.
escprune over 24 widget TUs: 0xECB60's GAIN was the only one; the only BETTER row was the 0xB5D80 one above.

Behaviour bugs fixed
--------------------
- 0xF1DB0 CB3VSelectComponent::Release: went on past an item without a sprite and freed later ones; the game stops there.
- 0xC5B20 CB3GlobeComponent::Func_C5B20: set all nine strip sprites invisible on every call; the game does it only when the
  last sprite was just built.

Merge items
-----------
- tools/: take build/agent_j1x/branchmap.py as a tool (it imports w.py's norm() from the same folder; needs a test).
- include/frontend/C_vt_003AB5A8.h: Func_CF2E0's parameter is probably one by-value CFeIdPair (0xCF2E0 133 -> 130); about 21
  source call sites and 12 harness stand-ins.
- include/frontend/C_vt_003AB500.h: 0xE5570 as a member of CB3PostEventComponent (115 -> 113); optional.
- FreeRootInline / FeFreeNodeInline: the same body now sits in C_vt_003AB558.cpp and C_vt_003AB4C8.cpp (other widget TUs have
  similar ones): one shared helper would do.
Split corrections: none. symbols.csv rows: none.

Unsafe forms: none added; one removed (0xF1DB0's folded `i < 9 ?` test). WEB_SUBST lines changed: none
(websubst_check: 16 replacements, 0 bad). Link-only escape added: g_linkEscapeGlobe (g_feTexture4645C8, g_feTexture464504) in
C_vt_003AB530.cpp; both are words of g_carSlots, whose address the game takes.

Link (2 relinks of build/ltcgfull_i8, my four source TUs replaced; output deleted)
--------------------------------------------------------------------------------
j1x_b: 3906 -> 3911, 0 lost. Gained 0xC5B20, 0xCE080, 0xCE140, 0xF1DB0, and 0xCD7F0, which is i8x's match (newer than the
snapshot), so 4 are mine. j1x_a, before FreeRootInline and the globe escapes: 0xF1DB0 124, 0xC5B20 36.

Checks
------
progress.py --force --no-map + tuscore --cmp against the start of the batch: C_vt_003AB4D0 35/45, C_vt_003AB500 55/61,
C_vt_003AB530 4/5, C_vt_003AB558 7/8, C_vt_003AB5A8 28/30, widgets_007 14/17; 0 lost in each. switchcheck (widgets) all SAME;
constset 0 rows; argroles 122 paired sites, 0 rows; annbind printed no rows; storec: one row, 0xCE2B0 `FIELD? +0x0` 29.0
against 4.0 / 9.0 (the column metric's extent and offset stores go through different bases there; I did not trace it).
gate.py not run (it uses git).
No driver outside widgets_007 includes a changed harness file.

Files changed
-------------
src/frontend/widgets/: C_vt_003AB4D0.cpp, C_vt_003AB530.cpp, C_vt_003AB558.cpp, C_vt_003AB5A8.cpp; notes only:
C_vt_003AB500.cpp, widgets_007.cpp
harness/frontend/widgets/: widgets_007.drv.cpp, .setup.cpp, .eb5e0.cpp, .febar.inc; new widgets_007.r2d5.cpp, .r2d6.cpp,
.texdict.cpp, .splitbar.cpp
include/frontend/C_vt_003AB500.h and C_vt_003AB5A8.h: I added declarations for tests and removed them again, so no change is
meant to remain. Not compared with HEAD (no git): check that their diff is empty before staging.
