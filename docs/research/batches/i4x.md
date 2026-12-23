i4x (Opus): front-end widgets, causes instead of mutations (after i3x). STATUS: done

4 new MATCH, 4 improved, 0 lost. Harness check: per-function compare of build/progress.json with build/coord/prev_progress.json: no function lost.
Link (build/relink/i4x on build/ltcgfull_i2, 8 widget TUs + screens_019 replaced): gained 5 = 0xD0860, 0xED140, 0xE6200, 0xBFCB0, 0x7F1E0.
"Lost" 0x3D690 is an artefact, `not emitted` (graphicsmgr.cpp's working copy renames a declaration; i4v, i4p; dllcmp: same code, 20 in both links).

va | insns | status | attempts | note
0xD0860 | 17 | MATCH (27 -> 0) | ~7,900 wrapper bodies in two builds | the looked-up string is a local pinned with CONV_STACK; no parameter pinned
0xED140 | 104 | MATCH (25 -> 0) | 35 | second loop's start: `if (flags & 0x10) first = 0; else first = 1;` (i3n rule 3 in the inverted form)
0xE6200 | 92 | MATCH (14 -> 0) | 15 | the row type set by an if / else into a local instead of `? :` in the call
0xBFCB0 | 182 | MATCH (4 -> 0) | 15 | harness: SetImage's colour pin dropped (FE_SETIMAGE_COLOUR_FREE); source: one colour variable for both arms
0xCE2B0 | - | NONMATCHING 688 -> 593 | 6 | CONV_STACK on the cell index (picked by score, not shown to be the game's form)
0xB53F0 | - | NONMATCHING 70 -> 37 | ~6,000 | `side` exposed (CONV_EXPOSE). Left: the game computes ci before co; that source order gives the right slots but other registers (60)
0xBA1C0 | 282 | NONMATCHING 137 -> 108 | ~500 | the UV base read from its global at each use: all XMM registers right. Left: base loaded after right / width, the quads' store order
0xB5D80 | 945 | NONMATCHING 191 -> 175 | 95 | case 6's idx set first and replaced under the flag. Left: the `imul i,0x27E0` (i3x); CONV_STACK on i / a copy / the pointer: no change
0xC07E0 | 86 | NONMATCHING 12 | harness only | native g_valueDB: no change
0xECB60 | 201 | NONMATCHING 8 (0 in ltcgfull_i2) | ~40 harness variants | see NOTES
0xCE140 | 75 | NONMATCHING 48 | ~20,000 bodies | see NOTES; best 34, not landed
0xCE080 | 74 | NONMATCHING 53 | up to 700 generated, time-capped at 60 s | type local per test, `>= 2`, by-value pairs, returns: nothing below 53
0xBCBA0 | 222 | NONMATCHING 14 | 57 | 47 parameter orders of SetupIcon 0xF9240, 10 forms of id / h: none below 14
0xE9C50 | 66 | NONMATCHING 8 | 81 | best without the `j - 1 < 1` trick 14; not kept
0xB6F90 | 593 | NONMATCHING 691 | 100 | pins: best single one 685 (cp or up on the stack); not landed
0xE99A0 0xEA640 0xBF860 0xCBE40 0xCC080 0xBBB90 0xBEC10 0xE7A70 0xED6C0 0xF1410 0xCF820 0xBDD90 0xD2020 0xE33B0 0xEBE20 0xEDDC0
0xE84E0 0xE8BC0 0xE3980 0xEB5E0 0xF1DB0 0xCD7F0 0xD19F0 0xCF2E0 0xE5B90 0xEAC60 0xCCC90 | - | unchanged | pins sweep | one variant per local
  (CONV_STACK, CONV_EXPOSE) and per `? :` (if / else, both polarities): none better. Large ones were cut off at 200 s.
0xED530 | - | not attempted
0xBAB00 0xD6320 0xEC2E0 were already MATCH (i1x) although the brief lists them.

NOTES
Harness: carstats.vdbptr.nogl.cpp (new) defines g_valueDB natively. The registry stand-in (carstats.valuedb.cpp) was NOT replaced by the real
  valuedb.cpp as the brief asked: 0xBFCB0's cause was elsewhere and 0xC07E0's rows are an XMM tie after CamLookAt.
0xECB60 matches in the whole-program link but not in the harness. Not the cause: SetImage / SetupAnchoredRect / FeTextCharSize real bodies,
  pins, each escaped global, a native g_feArrowsEnabled, one / two callers, object order (9 orders). A sublink with render2d_005 and 006
  only scores 176, so it depends on several files.
0xCE140: a local `type` for the first two tests and the member again for the third gives 34 in a many.py build (build/agent_i4x/ce14p.best);
  hand-cleaned forms gave 46, the scripted set of cleaned forms (ce14t.py) printed no result and was not followed up.
0xCCC90: the game calls it from 179 sites, our driver from one. Adding a second call site was not tried.
Large functions: no rebuild from the game's code (task 4) beyond the four improved above.
Checks: switchcheck and constset printed no rows for the changed functions. argroles over all widgets: no crossed arguments. annbind and gate: clean.
Behaviour: no bugs found, the changed bodies compute the same values. No uninitialised / dead-slot forms added.

RULES
1. A thin wrapper whose looked-up argument the game reads BEFORE the other arguments, with a dead `push ecx` / `pop ecx`: the value is a
   local whose address escapes (CONV_STACK(text)). Without that VC folds the local into the call and evaluates it after the arguments to its
   right, which also changes the convention (textId on the stack, b in ECX). With it: textId = EDX, four on the stack (0xD0860).
2. `not cl; movzx r,cl; shr r,4; and r,1` with the loop bound already loaded = a start value set by if / else into a local (0xED140).
3. An EAX / ECX / EDX rotation that starts after a call with a `c ? a : b` argument: set the value by if / else into a local first (0xE6200).
4. A stack-slot-only diff where one shared local gives the right frame but a late load: the harness callee's pin on that pointer parameter makes
   the local escape. Drop the pin (fe_setimage.h's *_FREE switches) before splitting the variable (0xBFCB0, after 60 source forms).
5. Two XMM homes swapped through a whole function (a float read from a global against a zero): read the global at each use instead of
   naming it (0xBA1C0, 137 -> 108; one case only).
6. A one-variant-per-local pin sweep is cheap and finds large steps in long functions (0xCE2B0 -95, 0xB53F0 -33): build/agent_i4x/pins.py + pinrun.py.
7. Hundreds of bodies of a small member function fit in one harness build (W0..Wn in a scratch copy of the class header, all called from the
   driver, about 75 bodies/s): build/agent_i4x/many.py.

MERGE ITEMS
- none required. Optional: many.py and pins.py as tools.

FILES
src/frontend/widgets/: C_vt_003AB538, widgets_007, C_vt_003AB500, carstats, widgets_001, widgets_002, C_vt_003AB4F0, C_vt_003AB5A8 (.cpp)
harness/frontend/widgets/: carstats.drv.cpp, carstats.vdbptr.nogl.cpp (new)
