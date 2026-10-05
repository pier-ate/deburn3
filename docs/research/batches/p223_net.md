p223_net report
va | size | status | attempts | note
0x00100CD0 | 0x1a8 | MATCH | 1 | CNetPlayer::RegisterMessages (new member, this=EAX); uses real NetPlayerAddSlot body as drv stand-in
0x00100950 | 0x1ae | NONMATCHING | 6 | CNetPlayer::Func_100950; flow right; g_audioTime must be escaped in drv; remaining: clock load via ECX then mov edx,ecx, type/stamp/flags store order
0x000FF650 | 0x1d3 | NONMATCHING | 5 | MatrixAxisAngle(axis=EAX, angle stack, pos=EDI, m=ESI); only first 14 instr scheduling (trace sum vs store v.x); d0/d1/d2 temps fixed the Vec4Sub block
0x001014F0 | 0x202 | NONMATCHING | 3 | ApplyCarPose(n=EAX, p, e stack, ret 8); blocked by NONMATCHING CPoseMatrix::Unpack call set-up

New rules: g_audioTime must be address-taken in the drv (harness_escape) for the original's per-use reloads (0x100950). Vec4Sub results into d0,d1,d2 locals before assigning rows reproduces the all-loads-first subps schedule (0xFF650).
Split corrections: none.
Merge items: include/net/netsession_min.h: added `void RegisterMessages();` to CNetPlayer (after Func_100950). Func_100950 stand-in removed from harness/net/C_vt_003AC6E8.drv.cpp (now defined in src).
Coordinator note: hud/hud_009 DRIFT (0x53300,0x53420,0x538B0) persists with my header edit removed, so it is not caused by this batch.
symbols.csv rows:
0x00100CD0,CNetPlayer::RegisterMessages,function,custom(this=EAX),medium,p223_net,installs message slots
0x000FF650,MatrixAxisAngle,function,custom(axis=EAX pos=EDI m=ESI angle stack),medium,p223_net,matrix to axis/angle/translation
0x001014F0,ApplyCarPose,function,stdcall custom(n=EAX),medium,p223_net,apply snapshot car pose to pose ring
0x000FDBA0 and 0x000FE100 handlers are not decompiled (declared in src as HandleJoinInfo/HandleFE100).
Pack gaps: none significant; pack didn't name 0xFE100 handler or note that Unpack's NONMATCHING state blocks 0x1014F0.
