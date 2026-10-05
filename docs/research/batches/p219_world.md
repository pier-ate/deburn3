p219_world report

va         | size  | status        | attempts | note
0x00189660 | 0x2d4 | MATCH         | 4        | EnvDirToAngle(const float *dir, float *angle, float *radial), __stdcall (eax=dir, ecx=angle, stack=radial, ret 4); in src/world/environment.cpp; harness driver calls it from HarnessEntry (environment 8/14, was 7/14)
0x001a3ea0 | 0x2a2 | NONMATCHING   | 3        | CTrafficWorld::Init (this=EAX). All stores/loops identical; differs only in entry pushes (game pushes only esi first, ebx/ebp lazily) and the 8-dword ring zeroing (ours LEA ESI base, game direct [eax+off] with an EDX zero). Permuter candidate.
0x001a3110 | 0x29d | NONMATCHING   | 5        | UpdateRacerSection(int key, CTrafficWorldView *world, float t, int idx), __stdcall, key in ECX, rest on the stack (ret 0xc). Whole structure matches; homes differ (game: world=EBP, section=EDI), frame, and callee RefreshTimes 0x1A5790 is NONMATCHING (wrong convention). Permuter candidate.
0x001a1e10 | 0x2dd | not-attempted | 0        | budget; see notes below

Progress check: trafficmodels 26/50 matched (no previously matching function lost); environment 8/14.

New matching rules / findings
- Inline-asm ATan2(y,x) (core/maths.h) spills its args to stack slots in the order of first use inside the arm: a local copy of an operand (`float x = dir[0]`) hoists the spill above the branch. Use the array element in the expression (0x189660). When the second operand is a computed `0.0f - dir[i]` and the first a plain element, the two slot stores come out reversed; a named local for the plain operand inside that arm (`float yy = dir[2];`) restores the game's order.
- `for (n = 0x3E80, i = 0; n; n--, i++) m_ptr[i] = 0xFF;` (two IVs, pointer member reloaded each time) reproduces a count-down loop beside an index (0x1A3EA0); `i < N` gives one IV.
- A float argument passed raw as both `int a` and `float c` to CRoadNode::UpdateLinks (0x1A3110): the original passes the same dword for both; modelled with `*(int *)&t`.
- Inlined copy of TestEdgeBit at 0x1A3110: hand-written static __forceinline helper (EdgeBitSet), the out-of-line 0x1A4150 stays a plain function.

Split corrections: none.

Merge items (shared headers; only additions / padding replaced, offsets of existing fields unchanged, size checks added)
- include/world/trafficnet.h: CTrafficWorld padding replaced with fields (m_drivers[254][0x180] at +0x127D0, m_cars[254][0x50] at +0x2A4D0, m_racerDist[6][254] +0x34454, m_racerFlag +0x35C24, m_36218[6][0x19], m_362AE[6][8], m_36320[8], m_36340, m_36350/m_36356/m_3635C[6], m_laneMask +0x3639C, m_363A0/4/6, m_363A7[2], m_363A9[2], m_363AB, m_numNodes +0x363AD, m_363AE, m_numLights +0x363AF, m_363B0, m_363B1, m_363BC +0x363BC), added `Init()`, `extern unsigned char g_trafficLaneMask[0x3E80]` (0x494F00), `#include <stddef.h>` and three offsetof CheckSize typedefs. The class now extends to 0x363BD.
- g_trafficLaneMask needs a definition in the final build (owner TU: world/trafficmodels; the driver defines it for the harness).
- harness/world/trafficmodels.drv.cpp: g_edgeBits enlarged to 4000, g_trafficLaneMask defined, calls Init() and UpdateRacerSection (both existing driver file edited, not replaced). New stand-in file harness/world/trafficmodels.remove.cpp (CTrafficDriver::Remove, this=ECX); progress.py links it.
- CTrafficSection (src/world/trafficmodels.cpp ~line 960) still has m_00 (= pointer to CLaneSpan array) and m_pad0C (= pointer to ushort array of per-node values) as untyped fields; UpdateRacerSection casts them. CNodeLinks::m_pad0C is a flags byte tested with &2 at 0x1A3110.

Proposed symbols.csv rows
0x00189660,EnvDirToAngle,function,stdcall-ltcg(eax=dir;ecx=angle),medium,p219_world,direction to radial value + diamond angle 0..1 (callers 0x3346E 0x33480 0x33492 0x334A4 0x189386)
0x001A3EA0,CTrafficWorld::Init,function,thiscall-ltcg(eax),medium,p219_world,resets queues/bitmaps/lane mask/edge bits (caller 0x1A1A1A)
0x001A3110,UpdateRacerSection,function,stdcall-ltcg(ecx=key),medium,p219_world,per racer section step or span step (caller 0x1A26EC)
0x00494F00,g_trafficLaneMask,data,u8[0x3E80],medium,p219_world,0xFF = free; CTrafficWorld::m_laneMask points here
0x001A1E10,CTrafficWorld::Release,function,stdcall-ltcg(stack this; and esp -16),low,p219_world,clears nodes, resets 254 drivers and cars, Unregister vehicle stats (not decompiled)

Context pack gaps
- ctxpack gave no struct/field names for the 0x1A3EA0 offsets (CTrafficWorld fields beyond the padding; had to derive the 0x127D0 driver and 0x2A4D0 car arrays from g_trafficDrivers/g_trafficCars addresses).
- ctxpack did not list that 0x1A3110's first param is ECX (key) with `this` the first stack arg; it printed it as a member (ret 0xc + ECX); the 0x1A28B0 neighbour (UpdateTrafficSections) already used the CTrafficWorldView + __stdcall pattern.
- tryfn.py prints every differing function's diff in the TU; harness.py --only still prints all blocks. A diff filter by symbol would save calls.
- src/world/trafficmodels.cpp has `#include <string.h>` at line ~1307 (mid-file); memset earlier in the file failed until a top include was added.
