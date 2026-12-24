g4 (Opus): wrong escapes in the harness and the whole-program link (worktree wave-i, nothing committed). STATUS: finished.
Harness: no new MATCH, 0 lost; one better by a merge item (0xEDDC0 46 -> 44). Link: 0x183140 and 0x184BE0 gained, 0x1A6070 lost (needs merge
items 1 and 2). Main finding: apart from g_breakerRandScale no wrong escape is left that holds an open function back.

GAINED / BETTER
va | before -> after | where | note
0x183140 | 6 -> 0 | link (harness MATCH since m22p) | merge items 1 + 2, relinks g4_3, g4_4, g4_5
0x184BE0 | 6 -> 0 | link (harness MATCH since m22p) | the same
0x17E8A0 | 18 -> 0 | link | m22p's g_fxListNext row, now also with the final corona.cpp
0x1A6070 | 0 -> 2 | link: LOST by merge items 1 + 2 | harness stays 0. See "OPEN"
0x121560 | 0 -> 0 | harness; link 2 -> 0 against merge items without the new form | the source no longer needs the escape
0xEDDC0 | 46 -> 44 | harness | merge item 3
0x186030 | 0 | link | m22p's order (Q2 before V0) holds in all five relinks

MERGE ITEMS (not my folders, nothing applied)
Items 1 and 2 belong together with the new row in config/data_noescape.csv (applied, neutral alone: relink g4_1). Item 1 without item 2 does nothing.

1. TU audio/audio_014 (m14s). File src/audio/audio_014.cpp, lines 32-33. Harness scores: no function changes with or without the escape.
   OLD (delete both lines):
// Link-only escape (p572, esc229 linkctx.py kind 2): five harnesses escape it. /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeBreakerRand[] = { &g_breakerRandScale };
   NEW: nothing.

2. TU traffic/traffic_001 (m14s). File src/traffic/traffic_001.cpp. Harness: 0x121560 0 -> 0, every other function unchanged, with g_breakerRandScale
   escaped or not and at 8 symbol pads.
   a) lines 319-320
   OLD:
// i4v: the random scale read by value (as a getter would): CGearbox::Step 2 -> MATCH in the harness.
template <class T> static __forceinline T ReadValue(const T &v) { return v; }
   NEW:
// g4: the generator step with a read back from the object (0x121560: 0; r.Int() 2). No reference to g_breakerRandScale: one
// `const T &` read of a global escapes it for the whole program (it cost 0x183140 and 0x184BE0 in the link).
static __forceinline float RandStep(CRandom *r)
{
    r->a = (r->a << 16) + (r->a >> 16);
    r->a += r->b;
    r->b += r->a;
    return (float)(unsigned)r->a * g_breakerRandScale;
}
   b) lines 466, 481, 512 (three times, other indentation)
   OLD: float r = (float)rng.Int() * ReadValue(g_breakerRandScale);
   NEW: float r = RandStep(&rng);
   c) the annotation note at 0x121560: "the random scale through ReadValue" -> "g4: RandStep".

3. TU frontend/widgets/widgets_011 (m22w). File harness/frontend/widgets/widgets_011.drv.cpp, lines 23-24. 0xEDDC0 46 -> 44 (its only function).
   OLD:
// esc567 (tools/escprune.py): &g_textBank no longer escaped: 0xEDDC0 825 -> 820, no MATCH lost.
void *volatile g_edEscape[] = { &g_feTexDict.m_textureId, &g_hudTextures };
   NEW:
// g4: &g_textBank escaped again (46 -> 44; esc567 had dropped it at 825 -> 820): it lies in an object whose address the image takes.
void *volatile g_edEscape[] = { &g_feTexDict.m_textureId, &g_hudTextures, &g_textBank };

