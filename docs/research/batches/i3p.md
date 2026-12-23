i3p (Opus): physics, camera, HUD, game, 2D (after i2p). STATUS: finished
2 new MATCH, 3 improved, 0 lost in the harness; 7 functions worked with builds, 15 only read, the rest untouched.

va | size | status (harness old -> new) | attempts | note
0x1C4A60 | - | MATCH (141 -> 0) | ~350 | rule A: the sprite's grid pointer reached on two paths
0x132950 | - | MATCH (25 -> 0) | ~46,000 orders (micro harness) | rule B: order of the constant stores
0x54700 | - | NONMATCHING 171 -> 13 | ~650 | rule C: the flag is tested again after the first if; left: `row`'s stack slot (game [esp+0x10], ours the hole at [esp+0x20])
0x1834E0 | - | NONMATCHING 120 -> 99 | ~2,200 | rule D: the unread r.y^4; left: pos in ESI (ours start), rC's store order. CONV_EXPOSE(start) gives another -13 but earlier waves showed it costs the callers 0x184590 / 0x185360; not kept
0x5F0A0 | - | NONMATCHING 69 -> 58 | ~1,900 | i not exposed, colour compared first. OPEN: the game tests the car (lo, hi) BEFORE the colour, our order is the reverse; the game's order scores 119 (101 with uses exposed)
0x4F020 | - | NONMATCHING 8 | 70 | 7 with a named reference for m_label; not kept
0x15C130 | - | NONMATCHING 210 | several hundred climbed (15 min; the exact count was not printed, the climb was stopped) | no gain: mode toggle as switch / helper, quat pointer named, FromMatrix, pitchIn forms, strafe / turn forms
not-attempted (diff and notes read, no builds): 0x57FA0, 0x55150, 0x4E450, 0x1634A0, 0x56300, 0x56DB0, 0x19A10, 0x50A70, 0x5DFD0, 0x59D20, 0x5FD30, 0x161DE0, 0x12FEE0, 0x12E4D0, 0x1C59A0
not-attempted (diff saved only, not studied): 0x15F5E0, 0x57040, 0x58F80, 0x12D640, 0x5B670; not opened: 0x1C8510, 0x1B24A0
not-attempted 0x15F10: known merge item (g_profile and the record at 0x44CB20 as one object, 51 files)
0x1C6850: Alloc's (layer, parent) order tested again for the HUD callers: only 0x59D20 gains (18 -> 13), 0x585B0 and 0x50790 lose their MATCH; (parent, layer) stays

New rules
A. The game re-reads a pointer field with no store or call in between, ours shares the load: the source reaches the
   field on two access paths, for example a reference to the field (`T *&grid = spr->grid;`) in most places and the
   field itself in the others. VC does not share loads between the two. The re-read positions in the game's code say
   which accesses belong to which path. 0x1C4A60: 141 with one path everywhere, 8 with two paths, MATCH with one
   shared `r, c` pair as well. One case so far.
   Leads: build/agent_i3p/rereads.tsv (from build/agent_i3p/rereads.py, ptrcopy.py's loop with another finder): 26
   rows in 20 NONMATCHING functions. 0x4A740 has six rows, 0x178E10 two (+0x34b, +0x47a: [ebx+0x154]); also 0xC4AC0,
   0xCE140, 0xD4C80, 0xDC3E0, 0x1A2B20. A row is a lead only: labels inside the block are not checked.
B. Initialisers of many constants (0x132950): the store order is the assignment order. Anneal over it with ~90 bodies in one
   translation unit (~50 orders/s). Two equal constants can stay exchanged at the end: swap them by hand.
C. An arm placed far from its test while all registers agree: the first `if` only sets a flag and a second one tests
   it; VC threads the jumps (0x54700: `if (!flagB)` first, side arm first).
D. A float the game computes and stores but never reads is a local that escaped in the original (0x1834E0). One case,
   not a MATCH.
E. When a TU is cut down for a climb, keep the target's callers, or its parameter homes change (0x1834E0: 120 with,
   181 without).

Whole-program relink on build/ltcgfull_i1 (relink i3p, five changed files): 3,814 -> 3,816.
Gained 0x132950, 0x1C4A60 and 0x1807C0 (corona; already a MATCH in the harness, not a change of this batch's making).
"Lost" 0xFF650 (net/C_vt_003AC6E8): the scorer finds no symbol for it, its signature changed after the snapshot was
taken (same row in i2b, i2p, i2v, i2w, i3a, i3v, i3x). 0x54700 13, 0x1834E0 99, 0x5F0A0 59 in the link.

Behaviour: none found. 0x54700, 0x5F0A0, 0x132950, 0x1C4A60 keep the same fields, values and results by reading.
Forms to know about:
- 0x1834E0 keeps a computation nobody reads (`fade`), because the game's code has it; it is kept alive by the
  existing CONV_EXPOSE macro, which is empty outside the matching build, so other compilers drop it.
- No uninitialised reads, masks or new volatile.
Checks on the changed functions: constset 0 rows, switchcheck SAME, argroles no crossed arguments, annbind clean, websubst 16 / 0 bad,
gate 0 errors / 0 warnings, tuscore --cmp 0 lost in the five TUs.

Process note: for about 14 minutes up to three of my 0x15C130 climbers ran at once (more than the 2 allowed compile
jobs): my process filter looked for python.exe, the processes are python3.12.exe. They were stopped by PID.

Merge items: none required. Optional: rereads.py as a tool in tools/.
Split corrections: none. New symbols: none.
Files changed: src/physics/physics_004.cpp, src/physics/corona.cpp, src/hud/strikeout.cpp, src/game/eventrecords.cpp,
src/cg1/render2d/render2d_005.cpp
