p503_mix report

TU counts (python tools/progress.py <tu>):
  entitymgr          before 23/36   after 23/37  (0x1AC430 added, NONMATCHING; nothing regressed)
  C_vt_003ABF04      before 14/20   after 14/20  (no edit)

va | size | status | attempts | note
0x0008B440 | 0x8a9 (ctxpack; task said 0x8d4) | not-attempted | 0 | BoardRowText: ~480 instructions of unrolled (x4 + remainder) record-template copies (CFeTextRecord 0x50 bytes x5 per row = 0x190, SFeStep 12 bytes x5 per row = 0x3c) plus a 5-entry jump table; a faithful body needs the CFeTextRecord/SFeStep/SFeCell layouts, and it is called by BoardShow in the MVP, so a guessed body risks a behaviour regression. Not written (budget). Findings below.
0x001AC430 | 0x8e1 (really ends 0x1ACD0E) | NONMATCHING | 9 compile-and-compare runs (6 informative) | SDebugWallBuffer::BuildWalls(int player), this=ESI, player on the stack (ret 4). Control flow, callees and operations agree; left: frame 0x58 vs game 0x68 and the stack-slot layout of the four quad points and the Clamp temporaries; ours hoists the two g_raceState keys (f0c/f10) out of the 2-entry section loop where the game compares against memory each pass (escape pin &g_raceState in the driver did not change it).

0x1AC430 semantics (for the next attempt)
  - It is the static helper called from 0x1AB820 (the debug-buffer prepare, not in src yet) as `mov esi,edi; push player; call`.
  - this = the 0x24E0-byte debug buffer cleared by EntityMgr_ClearBuffers: 42 wall triangles of 64 bytes (p0,p1,p2,normal) at +0xA80..0x1500, count at +0x24C8, road seg at +0x24CC (CRoadSeg*), node at +0x24D0 (u16).
  - section = g_worldStreams[slot.byte217].ReadyB(slot.byte216)->section (or -1); table at 0x3F7660 (2 entries x 0x28: keyA,keyB vs g_raceState.f0c/f10, then two (lo,hi,offset,flip) ranges); a hit gives a node offset and a flip flag.
  - Walks link 0 of the road graph to the end of the chain, applies the offset (wrap with idiv when the track loops, else MMX Clamp 0..count-1), then emits a wall quad per node along link 1 (CRoadNode.m_seg[1]/m_next[1]) using g_pickupState[4] points dropped by 30.0 and raised by 2020.0.
  - Written with macros (WALL_QUAD/WALL_NORMAL) under #pragma inline_depth(0) because GetY/SetY/Normalise are out-of-line calls in the game; ReadyB and the Min/Max clamp are therefore expanded by hand (HAND-ASM marked).

0x8B440 notes (for a future attempt)
  - 0x8B440-0x8B48A: counts racers in g_raceState.racers[0..numRacers) by byte [racer+0x1170] (finished -> [esp+0x24], not finished -> [esp+0x18], edi).
  - 0x8B492-0x8B50D: fills g_feBoardTracks (SFeCell[14], 12 bytes): cell0.x=0, cell0+0xC=6.5 (0x3B16B0 is 8.0? see pack: 0x3B16B0 float 8, 0x3B1E28 float 6.5), rows 1..n get 6.5 (0x467998 + 0xC*k), etc.
  - 0x8B50F-0x8B8C8: unrolled x4 loop copying the g_feBoardRecordTemplate CFeTextRecord / g_fe_56D870 SFeStyle templates into g_feBoardRecords[row][col] (stride 0x190 per row, 0x50 per record), setting m_text from g_textBank->strings[table 0x3926E0..0x3926EC + col*4], callbacks 0x1C3A80 (DrawFeCellFitA) and 0x1C4850 (FeDrawCellTextA) into g_feBoardCells SFeStep (0xC per record, 0x3C per row).
  - 0x8B8CC and 0x8B9D9: the two remainder loops (rows up to unfinished+1, then up to g_fe_56D818); 0x8BAF9: jump table at 0x8BCEC on (unfinished-1) in 0..4 selecting 0/1/2 for the last row; then a final record (text from strings[0xBA0/4]).

New matching rules
  - A 4-CVec4 local array (`CVec4 q[4]`) makes the front end emit the vector-constructor-iterator call (push ctor/count/size) even under inline_depth(0); four named locals (or a struct of four) avoid it but the compiler still orders their slots as it likes (not ascending by declaration), so a game frame with q0..q3 at ascending slots is not reproduced by declaration order alone.
  - Field<T>(p, off) is an inline template: under #pragma inline_depth(0) it becomes a call; use raw casts in such functions.
  - A forward `goto found` out of the search loop (instead of `break` + re-test) removes the re-test of the loop counter after the loop.

Split corrections
  - 0x8B440: ctxpack says the function ends at 0x8BCE9 (size 0x8A9), tu_split/task said 0x8D4; the jump table is at 0x8BCEC-0x8BCFF.
  - 0x1AC430 ends at 0x1ACD0E (ret 4), not 0x1ACD11 (task size 0x8E1 includes the 3 int3 padding bytes).

Merge items
  - None in include/ (only added code in src/debug/entitymgr.cpp: includes ai/airoad.h, world/worldenv.h, vehicle/vehiclesim.h, <stddef.h> at the top; structs SWallTri, SDebugWallBuffer, SWallSection; global g_wallSections (0x3F7660, initialised); BuildWalls).
  - Files changed: src/debug/entitymgr.cpp, harness/debug/entitymgr.drv.cpp (definitions of g_pickupState, g_roadSegs, g_localCountA, g_raceState, g_localSlotA; HarnessEntry6; harness_escapeWalls[]).
  - If a harness that #includes src/debug/entitymgr.cpp as a callee exists, it needs those five globals defined (only entitymgr.drv.cpp was affected here).

Proposed config/symbols.csv rows
0x001AC430,SDebugWallBuffer::BuildWalls,function,thiscall,medium,p503_mix,"wall triangles beside the road for one local player; this=ESI debug buffer, player on stack, ret 4; called by 0x1AB820"
0x003F7660,g_wallSections,data,SWallSection[2],medium,p503_mix,"two 0x28-byte entries keyed by g_raceState.f0c/f10: section ranges that enable the debug walls"
0x00667E90,g_localSlotA,data,,likely,p503_mix,"0x4AD0-byte local-player records (header declares only the first 0x219 bytes)"

Context pack issues
  - 0x1AC430 pack lists edx as a register argument ("first reads edx@1ac4a7") but that is `or edx,-1`, a write; real convention is this=ESI + one stack arg.
  - The pack did not mention that the caller 0x1AB820 has no src definition (so the driver needed a hand-written struct view to reach a member of a src-local struct).
  - Size for 0x8B440 differs between task (0x8D4) and pack (0x8A9).
  - tryfn prints each function's diff BEFORE its status header line (the header follows its own diff), which is easy to misread.
