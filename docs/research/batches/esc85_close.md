esc85_close report (Opus, near-miss round, scores 8-12)

va | size | status | attempts | note
0x1357E0 | 279 | MATCH | 4 | cause: the found-slot path indexes the slot array from the enclosing pool struct at g_vehicleAudioMgr+0xC68 (`lea eax,[i*0xD0+0x40ED88]; [eax+0x12D]; add eax,0xD0`). New private overlay include/audio/vehiclesoundpool.h (CVehicleSoundPool {pad[8]; m_bank; m_slots[5]} + VehicleSoundPool() accessor); `&pool->m_slots[i]`.
0x136160 | 172 | MATCH | 1 | cause: m_decel zero stores must go through a CEngineDecel* in a forceinline helper (ReleaseDecel) so the vptr load for this->Release() stays below them (esc83 rule, reverse direction).
0x135F40 (bonus, same TU) | - | NONMATCHING, 3 moved/operand + 4 regalloc -> 4 regalloc | 4 | sound-set search now from the pool base (slots and `&(&pool->m_bank)[i]`), its 3-byte/`add eax,8` gap closed. Left: release loop uses ECX/EDX for the RwSoundStop/SetCallback args where the game uses EAX/ECX; tried ReleaseVoice() (worse), RW stand-ins compiled without /GL (no change, reverted).
0x168BF0 | 208 | NONMATCHING, jump-table order + 2 regalloc -> 2 regalloc | 4 | cases reordered to the game's arm layout (jump table 0x168CC0: 0x0F, 0x0E, 0x14, 0x11, 0x16). Left: m_racer reload into EDX (game EAX), same as 0x168D60; tried forceinline WatchRacer helper, inline accessor, store order (no change).
0x1705F0 | 166 | NONMATCHING (unchanged, 5 operand) | 2 | `mov eax,esi` before the 9 stores in the game; stores+call in a forceinline LinkAIDriver(self, planner) helper: no change (reverted, noted).
0x147CE0 | 264 | NONMATCHING (unchanged, 3 operand 2 moved) | 2 | m_voice (+0x10) load hoisted above the +0x124/+0x00 stores; second struct view in a forceinline helper: no change. Load is hoisted to the first point EAX is free (after the -1 stores). Same as 0x147700.
0x17A3C0 | 178 | NONMATCHING (unchanged) | 3 | same shape: m_rate load hoisted above the +0x48/+0x4C stores (game multiplies by it from memory after them); tried g_minBoostTime * m_rate, forceinline SetMinFill helper.
0x18C2C0 | 231 | NONMATCHING (unchanged) | 4 | masked +0x1A22 RMW store sunk below +0x1A24..0x1A28; tried five 1-bit bitfields (identical code), clear before the 0x1A20/21 stores, forceinline helper.
0x1714F0 | 343 | NONMATCHING (unchanged, 3 regalloc) | 1 | delta without named locals: no change (reverted). Permuter candidate.
0x13F3F0 | 542 | NONMATCHING (unchanged) | 1 (analysis) | MSVC folds `-0.92f*r + 1.0f` into `1 - r*0.92` (subss); game keeps `mulss [-0.92]; addss 1.0` in the common tail. The constant 0x3B1860 (-0.92) sits in the .rdata literal pool; probably only a non-foldable constant reproduces it (not tried: data placement risk).
0x1C7C90 | 546 | not-attempted (diff read only) | 0 | addss operand order (origin vs pts first), the open "commutative operand order" family.
0x16FCD0 | 1068 | not-attempted | 0 | 9 stack-slot (MaxF spill slots; esc50: incoming parameter homes).
0x148C10, 0x1718A0 | 711, 365 | not-attempted | 0 | budget.
0x10F7E0, 0x111230, 0x111850, 0x12B280 | - | not-attempted | 0 | budget.

Counts: 2 matched of 13 assigned (10 attempted); 2 more improved (0x135F40, 0x168BF0).

TU counts before -> after (progress.py, after runs with --force):
audio/vehicleaudioai 6/9 -> 7/9
audio/vehicleaudio 16/25 -> 17/25
audio/audio_014 29/53 -> 29/53
ai/ai_001 3/4 -> 3/4
ai/ai_014 8/20 -> 8/20
audio/C_vt_003AD188 42/50 -> 42/50
ai/C_vt_003B1204 7/13 -> 7/13
vehicle/vehiclemodel 21/34 -> 21/34
score/boostbar 2/4 -> 2/4
(ai/ai_016 45/82, cg1/render2d/render2d_006 15/35: not edited)
harness/audio/sfxplayer.standins.h and harness/audio/vehicleaudio.drv.cpp were edited for a test and restored byte-for-byte (git diff empty); the test file harness/audio/vehicleaudio.rwsound.nogl.cpp was deleted.

New rules (docs/RULES.md esc85 line, docs/research/ltcg-matching.md "esc85_close"):
1. Found-path `lea eax,[i*stride+G+k0]; store [eax+k1+off]; add eax,k1` = the array is indexed from an enclosing struct's base (&pool->m_slots[i]); add an overlay for the enclosing struct (0x1357E0, 0x135F40).
2. esc83 reverse: game keeps a vptr load below member stores = the stores go through the member's own pointer in a forceinline helper (0x136160).
3. Inner switch arm layout = case order in the source; read it off the jump table (0x168BF0).
Open pattern (3 functions, not fixed): a load of the same object hoisted above (or an RMW store sunk below) neighbouring member stores in ours, kept in source order in the game: 0x147700/0x147CE0, 0x17A3C0, 0x18C2C0. Helpers, bitfields and statement order don't move it.

Merge items for header owners:
- include/audio/vehiclesoundpool.h (new, private): CVehicleSoundPool overlay at g_vehicleAudioMgr+0xC68; the 8 bytes at +0xC68 (CVehicleAudioSet's m_pad1 tail) are unidentified. If CVehicleAudioMgr is ever restructured, the pool could become a real member (m_set shrinks to 0xC58, pool at +0xC68), but that changes every m_bank/m_slots user.
- 0x168D60 (src/ai/C_vt_003A964C.cpp) has the same EAX/EDX m_racer reload as 0x168BF0.

Split corrections: none. symbols.csv rows: none new.

Files changed:
include/audio/vehiclesoundpool.h
src/audio/vehicleaudioai.cpp
src/audio/vehicleaudio.cpp
src/audio/audio_014.cpp
src/ai/ai_001.cpp
src/ai/ai_014.cpp
src/score/boostbar.cpp
src/vehicle/vehiclemodel.cpp
docs/RULES.md
docs/research/ltcg-matching.md
