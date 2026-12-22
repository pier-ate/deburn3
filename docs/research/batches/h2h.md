Batch h2h (Opus): audio TUs, continuation of h1h

va | size | status (old -> new score) | attempts | note   (size "-" = not looked up)
0x1C99D0 | 348 | MATCH (133 -> 0) | hill climb, 304 builds | FindBankSound; rules 1, 4
0x14DDF0 | -   | MATCH (272 -> 0) | hill climb | impact sound volume/distance; BEHAVIOUR FIX below; also fixes 0x183BD0 / 0x1839E0 in the whole-program link
0x13FB30 | 722 | NONMATCHING (46 -> 16) | 600+ | rule 3; scores 0 in the whole-program relink, so what is left is the harness context
0x13FE10 | -   | NONMATCHING (261 -> 84) | ~1000 | rule 5. Left: the five last stores sit between the pushes of the first call in the game
0x1CC910 | -   | NONMATCHING (22 -> 17) | 360 | StartVoice; XMM1/XMM2 tie left
0x148080 | -   | MATCH (harness, before and after); whole-program 35 -> 0 | 12 | rule 6
0x13B270 | -   | MATCH (harness); whole-program 12, NOT fixed | 9 source variants (5 of them relinked) | XMM2/XMM3 of lo / hi swapped
0x149730 | -   | NONMATCHING (36; 20 in a scratch copy) | ~200 | needs merge items 2 and 3; not applied
0x1CC130 | -   | NONMATCHING (22) | 451 | no form lower
0x149B30 | -   | NONMATCHING (52) | 38 | no form lower
0x145F60 | -   | NONMATCHING (34) | 42 | no form lower
0x13EF40 | -   | NONMATCHING (21) | 177 | `int any` gives 19 but one instruction too many: not kept
0x14A710, 0x136610, 0x146530 | - | NONMATCHING (96, 99, 107) | 0 | read only, no form tried
0x13DE10, 0x13FA60, 0x1434E0, 0x149DB0, 0x151D30, 0x151B70, 0x137F50, 0x1CBE00, 0x1CA9A0 | - | not attempted | 0 | 0x149DB0 stays at its score with merge item 2

WHOLE-PROGRAM LINK (relink h2h of build/ltcgfull_h1, B3_LTCGFULL_ROOT_ORDER=1, all five TUs + a scratch gameobj.cpp)
Of the five functions asked about:
  0x183BD0  holds (0)   the XMM1/XMM0 float belongs to the calls of 0x14DDF0; its match fixes the caller
  0x1839E0  holds (0)   same
  0x146FA0  holds (0)   ONLY with merge item 1 (gameobj.cpp)
  0x148080  holds (0)
  0x13B270  does NOT hold (12)
Gained 7: 0x13FB30, 0x146FA0, 0x148080, 0x14DDF0, 0x1839E0, 0x183BD0, 0x1C99D0.
The run prints "lost 2": 0x1BCC0 and 0x1654F0. Both score 0 in the relink's DLL (tools/dllcmp.py). Their functions were renamed in
src/profile/profile_001.cpp and src/race/race_001.cpp (other agents) after the snapshot, and the snapshot objects still have the old
symbol names. The printed total (3602 -> 3658) mixes old objects with today's annotations: do not quote it.
A null relink at the start gave 3602, 0 gained / 0 lost.

BEHAVIOUR BUG FIXED
0x14DDF0: the 150 / 50 distance is stored in params.m_maxDistance; the draft wrote m_minDistance. The draft's shared `volume = -1` local
was wrong too: each case stores params.m_volume, and an unknown id keeps the constructor's -1.
Not a behaviour change: g_vehicleSoundSpeedHigh (0x3EC0D4) is 0.85 in initialised .data; ours was a run-time copy of g_k39CC00.

RULES
1. Hill climb over a hand-written generator (build/agent_h2h/hc.py + one spec per function). It needs real alternatives in the spec
   (helper by value / inline, per-arm / shared, read order). 0x1C99D0 133 -> 0, 0x14DDF0 272 -> 0, 0x13FB30 46 -> 16, 0x13FE10 261 -> 84.
2. A field set in every case of a switch: store it in each case. A shared local stored after the switch gives other code (0x14DDF0).
3. `pos += row[1] * k` in both arms of an if: write it in both arms; VC merges the tails. A shared vector added once after the if costs 30
   (0x13FB30).
4. `id - id % 1600` on a 64-bit id: a small by-value inline helper gives the game's order (0x1C99D0).
5. Addresses kept in a stack array: `*(vol[i] = p) = v` gives the game's lea / mov [slot] / movss triple. Without CONV_EXPOSE on the array
   VC promotes it to registers (0x13FE10: 346-378).
6. CONV_STACK(x) takes &x, so x is a memory variable and loads through it may alias any escaped local. When a local's address escapes only
   in the whole-program link (params through the real CSoundPlayer::Play), use CONV_STACK_ASM. Second case after 0x147EA0 (g17): 0x148080
   35 -> 0 in the sublink audio_014 + cg1/audio/audioengine and in the relink; the harness score is 0 either way.
7. 0x13FB30's context: sublink with cg1/audio/audioengine + vehicle/* = 15; adding render/radialblur or net/C_vt_003AC6E8 = 11, with only
   the g_game register and masked addresses left. Both carry their own COMDAT copies of the CVec4 / CMatrix operators, which is a guess at
   the cause, not proven: `HARNESS-ORDER: drv-first` and an extra harness file using the operators both stayed at 16 (removed again).

MERGE ITEMS (not applied; other owners)
1. src/game/gameobj.cpp 0x15510: `extern inline __declspec(noinline) int CRandomGen::Next()`. Needed for 0x146FA0 in the whole-program
   link. Checked: relink (above) and the harness (0x15510 still MATCH, gameobj.cpp 52/53 as before). Scratch: build/agent_h2h/go/gameobj.cpp.
2. include/audio/audio014.h:179 EngineListenerResponse -> (CEngineAudioSource *src, float *gainOut, float *pitchOut, CVehicleSoundSlot *slot),
   with its definition and call in src/audio/audio_014.cpp and harness/audio/audio_014.drv.cpp:100. 0x149730 36 -> 29 alone.
3. include/audio/vehicleaudiomgr.h:42, 275, 288 Set(int, int, int, int) -> Set(CEngineAudioSource *src, float b, float c, float d).
   0x149730 -> 20 together with item 2, steer read after `t` and a `vol = b * d * gain` local. 0x14A0D0 stays matched in the scratch build.
   The callers in src/audio/vehicleaudio.cpp (0x13B270 passes `*(int *)&p.volume`) need the new types: not tested.

symbols.csv rows: none
Split corrections: none

FINAL CHECK (progress.py --force --no-map per TU, tuscore --cmp against the start; no DRIFT line, 0 lost, none worse)
audio_014 47/53, audio_015 45/48 (+1), vehicleaudio 22/25, C_vt_003AD188 46/50, audioengine 76/80 (+1)

FILES CHANGED
src/audio/audio_014.cpp   src/audio/audio_015.cpp   src/audio/vehicleaudio.cpp   src/audio/C_vt_003AD188.cpp   src/cg1/audio/audioengine.cpp
build/reports/h2h.txt     (no harness, header, docs or config file changed)