4. Optional, no score changes in any of these TUs: drop `&g_breakerRandScale` from the escape arrays of harness/audio/audio_020.drv.cpp:30,
   fx/C_vt_003B122C.drv.cpp:35, vehicle/C_vt_003B1108.drv.cpp:127, vehicle/crashprops.drv.cpp:49, vehicle/playercarrumble.crashobj.cpp:18,
   vehicle/surfaces.p525.cpp:35, world/world_001.drv.cpp:22. (m22p's merge item 3, now tested: neutral.)

RELINKS on ltcgfull_i18 (folder unchanged), 5 of 5 used. `matched` counts of relink.py are too high: scratch copies are scored as extra files. Gained / lost:
g4_1 | corona and physics_002 fresh, g_breakerRandScale + g_fxListNext not exported, audio_014 without its array | +0x17E8A0 | 0 lost
     (183140 / 184BE0 still 6: traffic_001's ReadValue(const T &) still took the address)
g4_2 | g4_1 + traffic_001 fresh, g_effectTarget and g_fe_571A54 not escaped | +0x17E8A0 | -0x1AABD0 (reads g_effectTarget: that array stays),
     -0x11BE50 (playercarrumble's old object against traffic_001's newer CGearbox::Step prototype). g_fe_571A54: neutral, left alone
g4_3 | g4_1 + traffic_001 without ReadValue, playercarrumble fresh | +0x17E8A0 +0x183140 +0x184BE0 +0x11AEF0 | -0x121560 (2) -0x1A6070 (2)
g4_4 | g4_3 with item 2's RandStep, trafficmodels fresh with a RandStep too | + the four above +0x19F560 | -0x1A6070 (2)
g4_5 | the csv row + items 1 and 2 as written above, trafficmodels fresh as in the tree, and 156 more exports dropped: every exported global the image
     does not take that no harness of a reader escapes | the same five as g4_4 | -0x1A6070 (2)
     So those 156 are neutral: no rows added (list: build/agent_g4/deny.txt, CLEAN, without g_profileCompletion / TrackA / TrackB).
0x11AEF0 and 0x19F560 come from the fresh sources (i18 is older), not from an escape.

OPEN: 0x1A6070 RunLink, link 2 (the two reloads at the loop bottom, instruction 123: the game loads lo [esp+20] then hi [esp+2c], ours the reverse). Its harness gives 0 whether the scale is
escaped or not. Sublinks reproduce it: trafficmodels + world, traffic, assets, vehicle, render/C_vt_003AB368 = 0, + game/gameobj.obj = 2, at 7
symbol pads. What gameobj adds was not found. Forms tried there: 8, best 2 (RandStep at either or both sites, hi first 22, fhi later, swapped compare).
Quick loop: python build/agent_g4/sv.py build/agent_g4/s13.py g4_4 0x1A6070 world__,render__c_vt_003ab368,traffic__,assets__,vehicle__,game__gameobj VARIANT

TABLE: TU | entry | taken? | effect of dropping it (every open TU; full rows in build/agent_g4/open.log, open2.log, res.jsonl)
Run 1: every `no` / `no?` entry of the open TUs, alone and all together. Run 2: every entry an open function reads, whatever its class.
No GAIN and no BETTER row in either run. Entries whose removal costs something, though the image shows no address taken (they stay):
C_vt_003AD188 g_sfxScaleD no? 0x13EA20 0 -> 6 | vehicleaudio g_skidCfg no? 0x13B480 252 | C_vt_003ABEE4 g_44D14C g_numCarsUnlocked g_numGoalsDoneB g_44D168
g_44D1C0 g_goalExtraCount 0x7C210 6 each | C_vt_003AB500 g_44D14C 0xE7640 2 | C_vt_003AB538 g_44D1BC 0xD2020 30 -> 32 (now a MATCH: 0 -> 2) |
C_vt_003AB5C8 g_hudFontTextDraw 0xD3060 6 -> 14 | gameobj g_valueDB 0x15A60 2 (not with the others dropped too) | corona g_trailRng 0x17E8A0 7 |
profile_001 nine profile-block globals, 5 to 81 | radialblur g_blurTabB 0x30150 8, g_blurTune 0x2EF90 22 -> 138 | render_004 g_effectVB 0x32580 35 |
render_006 g_2dBoundTexture 0x33740 9, g_rwXbStageTexture1 7 (written by RenderWare)
All other `no` / `no?` entries: SAME, alone and together. They are harmless and were left.
Reverse (escape what the image takes and the harness does not, per TU all together, then alone): 1 BETTER (merge item 3), 18 TUs WORSE, the rest SAME.
g_breakerRandScale in 14 TUs that read it, both states: no function differs except 0x183140, 0x184BE0, 0x186030 (corona) and 0x121560.

RULES
a. (0x183140, 0x184BE0, link; proved in the harness) A global escapes for the WHOLE PROGRAM as soon as one function anywhere reads it through an inlined
   `const T &` helper (ReadValue(g_x), a by-reference inline), although no instruction shows it. In corona's harness an unrelated exported
   function with such a read took 0x184BE0, 0x183140, 0x186030 from 0 to 6; the same function without the reference changed nothing. So never read a
   global through a reference to win a match in one TU: it moves other files in the link. tools/srctaken.py lists every such place.
b. The reverse of rule 179: "the image takes no address" is not proof that the game's global does not escape. The game's own inlined references
   leave no trace. Not-taken entries with a cost when dropped are common (list above). Measure; use the image only to choose what to measure.
c. A reload pair in exchanged order can depend on the escape of one global the function reads. It did not depend on the symbol pad
   (32 pads for corona, 8 for 0x121560, 16 for 0x1A6070): check with build/agent_g4/pad.py before calling such a function a flipper.
d. (0x121560) When a function matches only with a global escaped, look for a form that matches in both states: here the generator step written on a
   pointer, with `a` read back from the object after `b += a`, instead of Int()'s return value. About 40 other forms gave 2 or worse (over the 15-build guide, as scratch builds of a few seconds). The same rewrite at
   the 27 sites of corona, physics_002 and surfaces changes nothing.
e. A 25-second sublink of a relink's objects (build/agent_g4/sub.py) reproduces link-only differences and finds the object that causes them.

TOOLS (new)
tools/esctaken.py (+ test): the table of all escape lists -> build/reports/esctaken.tsv (4163 rows). `--va 0x..` lists every reference to an address.
   Harness entries: yes 1409, member 1135, unknown 241, no 197, no? 113, func 110. Built on escapeaudit.py's evidence; it also decodes references in
   code outside the known functions, which escapeaudit counts as taken (g_textBank, g_font and about 45 more names changed class).
tools/srctaken.py (+ test): globals whose address our source takes and the image does not -> build/reports/srctaken.tsv (46 globals, ~1 min, no link). Most rows
   are class objects (CVec2, CVec4, CRandom) read by inlined members, where the game probably has the same reference; g_breakerRandScale was the
   scalar that mattered. The others were not tested.
Scratch, reusable: build/agent_g4/prune.py, add.py, t.py, pad.py, r.py (relink with exports dropped), sub.py, sv.py, vote.py.

NOT CHECKED
- Escape entries inside harness HEADERS (counted in the table, not pruned), and TUs without an open function. Entries with no known address (`unknown`) were not dropped.
- Verdicts `no?` have a guessed extent, `member` rests on size evidence that can be wrong. The profile block 0x44D1xx shows as `no` though esc641 found it inside a taken object.
- Items 1 and 2 together with the trees other agents are changing now; no full ltcgfull run.
- With several sites open the runs saw other agents' edits as they were at that moment (src/world, src/frontend, src/audio, src/game changed during the batch).
- escprune.py itself was not used: prune.py does the same through its functions and never writes build/reports/escprune.tsv.
CHECKS: gate.py g4 0 errors 0 warnings; tests of both tools pass. No src or harness file changed, so there is nothing to compare with tuscore.
A Link.Exe of another agent (6 MB, a harness link) was running when g4_5 started; my own prune and add runs were never active during a relink.
But escape sublinks and srctaken's compiles ran beside other agents' links, and srctaken's compile ran while g4_2 was being scored.

BEHAVIOUR: none changed. SPLIT CORRECTIONS: none. SYMBOLS: none.
FILES CHANGED: config/data_noescape.csv (1 row), tools/esctaken.py, tools/test_esctaken.py, tools/srctaken.py, tools/test_srctaken.py.
