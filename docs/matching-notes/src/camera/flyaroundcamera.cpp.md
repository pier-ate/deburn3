# Matching notes: src/camera/flyaroundcamera.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0015BD10 inline_depth

FUNCTION: 0x0015bd10 ?Setup@C_vt_003A9514@@
k1t: matches in the harness too since the driver links the real LookBasis 0xBFB50 (common/lookbasis_real.h). The
opaque stand-in was why the two matrix results never shared a slot there; the notes below predate that.
(Forms tried before: esc629: `look = ToMatrix()` and/or `look = CamLookAt(..)`
moved into `static __forceinline` helpers taking `CMatrix &look` (either one or both): 8, frame 0x138, no sharing;esc620: NOT an out-pointer API: with
`CMatrix *CamLookAtP(CMatrix *out, ..)` LTCG passes out in ESI (ret slot in a register, conv DIFF, Setup loses
EDI), while the game pushes the slot as the by-value hidden return (stack +4); so ToMatrix/CamLookAt are by
value. Measured (build/agent_esc620/exp/tmp_case_b.cpp): VC7.1 shares two by-value return temporaries only when
the second call sits in another basic block (a real `if`: frame 0x80 vs 0xC0); sequential statements, `{}`
blocks, `if (1)`, an inline `Yes()` or an optimiser-folded `if (&g_up)` never share. The game has no branch
between the calls, so its shared slot needs another cause (open); esc297 20 -> 8: `CVec4 d = TransformPoint(..)` declared at its use (initialised) packs the frame like the game except two things: the game copies TransformPoint's result from its own slot into d (ours constructs d in place), and the game shares one slot for the ToMatrix and CamLookAt results (0xC0; ours 0x40 bigger frame); tried: two statements, braces around either or both, named m/r locals in blocks (28-60), look initialised from ToMatrix (62), d declared first, look before basis, basis initialised (82); esc265 (ddc's body): an inline_depth(255) region with Sqrt/ATan2 as header inlines (the __asm sqrtss/fpatan blocks gone), no noinline/CONV_STACK, locals declared up front, look assigned inside the CamLookAt argument, g_k3B168C[0]/g_k395D78 pool constants, and the real NormaliseLook leaf in the driver: 251 -> 20. Older note:the game takes this in EDI (out on the stack, ret 4); here LTCG leaves both this and out on the stack (ret 8), and the body then differs in the CopyMatrix-style copies (rep movsd for `basis = *car`, hidden-slot copies) and the x87 tail; tried: inline_depth(255) region (inlines TransformPoint), forceinline Sqrt/ATan2 wrappers (still out of line), hand-spelled sqrtss/fpatan, CONV_STACK(out), a second visible caller V04 (plain and with an aligned CVec4 local), Begin without CONV_ALIGN_NEED; esc300: the 8 is two pieces. `CVec4 d; d.v = TransformPoint(..).v;` gives the game's EAX read and copy (113/113 instructions) but alone every slot shifts (20), because the game uses one return slot for both ToMatrix and CamLookAt; `look = ToMatrix(); { CMatrix r = CamLookAt(&look, ..); look = r; }` (with the d.v form) gives the game's frame and slots, 12, left only r's copy read from its slot instead of [eax]. Unnamed temporaries never share a slot (two statements, braces around one or both, forceinline helpers: 20; `CMatrix r; r = ..` 31; `const CMatrix &r` 12; `&CamLookAt(..)` 20). CamLookAt's stand-in is now the real body: no change. Open: a CamLookAt result read through EAX whose temporary still shares ToMatrix's slot; esc574: the nested `look = CamLookAt(&(look = ToMatrix()), ..)` is now two statements (identical code, 8). With `CVec4 d; d = TransformPoint(..)` (the game's copy) every instruction matches and only the frame differs (20); adding a slot-sharing CamLookAt result gives 12 (four `movaps xmm0,[esp+0xc8+16k]` where the game reads [eax+16k]) for each of: a named `CMatrix r` in a block (M), `const CMatrix &r` (P), the header CopyMatrix macro's reference (R), a forceinline helper `return CamLookAt(..)` (Z2); every form that reads through EAX (`&CamLookAt(..)` pointer in or out of a block, unnamed temp) leaves the slot unshared (20), a named ToMatrix result never shares (39); best score 8)
f7a: the game's frame has TWO shared slots: ToMatrix/CamLookAt results (0xC0) and TransformPoint's result with
Length's vector temporary (0x70); Retarget below (MATCH) shares its ToMatrix temporary (read through EAX) with the
two block-scoped products (read from the slot), so a statement temporary shares with a LATER scoped one, never with
another statement temporary. One forceinline `SetM(CMatrix &d, const CMatrix &s)` expanded for both assignments: 8,
identical code (a by-value CMatrix parameter does not compile: C2719).
h16a: `d` is declared at the top and assigned (it was initialised at the call: 8 in the harness, 27 in the link). In the
whole-program link the ToMatrix and CamLookAt results share one slot (0xC0) as in the game and every row agrees; the
harness never shares them (frame 0x138 for 0xF8, cause not found: the real ToMatrix body changes nothing). With
`basis` in a block of its own the harness gives 1, but in the link `basis` then shares that slot too (frame 0xB8, 3).
The look-at pose from the followed car's matrix: distance, yaw and pitch (degrees) of the car's
position in the camera basis.

