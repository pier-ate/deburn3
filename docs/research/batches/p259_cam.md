Batch p259_cam report

va         | size  | status         | attempts | note
0x0015B320 | 0x21b | NONMATCHING    | 5 | CamReseed (src/camera/C_vt_003A93D0.cpp). Shape, constants, poly, convention (cam=EAX, dt=XMM5) right; angle wrap compiles to subss (d - sign*360) vs game addss(sign*-360); Abs/union temps use [esp+8] vs game [esp+0xc]; tmp*t schedule differs. V04 (caller 0x15B540) still MATCHes with the real CamReseed (needed #pragma inline_depth() around CamReseed, restored to (0) before V04).
0x0015D7C0 | 0x24b | NONMATCHING    | 3 | CFlowTimer::TrackPose (this=EAX, CVec4 *pos and float dt on the stack, ret 8). Convention, pose copies, both vcalls match; spring maths scheduling differs. Driver caller helper with an escaping CVec4 local re-homes pos/dt on the stack (R7d).
0x0015CDF0 | 0x293 | NONMATCHING    | 7 | QuatSlerp(a,b,t) -> CVec4 (all-stack args, hidden slot EAX, caller-pop). Everything matches up to the final y/z/w blend (game loads b.* before a.*, ours the reverse).
0x00159750 | 0x32b | not-attempted  | 0 | C_vt_003A93BC::V02 (slot 2): out of tool-call budget; needs a signature change (void V02() -> bool V02(CCamOut *out), ret 4, returns true) touching the 93BC/93D0 stand-ins; analysis below.

Counts: matched 0 / attempted 3 / assigned 4.
No regression: C_vt_003A93D0 7/13 (7 matched before), C_vt_003AA0C4 4/6 (4 matched before, +2 new NONMATCHING), race_003 11/14, C_vt_003A93BC 0/1 (unchanged).

Analysis of 0x159750 for the next agent
- ret 4: arg = CCamOut *out ([ebp+8], kept in EDI at the end); returns true (mov al,1) so V02 is bool V02(CCamOut *out); this=ECX (virtual).
- Body: m_path->m_964 = 0 and m_path->m_960 = 0.0; m_10..m_1f (CVec4 at +0x10) zeroed.
  if (m_fixed +0x49): iterate g_replayCameraBase (0x47A134) records from +0x998 (stride 0x20) while (flag dword & 0x80000000) is set: AddPoint(path in EAX, point ptr in EDX; point = 4 floats, 4th = [ebp+8] value loaded as ebx).
  else: for i in [0, base->count): AddPoint(path, &base->pts[i]) with stride 0x10 from base+0x10.
  then path->BuildTangents() (0x163870).
  if (m_fixed) { m_speed(+0x38) = 25.0 (0x3A795C); m_t(+0x34) = 0; common tail with xmm0 = 1.0 }
  else { 0x165140(m_scan in EAX, edx = path; stack &m_44, &m_3c...) fills m_3c/m_40; m_3c -= 40.0 (0x3B1884); m_speed = g_camScanSpeedMid (0x3F7108); m_t = m_3c / path->m_960; m_44 = (m_40 + 16.0 (0x3980F8)) / path->m_960; m_t = max(0, m_t); m_44 = min(1.0, m_44) (both through the MaxF/MinF stack-slot asm helpers); m_reached = 0 }
  common tail: p0 = path->PosAt(m_t); p1 = path->PosAt(m_t + 40.0/len); m_target(+0x20) = p1; m_target.y -= 4.0 (0x3B1690); d = m_target - p0; normalise (inline: sqrt of 3-lane sum, 1.0 from 0x3832AC splatted, divide, mulps); LookBasis(&g_camUp (0x414AE0), result matrix at esp+0xC0, dir in EAX/ebx); copy 0x40-byte matrix (rep movsd), row3 = p0; GetQuat(out+0x20 via ESI=out+0x20...) ; out->pos (+0x30) = tmp row3; out->m_10 = 60.0 (0x3B17E8).
- Callees already in the repo: AddPoint, BuildTangents, PosAt (cameratuning.cpp), LookBasis (carstats.cpp; stand-in harness/vehicle/vehiclemodel.p217.cpp), GetQuat (needs #pragma inline_depth(0)); 0x165140 is in race_001 with no declaration (edx=path, stack ret 0xC).

New matching rules
- A caller helper that holds an escaping CVec4 local re-homes the callee's EBX-direct stack params (push ebx; mov ebx,[ebp+8]); worked for a this=EAX member (0x15D7C0, driver TrackCaller).
- A hidden-return CVec4 function whose a,b pointers LTCG kept in ECX/EDX while the game has all args on the stack: CONV_STACK(a); CONV_STACK(b) restores it (QuatSlerp).
- The game's four-lane dot (movaps xmm0,[esi]; mulps xmm0,[edi]; three shufps 0x39 + addss; result stored to a float) is Criterion inline asm naming both pointers (they land in ESI/EDI). Intrinsics or CVec4::Dot (3-lane) give a different prologue. A static Dot4 with __asm (HAND-ASM marker, portable #else) in src/camera/C_vt_003AA0C4.cpp matches the prologue and branch layout (candidate for vec4.h as CVec4::Dot4).
- A polynomial `w2*w*c + w2*d` is factored by c2 (w2*(w*c+d)); separate statements (quad = w2*d; cube = w2*w; cube *= c; poly = cube + quad; poly += w; poly += 1) reproduce the game's unfactored chain.
- `d += s * -360.0f` and `s*-360 + d` are both rewritten to `d - s*360` by c2; the game's addss form was not reached (unsolved).
- Splat temps: one function-scope float with `(sc = s, _mm_mul_ps(a, _mm_load1_ps(&sc)))` puts every splat at [esp+0xc] like the game; separate inline locals alternate [esp+8]/[esp+0xc]; the CVec4 operator forms moved dt to xmm3 instead of XMM5.
- An inline_depth(0) region also stops the Abs/Sin asm helpers inlining: wrap a function that uses them in `#pragma inline_depth()` ... `#pragma inline_depth(0)` (CamReseed between Fill and V04).

Split corrections: none.

Merge items (header owners)
- include/race/playerflow.h: added `struct CVec4;` forward declaration, CFlowTimer::TrackPose(CVec4*, float), free `CVec4 QuatSlerp(const CVec4*, const CVec4*, float)`, `extern float g_camFollowGain, g_camFollowDamp;` (0x3F7204 / 0x3F7208; defined only in harness/camera/C_vt_003AA0C4.drv.cpp; the final link needs the real .data definitions in their owner TU).
- include/camera/C_vt_003A93D0.h: replaced padding in C_vt_003A93D0 with m_ac(+0xAC), m_c0(+0xC0), m_c4(+0xC4), m_18c(+0x18C), m_1a0(+0x1A0), m_1a4, m_1a8; the other offsets (m_c8, m_d4, m_dc, m_1d0, m_1e0, m_1e1) are unchanged. Added `extern float g_camDampTime;` (0x3F713C, 1.0f; defined in harness/camera/C_vt_003A93D0.drv.cpp). The harness stand-in `CamReseed` was removed from that driver because src now defines it.
- harness/camera/C_vt_003AA0C4.drv.cpp: added TrackCaller (noinline, escaping CVec4 local), SlerpCaller, globals g_camFollowGain/g_camFollowDamp; includes core/vec4.h and camera/C_vt_003A93D0.h.
- src/camera/C_vt_003AA0C4.cpp now includes core/vec4.h and core/maths.h.

Proposed config/symbols.csv rows
0x0015B320,CamReseed,function,custom(eax=cam;xmm5=dt),medium,p259_cam,"critically damped step of pose m_ac/m_c0/m_c4/m_c8 towards m_18c/m_1a0/m_1a4/m_1a8 with velocity m_1d0; wraps the angle goal within 180 degrees"
0x0015CDF0,QuatSlerp,function,cdecl(a b t on stack; hidden CVec4 return in eax),medium,p259_cam,"quaternion slerp: 4-lane dot, sign flip for negative dot, lerp-like blend for dot >= 0.999, sin by Taylor series"
0x0015D7C0,CFlowTimer::TrackPose,function,custom(this=eax;pos dt on stack;ret 8),medium,p259_cam,"refreshes pose records +0xB0/+0x100 (copy or states 0x178/0x17C vslot 4) then spring-damps *pos with velocity at +0x150"
0x00159750,C_vt_003A93BC::V02,function,thiscall(ret 4),medium,p259_cam,"slot 2: rebuilds the camera path from g_replayCameraBase points (or scan), builds tangents, places the output pose; returns true"
0x003F713C,g_camDampTime,data,float,medium,p259_cam,"1.0; CamReseed damping time (spring rate = 2/x)"
0x003F7204,g_camFollowGain,data,float,medium,p259_cam,"1.0; scale of the distance term in CFlowTimer::TrackPose"
0x003F7208,g_camFollowDamp,data,float,medium,p259_cam,"15.0; velocity damping in CFlowTimer::TrackPose"

Context-pack corrections / gaps
- The 0x15B320 pack did not mention that the driver already defined a stand-in CamReseed (it had to be deleted).
- tryfn names the symbol of a static helper placed directly under `// FUNCTION:`: the annotation must sit above the real function.
- 0x15D7C0: pack did not say the callee reads an uninitialised aligned local at [esp+0x30], nor that pos/dt are re-homed by the caller context (R7d).
- 0x159750: no signature given; bool return and the out param (ret 4, EDI=[ebp+8]) had to be read from the asm.
- 0x3F713C/0x3F7204/0x3F7208 are .data floats listed with no symbol.
