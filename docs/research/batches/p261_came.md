p261_came report (src/camera/cameratuning.cpp; progress.py cameratuning: 13/26 before, 14/30 after, no regression)

va | size | status | attempts | note
0x00162070 | 0x242 | MATCH | 3 | HermiteBasis: unrolled 4 rows of Vec4Add(Vec4Add(Vec4Add(g.row[0]*k[4i], g.row[1]*k[4i+1]), g.row[2]*k[..]), g.row[3]*k[..]); CONV_STACK(k). Defined above the `#if 0` block (the old driver stand-in was removed; the driver calls it from CallVecs like CKey::Hermite at 0x1636E7).
0x00161DE0 | 0x26f (batch said 0x284) | NONMATCHING | 6 | KfsLoadStep(CKfsLoad *ld, void *volatile buf, int mode) __stdcall: convention (mode=EAX, ret 8, buf reloaded) and state machine match; game: ld=EBX, mode=ESI, 0=EDI, rec=EBP, frame 0x50; ours ld=ESI, mode=EDI, 0=EBX, frame 0x20.
0x00160840 | 0x289 | NONMATCHING | 4 | InitSlot: all calls/blocks match; in the Look Back block the game stores the 3 zeros at +0..+8 BEFORE the pushes of group/name, ours after. Permuter candidate.
0x0015F270 | 0x2d7 | NONMATCHING | 4 | C_vt_003A94FC::Update(CCamOut*, float) (vtable slot 4), semantics reconstructed (orbit camera around the followed car). this=ECX direct in game vs EBX copy in ours, frame 0x114 vs 0xf4 (slot reuse). Permuter candidate.

New matching rules
- A header inline that contains `__asm` (TransformPoint, GetQuat) stays out of line without inline_depth(0); `#pragma inline_depth(0)` also stops __forceinline wrappers from expanding (they became calls), so it can't be combined with "keep Sin/Cos/MinF inline". Plain default inlining already gives call 0x13ca0/0x11640/0x11b10 here.
- A class that introduces a vptr and has an `align(16)` member (CMatrix) pads the vptr to 16: store the matrix as `float m_matRaw[16]` plus an accessor (as C_vt_003A93BC does).
- `#pragma` lines between `// FUNCTION:` and the definition make the harness parse the pragma as the symbol ("?inline_depth@@: symbol not found"): put pragmas above the annotation.
- An unreferenced real function in src (HermiteBasis) is dropped by the harness link ("symbol not found") unless the driver calls it; do not PIN_FUNC a custom-convention (EAX/EDX) function, call it from a noinline helper.

Split corrections
- 0x161DE0 ends at 0x16204F (size 0x26F), not 0x284 (the jump table 0x162050-0x162064 follows).

Merge items (include/ additions only)
- include/camera/cameratuning.h: added `class CFile; struct CKfsLoad {pad 0x3C; CFile *m_file; int m_state; int m_size;}; int __stdcall KfsLoadStep(CKfsLoad *ld, void *buf, int mode);` (at the end of the file). The definition's buf is `void *volatile`: the header declaration says `void *buf` (top-level volatile does not change the signature).
- NEW header include/camera/C_vt_003A94FC.h (class C_vt_003A94FC, CFollowCar, CFollowLive; vtable 0x3A94FC, slot 4 = Update; matrix kept raw at +0x10, Mat() accessor). Owner: this batch.
- src/camera/cameratuning.cpp now also includes cg1/hddfile.h, core/loadqueue.h, game/racers.h, stdio.h and declares locally `int FindVehicleIndex(CgsID)` and `extern CgsID g_tourEvent` (assets/vehicledb.h and frontend/online/screens_C_vt_003ABF34.h redefine CVehicle / conflict with vehiclesim.h).
- Harness (not shared): harness/camera/cameratuning.drv.cpp gained Register/RegisterFloat/LookBasis/OpenFile/FindVehicleIndex stand-ins, g_tourEvent/g_raceState/g_fileDevice globals, C_vt_003A94FC slot stand-ins + `g_chase`; new harness/camera/cameratuning.sprintf.nogl.cpp. Any other harness that #includes src/camera/cameratuning.cpp (grep before merging) needs: CValueRegistry::Register/RegisterFloat, LookBasis, CFileDevice::OpenFile, sprintf, FindVehicleIndex, g_tourEvent, g_raceState, g_fileDevice, C_vt_003A94FC::V00..V03 (the real InitSlot replaced the driver's InitSlot stand-in; PosAt/AcquireSlot users that stand in InitSlot must now not).

Proposed symbols.csv rows (only addresses not already present; please dedupe)
0x00160840,InitSlot,function,custom(eax=slot),medium,p261_came,registers the replay camera slot's six ValueDB camera-offset values
0x00161DE0,KfsLoadStep,function,stdcall+eax(mode),medium,p261_came,Data\Intro/After/Replay.kfs clip loader state machine (ld at 0x47A0D0)
0x00162070,HermiteBasis,function,stdcall(edx=g;eax=ret),high,p261_came,4x4 product k*g for the Hermite basis
0x0015F270,C_vt_003A94FC::Update,function,thiscall,medium,p261_came,orbit camera around the followed car (vtable 0x3A94FC slot 4)

Context pack gaps
- Pack said 0x161DE0 is 0x284 bytes; disassembly ends at 0x16204F.
- No pack entry for the 0x161DE0 callers' first stack arg (0x47A0D0 loader object) or the vtable class of 0x15F270 (needed a new header); the pack listed CGameMode as the base but the object has its own layout (vptr, matrix at +0x10).
- Pack's "relevant headers" for 0x161DE0 (assets/vehicledb.h, screens_C_vt_003ABF34.h) cannot be included in cameratuning.cpp (CVehicle redefinition / header conflicts).
