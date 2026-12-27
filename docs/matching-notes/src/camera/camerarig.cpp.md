# Matching notes: src/camera/camerarig.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00159C90 Solve

FUNCTION: 0x00159c90 Solve
The point (sin f, g, cos f) * dir->w placed in the frame of the basis rows 0-2 with dir as the
origin row.
w61c: Sin / Cos are the maths.h inlines (the hand-expanded fld/fsin/fstp blocks are gone, same 0): only the
TransformPoint call sits under depth 0, through a wrapper that writes `*out` itself (a by-value return
wrapper read the result from its stack slot instead of [eax]: 0 -> 3).
f2b: parameter order (out, dir, basis, f, g) from the callers' register set-up. Arguments are evaluated
right to left and the two register arguments keep that order when nothing else decides: basis (`mov eax`)
then dir (`lea ecx`) at the stack-dir sites 0x15A131 / 0x15A9FE, and `lea ecx,[esi+0x90]` before the out
push at 0x15A75F. Tried: (basis, out, dir) = lea ecx first at the stack sites (Prepare 6);
(dir, basis, out) = Prepare matches but 0x15A710 pushes out before the lea (6); a member of a CVec4-derived
class with this = dir changes the convention (Solve 3, Prepare 33). include/camera/camerarig.h still
declares the old order (an unused overload; merge item).

esc550: Start, FlowShotSetup and Resume at the normal depth: TransformPoint, Solve, Select, KeyUpdate, SnapToGround
all stay calls without a wrapper (identical code to the old function-wide inline_depth(0); forwarding wrappers for
TransformPoint/Solve made FlowShotSetup worse, 21 -> 30).

## 0x00159D60

FUNCTION: 0x00159d60 ?Start@CCamRig@@QAEXHPAUCRigOwner@@PBUCVec4@@HMHH_N@Z (w2c MATCH 14 -> 0: `m_a0 = *pos` through CVec4's user operator= (the store then stays [edi+0xa0] and the lea ebx,&m_a0 is formed after it instead of being CSE'd in front of the store) and `m_mat.row[3] = TransformPoint(m_look, m_a0)` assigned (the esc179 [eax] read) with `p = &m_mat.row[3]` declared after it (the lea esi lands after the call); history: esc257: ddc's `CMatrix *m = &m_mat` row stores and the TransformPoint result bound to a const reference before p = &row[3] (game reads [eax], not a slot copy), 22 -> 14 (= ddc); left: lea ebx,&m_a0 placement (a raw-offset m_a0 store: same 14). Before: only the lea ebx,&m_a0 / lea esi,&row[3] placement differs: ours forms them before the first store through them, the game after; tried: owner/mode declaration order, pointer locals for a0/row[3], rp-pointer join of both arms (worse); kept: c4 copy local before the branch, SnapToGround result copied straight from the call, harness SnapToGround stand-in fixed to pos=EAX/stream=ECX/stack slot; suspect: scheduling of the lea vs the store, maybe m_a0/row[3] written through a helper; best score 22)
Starts the rig on a subject: stores the mode, owner and look point, builds the basis through the
camera control (Select), puts the rig matrix at the transformed look point, and drops that point to
the ground (through the key line when `flag` is set); then hands `b` on.

`CRigOwner *MATCH_VOLATILE m_owner;`
+0x84 (reloaded after the stores; MATCH_VOLATILE: plain scores 22 -> 35)

## 0x00159E80 FlowShotSetup

