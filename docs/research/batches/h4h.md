h4h: audio, third pass (Opus escalation)
========================================

RESULT: 4 new harness MATCHes, 3 improved, 0 lost in the harness. A MATCH here is per-function evidence only.
MUST LAND WITH IT: the config/data_cppescape.csv row in merge item 1. Without it the whole-program link LOSES 8 functions.

Part 1 (shared edits): all three done, 0 MATCHes lost in the harness
  - h2l item B: CMusicPlayer::LoadSoundtrack member (0x155CB0); CSoundtrackInfo::Load removed
  - h2h item 2: EngineListenerResponse takes src first
  - h2h item 3: CVehicleSoundSet / Bank / Slot::Set typed (CEngineAudioSource *, float, float, float)

Part 2
va         | size  | status (old -> new)     | attempts      | note
0x00084B10 | 0x8C  | MATCH (4 -> 0)          | part 1        | LoadSoundtrack does not use `this`
0x00084BA0 | 0x145 | MATCH (25 -> 0)         | part 1        | same
0x00152F30 | 0x185 | MATCH (25 -> 0)         | 18            | see "Doubtful source" below
0x00135900 | 0x137 | MATCH (40 -> 0)         | 826 gen + ~15 | StopIdle() called in both arms
0x00149730 | 0x2DB | NONMATCHING (36 -> 14)  | ~60           | 0 in a scratch copy with merge item 2
0x00152CC0 | 0x139 | NONMATCHING (63 -> 4)   | ~1700         | left: value/handle load order in pushes 0x20 and 0x2C
0x00146530 | 0x531 | NONMATCHING (107 -> 90) | 12 + 92 + 6   | the distance range in a named local; pins are neutral
0x0013FB30 | 0x2D2 | NONMATCHING (16)        | 6 sublinks    | harness context only; matches in build/ltcgfull_h2
0x00154A70 | 0x5AE | NONMATCHING (28)        | 538 gen       | nothing below 28
0x00152400 | 0x291 | NONMATCHING (23)        | 1231 gen      | nothing below 23
0x00155FD0 | 0x324 | NONMATCHING (34)        | 925 gen       | nothing below 34
0x00136610 | 0x61C | NONMATCHING (99)        | barely tried  | builds are slow (~10 s); the climb was cut off by its timeout after
           |       |                         |               | a few builds, no conclusion. Generator ready: build/agent_h4h/g66.py
0x0013FE10 | 0x2FF | not attempted (84)      | 0             | diff read; h2h already spent ~1000 forms
0x001CC910 | 0x481 | not attempted (17)      | 0             | diff read only
0x0014A710 | 0xCB3 | not attempted (96)      | 0             | diff read only
0x0013B270 | 0x20E | harness MATCH           | 1 relink      | still 12 in the whole-program link; the typed Set call does not fix it
0x001489B0, 0x0014F690, 0x0013DCA0 | already MATCH, the brief's scores were stale

DOUBTFUL SOURCE (please review)
0x152F30: the game loads g_numLocalRacers under a condition and never uses it. The source now reads
`if (event && g_numLocalRacers > 1) X; else X;` with the same Allocate statement in both arms. The load is real, but the
comparison (`> 1`) and the reason for two arms are guesses; the comment in the source says so. It replaces a volatile dead load.
0x146530: the same trick on the dead lerp(+0x15C, +0x160, c) gives 96 (89 with the range). NOT used: the threshold would be
invented and it does not reach a match.

WHOLE-PROGRAM CHECK (relink of build/ltcgfull_h2, B3_LTCGFULL_ROOT_ORDER=1, base 3631)
  null relink                                   3628  lost 0x44EF0, 0x1654F0, 0x155CB0 (0x155CB0 = scored under its new name)
  all changed TUs                               3625  +4, lost 10
  all changed TUs + g_numLocalRacers escaped    3632  +4 (0x84B10 0x84BA0 0x135900 0x152F30), lost 3: 0x44EF0 0x1654F0 0x3B350
  0x44EF0 and 0x1654F0 are lost in the null relink too. 0x3B350 is not in the null relink; src/render/skids.cpp was edited by
  someone else at 23:22:29, between my relinks, and it is lost in every relink after that and in none before.
  The last row was built from a scratch wrapper (build/agent_h4h/x/audio_020.cpp) that adds the /EXPORT; the csv row itself is untested.
  A first relink left out audio__vehicleaudiomgr.obj, which still had the old Set signature: ignore build/agent_h4h/relink_a.log.

