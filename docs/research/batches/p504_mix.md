Batch p504_mix report

va | size | status | attempts | note
0x001A7910 | 0x90f | NONMATCHING (harness-visible, replaces the MVP draft) | 7 | CTrafficDriver::Drive. Real source in src/traffic/traffic_003.cpp (+ static __forceinline DriveAxleAt for the twice-inlined axle-difference/normalise block). The MVP draft Mvp_TrafficDrive_1A7910 and its helpers Mvp_AxleAt/Mvp_Basis are deleted; Drive() is the single definition and Update (and the MVP link) call it. Frame 0x38 agrees with the game and the first 88 diff lines (prologue, delta, dist, side, f, g) match. Differs from the step computation on: the game loads m_speed into XMM7 and g_frameTime into XMM2 for step = (m_speed + g) * ft (and uses g_frameTime as a memory operand in the k arm); ours folds m_speed/g_frameTime as memory operands and loads ft into a register for the k arm. Everything after is that register cascade (418 diff lines). Tried: delta as one function-scope CVec4 (frame 0x48, 0x10 too big), then d0 (plain temp) + block-scoped `delta` (the address-taken one for NormaliseLength) which gave the game's 0x38; dt / speed local copies; g_frameTime * (m_speed + g); m_route reloaded for frame and lateral; `old` copied by assignment (movaps) instead of copy-construct (integer moves); np results written into `delta` (shares the game's [esp+0x20] slot) and the Follow temp by assignment.
0x000C0960 | 0x8ee | not-attempted | 0 | C_vt_003AB4E8::Func_C0960 (carstats). Budget (70 calls) was spent on Drive; notes below for the next attempt. Harness stand-in (carstats.drv.cpp:101) and declaration (C_vt_003AB4E8.h:47, `void Func_C0960(int dt)`, this=ESI, dt on the stack, ret 4) unchanged.

TU counts (python tools/progress.py <tu>):
  traffic_003: before 3/7 matched, after 3/8 matched (Drive added as NONMATCHING; Remove, ReleaseRoute, InitalisePosition still MATCH)
  carstats:    before 10/17 matched, after 10/17 (not touched)
  trafficmodels (neighbour): 29/65 cached, unchanged