FUNCTION: 0x00159e80 FlowShotSetup (MATCH m2c 2 -> 0: idx read into a local (volatile read) before the matrix copy, then the stores c8, d0, c4 in the game's order. Before: w2c 16 -> 2 (permuter 300 s + one fix): `v` cast from `out` directly (`(CRigStartView *)((CCamRig *)out)`, not from rig: 21 -> 2), the m_c8 store `*(&v->m_c8) = six` in its own block, the matrix rows and the Solve/TransformPoint/ground tail in two scoped blocks (esc667 rule), `rec` declared at the top, `row[3].y = a0.y; row[3].y += r.y`, `180.0f + fov`, `m_90.w = b` without the `w` copy; left: the byte m_d0 store and the dword m_c4 store are swapped (source order d0, c4: 4); older: esc626 21 -> 16: `int *c8 = &v->m_c8` keeps m_c8 after the m_look copy; left: the b load (game before the m_c8 store) and the idx load; tried: `float w = b` before the slot 16, a bool slot on m_d0 19; esc257: ddc's body, fov stored first, m_c4 before m_d0, `CVec4 *dir = &m_90` + `float w = b` copy, `CMatrix *m` row stores, the result stored through rig->m_mat.row[3].y, 81 -> 21 (= ddc); left 3 load-schedule moves (idx load, look.row[3] store); m_d0 first 22; esc298: the game stores look.row[3] before the m_c8 store, ours after m_d0; source order of the int stores is honoured (m_c4 first 34), so tried: c8/d0/c4 (22), `float w = b` before the int stores (21), a `const CMatrix *src` local (21), an idx copy local (22), `m_look = *ctl` (69: operator= out of line at depth 0). Before: body near-identical but fov arrives in XMM1 (original XMM0) so the first loads/xmm numbers differ, and the game forms &m_90 in ECX early (z stored through it) which only appears here when a pointer local is used, and that local sends fov to the stack; tried: dir pointer local at x/z/all stores, bool one2 (original reads byte [ebp+0x38]; race/crashcamera decl and stand-in changed to bool), store orders; this session: fov copy local (f0) and fov stored first, both score 81 or worse, no gain; the variant builds of --variants failed with C3861 'x74' in this session, so those were run as Edit + tryfn; suspect: fov gets XMM1 at entry (game XMM0, c takes XMM1 after it), an allocation tie LTCG picks differently, not store order; best score 81)
f1c (still 2, ~130 more variants, docs/research/batches/f1c.md): the three GPR copies six/idx/one1 take their
scratch registers by position, eax, ecx, eax (each avoids the one before it, EDX is pos), and the ECX load is
then hoisted into the matrix copy; the game has six eax, one1 al, idx ecx with the stores c8, d0, c4. Source
order c8, d0, c4 gives eax, cl, eax (4) in every IL-equivalent form (inline setters by value / reference /
member, locals, pointer locals, casts, volatile reads or stores, an int or 1-byte struct one1, no CONV_STACK
pins). Only a GPR user between the c8 and d0 statements gives one1 al + idx ecx (`v->m_owner = e` or
`m_mode = mode` moved there: right registers, but that store then sits there too; `dir` declared there
keeps ECX, so idx gets eax). Not found: what holds ECX at the d0 statement in the game and frees it for idx.
w49f: re-checked source order c8, d0, c4 in this exact form (block store, stack pins): 4 (cl for one1, eax for idx,
the idx load not hoisted); c8, c4, d0 stays 2 and the only diff is the d0/c4 store pair. The game hoists the idx
load (`mov ecx,[ebp+0x30]`) above the third movaps of the look copy and loads one1 into al right before its store:
the order of the three loads is idx, six, one1 in both builds; only the stores' order differs.
Sets a rig up for a flow-camera shot (the sibling of Start): the shot's basis, subject, look
distances and fov are stored, the rig matrix is put at the transformed look point, and the point is
dropped to the ground (through the key line when d0 is set) unless `noGround`; then hands `x74` on.
Declared with this signature in race/crashcamera.cpp (mangled name must agree); params there are
placeholders: out is the rig, e its subject owner, ctl the shot's basis.

`int shot = *(MATCH_VOLATILE int *)&idx;`
matching (m2c): read here, before the matrix copy, as in the game (4 without)

`rig->m_look = *(CMatrix *)ctl;`
esc550: operator= expands at the normal depth (was four row copies)

`*(&v->m_c8) = six;`
w2c (permuter 16 -> 2): the store in its own block

## 0x0015A030 inline_depth

