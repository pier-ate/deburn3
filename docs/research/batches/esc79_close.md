esc79_close report

Result: 1 MATCH of 15 assigned (12 attempted with edits or analysis). No TU lost a match: per-function match sets
compared before/after (build/agent_esc79/before.json vs after.json, every one of the 14 TUs rebuilt with --force).

va | size | status | score before -> after | attempts | cause / note
0x97AF0 | 65 | MATCH | 5 -> 0 | 3 | Caller-side symptom of its callee PollPrompt 0x97EE0 taking `this` in EBX (game ESI). Cause in the callee's body: the game reads m_persona and g_lobbyRecord and pushes the TagFieldSetString args BEFORE storing g_lobbyRecord[0] = 0, i.e. the clear is inside an inlined helper that takes the args. `static __forceinline TagFieldStartString(buf, size, tag, value) { buf[0] = 0; TagFieldSetString(...); }` moved PollPrompt's this to ESI -> Slot0 MATCH.
0x97EE0 | - | NONMATCHING (better) | 18 regalloc+17 operand -> 7 operand, 3 missing, 2 moved, 1 extra, 1 regalloc | 3 | registers now right; left: both arms' first push (m_persona) is hoisted above `cmp m_mode,1` (common-prefix hoist), the game loads it inside each arm. Tried: persona local, SendReportByHand(persona) helper, TagFieldStartString (kept). Annotation updated.
0x2D530 | 35 | NONMATCHING | 4 -> 4 | 1 | game emits `mov ecx,esi` before the tail jmp to SeriesAbort 0x2D300, which never reads ECX (CSingleRace::Slot6 0x2D7A0 is a bare jmp, ECX untouched). Tried: SeriesAbort as a thiscall member of a shared struct called from both slot 6s: LTCG made `this` a caller-popped stack param (push ecx/add esp,4) and CSingleRace::Slot6 lost its match; reverted. Probably an unused register param whose use was optimised away after LTCG fixed the convention.
0x1B3CA0 | 36 | NONMATCHING | 5 -> 5 | 2 | caller-side: NextRequest 0x1B3CD0 takes this in ESI (game ECX). NextRequest's body: the game loads m_numFiles/m_next into a register each iteration (`mov edi,[ecx+0xc]; cmp edx,edi`, as for a volatile field), keeps the file pointer in EAX and adds 0x160 after the test; ours folds the reload into `cmp edx,[esi+0xc]` and copies the pointer. Tried: `file = &m_files[i]; i++;` (same), do-while with an n local (numFiles hoisted, worse). Likely needs m_numFiles/m_next volatile like m_request (shared with the I/O thread); not tried because the task forbids adding volatile. Reverted.
0x134F80 | 81 | NONMATCHING | 5 -> 5 | 0 (analysed) | the known container-constructor gap (ltcg-conventions.md "Open questions"): the initialiser 0x2BB180 passes this in ESI; the harness exploits the sub-constructor's small clobber set and uses EDX. Not a source cause.
0x1E5F0 | - | NONMATCHING | 4 -> 4 | 1 | game materialises session+8 (`add edi,8` after the car-id loads, `[edi+ebx*4+0x70]`); ours folds to +0x78. Tried: multiple-inheritance view (base at +8) with an inline Colour() getter: still folded. Same pattern as LoadStage 0x2D5B0 (`add ecx,8`). Reverted.
0x1EDB0 | - | NONMATCHING | 4 -> 4 | 1 | temp tie: racer pointer/sum ECX/EDX (game) vs EDX/ECX. Tried `racers[!pool[idx]]`: same. Reverted.
0x84B10 | - | NONMATCHING | 4 -> 4 | 0 (analysed) | the game's dead spill goes to the `screen` param's own stack slot ([esp+0x10] = esp0+4) right after Stop; the game re-reads m_9B8 for both later uses. Not tried further (m35 tried both re-read forms).
0xC3620 | - | NONMATCHING | 4 -> 4 | 1 | free-list push tie: game `mov ecx,[list]; mov ecx,[ecx+0x10]` ... final `mov edx,[list]`; ours EDX/ECX then ECX. Tried the FeFreeRootSprite 0x1C1610 body shape (no f local): same. Reverted. Same tie as 0x1C9DE0.
0x1C9DE0 | - | NONMATCHING | 4 -> 4 | 0 (analysed) | identical free-list push tie as 0xC3620 (BankNodeMove). A permuter target for both at once.
0x1629A0 | - | NONMATCHING | 4 -> 4 | 0 (analysed) | the two `*range = p->m_50` stores swap EDX/ECX; the game's early-return block uses EDX although ECX (p) is dead there. Nothing new tried.
0x173E40 | - | NONMATCHING | 4 -> 4 | 0 (analysed) | AILaneRight0/1 (0x174610/0x174680) register-arg order: game sets EAX before ECX. match_m36 already tried declaring the EAX operand last (moved i to EDX).
0x184AD0 | - | NONMATCHING | 4 -> 4 | 2 | the second VelocityAt temp and vel2 share one slot (game copies temp onto itself at [esp+0x40]; frame 0x48 vs ours 0x58). Tried: one vel2 variable reused (`vel2 = first; vel1 = vel2; vel2 = second`): worse (dword copy, 76 insns); vel2 as a by-value param of a forceinline helper: C2719 (aligned by-value param not allowed). Reverted.
0x197260 | - | NONMATCHING | 4 -> 4 | 0 (analysed) | commutative mulss operand order (game: movss g_frameTime, mulss rate). 0x3F75CC..0x3F75D8 (15, 4, 7, 12) look like one tuning struct; reading the rate as a struct field (different symbol) is the untried lever (changes 3 declarations in score.cpp).
0x1309F0 | - | not attempted | 4 | - | known LookBasis stand-in convention issue (p599/esc77).
0x169490 | - | not attempted | 4 | - | XMM0/XMM2 constant-load swap (2 regalloc).

New rules (docs/RULES.md esc79 line, docs/research/ltcg-matching.md "esc79: score 4-5 near-misses"):
- A load the game schedules ABOVE an aliasing store (args pushed, then the store, then the call) = the store is inside
  an inlined helper that takes the loaded value as an argument (PollPrompt 0x97EE0 / Slot0 0x97AF0). This changed the
  callee's own `this` register too (R3c), which is what its caller's diff showed.

Open patterns recorded in ltcg-matching.md esc79 (each seen twice): free-list push tie (0xC3620, 0x1C9DE0); a
materialised constant sub-object offset (0x1E5F0, 0x2D5B0).

TU counts (before -> after):
frontend/online/C_vt_003ABE04.cpp 1/6 -> 2/6
unchanged: profile_002 11/19, gamedata 12/15, C_vt_003ABED4 5/12, C_vt_003AB518 4/9, physics_002 16/58,
cameratuning 21/42, ai_002 0/1, ai_016 45/82, corona 15/54, score 49/73, audioengine 57/80, vehicleaudiomgr 2/3,
filedevice 34/38

Split corrections: none.
Merge items: none (no shared header changed).
Proposed symbols.csv rows: none.

Files changed:
src/frontend/online/C_vt_003ABE04.cpp
docs/RULES.md
docs/research/ltcg-matching.md
(src/track/gamedata.cpp, src/cg1/fs/filedevice.cpp, src/profile/profile_002.cpp,
src/frontend/widgets/C_vt_003AB518.cpp and src/physics/corona.cpp were edited and restored; git status shows them clean)
