n4x - decomp-escalation, four hard vehicle functions (worktree wave-i)
======================================================================

va       | before -> after | status                | builds | note
0x115130 | 21 -> 0         | MATCH (harness)       | 8      | CarMgrCall: matrix read through an inline getter returning const CMatrix &; no volatile, no pins left
0x105BD0 | 51 -> 0         | MATCH (harness)       | 3      | CPlayerCar::Func_105BD0: result record used in place, `||` test, direct store; repeated block = one inline helper
0x1084E0 | 56 -> 0         | MATCH (harness)       | 8      | cause in 0x107E90: a local copy of its box pointer; the function itself is plain C++ now
0x11D460 | 0 alone, 6 link | MATCH alone, open in the link (unchanged) | 21 of 25 links | the cause is narrower now (section "0x11D460"); no source form found, src/ untouched

Files changed: src/vehicle/surfaces.cpp (0x115130, BlastObject, SBlastCar), src/vehicle/vehicle_001.cpp (0x105BD0, helper FollowNearest),
src/vehicle/C_vt_003B1108.cpp (0x107E90 body, 0x1084E0, helper ScaleRow).
Behaviour: none changed.

Rules
-----
1. Reading a pointed-to object through an inline getter that returns `const T &` is the plain C++ form of "equal arms on the pointer":
   the owner gets the callee-saved register and the row address is computed once. 0x115130: 21 -> 6 at once, car in EBX,
   `add eax,30h`. By-value getter, row-reference getter, direct `m_matrix->row[3]`, copy constructor: 103; typed car local 109;
   assignment 196 / 202. The same getter on the pool objects inside BlastObject is worse (64-206): only for the followed car.
2. Two loops with the same operand-order problem: compare the DISTANCE of their load temporaries mod 4 first (what lies between the loops:
   uses, named values, loop form), then move both together with one edit in front. 0x115130: present 9ec(0)/a73(3); without the `pools`
   local and with a named `spin` 9cd(1)/a51(1); getter in the car loop +3, named length in the traffic loop +1, id read twice -1,
   `narrow` without volatile -1; 17 of 43 plain forms then score 0.
3. Correction to ltcg-matching.md "m48x" item 5: the order does follow the pool pointer's number. m48x's dead-local test moves optimiser
   temporaries only by multiples of 32 (rule 284), so it could not show it. m41x's "multiple of 4" was right.

4. A result record filled by a call and tested behind a join is used IN PLACE (`if (out.x)`, `out.z = true`), not copied into locals.
   Signature in the game: right behind the call the members are loaded in REVERSED member order (0x105E8A: b, a, z, x), the arm that
   does not call sets only registers, and later writes to a member never reach its stack slot. The compiler makes those loads itself at
   the end of the calling arm. 0x105BD0, 72 forms in one build (three ways of writing the 0/1 store x `||` or two tests x what is a
   local): only `||` + the direct store + bools in place = 0; one of the three missing 34-145. Copies in locals: 51 at best.
   The register trace alone (zero key -8, z 13) had led to "nothing raises the zero" in t7x: the keys were right, the webs were not.

5. (THE important one, code-neutral for the function it is in, so its own MATCH never shows it.)
   A NAMED COPY OF A POINTER PARAMETER in a function makes VC take the pointer as handed on. Every call of that function, and of every
   function that passes its own parameter on to it, then counts as a write of the object: the callers' values of that object die at the
   call (reload from memory, no fold with a later load, other registers). Without the copy VC sees that the object is only read and the
   callers keep its fields in registers over the call.
   0x1084E0: 0x107E90 had `const CBoxView *view = (const CBoxView *)box;`. 0x107FD0 passes its box pointers on to it, so all 15 test
   calls killed boxB / boxC. Reading through the parameter: 56 -> 26 with the old source, 0 with the plain one.
   Measured (31 forms in one build, build/agent_n4x/f7.py; probe = do the box values live over the call):
     dies : `T *v = p;` (same type, cast, float *), `T &v = *p;`, `&p->row[2]` or `const CVec4 &r = p->row[2];` in a local, a walking or
            conditional pointer, a copy made just for passing it on, an inline helper or member function that itself holds such a copy,
            and even a DEAD copy (`const T *v = p;` never used).
     lives: `p->x`, `((const U *)p)->x`, `p->row[i].x` in a loop, `*p` or `p` given to an inline helper / member function without a copy
            of its own, copies of the OTHER parameters (it is per parameter), writes through another pointer parameter, a store to a
            global, inline asm in the callee, Dot() and the other CVec4 helpers.
   h5f had seen one case in the other direction (CQuatPos::ToMatrix 0x13E50: a reference local makes the call opaque as the game has it).
   Use: a caller whose values the game keeps over a call and ours reloads (or the reverse) -> look for copies of the pointer parameter in
   the callee and in everything it passes the pointer to; add or remove the copy there. The callee's own code does not change.
   So `Raw *r = (Raw *)this;` / `Car *c = (Car *)car;` views in matched functions are not free.

