esc83_close report (Opus, near-miss round, scores 7-12)

va | size | status | attempts | note
0x10F8A0 | 43 | MATCH | 6 | vptr load for the Slot7 tail call is scheduled above the 5 zero stores only when the stores are made in the CPlayerCar (vptr-owning) context with plain `.v = _mm_setzero_ps()` stores; CCarFields::ZeroForces (base-class `this`) and CVec4 temporaries both block it. New CPlayerCar::ZeroForcesV (include/vehicle/playercar.h, additive).
0x109D20 | 237 | MATCH | 4 | the matrix arrives as an inline helper's argument: `BeginSurfaceProbe(&p, mat, m_1CC)` (pos = &mat->row[3] inside, w/x/y stores, z temp, g_contactLock = 0, z store). Inline in the caller, mat is copy-propagated and the load folds into `mov esi,[edi+0x204]; add esi,0x30` at the first use; as a helper argument it is loaded early to EAX and `lea esi,[eax+0x30]` (esc79 family).
0x1354A0 | 85 | MATCH | 5 | harness-only, as p609 said: the 0x1CA530 stand-in's callees had wrong conventions (voice update ESI instead of EAX, player update ESI instead of EDI), so the stand-in kept this direct in EDI/stack instead of EAX->EDI; plus ICF folded AudioBeginFrame/AudioEndFrame. Stand-ins fixed (audio_001.engine.cpp, drv.cpp); src unchanged except the annotation.
0x12D280 | 131 | MATCH | 7 | R11 on both callers: the driver called EdgeDots from CallDyn, whose ClampToBounds CVec4 return is an aligned object (moved to its own vector-free noinline helper from HarnessEntry), AND the src caller Func_12E4D0 (aligned body, harness-visible) needed the esc44 forceinline wrapper HitEdgeDots. Either alone: c stays on the stack.
0x152B00 | 77 | MATCH | 4 | the game converts with inline asm: `cvttss2si eax, f` on a memory operand (new TruncSS in include/audio/dspfilter.h, asm-only, result in EAX, C4035 disabled); `(int)v`, write-back into x, address pins all convert from XMM0.
0x152B50 | (bonus) | MATCH | 0 | inlined ToFixed, same fix.
0x12B280 | 235 | NONMATCHING (unchanged, 3 regalloc + 1 missing + 1 extra) | 3 | game copies damage ECX->EAX before the flag-byte store and falls into the loop through the alignment pad (ours `jmp` over it); tried flags pointer local, `int type` switch local: no change.
0x111230 | 271 | NONMATCHING (2 moved, unchanged) | 3 | push of NormaliseLook's arg scheduled after the 3rd movaps (game) vs before the 1st; tried SetLook(look, pose)/SetPose(obj, pose) forceinline helpers: no change.
0x111850 | 621 | NONMATCHING (8 stack-slot, unchanged) | 1 | spill-slot swap of i / strided slot pointer; the untried "no s variable" (#define s (&t->slots[i])) is far worse (49 operand); annotation updated.
0x10F7E0 (bonus, not assigned) | - | NONMATCHING 6 moved+5 operand+4 -> 2 moved | 5 | ZeroForcesV + B0..BC written through `float *v = &f->m_B0` in a CCarFields helper keep the m_matrix load below them as in the game; only the m_1524 store vs `xorps xmm0` order remains.
not attempted (budget, ~125 tool calls): 0x1357E0, 0x148C10, 0x168BF0, 0x1705F0, 0x16FCD0, 0x1718A0, 0x13F3F0, 0x1714F0, 0x18C2C0, 0x17A3C0, 0x136160, 0x147CE0, 0x1C7C90.

Counts: 6 matched of 21 assigned (8 attempted) + 1 bonus (0x152B50).

TU counts before -> after (progress.py, after runs with --force):
vehicle/vehicle_005 9/13 -> 10/13
vehicle/C_vt_003B1108 17/31 -> 18/31
physics/physics_002 16/58 -> 17/58
audio/audio_001 0/1 -> 1/1
audio/audio_019 3/7 -> 5/7
vehicle/surfaces 16/37 -> 16/37
ai/C_vt_003B1204 7/13 -> 7/13; vehicle/vehiclemodel 21/34 -> 21/34 (playercar.h includers)
Other includers of the two touched headers, rebuilt with --force after (no before count taken by me; compare with the ledger at HEAD): vehicle/vehicle_001 8/19, traffic/C_vt_003B1188 15/28, physics/corona 15/54, vehicle/playercarrumble 25/58, camera/camera_008 0/1. Both header changes are additive (new inline ZeroForcesV; new TruncSS + ToFixed body, ToFixed is used only by audio_019).

New rules: docs/RULES.md (esc83 line), docs/research/ltcg-matching.md "esc83_close":
1. Stores through a non-polymorphic base's `this` (CCarFields under CPlayerCar's vptr) keep a later vptr load below them; the game hoisting it = the stores are written in the vptr-owning class with `.v =` (0x10F8A0).
2. Early `mov eax,[mem]` + later `lea esi,[eax+k]` (ours `mov esi,[mem]; add esi,k`) = the value is an inline helper's argument (0x109D20).
3. A 3-register-param callee with the 3rd param on the stack: R11 must be cleared on EVERY caller (driver helper whose sibling call returns a CVec4; aligned src caller via esc44 wrapper) (0x12D280).
4. `movss [slot],xmm0; cvttss2si eax,[slot]` = inline-asm truncation helper (0x152B00).
5. Harness-convention near-miss of a caller: fix the stand-in's own callees' conventions first; check ICF folding of identical stand-ins (0x1354A0).

Merge items for header owners:
- include/vehicle/playercar.h: CPlayerCar::ZeroForcesV added. The other ZeroForces callers (vehicle_001 0x105AA0-area lines 781/1137, vehicle_005 0x10EEF0 area line 65, C_vt_003B1108 0x10A960) were not switched; worth trying ZeroForcesV where a virtual call follows the stores.
- include/audio/dspfilter.h: TruncSS added; ToFixed now `return TruncSS(MinSS(x, 1.0f) * 8388607.0f);`.
- src/audio/audio_019.cpp 0x152800: its annotation reads as target `?too@@` (parenthesis in the NONMATCHING note, RULES esc63), so it is never compared; fix the note (other TU-owner work).

Split corrections: none. symbols.csv rows: none new.

Files changed:
include/vehicle/playercar.h
include/audio/dspfilter.h
src/vehicle/vehicle_005.cpp
src/vehicle/C_vt_003B1108.cpp
src/vehicle/surfaces.cpp
src/physics/physics_002.cpp
src/audio/audio_001.cpp
src/audio/audio_019.cpp
harness/audio/audio_001.engine.cpp
harness/audio/audio_001.drv.cpp
harness/physics/physics_002.drv.cpp
docs/RULES.md
docs/research/ltcg-matching.md
