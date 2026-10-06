p409_vehi report

va         | size  | status                | attempts | note
0x0010D1C0 | 0x2c7 | NONMATCHING           | ~13 (incl. stand-in work) | src/vehicle/crashprops.cpp Func_10D1C0(CRecordTable*, float) __stdcall. Block layout, callees, constants, aligned frame and Length (inline_depth(0)) all agree; remaining diffs: skip-flag store `mov [esp+0x1b],0` hoisted above the last vcall (game: after the cmp 5), racer pointer / angVel copy in EDX/EAX where game uses EAX/EDX, slot-walk pointer EDX vs EDI (callee clobber sets of the not-yet-matching real Func_10CD10/10D490 differ from the game's). TU stays 13/19 (no regression).
0x0010DD20 | 0x7df | not-attempted         | 0        | budget; note the batch size 0x7f0 is wrong, the code ends at 0x10E4FF (0x7df). Existing stand-in in harness/vehicle/crashprops.drv.cpp (this=EBX recipe) is reusable.
0x0011AEF0 | 0xce6 | not-attempted         | 0        | extent is 0x11AEF0-0x11BBD6 (0xce6), not 0x4ff: see split correction.
0x0011BE50 | 0x63a | not-attempted         | 0        | needs `int arg` -> `float dt` in CPlayerCar::Func_11BE50 (include/vehicle/playercar.h:179; game reads [ebp+8] as float and rewrites it) plus new stand-ins for 0x121560 (esi/edi, 3 stack, ret 0xC, x87 return) and 0x123000 (this=ECX, 1 stack, ret 4); 14 callees listed in the pack.

Counts: matched 0 / attempted 1 / assigned 4.

New matching rules
- (0x10D1C0) A stand-in for a leaf whose caller keeps a float constant in XMM5 across the call (game: `movss xmm5,[0.75]` before the loop) must clobber only what the real leaf does: a g_fp() stand-in (clobbers all XMM) moved the constant load into the loop. Copying the real leaf body (views from race_001.cpp) into the stand-in fixed it, and also the integer clobber (EDX) that keeps a loop pointer out of EDX.
- (0x10D1C0) A stand-in `this`=EDI for a method: `int n = g_x; g_fp(); g_a = (int)this; g_b = n; g_fp(); g_c = (int)this; g_x = n; g_b = n;` (local with more uses takes ESI, `this` takes EDI; only plain stores of `this`, never `this + n`, which pushed `this` onto the stack).
- (0x10D1C0) `if (A || (B && C && Call())) S1 else S2` puts S1 last, as the game does; computing the condition into a bool first reverses the layout. `CVec4(x).Length()` inside the condition keeps the 4-dword copy on the tested path only; a named `CVec4 v = x;` hoists the copy above the earlier tests.
- (0x10D1C0) `if (0.0f >= x) {else-arm} else {call}` reproduces `xorps xmm0; comiss xmm0,[x]; jb` ; `0.5f >= t` reproduces `movss xmm1,[0.5]; comiss xmm1,xmm0; jb`.
- (0x10D1C0) Nested-if skip flag with `if (a != 6 && b != 3 && c != 4) { skip = false; if (d != 5) goto done; } skip = true;` matches the game's vcall/compare chain and per-arm `mov al` store; the one-line `||` chain merges the two zero stores.

Split corrections
- 0x0011AEF0: the start list cuts it at 0x11B3F0. Real extent 0x11AEF0-0x11BBD6 (0xce6 bytes); 0x11B3F0 is a false start inside it (EBX, EDI, EBP + XMM1-3 convention noted in carphyscallees.h is the harness's reading of this false start). Fix in config/function_starts_vtable_agent.csv (remove 0x11B3F0 as a start / merge into 0x11AEF0).
- 0x0010DD20: size 0x7df (ends 0x10E4FF), not 0x7f0.
- 0x0010D1C0: size 0x2c7 (ends 0x10D487); Ghidra says 0x2c4.

Merge items for header owners
- include/vehicle/crashprops.h: added declaration `void __stdcall Func_10D1C0(CRecordTable *table, float dt);` (end of file, before #endif).
- include/vehicle/playercar.h:179 `void Func_11BE50(int arg)` should be `float dt` (callers vehicle_001.cpp:294, vehicle_005.cpp:269, stand-ins vehicle_001.standins.cpp:105, vehicle_005.slot0.cpp:80 must follow). Not changed by me.
- src/vehicle/crashprops.cpp now declares locally: `CFlowEntry *FlowFastestEntry(CFlowRecord *rec);` and `extern int g_numLocalRacers;` (candidates for include/race/flowrecord.h and include/game/racers.h) and includes physics/partfx.h.
- New files: harness/vehicle/crashprops.p409.cpp (stand-ins: FlowFastestEntry as real-body leaf with EDX param, CPartDyn::Func_12F820 this=EDI aligned, g_numLocalRacers, g_flowRecords, g_flowCars, g_trackAudio definitions); HarnessEntry10 appended to harness/vehicle/crashprops.drv.cpp.
- 0x40FB4D is g_trackAudio+0x8DD (a byte flag set by Func_10D1C0 and Func_10CD10's neighbours), reached with a raw cast; a named field in CTrackAudio (inside pad884) would be nicer. 0x64ACE8+0xD (SCrashTableInit::m_0d) is the same table as CRecordTable; fields not unified.

Proposed config/symbols.csv rows (only if absent)
0x0010D1C0,Func_10D1C0,function,stdcall(ret 8; table,dt on stack),medium,p409_vehi,per-frame crash-prop timers of racer slot records and flow-car marks (caller 0x110ECB with g_64ACE8); NONMATCHING

Context pack issues
- ctxpack named 0x10D1C0 "Func_10CD10" (wrong function name for the TU entry) and gave 0x2c7 where Ghidra size is 0x2c4.
- ctxpack did not list racerPool[].progress.slot/kind as the fields behind `[edi]` (+0x19BC) and `[racer+0x1920]`; had to derive from racers.h (CRacer::progress at 0x10D0, slot +0x8EC, kind +0x850).
- tryfn.py prints diffs of every differing function of the TU, not just the requested one; the target's section is the last one in the output.
- The pack lists 0x11AEF0's batch size 0x4ff although its own EXTENT note says 0xce6.