0x11D460 (0 alone, 6 in the link): what is new
----------------------------------------------
- The two reloads behind the call of 0x11C7C0 are the zero (XMM5) and M.row[1] (XMM4), both for the tail at 0x11EC55. Their order can be read off a build by itself
  (build/agent_n4x/pair.py: `xor,mov` = game, `mov,xor` = link), also in a build with many copies of the function whose scores mean nothing. So one build tests
  80 caller forms or callee forms (specs g1.py, g3.py, g4.py for cp.py; hy.py = one form on the real file with the real callee; run_pairs.sh SPEC = both steps).
- 33 shapes of the callee pair 0x1AED30 / 0x1AECC0 (g1.py): only a call of an UNKNOWN function inside it gives the game's order. Without effect: extern inline,
  C++ reference, struct or id-struct parameters, id by reference or as `this`, returned buffer, signed division, reads and writes of other globals, writes through a
  global pointer, storing the buffer's address, volatile, a static counter, inline asm with and without a memory write, a destructor, recursion, strlen / memcpy.
  The compiler's 64-bit division helper does not count as unknown; the same helper declared and called by hand does (own code differs then).
- The unknown call must sit in 0x1AED30's place: unknown calls put into ApplyImpulse, Dot, TransformPoint or VelocityAt of the wheel loop do not give the order (g3.py);
  in 0x11C7C0 and ClipVelocity neither (hy.py).
- Rule 5 is not the cause: dead pointer copies in each callee's parameters, alone and all together, and 0x11C7C0 without its `c` and `m` views: no effect.
- 45 caller forms with the real callee: no effect on the order (helper function for the name test, struct with constructor or members, id or name through locals, 0.2f as
  a literal, compares the other way round, nested ifs, start values of pull / g, the static read into a local at three places, else instead of goto, wrapper round
  0x11C7C0, _ReadWriteBarrier() or an empty asm block behind the call).
- NEW FACT: the static's address must not be taken anywhere in the file. One `*(const volatile float *)&kMvpSlipNorm` in ANOTHER function of the file gives the link's
  order even with the opaque callee. So the game's static is neither address-taken nor hoisted out of the loop as a whole; it is killed on exactly one path.
- Not run, ready: g4.py (equal arms on the static, the 0.2, the tail's reads and the call; the tail written out behind the call as well as at the end, which would load
  the zero before the row by itself; `#pragma optimize` letters on the callee pair) and auto4.py g4 3 (tests its best three on the real file): memory stayed under
  1.8 GB at the end. The tail in both places (`tw`, `twh`, `twe`) is the plainest of these and the first to look at.

Merge items
-----------
- Leads from rule 5 for open functions (build/agent_n4x/paramcopy.py [VA ..] [--depth=N]: callees that hold named copies of pointer parameters, from the source text
  only, 4 s; a candidate for tools/). None of these is tested:
    0x16D420: AILaneRight 0x174880 `CRoadSeg *s = (CRoadSeg *)lane;` (ai_016.cpp:407), AILanePoint 0x175390 `CRoadSeg *w = (CRoadSeg *)lane;` (ai_016.cpp:1436)
    0xF9CE0: Draw2DFlatRects 0x1C75C0 `org = origin`, `rects_1 = rects` (render2d_006.cpp:1387-1388)
    0xB0AC0: 0xCCC90, 0xCC080, FormatRankField 0xB23F0 `out = dst`, FormatDistanceText 0x81800 `p = dst`, CFeTexDict::Free 0x1C68C0
    0xEFF90: CFeSprite::SetImage 0x1C19A0 `int *raw = (int *)this`, 0x1C68C0, 0x1C1B20;   0x5B670: 0x5AC20, DrawFadeQuads 0x5DD40, 0x5CA10
    none down to depth 2: 0x156AB0, 0x1BB6B0, 0x1AB820, 0xF31E0, 0xF2010, 0x5F0A0, 0x1C340, 0x4A740, 0x4B4D0, 0x4A470, 0x195DD0.
