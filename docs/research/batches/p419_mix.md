Batch p419_mix report

va | size | status | attempts | note
0x0017D0F0 | 0xf9  | MATCH | 3 | CEnvChannel::Update (src/fx/C_vt_003B122C.cpp). Needed: car vec copy BEFORE the m_60 load; if/else with two EnvChannelApply calls (true/false) instead of a bool temp (one shared call + jne/mov al,1/xor al,al). Stand-in 0x125790 in harness: ALIGN_NEED + CONV_STACK(target).
0x0017E150 | 0x16e | NONMATCHING | 5 | BreakerAddHit (src/fx/fx_002.cpp). Only register roles in 3 clamp tails differ (game loads g_breakerTotals before cvtsi2ss, total in ESI/cap in EDX). Tried: caps hoisted vs re-read, zero-arm-first if/else, t0/t1 locals, +=.
0x0017DD20 | 0x183 | NONMATCHING | 3 | CBreakerState::Func_17DD20. ret 0xC and structure agree (CONV_STACK(other)); float regalloc differs (game keeps 1.0f in XMM5, loads T1[ib],T0[ib] first).
0x0017E2F0 | 0x192 | NONMATCHING | 2 | CRacerTags::Draw. Frame 0x534 vs 0x564; ring walk based on m_recentTimes not m_recentCars; harness qsort stand-in gets a register convention (needs a nogl/opaque stand-in). First pass.
0x0017D790 | 0x1e3 | NONMATCHING | 4 | C_vt_003B122C::Init (vtable slot 1). Structure identical; ours hoists zero into EBX (esc50 zero-store count), game uses immediates/EDX/AX and EBX as the 0x438 pointer walker.

Matched 1 / attempted 5 / assigned 5. progress.py: C_vt_003B122C 12/17 (was 11/14), fx_002 2/4 (was 2/2); no regressions.

New matching rules / findings
- 0x17D0F0: a bool arg from `x == 2` in a call whose ARG register is AL: write the call in both arms of if/else (true/false) to get the game's `jne; mov al,1; jmp; xor al,al; call` tail.
- Object at 0x739C60 has a vptr at +0 (vtable 0x3B122C, 5 slots: 0,2,3,4 = NullFunction, slot 1 = Init 0x17D790). CBreakerState (fxtypes.h) m_00 is that vptr. Its m_awards[5][5]/m_4a8/m_numAwards views are wrong: real layout is awards[2][5]@0x438, int[2]@0x460, recentCars[8]@0x468, recentTimes[8]@0x488, recentHead byte@0x4A8, flags3[2][3]@0x4A9, numCars@0x4AF, hit[0x42]@0x4B0, three byte[2] arrays @0x4F2/0x4F4/0x4F6, bytes @0x4F8..0x4FB. New class C_vt_003B122C in include/fx/fxtypes.h (CheckSize 0x4fc).

Split corrections: none (all five addresses are inside their tu_split ranges).

Merge items (include/ only additions, except the one noted)
- include/fx/fxtypes.h: added class C_vt_003B122C, g_breakerTotals decl, BreakerAddHit decl.
- include/world/worldenv.h: added g_envSlotValue[] (0x7353E8, int per racer slot; playercarrumble.cpp declares the same address as unsigned char g_finishKind[]), EnvChannelApply decl (0x125790).
- include/fx/racertags.h: CHANGED existing field CTagEntry::age int -> float (only users: fx_002.cpp, harness/fx/fx_002.drv.cpp).
- Harness: C_vt_003B122C.drv.cpp got stand-ins EnvChannelApply and globals g_slotCars/g_envSlotValue/g_session/g_vtObj; fx_002.drv.cpp got stand-ins for HudBeginBatch, Set2DMode, Set2DStateB, qsort, CHudCar::DrawTag, C_vt_003B122C::Init, plus globals g_currentView/g_tagText/g_breakerTotals/g_752D80/g_audioTime/g_crashSetup2P/g_raceState/g_session. The old Draw stand-in was removed (real body in src now).
- src/fx/fx_002.cpp defines a local `struct CHudCar` (same member as vehicle_012.cpp) and `g_tagText` is only extern (0x735550, needs a data owner).

Proposed symbols.csv rows
0x00735550,g_tagText,data,,low,p419_mix,tag text block passed to CHudCar::DrawTag by CRacerTags::Draw
0x0055A288,g_breakerTotals,data,,medium,p419_mix,int[2] running crash breaker totals (player 0/1) capped at racerPool[p]+0x1754
0x007353E8,g_envSlotValue,data,,low,p419_mix,int per racer slot written by CEnvChannel::Update (same address as g_finishKind bytes)
0x0017D790,C_vt_003B122C::Init,func,thiscall,medium,p419_mix,vtable 0x3B122C slot 1; resets the crash breaker object
0x0017E150,BreakerAddHit,func,custom,medium,p419_mix,state=EAX car=ECX; ring of last 8 hits + running totals
0x0017E2F0,CRacerTags::Draw,func,custom,medium,p419_mix,this=EAX; sorts the recent-hit cars by distance and draws tags via CHudCar::DrawTag
0x00125790,EnvChannelApply,func,custom,low,p419_mix,flag=AL ch=EDI car=ESI target on stack ret 4; realigns stack

Context pack gaps
- Pack gave CBreakerState's wrong views (m_awards/m_4a8) for 0x17E150/0x17E2F0/0x17D790; no hint that the object has a vptr and that 0x17D790 is its vtable slot 1.
- 0x125790 had no decl or stand-in; its convention (flag=AL, ch=EDI, car=ESI) had to be inferred from the disassembly.
- 0x17E2F0 callee DrawTag's class (CHudCar) is only declared inside src/vehicle/vehicle_012.cpp, not in a header.
- Draw's qsort stand-in needs a non-LTCG (nogl) file; pack points to ai_016.drv.cpp but that one is compiled /GL there too.
