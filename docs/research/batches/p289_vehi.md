p289_vehi report
================
va | size | status | attempts | note
0x00105BD0 | 0x3f0 | NONMATCHING | 4 | CPlayerCar::Func_105BD0 (src/vehicle/vehicle_001.cpp). Structure, both duplicated racer loops (if kind==0 {if inRace loop} else loop, shared tail), pooled constants, 0x105FC0 call shape all match; differs in register allocation (game: racer ptr EDI, m_matrix in EBX across the Slot5 vcall, stream ptr in a stack slot; ours reloads m_matrix after the call, four IVs). Permuter candidate.
0x0010A490 | 0x441 | NONMATCHING | 3 | Func_10A490 (src/vehicle/C_vt_003B1108.cpp). Formula = 0x10F8D0 + inline R*D*R^T box inertia. Ops match; differs: out-of-line Mat3Mul convention (our 0x109040 is NONMATCHING: ret slot/a/b registers differ), zero const XMM1 (ours XMM7), MaxF temp slots, frame 0xEC vs 0xFC. Permuter candidate once 0x109040 matches.
0x0018CBC0 | 0x452 | NONMATCHING | 2 | Func_18CBC0 (src/vehicle/vehiclemodel.cpp). Arena (bump allocator) copy of g_streamIndex tables out of a locked block. Structure decoded; ours keeps the arena fields (flag/base/end/cursor/align/result at [esp+0x24..0x3c]) in registers, the game keeps them in memory and has an `and esp,-16` frame + double Release call on failure exits. cmovne size select DOES reproduce from `g_localOwnerId==2 ? a.pad : b.pad` (VC 7.1 /G6 emits cmov for a ?: of two memory loads).
0x00107950 | 0x533 | not-attempted | 0 | no src written. Large aligned function (own realign frame with EBX=orig esp, 10 stack args, add esp,0x28 at the caller 0x109F34/0x126E29): four chained ClipPolyAxis (0x1B09C0) calls over a 0x300-byte buffers, transforms via 0x13CA0/0x31330/0x11640 out of line, and Criterion inline-asm style minps/maxps through pointer copies (`mov esi,[ebp-0xc0]; mov [ebp-0x50],esi` dword shuffles). Not feasible in the batch budget.

Totals: attempted 3, matched 0, assigned 4.

New matching rules / observations
- tools/harness.py FUNC_RE: the `// FUNCTION: 0x..` line must sit DIRECTLY above the function signature (only // comments and blank lines may be between); a struct/helper between the annotation and the function makes the harness pick the first '(' after it (symbol "?allocator@@ not found" / wrong function). Put helper types above the annotation comment block.
- Output of tryfn/harness: a function's diff block is printed BEFORE its "0x... name: differs" line (the block above the line belongs to that function).
- 0x105BD0: a loop that appears twice in the game (two arms of `if (kind==0) { if (inRace) loop } else loop` converging on a shared tail) is reproduced by a __forceinline helper called in both arms with a shared post-loop block (found-flag bool selecting the special arm).
- 0x18CBC0: `x ? memA : memB` of two int loads gives `cmovne` under /G6 (not hand asm).
- 0x10A490: `-Abs(j)` (surfaces.cpp 0x10F8D0 form) and `d = Mat3Mul(d, rt); d = Mat3Mul(r, d);` reproduce the game's fabs/fchs and the in-place D copies; per-axis `1/((a*a+b*b)*m*0.5f)` with squares inline.

Split corrections
- none. (0x105FC0 is a separate function in the vehicle_001 TU, not decompiled; 0x105BD0 is 0x3f0 bytes, Ghidra's 0x12d size in build/decomp is wrong.)

Merge items for header owners
- none (no shared headers changed). New file-local view structs: CNearCarView/CNearDriverView/CNearSlotCarView/CNearResult (vehicle_001.cpp), CHitBoxCar/CHitMassCar (C_vt_003B1108.cpp), SStreamArena/SStreamCopy/SStreamIndexView/SStreamRun (vehiclemodel.cpp). Suggest: SStreamIndex (world/worldstream.h) gets +0x36 byte, +0x40 ushort, +0x44/+0x48/+0x4C/+0x50 pointers; Func_10A490's 6th parameter is a float (restitution) passed as int `stamp` by surfaces.cpp (g_netClockTick is probably a float global).
- Declarations added: Func_105FC0 (__stdcall, file-local declaration in vehicle_001.cpp; stand-in harness/vehicle/vehicle_001.p289.cpp), Func_18CBC0 and Func_10A490 are non-static free functions (surfaces.cpp already declares 10A490).

Files touched
- src/vehicle/vehicle_001.cpp (+Func_105BD0, include vehicle/vehiclemodel.h), src/vehicle/C_vt_003B1108.cpp (+Func_10A490), src/vehicle/vehiclemodel.cpp (+Func_18CBC0, includes game/locks.h app/feloadtask.h app/racetask.h cg1/audioengine.h string.h).
- harness: vehicle_001.standins.cpp (removed the old 0x105BD0 stand-in), NEW vehicle_001.p289.cpp (0x105FC0, WorldSectionAt, g_worldStreams), C_vt_003B1108.drv.cpp (+HarnessEntry6), vehiclemodel.drv.cpp (+HarnessEntryArena), NEW vehiclemodel.p289.cpp (CLock::TryAcquire, CFeStreamBuffer::Release, GetOnlineMemHooks, lock/hook globals).
- Progress after: vehicle_001 7/17, C_vt_003B1108 12/27, vehiclemodel 19/33, surfaces 15/26 (no regression; matched counts unchanged).

Proposed config/symbols.csv rows
0x00105BD0,CPlayerCar::Func_105BD0,function,thiscall-esi,medium,p289_vehi,picks nearest local racer to the followed car; derives follow/blend flags and m_1534 ramp
0x00105FC0,Func_105FC0,function,custom-eax-xmm1-stdcall2,low,p289_vehi,racer in EAX; distance XMM1; stack car and CNearResult out; ret 8
0x0010A490,Func_10A490,function,custom-edi-esi-stdcall5,medium,p289_vehi,two-body collision impulse with inline R*D*R^T box inertia; returns j in XMM0; ret 0x14
0x0018CBC0,Func_18CBC0,function,custom-eax,medium,p289_vehi,copies g_streamIndex tables into a locked arena block (bump allocator); false only if the lock fails
0x003FA4D4,g_lockOwner2,data,,medium,p289_vehi,CLock (size word at +8) used when g_localOwnerId==2
0x003FA014,g_lockOther,data,,medium,p289_vehi,CLock used otherwise

Context pack gaps
- 0x105FC0 shown as callee with "no decl" and a stand-in pointing at p170.cpp:1, but that file has no definition of it (just a header comment); the pack should say "no stand-in".
- The pack's "stand-in" for 0x105BD0 existed in vehicle_001.standins.cpp but isn't listed; it must be removed when the real body lands (otherwise duplicate symbol).
- g_numLocalRacers/g_racers are listed "no decl" but are g_raceState.numLocal / racerPool in game/racers.h (the 0x106370 code already uses them).
- Func_10A490's existing declaration lives in surfaces.cpp (not in include/), pack said "no decl" for the callee side; the pack did not mention that it takes a float in the int `stamp` slot.
