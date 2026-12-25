Batch o2x (Opus, 2026-12-26): 0x1AB820 GatherWalls
Matched 1 / attempted 1 / assigned 1. src/ holds the matching text and can be landed.

va | size | before -> after | status | builds | note
0x1AB820 | 773 insns | 183 -> 0 | MATCH in the harness and in the whole-program link, plain C++ | 20 of 60 (o2.py) + 3 progress.py builds, 2 relinks | 0 lost in entitymgr.cpp (39 of 39 at 0)
0x1AB650 EntityMgr_AddDebugQuad | - | 0 -> 0 | MATCH, its CONV_STACK(p3) removed | same builds | the pin was the cause of three of the open places in 0x1AB820

What changed (score in the link)
1. 183 -> 154  GatherQuad's node index is an int, not an unsigned short.
2. 154 -> 150  the second walk has an int index variable of its own (`at`); the first walk stays on unsigned short nd (one int for both walks: 94 from the match).
3. 150 -> 62   the test for equal point indices stands in GatherWalls itself, written twice: `b != a` before the first quad, `a == b` in the loop, whose arm looks the next node up for itself. The node's
               flags are read by their full path before the node pointer is made; next segment and next index by their full path too (NextWallNode).
4. 62 -> 24    CONV_STACK(p3) taken out of EntityMgr_AddDebugQuad 0x1AB650. It still matches: GatherWalls' real calls leave p3 on the stack.
5. 24 -> 16    e1 and e2 are variables of the function, one pair for both quads.
6. 16 -> 0     AddNearTri forms b - a before c - a.
Then simplified with the score staying 0 (a10.py, a11.py): the points as in BuildWalls (q2 = q0, q3 = q1), Vec4Sub for the two edges, no named copies of the corners, if / else in the loop.
Still needed: the clamp arm's 16-bit `count` (without it 32), the flags not read through gn (through it 104), the loop's look-up in both arms (one common look-up: 111), SCrossCall / SCrossInline (one plain
Vec4Cross for both quads: 178).

New rules (merge items for ltcg-matching.md / RULES.md)
A. A CONV_STACK on a POINTER parameter of a matched callee can be what keeps the caller open. The pin makes that parameter's objects escape in every caller. Look for one before trying source orders when, in the
   caller, stores to locals stand on the wrong side of a load through a pointer, or address-taken locals have the wrong slots or registers. Test: drop the pin in a scratch copy and score callee and caller together.
   Evidence: 0x1AB820 / 0x1AB650. The same caller text scored 62 with the pin and 24 without; with one e1 / e2 pair and b - a first, 122 and 0. The callee stayed 0. slotorder.py --refs: with the pin the corner struct q
   has 82 references, two of them next to ClampF's __asm block (rule 369's count for escaped objects); without it 80 and none there. That the escape also stopped the scheduler from moving the stores of q1 / q3 over
   the load of the first point is my reading of the two builds, not traced.
   Consequence: a refutation measured with such a pin in place does not hold without it. m12l had refuted "b - a first" (208); the point orders of n11x (383 to 404) were attempts at a row the pin caused.
B. Two expansions of one inline helper whose vector locals land in EXCHANGED slots in the second expansion = the locals belong to the caller (one pair, passed in or used directly). Slot model: objects of
   equal count come in the order e2, e1, e2', e1', and each goes into the LAST slot that is free for it, so the second pair is exchanged. One pair with the summed count gives both expansions the same slots.
   Evidence: 0x1AB820, e1 0x90 with the called triangles' c - a, e2 0xA0 with Vec4Cross's result, in both quads (24 -> 16).
C. The order of the scratch registers in `p->track->nodes[i]` tells the type of i. With an int the track pointer is loaded first, then i * 5, then the node array (EAX, ECX, EDX); with an unsigned short
   i * 5 is formed first. Evidence: ring trace of 0x1AB820, four look-ups; one parameter's type 183 -> 154.
D. Compare operands exchanged between two expansions of the same test (first quad 0x1ABBBE `cmp ax,cx`, loop 0x1AC001 `cmp cx,ax`) = the test was written twice, not once in the helper (150 -> 62 together with the
   separate look-up in the loop's arm).

Tool findings
- opsort.py --scan / scratchorder.py saw nothing for this function (n11x) because the name part they search for also occurs in the constructor of the function's UNNAMED LOCAL STRUCT
  (`??0__unnamed@?5??GatherWalls@SDebugWallBuffer..`), which is compiled first. With a named struct at file scope in the scratch copy every trace works. BuildWalls has the same shape.
- build/agent_o2x/o2.py: many whole forms of a MEMBER function in one real harness link (compile 0.3 s, link about 1 s, up to 66 forms), differing rows per zone of the function; TU_EDITS / ALSO in a spec change
  another function of the unit in the same build and score it. gen.py + a1.py .. a11.py are the specs, rows.log every result.

Leads
- Pins of the same kind elsewhere: a text search for CONV_STACK on names starting with p, v, src or & in src finds 71 lines. I have not looked at them. They matter where a function matches in the harness and
  not in the whole-program link. ptrescape.py shows none for the open 0xF2010 and 0x5CA10.
- Names from the PS2 map: the class is CB3WrongWayWall (B3WrongWayWall.cpp), GatherWalls = Update(CB3RaceCar*), EntityMgr_AddDebugQuad = AddTristrip(4 CGtV3d, 4 CGtV4d), wallColour 0x754B30 = lColourOpaque, the
  "-15 with wrap or clamp" step = CB3AILane::IncrementSegmentIndexClamped. No renames done.

Checks
- progress.py --no-map debug/entitymgr.cpp: 4252 matched / 4254 (whole tree, merged). tuscore.py --cmp: 39/39 at 0, 1 gained, 0 lost.
- relink.py on build/ltcgfull_i29 with the final text (o2x_2): 4248 -> 4249, gained 0x1AB820, lost 0. o2x_1 (the text before the simplification) gave the same.
- difftest.py: 0x1AB820 SAME, but only 57 of 322 trials ran to the end (79% of the code covered); 0x1AB650 SAME 400/400; 0x1AC430 SAME 386/400 (8% covered, its text is unchanged).
- fieldcheck (plain, --args, --codeargs), xcuvals --operands, argroles: no rows for the unit. switchcheck: 2 dispatches SAME. annbind: no row for the unit.
- gate.py o2x: 0 errors, 0 warnings (an earlier run showed one alias warning in include/profile/calculateddata.h, another agent's file; it was gone in the last run).

Behaviour: no change intended and none found.
Files changed: src/debug/entitymgr.cpp (AddDebugQuad's pin, AddNearTri, GatherQuad, NextWallNode, GatherWalls and its annotation). The harness is unchanged.
Merge items: rules A to D. No shared header, no symbols.csv rows.
