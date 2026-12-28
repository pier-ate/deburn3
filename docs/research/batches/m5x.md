m5x (Opus escalation): menu widgets, src/frontend/widgets, worktree wave-i

RESULT: 0 new MATCH, 0 lost in the harness. Two functions closer, plain C++: 0xDB4E0 223 -> 99, 0xC6720 109 -> 87.
Every build is logged in build/agent_m5x/builds.tsv (specs in build/agent_m5x/s/); the counts below come from it.
LIMIT BROKEN: 0xDB4E0 has 84 builds, over the hard limit of 60. It was falling (223 -> 179 -> 171 -> 101 -> 99) and I
counted only afterwards. All others are at or under 60.

va | score before -> now | status | builds | note
0xDB4E0 | 223 -> 99 | NONMATCHING | 84 | rules A and B below; frame 0x74 as in the game, 864 of 867 instructions. APPLIED
0xC6720 | 109 -> 87 | NONMATCHING | 52 | TurnBlend: back arm all right, forward arm reads the old yaw once; state 7's m_60 store through a pointer. APPLIED (by masked rows the forward arm is not closer: 35 against 28)
0xBBB90 | 9 | NONMATCHING | 46 | this IS the only open function of C_vt_003AB560.cpp ("the clock widget"). Three forms at 2 (`i - (i ? m_scroll : m_scroll)` with the name ternary), none lower; m_scroll in EAX / EDX, game ESI
0xEFF90 | 5 | NONMATCHING | 54 | 5-186; `i != (box ? keep : keep)` 6 turns both loads the other way round
0xEAC60 | - | m4v's | 26 | stopped on the coordinator's word; my best was 1, no form of my own at 0
0xED530 | 4 | NONMATCHING | 19 | 4-113
0xD6D20 | 2 | NONMATCHING | 11 | 2-219
0xD3060 | 6 | NONMATCHING | 24 | 6-325
0xC9B00 | 8 | NONMATCHING | 29 | 8-264
0xC07E0 | 12 | NONMATCHING | 16 | 12-36
0xB6F90 | 196 | NONMATCHING | 39 | both branches traced: same behaviour (see BEHAVIOUR); 194 with a volatile font read, not kept
0xC24E0 | 2 | NONMATCHING | 11 | m4v's rules, none below 2
0xC8F10 | 2 | NONMATCHING | 13 | same
0xDDCF0 | 2 | NONMATCHING | 12 | same
0xD8530 | 40 | NONMATCHING | 33 | volatile read of m_layers in PickAllocAtOffset 34, not kept
0xEB5E0 | 43 | NONMATCHING | 34 | m1x's volatile pitch 12, nothing below it: x read before the 1/w store by volatile, by value, by pointer, by its own local, globals escaped in the driver, one helper per loop: 12-342
0xE5B90 | 60 | NONMATCHING | 50 | see NOTES
0xCCC90 | 131 | NONMATCHING | 10 | zero in EBX for the game's EDI. Volatile on all four byte uses still gives `bl` (131): volatile does not take a constant 0 out of its register
0xE84E0 | 49 | NONMATCHING | 28 | dt read from its slot (volatile) at the first add 69; no form below 49
0xC4AC0 | 58 | NONMATCHING | 10 | volatile reads of text[i] 53 (known), the reference form (rule 63) 61-70
0xDF960 | 6 | NONMATCHING | 5 | BLOCK_BORDER before the call 28, equal arms 6 / 28
0xE0250 | 11 | NONMATCHING | 8 | equal arms on value or address 11, BLOCK_BORDER 17
0xBCBA0 | 14 | NONMATCHING | 8 | BLOCK_BORDER round the id store 46 / 52
0xE5570 | 16 | NONMATCHING | 9 | chained / shared `shown` 16, pointer or reference to the total 53
0xF1410 | 30 | NONMATCHING | 8 | BLOCK_BORDER at four places: no row moves
Diff read only, nothing built: 0xCBE40 6, 0xCC080 8, 0xEF600 11, 0xC1BD0 17, 0xB53F0 33, 0xEBE20 31.
Not attempted: 0xCA8F0, 0xBEC10, 0xE8BC0, 0xC9460, 0xE7A70, 0xD2020, 0xBDD90, 0xEDDC0, 0xD4C80, 0xCF2E0, 0xCE2B0.

RULES
A. A chain of arms that sets a struct from by-value calls, frame too small by 8 bytes per call (extends rule 58): write the
   chain as ONE conditional expression that assigns the variable in each arm, and hand it straight to an unused `const T &`
   parameter of an inlined helper that covers the rest of the block:
       Rest(w, sc, t < a ? (sc = CVec2(1, 1)) : t < b ? (sc = Lerp(..)) : (LastArm(sc), sc));
   The temporaries of the whole expression live until the helper ends, so each call result gets a slot of its own; code and
   block layout stay the same. The same expression as a plain statement or as an operand of the next one changes nothing (223).
   0xDB4E0: second chain 223 -> 179, first chain too 171. The evidence is this one function; not tried on another.
B. A size computed for one arm is a local of that arm, not the function-level one: 171 -> 102 (0xDB4E0), 69 slot rows gone.
C. BLOCK_BORDER (rule 70): no gain in the 4 functions tried here (0xDF960, 0xE0250, 0xBCBA0 worse, 0xF1410 unmoved).

NOTES
0xDB4E0, what is left: SatNavArrive's box and two temporaries exchange slots (box shared with the zoom-in 99, own box 101);
the event page's two zero points are stored in the other order; `g_junctionMarkerPos.x == x` copies x first in the game (0xDB641);
two loop pads that follow the size.
0xE5B90: the slot rows are explained: with the first 0x100 arm storing the tag by index and leaving through `break` all slots
are right (64, one instruction more); with `return` there VC merges the two arms (97). The scratch rotation in 0x40's arm stays.
0xB6F90: the game has frame 0xC4 against our 0xB4, the text buffer above all vectors.

BEHAVIOUR
0xB6F90 0xB72C1 (jmp B72CB / ours past it): the end of bit 0x40's t < 1 arm. The game jumps to the shared `col1.w =` store, ours has
its own copy of the store and jumps behind it. Same values. 0xB77A5 (je B7641): the glyph search reaching the last glyph; ours goes
through a reload of g_font first, then to the same loop head. No behaviour difference in either.
0xDB4E0, 0xC6720: branchmap --slack 0, fieldcheck, constset, argroles, switchcheck: no row.

CHECKS
tuscore --cmp on both TUs against the start: 2 better, 0 gained, 0 lost. annbind: no hit. gate.py m5x: 0 errors, 0 warnings (run
before this text was complete).
Link: build/relink/m5x (one relink, against ltcgfull_i15): 4031 -> 4030. Gained 0xDAED0, which is m4x's match, not mine (m4x
gained it in its own link). Lost 0x458C0 (naming artefact) and 0x1B64E0, both on the list of functions that flip without cause; I
did not trace them. I ran no null relink.

FILES: src/frontend/widgets/C_vt_003AB4D0.cpp, src/frontend/widgets/C_vt_003AB530.cpp
Splits: none. Symbols: none. Merge items: none.
