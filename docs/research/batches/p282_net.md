p282_net report (src/net/C_vt_003AC6E8.cpp)

va         | size  | status      | attempts | note
0x000FFF00 | 0x3ec | NONMATCHING | 4  | CNetPlayer::Func_FFF00(owner=EAX, value stack, this=ECX, ret 4). 8 of 161 instrs differ: orig emits `lea eax,[esi+0x6f8]` before the 0x1740 header stores, mine after them. Everything else (regs, ResetBoundsAndMsg x2, 20 inlined CNetMsgHeader::Reset) agrees. Permuter candidate.
0x00103150 | 0x50f | NONMATCHING | 9  | CPoseMatrix::Pack(msg, tag, vel1, vel2) this=EAX ret 0x10 (inverse of Unpack). Structure/_ftol2/direct bound loads match; differs in stack-slot layout (orig c1/c2 +0x20/+0x30, frac +0x40, shared asm temp +0x50, bounds +0x60, frame 0x64; mine frame 0x74) and scheduling (next component loaded before the previous word store; neg before subss). 122/352 lines differ. PushRec 0x103f50 (caller) still MATCH.
0x00103950 | 0x5f9 | NONMATCHING | 6  | CPoseMatrixFull::PackFull(msg, vel1, vel2, in, tail, extra:ushort) this=EAX ret 0x18. Same near-miss as 0x103150 (98/418 lines differ); the flag/tail/PickMaskSlot tail agrees entirely.

Counts: 0 matched / 3 attempted / 3 assigned (all three are near misses).
progress.py C_vt_003AC6E8: 33/56 matched (was 33/53); no regression.

New matching rules / findings
- Inline-asm vector clamp helper (Criterion style): asm naming the parameters directly (`mov esi, v; mov edi, lo` for pointer params) makes the compiler load them straight from the stack home/immediate (`mov esi,[ebp+0x10]; mov edi,0x5A38E0`), while `pa=&a` locals (collisionhull.h Vec4Min/Vec4Max) are spilled to [esp+0x18]/[esp+0x1c]. The original uses the spill form for the position clamp (lea-computed operands) and the direct form for the velocity clamps (ClampVec in this file; same shape as ClampToBounds 0x1292B0 in physics_002.cpp).
- Sign-magnitude 8.8 pack: `unsigned short w = (unsigned short)((whole<<8) - (unsigned)(frac * -256.0f))` gives the original x87 `fmul [-256]; call _ftol2`; the same expression with an int/unsigned local gives mulss+cvttss2si instead (the compiler narrows unsigned->int when the result feeds int arithmetic).
- Position fraction: `(unsigned short)(unsigned)(frac * 65536.0f)` gives fld/fmul/_ftol2 like the original.
- 0x103150 was already declared in the TU as `BuildQueueRec(int b, char*rec, int a, SRec16*d, SRec16*c)` with `b` really being the pose matrix (EAX); it is now the member CPoseMatrix::Pack and PushRec casts (PushRec stays MATCH).

Split corrections: none. All three addresses lie inside 0xFF090-0x104410.

Merge items (headers, add-only)
- include/net/netsession_min.h: added `void Func_FFF00(int owner, int value);` to CNetPlayer (after Func_100440).
- src declarations moved up inside src/net/C_vt_003AC6E8.cpp (SCarPoseMsg, CPoseMatrix now above PushRec; SByte3 above CPoseMatrixFull); new decls Pack/PackFull; new `#include "vehicle/collisionhull.h"`.
- harness/net/C_vt_003AC6E8.drv.cpp: removed the BuildQueueRec stand-in; added stand-ins ExtractRotationBytes (0x102CA0: eax=matrix, 3 stack byte pointers, caller-pop) and a copy of the real CNetPlayer::Reset (0x1B6DB0, online_001.cpp) body; HarnessEntry calls PackFull and Func_FFF00.

Proposed config/symbols.csv rows (addresses not yet in the file)
0x000FFF00,CNetPlayer::Func_FFF00,function,thiscall(this=ECX owner=EAX value=stack ret 4),medium,p282_net,constructs a player record in place (Reset + 20 header slots reset); called from the session init 0xFC420 for the 8 records
0x00103150,CPoseMatrix::Pack,function,custom(this=EAX msg/tag/vel1/vel2 on stack ret 0x10),medium,p282_net,packs a pose into a 0x16-byte SCarPoseMsg; inverse of Unpack 0x103660; caller PushRec 0x103F50
0x00103950,CPoseMatrixFull::PackFull,function,custom(this=EAX msg/vel1/vel2/in/tail/extra on stack ret 0x18),medium,p282_net,packs the full 0x30-byte car message; inverse of UnpackFull 0x103FB0; calls PickMaskSlot 0x1042A0
0x00102CA0,ExtractRotationBytes,function,custom(matrix=EAX a/b/c stack caller-pop),low,p282_net,not decompiled: matrix -> three angle bytes (inverse of BuildRotationBytes 0x102FD0); and-esp-16 frame with fpatan; callers 0x103150 0x103950

Context pack gaps
- ctxpack did not say that 0x102CA0 (callee of two targets) has no stand-in and is undecompiled; I wrote its stand-in in the driver.
- 0x103150 was listed as a callee-less function but already had a declaration/stand-in under the name BuildQueueRec (misnamed, int b really the matrix); pack shows no "existing declaration" line for undecompiled-but-declared functions.
- The pack's Reset callee (0x1B6DB0) said "no stand-in" but the driver needed one (include of online_001.cpp is not possible there; I copied the body).
