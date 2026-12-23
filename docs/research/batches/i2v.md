i2v (Opus): large vehicle, entity and world functions (after i1v, i1c). STATUS: complete (stopped at the tool-call budget)

va | size | status | attempts | note (harness before -> after)
0x1AC430 | 0x8DE | MATCH | ~150 | 940 -> 0, src/debug/entitymgr.cpp; also 0 in the relink (932 before)
0x1AB820 | 0xC07 | NONMATCHING | ~235 | 1266 -> 278, src/debug/entitymgr.cpp; 287 in the relink (1266 before)
0x1ADD60 | - | NONMATCHING | 8 | 110, no gain: index read late 126, bool for vis == 2 189, byte vis 155, spin first 116,
         one i for both loops / CONV_STACK on stream or index 110. src unchanged
0x1C8F70 | - | NONMATCHING | 7 | 8, no gain: GetX..GetW in LightColumn 21-230, alpha = GetW() through the reference 8. src unchanged
0x10A490 | - | NONMATCHING | 14 | 6, no gain: the i1p one-tree sum bound to a const reference 6, copied 26; tmp for *res 110-150,
         r / rt / tmp declaration orders 6, rt in its own block 23. src unchanged
0x19D400 | - | not-attempted | 0 | 26; read only (its note records about 1,500 forms)
0x11C7C0 0x11D460 0x19F560 0x1A4710 0x1C340 0x115130 0x123FD0 0x11AEF0 0x112E70 0x1AE340 0x10DD20 0x18A170 0x116E30 |
         not-attempted | 0 | the budget went to the two entitymgr functions. The i1p sites 0x1121F0, 0x11C7C0, 0x11D460 and
         0x126520 are untried as well

0x1AB820, WHAT IS LEFT
Frame 0xc4 against 0xa4: ours spills rs and keeps hasB in BL; the game keeps rs in EBX, hasB at [esp+0x13] and nd * 10 in ESI.
When the loop's quad returns &rs->m_track->m_nodes[nd] from each exit (build/agent_i2v/c13.py, variants c?m0), rs, hasB and ESI
are as in the game and the frame is 0xb4, but the scratch registers rotate from the clamp on (game movzx edx,[ecx+0xc], ours
ecx) and the score is 336-392. 16 forms of the clamp statement (c14.py) do not turn it. If that rotation is found, start there.

RULES
1. A function written under inline_depth(0) for the sake of a few out-of-line calls: write it at normal depth and put only the
   calls the game makes in one-line `static __forceinline` helpers under inline_depth(0) (0x1AC430 940 -> 536 at once).
   The same helper can be called at one site and expanded at another (a functor type argument: SNormaliseCall / SNormaliseInline).
2. A value the game keeps in a callee-saved register across calls: write the statement that uses it in both arms of the `if`
   (first corner store, last count++): 0x1AC430 350 -> 75.
3. Two ints compared with two adjacent globals, reloaded each pass = one 64-bit id compare (CgsID ==): 0x1AC430.
4. `rs->m_track->field` at each use, no `trk` local: 0x1AC430 35 -> 8.
5. A store the game keeps above a global's load, sunk by ours: escape that global in the driver (&g_localCountA): 8 -> 0.
6. Copy the vectors to __m128 locals before storing them (0x1AB820 511 -> 398); gotos for a shared arm (385 -> 327).
Rules 1-6 rest on one or two functions each, not on three validated cases.

BEHAVIOUR BUGS
- 0x1AB820 GatherWalls: the near-wall triangles' normal was negated in the draft (Cross(b-a, c-a)); the game computes
  Cross(c-a, b-a). Read from the game's operands; not checked in a running build.

MERGE ITEMS
None needed. (g_localCountA is escaped only in the harness driver; BuildWalls scores 0 in the link without a config row.)

LINK (1 relink, build/relink/i2v: ltcgfull_h20 with only debug__entitymgr.obj replaced)
- tuscore.py on the linked image: entitymgr 27/39 -> 28/39; 0x1AC430 932 -> 0, 0x1AB820 1266 -> 287, nothing else in the unit moved.
- relink.py's own summary reads 3799 -> 3797, gained 0, lost 2. It is not a clean result and should be re-run by the
  coordinator with every changed unit; the three rows are explained as follows:
  - gained 0: my annotation then lacked the space between 0x001ac430 and the name (fixed since; link not repeated).
  - lost 0xCF0D0 and 0xFF650: the sources now declare them with other parameters (i2x's CFeIdPair; another agent's uncommitted
    MatrixAxisAngle order), and the snapshot's old objects carry the old names, so the scorer finds no symbol. The map of the
    relink and of the snapshot list the same old symbols at the same addresses. Neither was scored under its old name.

CHECKS
- progress.py --force --no-map debug/entitymgr.cpp: 35/39 matched; tuscore --cmp against build/coord/base_i: 1 gained, 0 lost.
- switchcheck: SAME; constset: no game-only / ours-only constant in the two functions; argroles: 19 and 18 paired call sites,
  none crossed; annbind: clean. No other harness file includes entitymgr.drv.cpp.

FILES CHANGED
src/debug/entitymgr.cpp, harness/debug/entitymgr.drv.cpp (escape of g_localCountA, PIN_METHOD of GatherWalls)
No symbols.csv rows.
