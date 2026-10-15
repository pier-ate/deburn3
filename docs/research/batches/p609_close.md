p609_close: 0 matched of 20 attempted (no new MATCH). TU count before and after: 2630 matched / 4247 attempted (unchanged; progress.py run per touched TU).
Note: tryfn prints each function's diff ABOVE its "0x.... name: differs" header line.

va | TU | result
0x18E860 CompareRacers | NONMATCHING (6, unchanged): loads a before b; tried one-expression call, locals a/b order, pointer locals. Compiler ignores source order.
0x17F6E0 ClearLists | NONMATCHING (6): tried float* walk with &p->m_0c hoisted (worse, reverted).
0x179D0 ButtonAPressed | NONMATCHING (6): header-only PressValue (include/game/input.h); not changed (shared header); prior notes cover tried forms.
0x18440 Load | NONMATCHING (6): tried memcpy of profile, SSaveSlot* local; no change (mov ecx / add esi order).
0x5A640 Refresh | NONMATCHING (6): tried mins/secs locals before m_shown store; no change.
0x1177B0 InitRacerSlot | NONMATCHING (6): tried deferring the 4ACC store past 3A78 via a local (movsx moves late, worse); reverted.
0x137F50 CVehicleAudioSet::Init | NONMATCHING (6): 2 diff lines of 4200; not touched (extensively tried before).
0x1653A0 FlowScanEntries | NONMATCHING (6): not retried.
0x186D50 FxCrashSparks | NONMATCHING (6): tried vel-before-pos, carVel temp (both worse); reverted.
0x1B4CF0 Poll | NONMATCHING (6): wait lives in EDX (CONV_STACK WaitIO) vs ECX; not retried.
0x1B5E70 Reset | NONMATCHING (6): m_14 store after strncpy arg push; not retried.
0x1BED80 Restart | NONMATCHING (6): tried explicit 15-int loop instead of memset (worse); reverted.
0x16D00 ShutdownRace | NONMATCHING (7): tried bool store after current/thing (orig loads flow0 vptr before all three stores); reverted.
0x26C20 | NONMATCHING (7): not retried (many tries in note).
0x2AEA0 ReceiveSnapshot | NONMATCHING (7): tried size+base operand order, no local for end; no change (ecx/edx roles swapped in lea).
0x5AA60 SetPromptText | NONMATCHING (7): tried m_10 store after the floats (swaps al/dl roles, worse); reverted.
0xFB810 SetupBar | NONMATCHING (7): not retried.
0xFE170 HandleSnapBlock | NONMATCHING (7): not retried.
0x101790 Func_101790 | NONMATCHING (7): tried direct byte test without local; no change.
0x12D280 EdgeDots | NONMATCHING (7): harness convention (third reg param on stack), not source.
0x152B00 ToFixed | NONMATCHING (6): needs a change to include/audio/dspfilter.h ToFixed (store product to stack slot, convert from memory); header not mine.

Files changed (all edits net-equivalent in output):
src/vehicle/vehicle_011.cpp
src/game/savegame.cpp
src/net/C_vt_003AC6E8.cpp
(other edited files were reverted to their original text: corona.cpp, playercarrumble.cpp, online_009.cpp, hud_016.cpp, gameobj.cpp, gamemodes_013.cpp, game_010.cpp)

Merge items: none. New rules: none. Symbols rows: none. Split corrections: none.
Pack notes: ctxpack diff output ordering (diff above header) is confusing; tryfn prints the whole TU for a single va, so a --only filter would save tokens.
