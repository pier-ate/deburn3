Batch p287_phys report

va | size | status | attempts | note
0x00127180 | 0x1bb | MATCH | 4 | CCarView::Func_127180(), this=EAX; five Func_1270D0 calls; locals must be 16-aligned (CVec3A wrapper) to get the `and esp,-16` frame; dir declared before a
0x00187C70 | 0x1cf | NONMATCHING | 6 | FxSub187C70; structure/convention right; game keeps size (xmm4) and 0.5 (xmm5) in registers across the 0x1879E0/0x187AC0 calls, ours reloads: our real FxGlowStreaks/FxGlowStreak bodies clobber more XMM than the game's (game callees touch only xmm0-2)
0x0012D460 | 0x1bb | NONMATCHING | 5 | CPartFxEnd::EdgeAnchor; only this=EDI/index=ESI vs game this=ESI/index=EDI plus the wide flag load one instruction earlier
0x001293D0 | 0x1de | NONMATCHING | 5 | Func_1293D0; frame 0xd4 vs 0xe4, LookBasis return slot/temporary layout and registers differ (see annotation)

New matching rules
- A function with an `and esp,-16` frame whose only aligned callee takes 12-byte locals: declare the locals as an align(16) wrapper (struct __declspec(align(16)) CVec3A : CVec3); plain CVec3 gives an unaligned frame (0x127180).
- PartAnchor 0x128C30 is called as PartAnchor(wide, false): wide = stack arg (pushed dword from a byte local), fromModel = AL = 0. In 0x12D460 the `xor al,al` + pushed flag is that.
- A same-TU real callee compiled in the harness can change the caller's XMM allocation (callee XMM clobber set); stand-ins must clobber exactly the game's XMM set (XmmBusy<n>), and a real-but-NONMATCHING callee may use more XMM than the game's.
- CMatrix by-value param cannot be written in source (aligned formal parameter C2719); use a named copy local.

Split corrections
- 0x12D460 is 0x1bb bytes (ends 0x12D61B, then the 6-entry jump table at 0x12D61C), not 0x1d4.

Merge items for header owners
- include/traffic/carview.h: added `void Func_127180();` to CCarView.
- include/physics/partfx.h: added `CVec4 EdgeAnchor(int edge);` to CPartFxEnd (0x12D460, this=ESI, edge=EAX, slot on stack, ret 4).
- include/physics/partfx.h comment on CPartFxEnd::PartAnchor is right about registers only if read as wide=stack, fromModel=EAX (see rule above).
- include/physics/corona.h: FxSub187C70 declaration unchanged (comment says "not yet decompiled", now defined in src/physics/corona.cpp).
Harness edits: removed the FxSub187C70 stand-in from harness/physics/corona.drv.cpp; commented out PIN_FUNC(FxGlowStreaks/FxGlowStreaksSided) there; CGlowPool::Add stand-in uses XmmBusy3 instead of g_fp (clobbers only xmm0-2); new harness/physics/corona.fx187.cpp (NormaliseLook stand-in + real NormaliseLength); removed the Func_1293D0 stand-in from physics_002.standins.cpp (real body in src now, PIN_FUNC kept), added LookBasis stand-in there; physics_002.drv.cpp got CallEdgeAnchor; physics_001.drv.cpp got HarnessEntry2 (0x127180).
progress.py: physics_001 2/3 (was 1/2), corona 12/27 (unchanged), physics_002 13/30 (unchanged).

Proposed symbols.csv rows
0x00127180,CCarView::SpawnDebrisBurst,function,custom(this=EAX),medium,p287_phys,five Func_1270D0 calls (debris from five car faces)
0x00187C70,FxSub187C70,function,custom(fx=EDI;p=ESI;b=EBX),medium,p287_phys,glow streaks around a car; slots 0-6 by flag bits at +0x58
0x0012D460,CPartFxEnd::EdgeAnchor,function,custom(this=ESI;edge=EAX),medium,p287_phys,nearest point on chain edge + anchor/2; returns CVec4 via stack slot
0x001293D0,Func_1293D0,function,custom(part=EDX;fx,v stack),medium,p287_phys,re-aims pose matrix mats[0x1C+part] at v keeping row lengths
0x004161A0,g_glowVelA,data,,medium,p287_phys,CVec4 1.5 1.5 1.5 0 (FxSub187C70 streak velocity)
0x004161B0,g_glowVelB,data,,medium,p287_phys,CVec4 1 1 1 0
0x004161C0,g_glowVelC,data,,medium,p287_phys,CVec4 1.4 0 0 0
0x004161D0,g_glowVelD,data,,medium,p287_phys,CVec4 1.1 0 0 0
0x004161E0,g_glowVelE,data,,medium,p287_phys,CVec4 1.0 0.9 0 0
0x004161F0,g_glowVelF,data,,medium,p287_phys,CVec4 0.9 0.9 0.9 0

Context pack gaps
- 0x12D460 pack said 0x1d4 bytes; the disassembly (and pack note) shows 0x1bb.
- Pack lacked the jump-table targets for 0x12D460 (decoded by hand from 0x12D61C) and the data vectors at 0x4161A0.. (dumped with xbedata).
- tryfn.py cannot resolve a function whose symbol substring also matches a harness pin (harness_pin_Func_1293D0): needed the full mangled name in the FUNCTION line.
- Pack's "callees" for 0x187C70 did not say the callees' XMM clobber sets (game: 0x1879E0/0x187BE0/0x42B00 use xmm0-2 only), which is what decides the mismatch.
