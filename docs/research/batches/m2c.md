m2c (Opus escalation, wave i): HUD, menu screens, camera, 2D rendering, network. STATUS: complete

4 matched, 29 attempted, 29 assigned. Nothing lost. No score improved without a match.

va | status | before -> now | builds | note
0x00159240 | MATCH | 8 -> 0 | 17 | rule 24 with the byte offset in a local outside the equal arms
0x00159E80 | MATCH | 2 -> 0 | 25 | idx read into a local (volatile read) before the matrix copy; stores c8, d0, c4 in the game's order
0x001C2D90 | MATCH | 9 -> 0 | 15 | a volatile read of the left factor (scale2.x) of one product inside CVec2(..)
0x0008C920 | MATCH | 68 -> 0 | ~45 | item 4. NOT free of volatile, but a full match: l1s's two reads (third loop's count and index) + the four screen stores; all six needed
0x00015F10 | NONMATCHING | 34 | ~65 | item 1 refuted, see below
0x000828F0 | NONMATCHING | 2 | 10 | SetCurrentScreen forms, equal arms, volatile stores: all 2
0x0004E450 | NONMATCHING | 35 | ~25 | volatile size.x in at.x 33, plus equal arms on MeasureFontAdvance's font 29; not kept (no match)
0x0005DFD0 | NONMATCHING | 34 | 12 | 34-302
0x0008BFF0 | NONMATCHING | 33 | 16 | 33-82
0x0005DD40 | NONMATCHING | 31 | 13 | 31-104
0x000837F0 | NONMATCHING | 48 | 10 | store places and local order 48-105; volatile / equal arms on the cell stores 1136 (stop the unrolling)
0x0005C380 | NONMATCHING | 124 | ~27 | l3c's lead form still 145 (ED 2, frame as the game); the stack slots of the four origins did not move
0x00085F70 | NONMATCHING | 17 | 12 | 17-33
0x00050F60 | NONMATCHING | 17 | 30 | k = fadeIn ? 1-t : t 12, with rule 27's dead store 22-30
0x00080BD0 | NONMATCHING | 16 | ~45 | 0x55927F + phase stores volatile + m_active or m_0B volatile 6 (one row: shl ecx,4); not kept
0x001C1060 | NONMATCHING | 15 | 11 | volatile / equal arms on the *next stores 15; `next` itself volatile 124 and loses 0x1C28E0
0x001C2790 | NONMATCHING | 19 | 20 | 19-59
0x0007C060 | NONMATCHING | 15 | 10 | 15-23
0x000FBF50 | NONMATCHING | 15 | 24 | messages 0 and 1 written out, ten volatile stores 6, seq before flags 2; not kept (no match)
0x00054700 | NONMATCHING | 13 | 12 | 13-97
0x00054D90 | NONMATCHING | 8 | 9 | 8-80
0x00082010 | NONMATCHING | 8 | 12 | 8-91
0x001C1CB0 | NONMATCHING | 8 | 12 | 8-106
0x0004FCA0 | NONMATCHING | 7 | 12 | 7-36
0x00056300 | NONMATCHING | 6 | 11 | 6-80
0x00102610 | NONMATCHING | 6 | 12 | 6-117
0x00056DB0 | NONMATCHING | 3 | 9 | 3-100
0x00019A10 | NONMATCHING | 2 | 9 | 2-13
0x00103150 | NONMATCHING | 2 | 31 | v[5] / tag stored in both arms: 17 at best (an extra mov ecx,esi)
Over the 40-build limit: 0x15F10 (~65), 0x80BD0 (~45), 0x8C920 (~45, falling).

ITEM 1 (0x15F10): THE MERGE ITEM IS WRONG, DROP IT
h7d's scratch score 0 came from the driver, not from the C++. harness/game/gameobj.init.cpp defines g_profileBuf44CB20 with
0x400 bytes, so the store at +0x49C was past its end. With 0x49C, 0x4A0 or 0x800 bytes the same form scores 34, and so does a
real struct { record; current; } with g_profile as a macro on its member. The other 52 functions of the TU did not change.
The other TUs that name g_profile were not scored, because there was no gain to keep. No header was changed.
Cause of the last row: VC puts EBX in the store unless a basic-block border lies between the ResetProfile call and the store.
A dead `case 0x40:` label there scores 1 (only the switch range differs, and the game has no such case, so it is not usable);
an `if` on the call's result 14. do/while, one-pass for, goto, inner switch, equal ifs, helpers, `__asm {}`, volatile: 34.

RULES (each seen in one function in this batch, so leads, not settled)
1. Equal-arm ternary for an address: compute the byte offset in a local first, then `c ? base + off : base + off`. This keeps
   `lea reg,[eax+g]` (0x159240: 0; with the product inside the arms 20).
2. A volatile read of only the left factor of one product fixes its load order; inside `CVec2(a * b, c * d)` it leaves the
   other component alone (0x1C2D90: 0; component stores 105, ternaries 9-25).
3. For three register copies whose load is hoisted into a block copy: read that value into a new local before the copy with a
   volatile read, then write the stores in the game's order (0x159E80: 0; volatile stores in the game's order 4-11).
4. SetCurrentScreen's stores spread among other stores: write the four stores out, all volatile (0x8C920). In 0x828F0 and
   0x80BD0 this does not finish the function.
5. Before you trust a scratch match that stores through a driver buffer, check that the buffer is large enough (0x15F10).

VOLATILE KEPT (matching only, defined C++, same values on a port): 0x159E80 one read, 0x1C2D90 one read, 0x8C920 two reads and
four stores. 0x159240 has a ternary with equal arms. None needs a port guard.

BEHAVIOUR DIFFERENCES: none found in the four matched functions. The NONMATCHING ones were not checked again.

CHECKS
- progress.py --force on the 9 changed TUs; tuscore --cmp against the scores saved before the first edit: 4 gained, 0 lost, no
  other score changed.
- render2d_005.cpp is also included by the drivers of 8 other TUs: 0 lost. radialblur shows 0x31AB0 21 -> 0 there; that is
  l3b's earlier match (the saved scores came from a build older than it), not a result of this batch.
- branchmap --slack 0 --matches, switchcheck, constset, argroles on the four matches: no rows. annbind: clean.
- One relink on build/ltcgfull_i13 (build/relink/m2c_a): 4001 -> 4004, the four matches gained, 1 listed as lost: 0x19F1C0
  (world/trafficmodels). That is not a real loss: its code scores 0 in both links (dllcmp --game --mask). Another agent
  changed Advance's signature (int -> bool, bool) in the shared tree, so the new annotation's name is not in the old snapshot.

FILES CHANGED
src/camera/camera_008.cpp, src/camera/C_vt_003A93D0.cpp, src/cg1/render2d/render2d_005.cpp,
src/frontend/screens/C_vt_003ABF1C.cpp (code and note);
src/game/gameobj.cpp, src/hud/C_vt_003AB32C.cpp, src/hud/C_vt_003AB374.cpp, src/frontend/screens/C_vt_003ABFB4.cpp,
src/net/net_010.cpp (note only).

MERGE ITEMS: drop the g_profile / 0x44CB20 item (m1c, h7d). No new ones.
SPLIT CORRECTIONS: none. SYMBOLS: none.
