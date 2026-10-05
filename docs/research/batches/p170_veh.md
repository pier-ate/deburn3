p170_veh report

va | size | status | attempts | note
0x00106150 | 0x13f | NONMATCHING | 6 | CPlayerCar::Func_106150 (car reset). Only scheduling: game stores the flags byte, then m_212=0, after `lea edx`; ours hoists m_212 above. Also `pop edi` placement at the tail. Same pattern as 0x104840.
0x0010C0D0 | 0x141 | NONMATCHING | 2 | ClipSegmentsToPlanes. Body shape agrees (ping-pong buffers, dedupe loop with inline AbsVec asm); register homes differ because the callee ClipSegmentsByPlane (0x10C220, itself NONMATCHING) takes plane in EAX here, game ECX/EDX.
0x0018EF10 | 0x144 | NONMATCHING | 8 | CHudCar::DrawTag. 22 diff lines left, all at entry: game loads car+0x204 between the height load and the global store; ours after the store.
0x0010BE70 | 0x18c | NONMATCHING | 3 | ClipRayToPlanes: ClipRayToHull (0x10BCC0) over an explicit plane array (hull replaced by planes+numPlanes in DL). Same SSE register-role near-miss as 0x10BCC0. Frame size now equal.
0x00105FC0 | 0x18f | not-attempted | 0 | budget; 5 float constants table at 0x39A858 (1600,...), cmov-based search loop, RacerAhead(esi=eax+0x10D0, edi=[ebx+0x1568]+0x10D0), ret 8, xmm1 float param.

Matched 0 / attempted 4 / assigned 5. No regressions (progress.py vehicle_001 7/13, vehicle_004 3/11, vehicle_012 0/2).

New rules / findings
- 0x10BCC0 and 0x10BE70: the local depth[] array is 39 floats, not 43 (frame sizes then equal 0xC8 / 0xCC). Fixed in src; ClipRayToHull note updated.
- A stand-in for a callee-pop (ret N) function that takes one register param in EDX and no ECX param: `__stdcall` free function whose first statement is `Sink(0,(int)pos)` with a PIN_FUNC'd `__fastcall Sink(int,int)`; a dummy `__fastcall` first param makes the caller emit `xor ecx,ecx`. (0x18F060 stand-in, harness/vehicle/vehicle_012.p170.cpp)
- Bounded wide-string copy into a global buffer (0x18EF10): `*d=*s; for(;;){ if(!*s) goto done; s++; c=*s; d++; *d=c; if (d<&buf[63]) continue; buf[63]=0; break; } done:` reproduced the loop exactly (top test, jb back-edge, store after the 0 check). `s++; c=*s; d++` order gives the game's add eax/add ecx order.
- A stack-passed int that is used several times after calls comes back as EBX register param unless CONV_STACK(money) (0x18EF10 money).
- The 0x10BE70 inline abs mask idiom (mov esi,[esp+1C]; andps xmm0,[esi]) is the AbsVec helper expanded again (HAND-ASM static __forceinline in vehicle_004.cpp).

Split corrections: none.

Merge items (headers)
- include/vehicle/playercar.h: added `void Func_106150();` to CPlayerCar.
- include/vehicle/collisionhull.h: added `ClipSegmentsToPlanes(...)` (0x10C0D0) and `ClipRayToPlanes(...)` (0x10BE70) declarations.
- Changed CHudCar::DrawTag's declaration in src/vehicle/vehicle_012.cpp (local struct): (int idx, void *tags, int money, float scale, bool flag); standin DrawTag removed from harness/vehicle/vehicle_012.standins.cpp (now the real body); callees in harness/vehicle/vehicle_012.p170.cpp.
- New externs declared in src (definitions are harness-only until datadefs assigns them): g_clipBuf[2][0x78] CVec4 @0x5A53C0 (vehicle_004.cpp; defined in harness/vehicle/vehicle_004.drv.cpp), g_hudTagHeight @0x494E70, g_hudTagName[64] @0x494E78, g_hudCarText @0x3A00C8, g_hudTrafficText @0x3A0970 (vehicle_012.cpp), g_racerTimers local view CRacerTimerRec (vehicle_001.cpp; hud/countdownwidget.h clashes with playercar.h).
- 0x106150 uses the g_session+0x1B8 vtable slot 44 (+0xB0) via a local CSessionModeV44 (crashprops.cpp has the slot-40 view): candidates for one shared header.

Proposed symbols.csv rows
0x0010C0D0,ClipSegmentsToPlanes,func,custom(src=EAX count=EDX; out planes numPlanes on stack),medium,p170_veh,clips segment list against planes in turn then dedupes into out; returns count
0x0010BE70,ClipRayToPlanes,func,custom(plane=EDI dir=ECX start=ESI numPlanes=DL; planes on stack),medium,p170_veh,ClipRayToHull over explicit planes
0x00106150,CPlayerCar::Func_106150,func,this=EAX,medium,p170_veh,car reset: timer/slot clear or ResetRacerSlot; forces; wheel flags; racer +19C0/19D0
0x005A53C0,g_clipBuf,data,,medium,p170_veh,two 0x780-byte CVec4 ping-pong buffers
0x00494E70,g_hudTagHeight,data,,medium,p170_veh,float set by CHudCar::DrawTag
0x00494E78,g_hudTagName,data,,medium,p170_veh,64 wchar tag name buffer
0x0018F060,DrawTagSprite,func,custom(pos=EDX; 9 stack args ret 0x24),medium,p170_veh,draws a car tag (not decompiled; callee of DrawTag)

Context pack issues
- 0x10C0D0 convention line omitted that EAX = src and EDX = count are both forwarded; had to infer the stack-param order from the caller site.
- For 0x18EF10 the pack's callee list lacks text-id tables (0x3A00C8/0x3A0970) and the 0x494E78 buffer extent; the existing CHudCar::DrawTag signature in src was wrong (`int zero` is a bool read as a byte, money is a stack param).
- tryfn output prints each function's label AFTER its diff body: easy to attribute diffs to the wrong function.
