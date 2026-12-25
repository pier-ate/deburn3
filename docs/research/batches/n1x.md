n1x: AIAddSweptBox 0x16D420 and CSkinData::Skin 0x156AB0
=======================================================

va | size | before -> after | status | builds | note
0x00156AB0 | 672 | 45 -> 0 | MATCH | 1 | plain C++: all eight products as by-value __m128 temporaries (ScaleRow), old row first in every sum (rule 1)
0x0016D420 | 4540 | 259 -> 12 | NONMATCHING | 15 | 259 was in src when I started (the task's 355 is the state before m65x's last edit). 0 in scratch with the merge item below (three functions of
           |      |           |             |    | src/ai/ai_016.cpp, a file that is not mine): apply it and this becomes a MATCH. One volatile read and two barriers are left in it, commented.
0x001742F0 | -    | 0 -> 0 | MATCH kept | 1 | scratch only: which forms of AILaneLength match AND read as a plain reader (merge item)

Builds: 25 in build/agent_n1x/builds.log (15 + 1 + 1 many-copy builds, 8 check builds of other files with the merge item). Traces (regorder, schedorder, scratchorder, opsort) and the
progress.py builds of the two files are not in that count.


MERGE ITEM 1: src/ai/ai_016.cpp (needed for 0x16D420 = 0)
---------------------------------------------------------
Three walks lose their dead assembler and use the helper SegNodeClearInline(slot, node) that is already in the file (about line 307). All three functions still score 0.
The complete old and new functions are in build/agent_n1x/merge16.txt, the whole edited copy of the file in build/agent_n1x/rl/ai_016.cpp.