FUNCTION: 0x0015a030 ?Resume@CCamRig@@QAEXM@Z
h1g MATCH (80 -> 0). (1) The slope block's distance is `Vec4Sub(pos, row 3).Length()` written out each time: with a
named d2 VC merges d2 * d2 of the two Lengths and every XMM number after it moves (80 -> 6). (2) At least three named
locals fewer: the last two rows (at the join after the slope block the game reloads the pitch before it zeroes XMM3)
only depend on how many named locals the function has. Any three of {no `unused`, no `dist`, no `pitchNeg`, `len`
reused, `r` reused for the roll, no `step`} give 0, any two leave 6 (found by the permuter, then isolated).
Kept from before: each `m_mat = m_mat * rot` is a block-scoped `CMatrix prod` (one shared slot), d.GetZ() for the yaw
(d.z gets its own slot), Solve's parameter order (out, dir, basis).
Re-aims the rig matrix. Kinds 0 and 4 look at the subject's position, 5 at the mirrored look point,
6 at the point Solve gives for the stored direction; kinds 1-3 chase the subject: the yaw is turned
toward it by a capped step, the pitch toward its slope, then the roll is levelled.

## 0x0015A790 inline_depth

FUNCTION: 0x0015a790 ?Refresh@CCamRig@@QAEXXZ
esc608: matched (was 12). The row is assigned with CVec4::operator= before p is taken (a `p->v =` store through
the pointer hoists lea esi above the call); the capped drop is clamped into d per branch and added once
(`d + r.y`: the per-branch `MinF(..) + r.y` put the sum in the MinF register).
Re-seeds the rig from its subject: mode 0 takes the subject's eye (SubjectEye), other modes its live
position; the look point and the rig position follow, and the rig is dropped onto the ground (the key
line in mode 0 when d0 is set, snapped otherwise); in mode 1 the drop below the key line is capped
(45 for the 100th vehicle of the tour, 25 otherwise).

## 0x0015A970 inline_depth