- tools/xcuvals.py --operands vehicle/vehicle_001: one row that is not from n4x, not looked into: 0x105FC0 (MATCH) reads 0x39A858 = 1600 in the game, ours 0.15 at
  g_k3A1248+0xC of a driver object (probably a stand-in constant).
- docs/research/ltcg-matching.md: new section "n4x" with the five rules; correction at "m48x" item 5; docs/RULES.md: one line for rule 5, one for rule 4.
- File this report as docs/research/batches/n4x.md (surfaces.cpp and vehicle_001.cpp cite it).
- include/vehicle/vehiclesim.h: Func_107E90 / Func_107FD0 could take `const CBoxView *` (the casts in 0x107E90 would go); same code, not needed.
  C_vt_003B1108.cpp holds four views of one struct (COrientedBox, CSatBox, CBoxView, CBoxLimits); PS2: CGtOrientedBox = min, max, a
  CGtMatrix3x4 (axes + centre), half dimensions.
- build/agent_n4x/cls.py (class mod 4 of load temporaries for every form of one build, one debugged link) is a candidate tool.
- symbols.csv notes (PS2 names, by order and callers): 0x115130 = CB3PhysicsManager::DoCrashBreaker(CB3VehiclePhysics*);
  0x111750 probably CB3PhysicsManager::InduceTrafficVehicleCrash(CB3TrafficVehicle*, CB3VehiclePhysics*, bool);
  0x1084E0 = _SatBoxTestHalfDimensions(const CGtAxisAlignedBox&, const CGtAxisAlignedBox&, CGtMatrix3x4*, ...) (B3BoundingBox.cpp);
  0x108EF0 = BoxBoxCollision(const CGtAxisAlignedBox&, const CGtMatrix3x4&, const CGtAxisAlignedBox&, const CGtMatrix3x4&, ...).

Checks so far
-------------
- Relink n4x_1 (1 of 2; whole program, base build/ltcgfull_i27, the three changed files): 4232 -> 4235 of 4257, gained 0x105BD0, 0x1084E0, 0x115130, lost 0.
- progress.py vehicle/surfaces.cpp --no-map: 4233 matched / 4254 (before 4232); tuscore --cmp: 37/37 at 0, 1 gained, 0 lost.
- progress.py vehicle/vehicle_001.cpp --no-map: 4234 matched; tuscore --cmp: 19/19 at 0, 1 gained, 0 lost.
- progress.py vehicle/C_vt_003B1108.cpp --no-map: 4236 matched / 4254 (99.58%); tuscore --cmp: 31/31 at 0, 1 gained, 0 lost.
- difftest.py 0x115130 0x105BD0 0x1084E0 0x107E90 --trials 200 on the harness builds: SAME for all four (cover 50% with only 21 trials compared, 100%, 81%, 100%).
  On the relink's DLL: SAME for the last three; 0x115130 prints DIFF (`CALLS`, game 0x10E610, ours 0x245EE0). Looked into, not a difference in the code: the call at
  0x11572D is __allshl on both sides, but the whole-program DLL has no C runtime and the tool logs ours as an unknown call. build/ltcgfull_i27 (before n4x) prints
  the same kind of DIFF.
- xcuvals.py --operands on the three files: 1 row, 0x105FC0, not from n4x (merge items). switchcheck.py: 4 dispatches, all SAME. argroles.py: no rows for the four.
- datacheck.py --report: nothing for the four but one INFO row (0x1084E0, an unlisted static with the same value).
- annbind.py src/vehicle: no hit. gate.py n4x: 0 errors, 0 warnings, 6 info.
- fieldcheck.py --va: "0 functions checked" for the four, as it reads NONMATCHING functions only: it says nothing about them.

NOT DONE (free memory stayed at 0.7 - 1.5 GB for the last 25 minutes, under the 1.8 GB a link needs)
- progress.py again for the files whose harness takes in one of the three changed files. vehicle/surfaces.cpp is the important one: its last run was before the change to
  C_vt_003B1108.cpp, whose real bodies harness/vehicle/surfaces.bind.cpp links. Also vehicle/playercarrumble, traffic/C_vt_003B1188, traffic/traffic_001,
  world/trafficmodels, ai/C_vt_003B1204. The relink (0 lost) covers these functions in the whole program, not their harness scores.
  To run: `bash build/agent_n4x/checks2.sh` (each step waits for memory, bounded; it also runs g4 at the end), before landing.
- The second relink was not used.