(a) AILaneLength 0x1742F0, BOTH loops. This is the one 0x16D420 needs (12 -> 0).
OLD
    for (;;) {
        CONV_EXPOSE(node);
        if (id == 0xFF)
            break;
        if (!ClearAheadInline(g_roadSegs[id].m_track, node, 1))
            break;
NEW
    while (SegNodeClearInline(id, node)) {
(b) AILanePoint 0x175390
OLD
    for (;;) {
        CONV_EXPOSE(next);              // h1a: ...
        if (id == 0xFF)
            break;
        if (!ClearAheadInline(g_roadSegs[id].m_track, next, 1))
            break;
NEW
    while (SegNodeClearInline(id, next)) {
(c) RoadStepFind 0x175190
OLD
    for (;;) {
        LOOP_UNROTATED();
        if (0xFF == id)
            return;
        if (!ClearAheadInline(g_roadSegs[id].m_track, next, 1))
            return;
NEW
    while (SegNodeClearInline(id, next)) {
The comments there that explain the exposed node ("h1a: three things together: CONV_EXPOSE(node) INSIDE the loop body ..") are then stale: remove them.
Measured with (a), (b) and (c) together in scratch builds (build/agent_n1x/cal.log), 0 changed / 0 gained / 0 lost in each:
ai/ai_016 83/83, ai/C_vt_003B1204 13/13, camera/cameratuning 43/43, race/race_001 41/41, score/score 72/73 (as before), vehicle/vehiclemodel 34/34, ai/ai_005 7/7, ai/ai_017 1/1.
ai/ai_014: see CHECKS.
After it: the annotation of 0x16D420 becomes "MATCH n1x" and the first note line there ("0 as soon as ..") goes.


NEW RULES (evidence; also in docs/research/ltcg-matching.md "n1x", one line in docs/RULES.md)
---------------------------------------------------------------------------------------------
1. (extends 324) By-value product temporaries are all or nothing over the like sums of a function. 0x156AB0, `__m128 ScaleRow(__m128 v, float s)` for CVec4 operator*(float), old row first:
   loop sums and the four sums behind the loop 0; loop only 167; behind the loop only 109; neither 109. About 5,000 earlier forms changed one place at a time or kept operator* and stopped at 45.
   Read off regorder's keys: with operator* the rows' exit pieces (312) are coloured before the splats behind the loop (304), so row 2 takes XMM1, which the game keeps for a splat.
   I predicted the turned order (240 against 232) before the build; the finished form was not traced, only scored.
   So start from the form whose OPERANDS are the game's (109), not from the one with the best score (45): 45 had two sums turned round to hide the colouring.
2. Dead assembler in a MATCHING callee (CONV_EXPOSE, LOOP_UNROTATED) makes it a memory writer for LTCG, as volatile does (m54x). Its callers then keep loads in front of the call.
   0x16D420 / callee 0x1742F0: summary byte 60h with the exposed node, 6Ah (reader) without; the order of two loads at 0x16E173..0x16E181 follows (35 -> 23, and 12 -> 0 at the end).
   Sign: two independent loads or products in the wrong order in front of a direct call whose callee scores 0 but holds dead assembler.
3. A top-tested walk whose test holds an inner loop is `while (helper(id, node))` with the inlined bool helper: no unrotate pin needed. 0x1742F0 (two walks), 0x175390, 0x175190 and three walks
   of 0x16D420. Not all: SweepKey's walk still needs LOOP_UNROTATED (while / for without the pin 248-308).
4. Run a loop on the bound variable itself, written out in both arms; a helper's parameter or a second index is a second value and lo / hi take each other's register (0x16D420: 240 -> 163).
5. One variable used again for the like term of two sums (`B = acc + t0 - m` after `A = acc + t0 - m`), not t0 and t1: then both sums have the game's operand order (163 -> 39).
6. Slots counted backwards: reference counts of the game's frame give how many vectors there are and which scope they have. Here five for both halves, plus helper-local forward vectors (259 -> 218).
7. A _ReadWriteBarrier at the head of both arms is joined above the compare and holds the comiss at the jump (8 rows). One volatile first read gives the same three loads without that.
8. `cond ? a : b` with a condition already known at that point makes no code but turns a one-use pointer (scratch ring) into a coloured value (0x16D744..0x16D764: 15 rows).
   This one is a MATCH-only form, commented as such; a dozen natural forms of that walk scored 15-163.
9. A reference local counts one symbol number (`CB3AIAvoidanceMap *const &mapRef = map;`): without it 113.


LEADS
-----
- Rule 2 can be scanned: matching callees that hold dead assembler and write nothing in the game (class for build/agent_m54x/rostate.py). 0x178B80 still has CONV_EXPOSE(n).
- fieldcheck's +0xD59 row (0x16E179, 0.3f against 0.5f) was a misaligned pair, no wrong constant: the two weights stand in the other order there. fieldcheck now flags nothing.
- m63x's lead (AILaneLength as a member) was not tested: not needed.
- PS2 names (derived): 0x16D420 AddCarToMap (member of the avoidance map), 0x1742F0 GetTotalWidth, 0x1748D0 GetWidth, 0x1746F0 / 0x174880 / 0x174740 GetAvgLeftwards / Rightwards / ForwardsVector,
  0x175390 GetSidePosition, 0x173C40 LaneIsDriveable, 0x174050 IsInSegment, 0x175570 / 0x1756E0 WalkLanes / WalkDrivableLanesToFindPosition. No rename done.
- build/coord/waitmem.sh exits 0 also when it gives up, so `waitmem.sh 1.8 3 && build` builds anyway. It should exit 1 then (see CHECKS).


CHECKS
------
- tuscore --cmp against my baselines: ai/ai_014 259 -> 12, 19/20, 0 lost; assets/assets_003 45 -> 0, 1/1, 0 lost. No shared header changed.
- 0x16D420 = 0 with the merge item was scored in a scratch build (a15, copy sf: 20/20 in the file, 1 gained, 0 lost). The landed function has that copy's text (a15 took the src text and
  replaced the one statement for E1 that I then edited in). NOT DONE: a build of the landed file together with the merge item. Free memory stayed at 0.96-1.6 GB, under the 1.8 GB floor.
  To do it: `python build/agent_n1x/cal.py ai/ai_014:0x16D420` (one harness link), expected 20/20.
- NOT DONE: a relink (0 of 2 used), same reason. So neither function has been seen in the whole-program link, and the merge item only in harness builds.
- After the last build of ai_014 one comment line in SweepKey was reworded (no code); not rebuilt since.
- gate n1x: 0 errors, 0 warnings. argroles: 34 paired call sites, no crossed or shifted arguments; 4 rows of its lowest class, not read.
- difftest: 0x156AB0 SAME (400 of 400 trials, 99% of the blocks); 0x16D420 SAME (400 of 400, 95%; 15 of them only up to the last call before the game's side stopped).
  Not reached by it: 0x16D73B-0x16D7E9 (the second lane walk) and six single blocks.
- fieldcheck 0x16D420: nothing flagged. xcuvals --operands on both files: no rows. switchcheck: no switch in either file. annbind: clean.
- MEMORY FLOOR MISSED ONCE: the last progress.py build of ai_014 ran with 0.98 GB free (floor 1.8), because of waitmem.sh's exit code. It finished normally. My earlier builds used the
  same chain, so I cannot rule out more (cal.py does not even print the figure); the ones I looked at had 2.1-2.4 GB.


BEHAVIOUR
---------
No change intended and none found: same values, same order of the float operations, same calls. `found ? lane : ..` always takes the second value there.


FILES CHANGED
-------------
src/ai/ai_014.cpp, src/assets/assets_003.cpp (uncommitted), docs/research/ltcg-matching.md, docs/RULES.md (my first version of the docs went into HEAD with another batch's
commit; two wording fixes in ltcg-matching.md "n1x" are uncommitted)

SYMBOLS
-------
none