FUNCTION: 0x0015a970 ?Prepare@CCamRig@@QAEXM@Z (f2b MATCH: Solve's parameter order is (out, dir, basis, f, g), so the call evaluates basis (`mov eax,edi`) before `&dir` (`lea ecx`); see the note at Solve. Before: w19a 213 -> 6,written after its matched twin 0x160080 (cameratuning.cpp; found with lookalike.py --source): block-scoped products (213 -> 168), the angles as `q.z = 0; q.x = pn; q.y = yaw; CVec4 ang; ang.v = q.v;` then Rotation(.., ang.y) / (.., ang.x) (168 -> 71: the game's z, x, y stores and the movaps copy, and the eye/dir/d slots follow), `d.GetZ()` for the yaw (71 -> 36), the roll as `(Dot(g_camUp) < 0.0f) ? 180.0f : 0.0f` (36 -> 14), `live` loaded before the look copy and `&live->m_pos` after NormaliseLook (14 -> 6). Left (6, 2 moved rows): in case 6 the game sets `mov eax,edi` (&m_look) before `lea ecx,&dir`, ours the reverse (the same two rows differ in Resume 0x15A030); a `CMatrix *basis = &m_look` local changed nothing. Intermediate text, 213 -> 168: the three `m_mat = m_mat * rot` as block-scoped `CMatrix prod = m_mat * rot; m_mat = prod;` (as Resume 0x15A030): the matrix temps now sit at the game's +0xC0/+0x120 slots, 0 rows differ in the Rotation/operator* tail. Left (168): eye/dir swapped (game eye +0x20 sharing d's slot, dir +0x30; ours eye +0x30, dir +0x20), pn/lim/step slots ([esp+0x10/0x14/0x18] in the game, ours rotated), the game keeps q = (pn, yaw, 0) in memory (z, x, y stores, then a movaps self-copy [esp+0x20] -> [esp+0x20]) where ours keeps the three in registers. Tried w19a: `float dz = d.z` before ATan2 (Resume's form; moved d to +0x30: 174), block-scoped eye (neutral), step declared before lim (neutral), q from a forceinline returning-by-value helper (GPR copies: 184), a TurnBy(CMatrix*, const CVec4 &q) helper (344). Earlier esc433: 290 -> 213:`look = m_mat` (CMatrix assignment: rows through ESI = &m_mat, as the game) with lp computed before it (a `live` local with &live->m_pos after NormaliseLook: 256), `g * (m_b8 / f)` operand order, and both `0.0f - ATan2(..) * RAD_TO_DEG` split into a named product then `0.0f - p` (one expression folds to `* -57.29578f`, constset ours-only -57.2958). Left: the 64 stack-slot rows (eye/dir +0x20/+0x30 swapped in kinds 5/6, the game's CamLookAt/TransformPoint result temps 0x40 higher). The SlopeAngle Length is out of line in ours too now. Earlier: kind dispatch (test, cmp 1-3, sub/dec chain), reloads of [edi+0xC8] and the first half match; differs: the game calls CVec4::Length out of line for the SlopeAngle argument (0x13C10) while inline for the first and last Length, ours inlines all three (inline_depth(0) also stops Abs/ATan2/Sqrt/Dot expanding, so no depth setting gives the game's mix), eye/dir stack slots swapped (+0x20/+0x30), temporaries layout; tried: inline_depth(0) with __forceinline wrappers, default depth, switch vs if-chain, eye at function scope, block-scoped eye)
Brings the rig matrix up to date for this frame (dt = f): kinds 4-6 look at their point like Resume;
kinds 1-3 chase the subject by steps: the yaw and pitch toward the subject are capped by the
smoothed slope angle, the roll is levelled, and the basis is re-orthonormalised.

w20b (6, before f2b's Solve parameter order): case 6 `mov eax,edi` / `lea ecx,&dir` order (the game's callers 0x15A131
and 0x15A9FE both do eax first for a stack dir, 0x15A762 does lea ecx first for a heap dir): `const CVec4 *dp = &dir` 6,
dir declared with eye at switch scope and assigned in the arm 164 (worse). f2b tries with the old order: a forceinline
SolveFrom(basis, out, from, f, w) that copies the direction 6, the w store through a pointer local 34.

`float pn = 0.0f - pdeg;`
esc433: `0.0f - a * K` folded to `a * -K` (the game keeps xorps/subss)

esc593: the aligned frame of 0x15B100 from a call-free forceinline helper, not a dead CVec4 in the body
(an __m128 holder in the whole program, esc591's 0x828F0 rule).

## 0x0015B100 CCamRig::Export

FUNCTION: 0x0015b100
esc298: the pose goes through CQuatPos::FromMatrix (out->Pose()) under inline_depth(1), so the helper
inlines while its GetQuat call stays out of line (the game keeps out+0x20 in EDI across that call).

## 0x0015B170

FUNCTION: 0x0015b170 ?FlowSnapCopy@@YAPAXPAXPBUCFlowSnapshot@@@Z
Copies a 0xD1-byte flow snapshot (dst in EAX, src in ECX) and returns dst. Field view of the data.
h1k: a free function with the source last (was CFlowSnapshot::Apply): race/crashcamera's callers set up ECX first.
f40a: `extern inline` (esc514 COMDAT form, as the race/crashcamera stand-in already was): the game's
caller Func_166790 0x166790 reloads its two float locals from the stack after this call though
the body writes only XMM0; with a plain definition the whole-program link kept them in XMM1/XMM2
(link score 38 -> 0, relink f40a_b2).

## 0x0015B320 CamReseed

FUNCTION: 0x0015b320 ?CamReseed@@YAXPAVC_vt_003A93D0@@M@Z
h1g MATCH (82 -> 0): the damped step written with the CVec4 operators (Vec4Add / Vec4Sub / operator*(float))
instead of __m128 locals (82 -> 29: every splat is its own inlined `float t = s`, so each takes its own lea of the
one shared slot), and one variable reassigned for the weighted change and the step (`tmp = change * t; tmp = (vel +
tmp) * dt`: 29 -> 0; as one expression dt moved to XMM7). `tmp *= dt` 85, `tmp += vel` 102, vel in a local 146.
The wrap product is its own statement: in one expression VC folds it to d - sign * 360 (esc435).
Critically damped step (Game Programming Gems 4's SmoothCD) of the pose (m_ac, m_c0, m_c4, m_c8) towards the
goal (m_18c, m_1a0, m_1a4, m_1a8) with velocity m_1d0. When following (m_1e1) the angle goal is wrapped to within
180 degrees of the current angle. dt arrives in XMM5.

## 0x0015B540

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
