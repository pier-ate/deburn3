# Matching notes: src/camera/followcamera.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003A9C28: the game's source file of row 440 of config/xcu/header_profiles.csv. Part of cameratuning.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0015E550 C_vt_003A9C28::V04

FUNCTION: 0x0015e550 ?V04@C_vt_003A9C28@@UAEXPAUCCamOut@@M@Z
(MATCH since f27a, 45 -> 0: the dot is taken on copy-constructed copies of the two normalised vectors, `CVec4 carFwd = e1;
CVec4 camFwd = e2;`. Without them VC forwards e1's Normalise multiply into the dot's product and schedules it after e2's
length (1/|e1| kept in xmm4, the 0.0 register in xmm6 for xmm5); with the copies e1 is scaled right after its divss and the
dot multiplies e1's register in place (game 0x15EB4x `mulps xmm3,xmm2 .. mulps xmm3,xmm4; movaps xmm0,xmm3`). Only e1 copied
8 (the multiply lands below `e2.y = 0`); a copy by `n = e1` (operator=) 45; the copy between the two Normalise calls 52.
History: f25a 54 -> 45: the position is re-read through
the pose pointer after CQuat::ToMatrix (`pose->rot.ToMatrix(); m.row[3] = pose->pos`, game 0x15EE7E [esi+0x10]); `out->pos` twice
was one value kept in a stack copy across the call. The PAL pow tail matches since f24a (66 -> 54, `cp = pow(cp, 1.2f)`; `powf`
scores the same here).
w16b 228 -> 66: `blend = 1 - blend` in place right
after the damping loop (slots [esp+0x24]/[0x28] as the game), `pull` broadcast through its address (_mm_load1_ps(&pull): the
extra address-taken scalar ranks `c` below the pitch blend), and `ang *= yawBlend` before the m_24 test with Rotation(g_camUp, ang)
getting the damped angle (behaviour fix); left 66: xmm allocation through the two inlined Normalise calls (ours scales e1 after
e2's length, the game right after its divss; tried: Normalise right after each vector 254, e2 first 80, e2.Dot(e1) 69, e2.y/e1
order no change), the out->pos re-read after CQuat::ToMatrix (ours forwards a stack copy: the callee body is visible, the game's
COMDAT copy is memory-opaque), the PAL pow tail's load order; older: esc459 638 -> 302: t = the inline-asm
TransformPoint(a, mount row 1) (keeps `a` in memory: the game's four movaps row stores at entry), the speed re-read
from car+0xBC at the end (no `speed` local), `row[2] * 5.0f` through CVec4::operator*, and the distance vector from
[car+0x204]+0x30 (behaviour fix: was +0x208). Left: the blend loop: the game keeps pitchBlend/yawBlend in memory
([esp+0x24]/[esp+0x28], 8 multiplies then a store each); `float blend[2]` gives that loop exactly but costs 163
in slots (frame 0x1d4 vs 0x1e4), so the scalars stay; older notes: semantics reconstructed from the disassembly/pseudo-C but not yet compared line by line: first harness build not examined; expect the same slot/temporary layout differences as 0x15E060 (Fill) and the unrolled damping loops; esc437 640 -> 638: the two esc435 `prod` folds split into named products, constset clean)
The damped version of Fill: the car's pitch (m_1c) and yaw (m_18) follow the car's pose by
(1 - p) where p = (1 - mount coefficient) * speed^n over the n = floor(60 dt + 0.5) frames of this
step (PAL: raised to 1.2); the shot is the car matrix with those angles removed, a roll from the
mount, a fov that grows when the car is not climbing (+0x11AC), pulled back by the fov; below
50 mph the shot is also placed (PlaceAt) 5 units ahead along the view.

`float mph = ((CMountCarFull *)car)->m_bc * 2.2369363f;`
esc437: named first, the game multiplies twice (no folded 0.0447)

math.h's float overload (inline powf): the exponent is (double)1.2f (game 0x3B1DB8, esc308) and
the x87 result is stored late, after the reloads (f24a)

`CVec4 t = TransformPoint(a, m_mount->row[1]);`
esc459: the inline asm TransformPoint (keeps a in memory)

`CVec4 carFwd = e1;`
f27a: the dot is taken on copies (the game scales e1 right after its divss)

`float halfFov = fov * 0.5f;`
esc437: no folded 0.5 * DEG_TO_RAD

`b.row[3].v = _mm_add_ps(b.row[3].v, _mm_mul_ps(b.row[2].v, _mm_load1_ps(&pull)));`
w10d: the game broadcasts from the stored scalar

`if (((CMountCarFull *)car)->m_bc * 2.2369363f < g_camMountSpeedMax) {`
esc459: the game re-reads the speed

`d.v = _mm_sub_ps(out->pos.v, ((CMountCarFull *)car)->m_mat->row[3].v);`
esc459: +0x204 (was +0x208)

`CQuatPos *pose = &out->Pose();`
f25a: the position is re-read through the pose (0x15EE7E [esi+0x10])

`ahead.v = _mm_add_ps(m2.row[3].v, (m2.row[2] * 5.0f).v);`
esc459: operator* (5.0 stored to a slot, load1)

esc481: the game passes out itself as the path (EAX = out, pose at +0x20) and pushes out->m_40 as
the lens (0x15EEC7 mov eax,[ebx+0x40]; 0x15EEDA push eax; 0x15EEE5 mov eax,ebx); the two were swapped.

## 0x0015EF00 C_vt_003A9C28::V01

(q38x) Two tables in the form of carviewcamera.cpp's g_camEyePts / g_camAimPts with other values: where a camera stands beside the car and what it looks
at, three points for each of twelve shots. Nothing reads them, nor the direction and the three points in front.
