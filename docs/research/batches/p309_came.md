Batch p309_came report

va | size | status | attempts | note
0x00160080 | 0x608 | NONMATCHING | 1 | C_vt_003A9AB8::V04(CCamOut*, float) in src/camera/cameratuning.cpp. Written from asm + Ghidra (same algorithm as Prepare 0x15A970 on a local matrix); compiles and links in the harness, diff not iterated (318/334 diff lines, misaligned). New header include/camera/C_vt_003A9AB8.h (placeholder class: m_10 racer index, m_20 inhibit flag) + driver stand-ins.
0x0015A030 | 0x6b9 | NONMATCHING | 3 | CCamRig::Resume(float dt). Dispatch, kinds 0/4/5/6 half (operator=, TransformPoint, Solve, CamLookAt) match instruction-for-instruction up to frame offsets. Differs: stack layout of temporaries (game: op*/Rotation ret temps at +0x80/+0xE0/+0x120, rot copy +0x40, Length temp +0x30, d +0x20; ours packed differently) and the XMM numbering that follows (d xmm4 vs xmm3, RAD_TO_DEG xmm6 vs xmm5).
0x0015A970 | 0x784 | NONMATCHING | 6 | CCamRig::Prepare(float f). Dispatch (test/cmp 1-3/sub-dec chain), [edi+0xC8] reloads, case 4/5/6 half match. Differs: the game calls CVec4::Length OUT OF LINE (0x13C10) for the SlopeAngle argument but inlines the other two; we inline all three. inline_depth(0) is no help because it also stops Abs/ATan2/Sqrt/Dot expanding (and __forceinline wrappers are not expanded under depth 0 either). eye/dir slots swapped (+0x20/+0x30).
0x0015E550 | 0x9b0 | NONMATCHING | 1 | C_vt_003A9C28::V04(CCamOut*, float dt): the damped version of Fill (0x15E060). Semantics reconstructed from Ghidra + asm (pow loop, pitch/yaw blends, fov/pull-back, PlaceAt below 50 mph); one build, diff ~500 lines, not iterated (budget).

Matched 0 / attempted 4 / assigned 4. Regression check: progress.py cameratuning 15/36 (was 15 matching), progress.py C_vt_003A93D0 7/15 (was 7), no DRIFT lines after annotating.

New matching rules / findings
- The inline_depth(0) region of src/camera/C_vt_003A93D0.cpp (Solve..Fill) cannot express "Length out of line, Abs/ATan2/Sqrt/Dot inline": the asm helpers (core/maths.h) only expand at default depth, and __forceinline wrappers do not survive depth 0. Bracket a function that needs the asm helpers with `#pragma inline_depth()` ... `#pragma inline_depth(0)` (as CamReseed already does); an out-of-line header inline then cannot be forced (0x15A970 stays NONMATCHING on that).
- A "kind" member read at the top and again after calls: use the member (v->m_c8) at every use instead of an int local, otherwise we spill it ([esp+0x18]) and the compares differ.
- Rotation temp pattern: the game copies the Rotation() result into a named CMatrix local (4 movaps via EAX) and then passes its address to operator*: `CMatrix rot; rot = CMatrix::Rotation(axis, a); m = m * rot;`.
- 0x15A030 / 0x15A970 / 0x160080 share an algorithm: aim matrix steered by capped yaw/pitch steps (step from b8 or the fov times constants), roll levelled (|m.row0.y| <= 1.5258789e-05: roll = dot(row1, g_camUp) < 0 ? 180 : 0, else minus asin-degrees), Orthonormalise (0xFF270, matrix in ESI) at the end.
- CCamRig+0xC8 is the camera kind (the Start() `a` parameter), distinct from m_mode at +0xCC.
- CCamRig::Resume's stack arg is a float (divss [ebp+8]) although Start/FlowShotSetup pass an int parameter: callers now use Resume(*(float *)&b) (the raw dword is pushed unchanged). The real parameter of Start's `b` and FlowShotSetup's `x74` is a float dt (merge item below).

Split corrections
- None. Resume is 0x15A030-0x15A6E9 (0x6b9 bytes; the task listed 0x6d8; 0x15A6EC-0x15A707 is its jump table, 7 dwords, entries for cases 1-3 point at the default).