New matching rules
1. Removing a cast that takes a global's address un-escapes the global for the WHOLE program. `*(volatile int *)&g_numLocalRacers`
   in 0x152F30 was the only address-taking of 0x73A1C0; without it LTCG moves its loads in 8 functions of three other files
   (crashprops 0x10D1C0; audio_014 0x142690; audio_015 0x14D2C0 0x14D5F0 0x14D8A0 0x14DB50 0x14DDF0 0x14F130; four diffs read).
   The harness does not show it. Before dropping an `&global`, grep for another one, else add a data_cppescape.csv row.
2. A reload from the argument slot where the game has `mov reg,reg` at a call is the callee's parameter order: declare the argument
   that takes the pointer's register to the left of the pointer (0x149730, 20 -> 6 in scratch).
3. `x = y; x *= k;` with a double constant delays the fstp behind later stores (0x149730, 6 -> 0 in scratch).
4. A goto-shared tail is the inlined helper called in both arms: uses of the zero are counted before the merge and decide ECX/EDX for
   the whole function (0x135900, 40 -> MATCH).
5. A difference used twice in a clamp argument wants a named local: 17 points at once (0x146530, 107 -> 90).
6. A remainder in an `unsigned` local tested afterwards puts the parameter-block set-up after the `div` (0x152CC0).
7. h2l rules 1 and 2 confirmed in the real tree (0x152F30; 0x84B10, 0x84BA0).
8. CONV_STACK pins on a __stdcall function's own pointer parameters were neutral here (0x146530, 8 variants, all 107).

Merge items
1. REQUIRED WITH THIS BATCH. config/data_cppescape.csv, add:
   0x0073A1C0,g_numLocalRacers,h4h: escaping it keeps 0x10d1c0 0x142690 0x14d2c0 0x14d5f0 0x14d8a0 0x14db50 0x14ddf0 0x14f130 (relink h2)
2. 0x149730 14 -> MATCH. Proved in scratch: 0x149730 = 0, camera_007 0x159060 = 0, no other function in either TU changed.
   - include/camera/emitterspec.h: remove CEngineEmitterPlayer::PlaceEmitter, forward-declare the struct, and give SBalance
     void PlaceEmitter(SVoice *voice, const CEngineEmitterPlayer *player, float gainL, float gainR) const;
   - src/camera/camera_007.cpp: as in build/agent_h4h/merge/camera_007.cpp
   - harness/camera/camera_007.drv.cpp:24: g_bal.PlaceEmitter(voices[i], &g_player, a, b);
   - src/audio/audio_014.cpp 0x149730: ((const SBalance *)out[i])->PlaceEmitter((SVoice *)r->voiceA[i],
     (const CEngineEmitterPlayer *)src, gain * volume * layer, pitch);
3. config/symbols.csv, existing row 0x00155CB0: rename CSoundtrackInfo::Load to CMusicPlayer::LoadSoundtrack
   (out=EAX, index on the stack, ret 4, `this` unused).

symbols.csv rows: none new. Split corrections: none.
Behaviour bugs: none found.

Checks
  progress --force --no-map: audio_014 47/53, 015 45/48, 018 2/3, 019 6/7, 020 44/45, 021 11/11, 022 1/2, C_vt_003AD188 46/50,
  vehicleaudio 22/25, vehicleaudioai 9/9, vehicleaudiomgr 3/3, soundmgr 3/3, audioengine 76/80, C_vt_003ABED4 9/12; no DRIFT, 0 lost.
  Outside users of the vehicle-audio headers compile: C_vt_003B1204 12/13, gameobj 52/53, vehiclemodel 30/34 (not compared to a baseline).
  Outside users of musicplayer.h / musicstream.h were compiled only by the port build, not run through the harness.
  Port: portbuild.py --jobs 2 (no --link): 546 of 546 TUs, 0 errors. It ran before three comment-only edits (audio_018, 020, 022).

Files changed (all existed before)
  include/audio/audio014.h, musicplayer.h, musicstream.h, vehicleaudiomgr.h
  src/audio/audio_014.cpp, audio_018.cpp (comment), audio_019.cpp, audio_020.cpp, audio_021.cpp, audio_022.cpp (comment),
    vehicleaudio.cpp, vehicleaudioai.cpp
  src/frontend/screens/C_vt_003ABED4.cpp
  harness/audio/audio_014.drv.cpp, audio_020.standins.cpp, audio_021.drv.cpp, vehicleaudio.drv.cpp, vehicleaudioai.drv.cpp,
    vehicleaudiomgr.drv.cpp
  harness/frontend/screens/C_vt_003ABED4.player.cpp