## 0x0015BEF0 C_vt_003A9514::Retarget

The camera's quat/pos re-based from the car in the old slot to the car in the new one (V04's slot change).
esc501: V04 calls it through the forwarding RetargetCall wrapper (slot=EAX out=ECX cam=ESI) and the ToMatrix result
is copied through the returned pointer. esc515: harness/camera/flyaroundcamera.app001.cpp keeps ToMatrix memory-opaque (the
game's 0x13E50 calls the COMDAT 0x13D10), so m_68 is re-read after the call. esc517: GetQuatOf (q, m) under
inline_depth(0) is the COMDAT 0x11B10 call with the game's set-up order (matrix EAX before quat ECX).
g4 / g16 (whole-program link, 45): there LTCG proves that 0x13E50 writes nothing but its return slot and keeps
`slot` in EBX instead of re-reading m_68. Not a lever: COMDAT, noinline, address-taken, unknown-pointer callers
(g4), an explicit out-pointer API `CMatrix *Into(const CQuatPos *, CMatrix *out)` (g16). Ours does re-read m_68
after the two operator* 0x116E0 calls (an `__asm` body), so the game treats 0x13E50 like unknown code.
FUNCTION: 0x0015bef0

## 0x0015C070 C_vt_003A9514::Begin

The game's frame is 16-aligned (and esp,-16; sub esp,8): an unused aligned local gives it (esc265, from ddc;
CONV_ALIGN_NEED gave the alignment without the 8-byte area). The player index is read as a byte (movsx).

esc332: storing through a named pointer local (not `*(CMatrix *)m_10` directly) makes the game reload
m_68 after the four row stores (they may alias it), which frees EDX and leaves `who` in DL.

Rotates m about `axis` by the stick value `in` (squared, sign kept) with the translation held out (zeroed around
the product). l3c: the angle is computed here, after `saved`: the game loads the four words first.
The two arms of `car ? .. : ..` are the same on purpose: `car` is never null here and no test is left in the code,
but the extra temporary gives the caller's fwd / turn the game's registers (XMM5 / XMM4).

The game copies the Rotation result into rot through the returned pointer (EAX) (esc119).

0xFF270 CMatrix::Orthonormalise (core/matrix.h; net/networkplayer.cpp; the matrix in ESI)
esc501: V04 is aligned (CMatrix locals); a forwarding wrapper with no aligned object of its own is
Retarget's pre-inlining caller, so Retarget keeps two scratch registers (slot=EAX, out=ECX; esc497).

## 0x0015C130 C_vt_003A9514::V04