Files changed:
  src/traffic/traffic_003.cpp  (Drive real source before the #ifdef B3_MVP block; draft + Mvp_AxleAt + Mvp_Basis + member forwarder removed; `#include "core/maths.h"` added there for ClampF/Sqrt)
  harness/traffic/traffic_003.callees.cpp  (Drive stand-in removed)
  harness/traffic/traffic_003.drv.cpp  (HarnessEntryDrive added: a second caller so Drive stays out of line)
  include/traffic/trafficcar.h is NOT changed; its comment on Drive ("MVP draft only, not decompiled") is stale (merge item, comment only).

New matching rules / findings:
- Frame 0x10 too big with address-taken CVec4s: the game shares one slot between the Length() temp (inlined `CVec4 t`), the NormaliseLength target and the np results. Keep the first difference vector as a plain temp (`d0`, never passed by address) and declare the address-taken `delta` in a narrower block that opens after the Length/Dot calls and ends after the axle stores; then the frame is the game's 0x38 (esc47 block-scope rule confirmed for a non-escaping vs escaping pair). Reuse that one variable for the new axle positions (`delta = Vec4Add(old, delta * step); ax[0].m_pos.x = delta.x ...`).
- `CVec4 old = ax[0].m_pos;` gives four integer moves; the game's `movaps xmm6,[edi]` needs `CVec4 old; old = ax[0].m_pos;` (also for the Follow temp).
- The game reloads [edi+0x114] (m_route) for the frame index and again for m_lateral: write `m_route->m_49` and `m_route->m_lateral`, no `route` local.
- Draft MVP misread worth keeping in mind (it ran in the MVP link): the k-select compares `g * 225 > m_speed * step` where g is the lane-speed term (XMM2), not frameTime; the old draft used `dt * 225`. The real source now has g. The MVP behaviour of Drive therefore changes (to the disassembly's); check traffic cars in the next smoke run.
- ctxpack: the disassembly in the pack (and `xbedis` output piped through awk) dropped `lea esi,[esi+esi*4]` after `movzx esi,[eax+0x49]` at 0x1A7924; the harness diff shows it (frame stride is 0x50). Trust the harness diff over the pack listing for the frame index.

Func_C0960 notes for whoever takes it (decoded, not verified):
- this=ESI, dt=[ebp+8]; `and esp,-16`, frame 0x33c. cam = CMatrix initialised from g_vecX/g_vecY/g_vecZ/g_vecOrigin (rows at esp0+0x3c..0x6c).
- switch (m_e8) 0..4 (table at 0xC1250: c09b3, c0a98, c0cd5, c0ef4, c1085; >4 -> end 0xC11DC). Cases 0..3 compute a camera matrix then fall to the shared tail; case 4 is the turntable (m_88 += -dt*20 wrapped at 360, uses fsin, CamLookAt 0xBFBE0 on m_70..).
- Case 0: t = m_ec*0.33333 (x87 fld/fmul/fstp); cam = CMatrix::Rotation(g_fe_406B70 axis, 145.0f); cam.row[3] = Lerp(0x406BA0, 0x406BB0, t); if (!m_flashing && t > 1 && m_slotB != -1) { StartFlash(0.5f); m_0c = 1; } if (m_flashing && m_flashTime >= 0.06665f) { m_ec = 0; m_e8 = 1; }.
- Cases 1..3: box = &g_feShowCars[m_slotB] (stride 0x2470, pointer at 0x73F1E0 +box at +0xE80); h = box.min.y - box.max.y; t2 = m_ec*0.5; cam = Rotation(cam.row[1], angle); T = Rotation(cam.row[0], k); cam = cam * T (operator* 0x116E0, this=ECX, hidden result + other on the stack, ret 8); cam.row[3] = Lerp(a, b, t2) with a/b from the box (stack order: a = last pushed). Case 1: angle lerp(185,145,t2) [0x3EB144/0x3EB148], k=-5, a=(x,y,zc), b=(-2x,y,zc-0.5), zc = min(1.5h,2.5)+min.z, y=0.3h; done when t2>=1 -> m_e8=2. Case 2: angle 15, k=10, y=0.9h, z2=max.z-min(1.5h,2.5), x=max.x, a=(-2x,y,z2), b=(x,y,z2); -> m_e8=3. Case 3: Rotation(g_fe_406B70, 270), min(2.5h,6.5)+min.x ...; -> m_e8=4, m_ec=0. Flash block after each Lerp: `if (!m_flashing && m_ec + 0.06665 >= 2.0) StartFlash(0.5f)`.
- Shared tail (0xC11DC): GetQuatOf(q=&m_component+0x20 (esi+0x40), cam) via 0x11B10 (EAX=matrix, ECX=out per M35); [esi+0x50] = cam.row[3]; (*vtbl[+0x10])(m_component, g_audio4AE1FC); m_30 = 45.0f; g_viewCamera.Update() (EDI=0x4D6200); g_invViewWidth = 1/g_viewCamera.m_viewWindow.x; m_ec += dt.
- Callees: CMatrix::Rotation 0x11900 (axis EAX, angle XMM0, result slot on the stack), CMatrix::operator* 0x116E0, Lerp 0x340E0 (hidden result EAX, 3 stack args), CamLookAt 0xBFBE0, StartFlash 0xC1270 (matching, in this TU). Stand-ins exist (carstats.vec4.cpp, camera/*vec4*). Rotation/operator*/GetQuat are NONMATCHING real functions: copy-construct results into the cam matrix rows with `cam = f(...)`, expect an alignment-provider frame (callees realign16).

Split corrections: none.

Merge items (header owners):
- include/traffic/trafficcar.h:177 comment on Drive is stale ("MVP draft only, not decompiled"); now 0x1A7910 real source, NONMATCHING (comment only).

Proposed symbols.csv rows: none (all addresses already known).

ctxpack improvements:
- Instruction listings dropped `lea` after a 4-byte `movzx` (0x1A7928); the listing should be cross-checked against the harness diff.
- The pack's field table for CTrafficDriver does not list that +0x14C/+0x150/+0x15C/+0x158/+0x154 are the axle offsets and lean limits; matching needed all of them from the Update-side header.
