p39_cam report

va | size | status | attempts | note
0x0015DB50 | 0x109 | NONMATCHING | ~8 | C_vt_003A9384::FillPose (slot 4, ret 8). Frame/regs/case order match; game evaluates GetMatrix() before loading car->m_204 for operator* (ours pushes m_204 first); kind-1 add ends in xmm0 for the shared tail store (ours xmm1)
0x0015DA10 | 0x13b | NONMATCHING | ~8 | C_vt_003A9384::Fill (slot 2, ret 4). Same two differences. Everything else matches (kind-first local, `CMatrix prod = a*b; m = prod;` for case 2)
0x00159A80 | 0x171 | NONMATCHING | 2 | C_vt_003A93BC::Update (slot 4, ret 8). Logic decoded; stand-ins for FlowScanEntries/PosAt/CamLookAt not settled (see below), so diff is mostly call set-up
0x0015F550 | 0x8b  | MATCH | 1 | float __stdcall FovFromDist(float): 10/d -> AtanDeg*0.5 -> ClampF(g_fovMin 0x3F7220=25, g_fovMax 0x3F7224=60). Sibling of SlopeAngle 0x159C10
0x001629A0 | 0x8d  | NONMATCHING | 5 | ShotAllowed2(CShotPick2*, float*): same instrs and branches, only the register for the two stores of p->m_50 is swapped (game: EDX in 0x400 early-return block, ECX in the final)
0x001622C0 | 0x90  | NONMATCHING | 8 | TransformVec4(const CMatrix *m /*EDX*/, const float *v /*ECX*/) -> CVec4 via stack slot, caller-pop: v*M. Frame, convention, 4 float copies match; game loads row0 into XMM4 early and does mulps xmm4,splat; ours splat*row, loaded late

Counts: 1 MATCH / 6 attempted / 6 assigned. Progress after: cameratuning 8/12 (was 7 matching, no regression), C_vt_003A9384 0/2, C_vt_003A93BC 0/1.

New rules / observations
- `#pragma inline_depth(0)` to force one header inline out of line also forces CMatrix::operator=, CVec4::operator=, Vec4Add etc. out of line. Where the game inlines the cheap ones but calls operator*/GetQuat out of line, write the cheap ones with raw .v row copies (const CMatrix &r = f(); m.row[i].v = r.row[i].v reads through EAX) or try /d2:-inlT (inlsweep gave nothing for 0x15DA10).
- `CMatrix prod = a * b; m = prod;` makes the copy read the local slot ([esp+0x50]); `m = a * b;` reads through the returned EAX. Case 2 of Fill/FillPose needed the former.
- Hoisting `unsigned kind = p->m_flags & 0xF;` above the car lookup reordered the loads to the game's (and cut the diff from 72 to 51 lines).
- A class with a vptr and a CVec4 (16-aligned) member pads the vptr to 16: keep the member raw (float[4]) and add an accessor (C_vt_003A93BC::Target()).
- Virtual function symbols vanish (/OPT:REF) unless the driver defines one instance of the class.

Split corrections: none.

Merge items (header owners)
- include/race/placement.h: added `unsigned char m_fovByte;  // +0x19` to CPlacement (inside existing padding, size unchanged).
- include/camera/cameratuning.h: appended FovFromDist, ShotAllowed2/CShotPick2, TransformVec4, extern g_fovMin/g_fovMax (declarations only).
- New headers: include/camera/C_vt_003A9384.h, include/camera/C_vt_003A93BC.h (new files). g_fovMin/g_fovMax and g_camScanSpeed*/g_camUp are defined in the harness drivers only; real definitions live in whichever TU owns 0x3F7104-0x3F7108-0x3F710C, 0x3F7220/24 and 0x414AE0 (.data).
- Conflict risk: name `CamLookAt` (0xBFBE0, carstats.cpp), `FlowScanEntries` forward decl in C_vt_003A93BC.h (race_001.cpp has the definition, no header decl).

Proposed config/symbols.csv rows
0x0015F550,FovFromDist,function,stdcall,medium,p39_cam,float(float d): atan(10/d) in degrees * 0.5 clamped to g_fovMin/g_fovMax (0x3F7220/0x3F7224)
0x001629A0,ShotAllowed2,function,cdecl,medium,p39_cam,variant of ShotAllowed 0x163040 with a 0x50 limit and 0x400/0x800 flag cases
0x001622C0,TransformVec4,function,custom(ecx=v edx=m),medium,p39_cam,v * M with the result through a stack slot; callers 0x163630 0x1C09E0
0x0015DA10,C_vt_003A9384::Fill,function,thiscall,medium,p39_cam,vtable 0x3A9384 slot 2: placement kind 0/1/2 pose into CCamOut
0x0015DB50,C_vt_003A9384::FillPose,function,thiscall,medium,p39_cam,vtable 0x3A9384 slot 4: as Fill, kind 0 does nothing
0x00159A80,C_vt_003A93BC::Update,function,thiscall,medium,p39_cam,vtable 0x3A93BC slot 4: path follow camera, speed from FlowScanEntries count
0x000BFBE0,CamLookAt,function,custom(eax=from ecx=to),medium,p39_cam,returns CMatrix through a stack slot; up vector on the stack (0x414AE0 = 0 1 0 0)
0x00163C90,CCamPathObj::PosAt,function,custom(edx=this eax=slot),medium,p39_cam,CVec4 PosAt(float t) on the path object (length at +0x960); ret 4
0x003F7104,g_camScanSpeed0,data,,medium,p39_cam,float 30.0
0x003F7108,g_camScanSpeedMid,data,,medium,p39_cam,float 12.0
0x003F710C,g_camScanSpeedHigh,data,,medium,p39_cam,float 7.5
0x003F7220,g_fovMin,data,,medium,p39_cam,float 25.0
0x003F7224,g_fovMax,data,,medium,p39_cam,float 60.0
0x00414AE0,g_camUp,data,,medium,p39_cam,CVec4 (0 1 0 0)

Context pack gaps
- Pack said FlowScanEntries "no decl": it is defined in src/race/race_001.cpp with sig (CFlowRecord*, float, float); pack could print that signature.
- 0xBFBE0 arg roles (from, to, ret slot, up) had to be read from its disassembly; pack gave only register sets.
- Pack did not warn that GetMatrix/operator*/GetQuat out-of-line + inline_depth(0) breaks the other inlines.
- 0x15DA10/0x15DB50 are siblings of the 0x15DC60 vtable (3A975C) shape: slot layout could be suggested.
- tools/variants.py takes the TU as `camera/cameratuning` (path under src), pack example implied bare name.