FUNCTION: 0x0015c130 ?V04@C_vt_003A9514@@UAEXPAUCCamOut@@M@Z
l3c: the last `cur.row[3] += car->row[3]` written in both m_89 arms puts car in EDI, out in EBX and spills the pose pointer; the angle is computed inside Turn after `saved`.
l4c: 26 -> 0. The matrix copy is four CVec4 assignments through a named pointer (whole-matrix assignment: 7), and the angle in Turn has two equal arms (19 without).
OLDER NOTES, superseded where they differ: h9a unchanged: 179 climbed forms (the quat pointer
named, the switch toggle, the order of the seven input floats, the clamp, the rot / back scopes); h5a: mode 2 as `row[3] -= ..; row[3] += ..` (the difference is stored between), 220 -> 210; with the switch toggle 377, its real rows being the out / car homes and scratch rotation; w61c: the seven `absTmp = Abs(x)` are the maths.h inline (the file's depth is 255 here; the in-place asm copy is gone), 226 -> 220; w51n: the Orthonormalise stand-in now clobbers exactly the game's XMM0-3/EAX/ECX/EDX (local leaf helper, matrix kept in ESI, conv SAME; xmmclobber agrees): score 226 unchanged, the switch toggle still 407; the only xmmclobber row left is CMatrix::Rotation's XMM6 (body is in include/core/matrix.h); w51k re-measured 226: the switch toggle's 407 is mostly the aligner (320 moved rows from the look-alike m_89 arms; the real differences are 68 regalloc + 30 operand: out EBX/car EDI vs ours edi/ebx, pitchIn in XMM4); CONV_EXPOSE(pitchIn) with or without the switch 500 (slot shift); ours does `mov edi,[ebp+8]; add edi,0x20` (out is turned into the quat pointer in place, the clamp's `out` is a second range reloaded at 0xC58) where the game keeps out in EBX as one range and the quat pointer as a separate spilled value; lead for a shared-header owner: our CMatrix::Rotation (0x11900) clobbers XMM6, the game's only XMM0-5, so the m_89 arms' callers see another free-register set (tools/xmmclobber.py);f23a: re-measured the switch toggle: it is exact for its block and does NOT change the block layout (the 320 `moved` rows are the aligner pairing the two look-alike m_89 arms); its real cost is pitchIn kept in XMM4 across the m_88 merge (`movaps xmm4,xmm2; movss [esp+0x68],xmm4`, the game keeps it only in the slot) and `m_5c + pitchIn` / `yawIn + m_54` taking the register operand first: 407; with FromMatrix or a named pose pointer 410, with the m_89 arms swapped 526 (392 without the switch). In the non-orbit branch the game has turn XMM4 / fwd XMM5, ours the reverse: turn before strafe (228), strafe / turn declared at the top, `-side`, yawIn negated in place, a `move` copy of fwd (all 226); docs/research/batches/f23a.md; (w10a; w6d 228, was 838 in the harness). w10a: the then-arm stores are zoomA, rollIn, zoomB (the game stores [0xcc] before [0xc8]: 228 -> 226). The out/car/quat-pointer homes are an allocator choice, not a source form: ours splits `out` (reloads [ebp+8] before the zoom clamp) and keeps the CSE'd quat pointer in EDI, the game keeps out in EBX (one range, loaded at 0x2E4) and spills the pointer, which is its longest range; `out->Pose().FromMatrix(cur)` is the game's tail (it stores pos through the reloaded pointer, `movaps [esi+0x10]`) but scores 3 worse until the homes are right (229/231), kept the explicit GetQuatOf + pos store; tried with no home change: named qp / o locals, qp before or after car, car after ToMatrix, a forceinline FinishPose(out, cur, zoomB), extra out uses mid-function, float& for m_10. The `switch (m_74) { case 2: m_74 = 1; break; default: m_74 = 2; }` toggle is exact for its block but costs ~180 (410: pitchIn gets a phi in XMM4 at the m_88 merge, scratch registers rotate in the m_89 arms), tools/stmtsweep.py: 25 moves, none better. Older (w6d): conventions agree and the frame (0x194) and every stack slot of the big locals match. w6d structure fixes: Turn's `saved` is a memberwise `CVec4 saved = m.row[3]` (four integer moves, slot 0x70), `if (m_74 != 3) {m_74 = 3; Setup} else m_74 = 0` and `if (m_89) {m_58 += 3 ..} else {..}` (the game lays the second arm out of line), locals declared fwd, side, yaw, pitch, zoomA, zoomB, roll (init store order), `strafe`/`turn` = 0 - side / 0 - yaw computed before the `fwd != 0` test, the m_10 copy through a named `dst` pointer (keeps the m_88 load behind the stores, as in Begin). Left: (1) the game keeps `out` in EBX through the function and spills `out+0x20` (the CSE'd quat pointer) to [esp+0x10] (GetQuatOf ecx = reload, store `[esi+0x10]`), ours keeps the quat pointer in EDI and reloads `out` for the zoom clamp, car in EBX instead of EDI (about 40 rows); locals `qp` / `o` / out->quat everywhere: no change (228-243). (2) the mode-2 toggle is a `switch (m_74) { case 2: m_74 = 1; break; default: m_74 = 2; }` in the game (`sub eax,2; je`), which gives the exact block here but moves later registers (score 400 with it: kept the `if`); (3) our CMatrix::Rotation (0x11900, 96, shared header) clobbers XMM6, the game's only XMM0-5 (tools/xmmclobber.py); (4) `m_54 = yawIn + m_54` loads the field first here, the local first in the game (operand order does not follow the source: 4 spellings), pitch kept in XMM4 after the m_88 merge)
Per-frame update of the player-controlled free camera: pad sticks move or turn the held pose
(modes 0-2 by relative moves, mode 3 orbits), the pose is written back to out.
