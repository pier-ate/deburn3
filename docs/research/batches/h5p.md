h5p: world, menu flow, profile, core (Opus)
7 new MATCH, 0 lost; 6 more improved. "tried" = source changed or variants built in this batch.

va | size | status | attempts | note
0x19DFD0 | 386 | MATCH (53 -> 0) | ~4000 generated | CTrafficAxle::Follow (world_010)
0x19CF20 | 470 | MATCH (62 -> 0) | ~1500 generated | CWorldStream::Follow (worldstream); harness RacerSection now has the game's read-only body
0x219C0 | - | MATCH (19 -> 0) | generated | CInput::ReleasePlayer (profile_003)
0x66AC0 | - | MATCH (38 -> 0) | generated | ShowCar (C_vt_003AC1B8)
0x615D0 | - | MATCH (60 -> 0) | generated | loadscreen
0x636D0 | - | MATCH (44 -> 0) | generated | loadscreen
0x6A480 | - | MATCH (90 -> 0) | 620 generated | C_vt_003AC150::Func_6A480
0x189D50 | - | NONMATCHING 176 -> 39 | ~4500 generated | SFxFireSys::Spawn (world_001); only scheduling left
0x1A1E0 | - | NONMATCHING 149 -> 49 | ~3000 generated | DrawRaceMessages (worldtime); XMM0/XMM1 trade places after the height conversion
0x156AB0 | - | NONMATCHING 109 -> 61 | ~3300 generated | CSkinData::Skin (assets_003)
0x19B1E0 | - | NONMATCHING 54 -> 14 | generated | world_006; ECX/EDX of two movsx, one store
0x19DDF0 | - | NONMATCHING 39 -> 25 | generated | CTrafficAxle::Probe (world_009)
0x6A130 | - | NONMATCHING 27 -> 15 | ~1700 generated | C_vt_003AC150::Func_6A130; i / out2 stack slots and one store left
0x11D90 | - | NONMATCHING 34, MATCH in a scratch copy of the header | ~2400 generated | QuatRight: see merge item 1
0x13D10 | - | NONMATCHING 100, 63 in scratch | ~2100 generated | CQuat::ToMatrix: header, not applied
0x6BC40 | - | NONMATCHING 93 (92 in scratch, not kept) | ~450 | see note A
0x1F450 | - | NONMATCHING 51 | 274 | 14 loop forms per case, none better
0x1A3470 | - | NONMATCHING 52 | ~230 | link loop forms, end / start / lookup forms, none better
0x66C40, 0x64580, 0x6C410, 0x1EFE0, 0x21790, 0x1A3AE0 | - | unchanged | read only (parameter-order sweep where the tool could build) | earlier notes already cover the forms
0x1A20F0, 0x19D400, 0x18B250, 0x19B890, 0x11900, 0x134D0, 0x1CBC0, 0x1C340, 0x6B920 | - | not worked on beyond the automatic parameter-order sweep | - | out of budget

Note A (0x6BC40): with `volatile` reads the nine counters load through registers in the plain row 0, 2, 1 order, as in
the game, but EAX and EDX swap and the score rises to 106. `volatile` on SHintFlags::show gives the game's jump target
after the sum. Diagnosis only, not applied. Escaping g_flowMessage, the counters or the state object in the driver: no change.

NEW RULES (each from one function unless noted)
1. A stand-in that writes memory where the game's callee only reads makes the caller reload its members. With the
   read-only body, a member written at every use stays in a callee-saved register (0x19CF20).
2. A slot search with its own `id` local belongs in an inline that takes the object and returns the pointer: it settles
   numSlots / id registers in the caller (0x6A130 27 -> 15; part of 0x6A480 90 -> 0).
3. Tails that the game merges are written out once per arm; a shared tail behind `continue` moves the registers (0x6A480;
   esc415 found the same for 0x6A130).
4. Pins can be wrong: 0x6A480's best form has no CONV_STACK on screen and flag. Try dropping them together with other changes.
5. A 4-byte local that sits in the 16-byte slot region is a member of a small range struct set through const float refs
   (0x189D50: 101 with direct stores, 39 with the refs).
6. An inline that stores two vectors, given the product and the call as arguments, computes the product after the call and
   before the copy of the call's result (0x189D50).
7. The parameter order of a TU-local forwarding inline sets the evaluation order of its arguments, so it places the
   temporaries (0x1A1E0).
8. A byte parameter is used itself at every use, through `const char &` in the inlined callee (0x219C0).
9. No reference local for a view accessor: call it at each use (0x66AC0 38 -> 0).
10. Two arms that call one inline which owns the temporary struct (0x615D0 60 -> 0).
11. `setne cl; mov eax,ecx` = an int inline with two returns (0x636D0).
12. Method: a hill climb over a source generator (build/agent_h5p/hc.py + one spec per function) made all seven matches.

BEHAVIOUR DIFFERENCES FOUND: none.
XDK functions newly called: none. symbols.csv rows: none. Split corrections: none.

MERGE ITEMS (include/core/matrix.h, not applied)
1. QuatRight (0x11D90): harness score 0 in a scratch copy of the header, core/vec4 only. No includer was rebuilt, and
   the MATCH form has unused locals, so do not merge it as it stands. The scoring body:
       CVec4 s;  s = q * SQRT2;
       float x = s.x;  float y = s.y;  float z = s.z;      // unused: x, y, z
       CVec4 r;
       r.x = 1.0f - s.GetY() * s.GetY();
       r.x -= s.GetZ() * s.GetZ();
       r.y = s.w * s.GetZ() + s.GetX() * s.GetY();
       r.z = s.GetZ() * s.GetX() - s.w * s.GetY();
   The unused locals count as dead code under the brief. Forms that use the locals reach 2 (float x, y read once each,
   GetX/GetY/GetZ elsewhere); without locals 29.
2. include/game/input.h: CInput::SendRumble's int parameter is why profile_003 has its own copy; `const char &` there
   breaks 0x21920.

CHECKS: progress.py --force --no-map and tuscore.py --cmp for all 11 changed TUs: 7 gained, 0 lost, no DRIFT / ERROR line.
vehicle/playercarrumble links worldstream.cpp: rebuilt, no DRIFT line, 44/56 at 0 (no score baseline was taken for it).
datacheck.py --all lists none of the seven new matches. annbind.py: no hit in the changed folders. No background job is left.
No full-tree run and no whole-program link was made.

CHANGED FILES
src/world/world_001.cpp
src/world/world_006.cpp
src/world/world_009.cpp
src/world/world_010.cpp
src/world/worldstream.cpp
src/app/worldtime.cpp
src/assets/assets_003.cpp
src/profile/profile_003.cpp
src/frontend/loadscreen.cpp
src/frontend/flow/C_vt_003AC1B8.cpp
src/frontend/flow/C_vt_003AC150.cpp
harness/world/worldstream.drv.cpp