Merge items for header owners (additions or signature updates I made)
- include/camera/C_vt_003A93D0.h: CCamRig::Resume(int a) -> Resume(float dt) (updated both callers in src/camera/C_vt_003A93D0.cpp and the driver); added externs g_camLimitA 0x3F7110, g_camStepA 0x3F7114, g_camScanSpeedA 0x3F7118, g_camLimitB 0x3F711C, g_camStepB 0x3F7120, g_camScanSpeedB 0x3F7124, g_camSlopeBlend 0x3F7130. The driver defines them; ltcgfull/data-definition owners must define them with 0.3, 0.1, 15.0, 0.1, 0.1, 40.0, 0.2.
- include/camera/C_vt_003A9C28.h: V04() -> V04(CCamOut *out, float dt) (the cameratuning.drv.cpp stand-in was removed: src now defines it); added externs g_camFramesPerSec 0x3F720C (60), g_camMountFovHigh 0x3F7210 (110), g_camMountPull 0x3F7218 (2.3), g_camMountSpeedMax 0x3F721C (50).
- NEW include/camera/C_vt_003A9AB8.h (placeholder class for vtable 0x3A9AB8, slot 4 = 0x160080).
- src/camera/cameratuning.cpp now includes input/options.h (g_pal50Hz 0x45B9C0) and declares g_camAimLimit 0x3F7228 (0.2) / g_camAimStep 0x3F722C (0.3) locally; Orthonormalise is declared locally in both camera TUs (src/net/C_vt_003AC6E8.cpp owns it; no shared declaration exists).
- harness/camera/cameratuning.drv.cpp: added _CIpow stub (naked), g_pal50Hz, Orthonormalise stand-in, C_vt_003A9AB8 vtable stubs, constants. harness/camera/C_vt_003A93D0.drv.cpp: removed the Prepare and Resume stand-ins; added CamLookAt, g_camUp, Orthonormalise stand-ins and a Resume call in HarnessEntry.

Proposed config/symbols.csv rows (verify against the file before merging)
0x0015A030,CCamRig::Resume,function,thiscall,medium,p309_came,"this=EDI ret 4; float dt; re-aims the rig matrix by camera kind m_c8 (0/4 subject, 5 mirrored look point, 6 Solve, 1-3 chase)"
0x0015A970,CCamRig::Prepare,function,thiscall,medium,p309_came,"this=EDI ret 4; float dt; per-frame version of Resume with Orthonormalise"
0x00160080,C_vt_003A9AB8::V04,function,thiscall,medium,p309_came,"vtable 0x3A9AB8 slot 4; ret 8 (CCamOut*, float dt); aims out at racer m_10"
0x0015E550,C_vt_003A9C28::V04,function,thiscall,medium,p309_came,"vtable 0x3A9C28 slot 4; ret 8 (CCamOut*, float dt); damped Fill"
0x003F7110,g_camLimitA,data,float,medium,p309_came,"0.3 Resume/Prepare yaw step scale (kinds 1,3)"
0x003F7114,g_camStepA,data,float,medium,p309_came,"0.1 Resume/Prepare pitch step scale (kinds 1,3)"
0x003F7118,g_camScanSpeedA,data,float,medium,p309_came,"15.0 slope numerator, kind 1"
0x003F711C,g_camLimitB,data,float,medium,p309_came,"0.1 yaw step scale, kind 2"
0x003F7120,g_camStepB,data,float,medium,p309_came,"0.1 pitch step scale, kind 2"
0x003F7124,g_camScanSpeedB,data,float,medium,p309_came,"40.0 slope numerator, kind 2"
0x003F7130,g_camSlopeBlend,data,float,medium,p309_came,"0.2 blend of m_b8 toward the slope angle"
0x003F7228,g_camAimLimit,data,float,medium,p309_came,"0.2 yaw cap scale in C_vt_003A9AB8::V04"
0x003F722C,g_camAimStep,data,float,medium,p309_came,"0.3 pitch cap scale in C_vt_003A9AB8::V04"
0x003F720C,g_camFramesPerSec,data,float,medium,p309_came,"60.0 damping steps per second in C_vt_003A9C28::V04"
0x003F7210,g_camMountFovHigh,data,float,medium,p309_came,"110.0 fov at +0x11AC == 0"
0x003F7218,g_camMountPull,data,float,medium,p309_came,"2.3 pull-back scale"
0x003F721C,g_camMountSpeedMax,data,float,medium,p309_came,"50.0 mph threshold for PlaceAt"

Context pack notes (for tools/ctxpack.py)
- tryfn.py prints the diff of every differing function in the TU (hundreds of lines), not only the requested one, and the diff precedes its header line. I used a small filter script (build/agent_p309_came/run.sh).
- Prepare/Resume stand-ins lived inside the driver (drv.cpp), not in a stand-in file: defining the real function gives LNK2005 until the driver copy is removed. The pack should flag driver-embedded stand-ins of the targets.
- The pack shows the 0x3A9C28 slot 4 as V04() although it is callee-pop 8.
- No class existed for vtable 0x3A9AB8 (pack says only "9 vtables share the interface"); I created one.
- 0x15E550 calls 0x244E9C (thunk to the CRT pow, _CIpow); the pack called it "?" without naming it, so the harness needed a _CIpow stub (copied from harness/camera/C_vt_003AA118.drv.cpp).
