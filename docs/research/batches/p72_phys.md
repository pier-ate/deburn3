p72_phys report

va        | size | status      | attempts | note
0x00187BE0 | 0x86 | MATCH       | 3 | FxGlowStreak: __stdcall free fn (a=EAX,b=ECX, 4 stack, ret 0x10). Add stand-in needs this=ECX,pos=EDX via an address-taken __fastcall sink.
0x00129340 | 0x8f | NONMATCHING | 5 | CPartFx::MovePartClamped (this=EDI, part=ESI, ret 0xC). Only scheduling: game loads t (xmm1) and *dir (xmm2) before row copies, we load *dir then t.
0x001295B0 | 0x90 | NONMATCHING | 6 | RotateAbout, CMatrix __stdcall (m=EAX, origin=ECX, slot+b stack, ret 8). Frame 0x84 and operator* call match (single local: a = a * b in place). Only load order of row3/origin (xmm0/xmm1 roles) differs.
0x00180520 | 0x90 | NONMATCHING | 9 | FxCrashUpdate (fx=EAX->EBX copy, car=ESI). Everything matches except cmp byte [ecx+eax+0x4ac],3 (game) vs [eax+ecx+0x4ac] (base/index swapped).
0x001805B0 | 0x9a | MATCH       | 1 | FxFadeByte(p=ESI, target=XMM1, step stack): MinF/MaxF + (unsigned char)(unsigned)(v+0.5f), plain compile.
0x0017E550 | 0xa5 | MATCH       | 3 | FxHitVelocity: returns CVec4 (hidden slot lands in ESI, ret 4), __stdcall free fn; e=ECX.

Counts: 3 matched / 6 attempted / 6 assigned. progress.py: physics_002 9/15 (no regression, 9 matched before), corona 8/10 (ClearLists pre-existing NONMATCHING).

New matching rules
- A "ptr in ESI, out pointer written, mov eax,esi" function is a CVec4-returning function: the hidden return slot gets a callee-saved register (ESI) and is echoed in EAX. Declare it returning CVec4 (0x17E550), not with an out pointer.
- A matrix op that overlaps its operand locals (local a at esp+4 and result at the same slot) is `a = a * b; a.row[3] += o; return a;` (one local).
- Stand-in for a leaf returning CVec4 (VelocityAt 0x1066A0, slot=EAX, this=ECX): write a pure leaf (no g_fp call); a stand-in that calls g_fp puts the slot in ESI.
- Caller convention of a callee-saved-register parameter (fx EAX copied to EBX in 0x180520): it is copied only because the function later writes EBX (mov ebx,imm for the 0x1462B0 call); make that callee's stand-in take its first arg in EBX (loop with one pointer local, args used only after the loop via int stores) or the target gets EBX directly.
- Stand-in with first scratch params EAX/ECX: the first-used statement decides the role; `g_s1 = g_s2 << (int)out;` first pins out=ECX so the other becomes EAX.
- CONV_STACK all params of a __stdcall stand-in with many args, else LTCG moves some into registers (0x1807C0).

Split corrections: none.

Merge items (header owners)
- include/physics/partfx.h: added CPartFx::PartMatrix (0x128860), SetPartMatrix (0x129040), MovePartClamped (0x129340) and free CMatrix __stdcall RotateAbout (0x1295B0) at the end of the file / struct.
- include/physics/corona.h: appended `#include "render/glowpool.h"`, SFxGlowOwner, FxGlowStreak, FxFadeByte, SFxDirPair, SFxHitEnt, FxHitVelocity, SFxPoints/SFxDamage/SFxCrashCar, FxPoints180650, FxWheelEffect, FxUpdatePoints, FxSoundSub, FxCrashUpdate; and two members appended to CCoronaFx (pad6457C[8], m_64584 at +0x64584).
- src/physics/corona.cpp now includes vehicle/playercar.h and audio/soundmgr.h.
- harness/physics/corona.drv.cpp: new stand-ins CGlowPool::Add, CPlayerCar::VelocityAt, _ftol2, FxPoints180650, FxWheelEffect, FxUpdatePoints, FxSoundSub, raw g_soundMgrStorage + alternatename; if another harness in a combined link defines _ftol2 / g_soundMgr the same way, dedupe.
- harness/physics/physics_002.standins.cpp: CPartFx::PartMatrix, SetPartMatrix stand-ins; physics_002.drv.cpp: CallP72 helper.

Proposed config/symbols.csv rows
0x00187BE0,FxGlowStreak,function,stdcall(eax a; ecx b; stack owner pos vel size),medium,p72_phys,queues glow sprite along vel*dot(a;b) when positive
0x00129340,CPartFx::MovePartClamped,function,thiscall(edi this; esi part; stack dir t bounds),medium,p72_phys,pose translation += dir*t clamped to bounds; stores matrix (NONMATCHING scheduling)
0x001295B0,RotateAbout,function,stdcall(eax m; ecx origin; stack slot b),medium,p72_phys,(m with translation-origin)*b + origin (NONMATCHING scheduling)
0x00180520,FxCrashUpdate,function,custom(eax fx; esi car),medium,p72_phys,per-car crash effects update (NONMATCHING cmp base/index)
0x001805B0,FxFadeByte,function,custom(esi p; xmm1 target; stack step),high,p72_phys,moves colour byte towards target*255 by step*510
0x0017E550,FxHitVelocity,function,stdcall(ecx e; stack p; slot esi),high,p72_phys,hit entity velocity by kind
0x00128860,CPartFx::PartMatrix,function,custom(eax this; ecx part; stack slot),medium,p72_phys,returns the part's 4x4 pose matrix
0x00129040,CPartFx::SetPartMatrix,function,custom(eax part; ecx m; stack this),low,p72_phys,stores a part matrix; not decompiled
0x00180650,FxPoints180650,function,custom(eax src; ecx out),low,p72_phys,fills 2-dword SFxPoints from def+0x5C; not decompiled
0x001807C0,FxWheelEffect,function,stdcall(7 stack dwords),low,p72_phys,per-wheel crash effect; not decompiled
0x001462B0,FxSoundSub,function,custom(ebx snd; edi car),low,p72_phys,sound-mgr search on g_soundMgr+0x48A0; not decompiled

Context pack errors / gaps
- 0x180520 pack: convprobe listed 0x1462B0 as reading ecx first; it sets ecx itself (or ecx,-1), so ecx is not an input.
- 0x129340: the pack did not say that the pre-existing driver comment "0x129340 / 0x12dba6" on ClampToBounds is wrong (ClampToBounds is 0x1292B0).
- 0x180520 callers' locals (struct at orig+0, M at orig+4) had to be reconstructed by hand from esp arithmetic; the pack's callee list showed no member/arg shape for 0x180650 (eax=src, ecx=out).
- 0x187BE0 / 0x17E550: ESI as hidden return-slot register was not hinted; "regs[ecx esi]" with `mov eax,esi` at the end means a CVec4 return.
