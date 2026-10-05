esc21: dead stores the game keeps (or drops) and our VC7.1 /GL build doesn't

Result: 5 of 9 targets now MATCH (0x116310, 0x159330, 0x147EA0, 0x147F90, 0xD3AD0); 0x159060 improved
(dead stores and store order fixed, convention diff remains); 0x1B8270, 0x1B8300, 0x1B8390 and 0xA7130 unresolved.

va         | size  | status       | attempts | note
0x00116310 | 0x200 | MATCH        | 1        | was NONMATCHING; the "dead" 0.0 store is colour.g (not .a) = a missing source statement `colour.g = 0.0f` before the loop
0x00159330 | 0x140 | MATCH        | 8        | was NONMATCHING; SetParams stand-in reads AND escapes the block; member-wise float copies; CSound3DParams ctor in CSoundParams order (include/audio/sound3d.h)
0x00147EA0 | 0xF0  | MATCH        | 4        | was NONMATCHING (ours kept m_voice=-1); Play stand-in no longer escapes params (harness/audio/audio_014.standins.cpp); looped stored before priority
0x00147F90 | 0xF0  | MATCH        | 2        | was NONMATCHING; same stand-in fix
0x000D3AD0 | 0x1E  | MATCH        | 1        | was NONMATCHING; "dead push ecx" = aligned-entry pad (R7b): driver calls SetValue from an ALIGN_PROVIDER helper, Layout stand-in ALIGN_NEED
0x00159060 | 0x1E0 | NONMATCHING  | 6        | dead pos/vel defaults + store order now match (PlaceVoice stand-in reads+escapes; ctor order); left: bal EAX->ESI copy (game ESI direct), voice held in EBX, zero not a shared EBX const
0x001B8270 | 0x90  | NONMATCHING  | 3        | `slot->flags = 3` kept on heap memory with no intervening load in the final code; parity-helper read-back (in body and inline helper) didn't keep it
0x001B8300 | 0x90  | NONMATCHING  | 0        | same as 0x1B8270 (not retried)
0x001B8390 | 0x150 | NONMATCHING  | 0        | analysed only: not a dead store; `-1` and `0` written to one spilled stack slot (cand) + loop index spill = register-pressure spill of a variable live range
0x000A7130 | 0x88  | NONMATCHING  | 1        | the push ecx pad already matches now; left: game copies this to EAX at entry and switches via ECX with movzx (m_state looks unsigned char); `(unsigned char)` switch fixes only movzx, reverted

Per-TU progress (TU filters, foreground): audio_014 20/35 -> 22/35 (only +0x147EA0 +0x147F90 changed);
camera_009 0/1 -> 1/1; vehicle_006 3/5 -> 4/5; C_vt_003AB5C8 2/4 -> 3/4; camera_007 0/1 -> 0/1;
online_004 10/14 -> 10/14 (unchanged src); cg1/online_001 29/39 unchanged (src restored). No match lost.
integrate esc21: all clean (28 includer TUs re-checked).

Rule (docs/research/ltcg-matching.md "Dead stores: when VC7.1 keeps a store it could kill (esc21)", RULES.md line):
- VC7.1 kills overwritten stores, also across blocks (d11 S_after).
- A LOCAL block keeps overwritten defaults only if (1) its address escapes from the function (a callee stores
  the pointer or hands it to non-LTCG code) AND (2) a load through a pointer that was itself loaded from memory
  sits between store and overwrite (d13: EG/EGL keep, EP/EGD/RG drop; flow-insensitive). A CONV_STACK'd
  parameter counts as memory-loaded (0x147EA0).
- HEAP memory: a store is kept when a load through any may-alias pointer comes between (d09 K_load/K_lchar);
  intervening stores never keep it (K_other/K_int/K_char).
- Do NOT keep dead stores: any inline ctor form, cross-module inline, base ctor, Reset(), constant loops, unions,
  __asm blocks (d01-d08, d12).
- A callee that never reads the block makes LTCG delete every store to it.
- Matching: block-consuming stand-ins must read the block and escape it exactly when the real callee does
  (SetParams 0x1CC3E0 `push edi; call 0x1FBAE0` escapes; PlaceVoice 0x1CA9A0 escapes; Play 0x1CD8D0 does not).
  Kept defaults expose the constructor's statement order; `a = b = c = k` stores c, b, a.
Experiments: research/phase4/deadstore/d01_ctor..d13_escape2.cpp, count.sh (dup-stored slot counter).

Shared changes:
- include/audio/sound3d.h: CSound3DParams ctor rewritten in CSoundParams statement order (only camera_009 uses it).
- harness/camera/camera_009.drv.cpp: SetParams stand-in escapes params (g_escParams).
- harness/camera/camera_007.drv.cpp: PlaceVoice stand-in reads + escapes the block.
- harness/audio/audio_014.standins.cpp: Play stand-in no longer escapes params.
- harness/frontend/widgets/C_vt_003AB5C8.drv.cpp: aligned caller helper for SetValue, ALIGN_NEED in Layout.

Follow-ups for batch agents:
- Audit block-consuming stand-ins (CSoundParams/CSound3DParams/SEmitterPlace callers, other parameter blocks)
  against the real callee: escape iff the real one passes the pointer to a call/stores it. NONMATCHING
  functions with "dead default stores dropped/kept" are candidates (audio_014 0x142990/0x142CD0/0x148080 have
  CSoundParams store-schedule diffs: check their Play/SetParams stand-in escape first).

Merge items for header owners:
- include/camera/emitterspec.h SEmitterPlace == include/audio/sound3d.h CSound3DParams == CSoundParams
  (audio/soundparams.h): same 0x48-byte block and constructor; 0x159060 writes the defaults by hand in the
  ctor order; should become one type with the CSoundParams constructor.
- include/frontend/online/screens_online_004.h COnlineScreen3ABDF4::m_state (+0x45D): read with movzx at
  0xA7143, probably unsigned char (check the other users before changing).

Split corrections: none.
symbols.csv rows: none new.
