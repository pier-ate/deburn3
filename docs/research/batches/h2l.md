h2l: front-end screens and widgets (Opus escalation, 2026-12-22)

6 new harness MATCHes, 0 lost; 4 more reach 0 in scratch copies and wait on merge items A and B.

va | size | status (old -> new score) | attempts | note
0x89330 | 0x61C | MATCH (6 -> 0)  | part 1 | Func_ECB60 parameter order
0x8BD20 | -     | MATCH (17 -> 0) | part 1 | Func_ECB60 parameter order + BoardApply(bool)
0x77DC0 | 0x2F8 | MATCH (23 -> 0) | 8  | dead load = if / else with two identical arms
0x776D0 | -     | MATCH (57 -> 0) | 7  | the store of `true` written in every switch arm
0x76FD0 | -     | MATCH (76 -> 0) | 30 | case 3 without locals, member expressions at every use
0x7CF30 | -     | MATCH (79 -> 0) | 5  | a case block written twice
0x85F70 | 0x475 | NONMATCHING (73 -> 17) | 30 | bool-result helper, second local for the number; only FeFaderBegin's block is left
0x759F0 | -     | NONMATCHING (79 -> 55) | 35 | parameter order, score by reference, store order, vectors in their own block
0x828F0 | 0x2BC | NONMATCHING (44, unchanged) | 30 | plain count/a/c, aggregates, duplicated arms: all worse or equal
0x79590 | 0x2E8 | NONMATCHING (51; 0 with merge item A, scratch) | 7 | IsTrackOpen is a member with an unused `this`
0x84B10 | 0x8C  | NONMATCHING (4; 0 with merge item B, scratch)  | 6 | Load is a player member with an unused `this`
0x84BA0 | 0x145 | NONMATCHING (25; 0 with merge item B, scratch) | 17 | same
0x9A3A0 | -     | NONMATCHING (20; 0 with merge item A, scratch; not my TU) | 2 | same as 0x79590
0x82010 | -     | NONMATCHING (60 -> 54) | part 1 only | parameter order; nothing else tried
0x96BA0 | -     | NONMATCHING (313 -> 253) | part 1 only | item 3, stand-in repair
0x837F0 | -     | NONMATCHING (518 -> 515) | part 1 only | items 1 and 3
0xAF090 | -     | NONMATCHING (163 -> 158) | part 1 only | parameter order
0x7C210 | -     | NONMATCHING (354 -> 352) | part 1 only | parameter order
0x717B0 | -     | NONMATCHING (80) | read only | see merge item C
0x8C920 | -     | NONMATCHING (85) | read only | the game calls 0x8D490 (an ICF twin of ShowMenuTwo) from two unmerged arms
0x782F0, 0x78DD0, 0xED6C0 | not attempted (budget)

RULES (each found on the functions named; scores are harness scores)
1. A dead load kept in front of a call = `if (flag) X; else X;` with two identical arms. The arms merge after code
   generation, the test and branch vanish, the load stays. 0x77DC0 23 -> 0. A ternary, `if (x) {}` and an `if`
   around a value do not do it. Untested leads with a dead load: 0x152F30, 0x96520, 0xFC8CD / 0xFC710, 0x1959A0.
2. A dead spill (`mov [param slot],reg`, never read), or a scratch-register rotation that starts at one call = that
   call is a member whose callee never uses `this`, on an object pointer read into a local before the call.
   0x79590 51 -> 0, 0x9A3A0 20 -> 0, 0x84B10 4 -> 0, 0x84BA0 25 -> 0 (all four in scratch). A `ret N` callee
   declared as a free __stdcall function can be such a member. The local's place matters (0x79590: before `region` 0,
   before the Pick call 2, before the `for` 25, in the loop or no local 51).
3. A constant in a callee-saved register for no visible reason = the store is written in every switch arm (uses are
   counted before the arms merge). 0x776D0 57 -> 0.
4. The last push and the register set-ups of a block in reverse order = the block was written twice and merged.
   0x7CF30 79 -> 0 (two copies match however the cases are split; four copies: 259).
5. Values the game keeps in registers over a loop and its join can come from member expressions at every use, with
   no locals (`push ecx` for `if (rank == 4) Retire(rank)`). 0x76FD0 76 -> 0.
6. A scratch-register rotation starting at `count++` before `F(&count)` = a second local (`int number = count + 1;
   F(&number)`), which shares the first one's slot. 0x85F70 50 -> 17.
7. `if (a && b && b->V())` where the game loads b straight into ECX = an inlined helper that sets a bool under
   `if (a && b)` and returns it. 0x85F70 73 -> 50. A helper returning the && expression does not do it (esc533).
8. Address-taken locals at the end of a function go in a block of their own when the game shares their slots with
   earlier locals (esc667's rule again). 0x759F0 63 -> 57, frame offsets included.
9. Stand-in repair: store `a` first and take the aligned local's address after the clobber call. 0x96BA0 313 -> 253.
Rules 1, 3, 4, 5, 6 and 7 rest on one function each.

MERGE ITEMS (A and B scored in scratch copies, 0 lost in the TUs listed; not applied, files not mine)
A. IsTrackOpen 0x1BCC0 is a member of SProfileRecord with an unused `this`, called on g_profile.
   include/game/savegame.h: `bool IsTrackOpen(CgsID id);   // 0x1BCC0` in struct SProfileRecord (thiscall, ret 8).
   src/profile/profile_001.cpp:259 `bool SProfileRecord::IsTrackOpen(CgsID id)`, same body;
   harness/profile/profile_001.drv.cpp: declaration (line 82) and call (line 262).
   src/frontend/screens/C_vt_003AC0F8.cpp 0x79590: `SProfileRecord *profile = g_profile;` BEFORE `int region = ..`, then
   `if (!profile->IsTrackOpen(id))`; its driver defines the member instead of the free function. 51 -> 0.
   src/frontend/online/C_vt_003ABECC.cpp 0x9A3A0: the same local before `int region`; its driver defines the member and
   g_profile, escaped. 20 -> 0.
   profile_001 stays at 45/47 with 0x1BCC0 still a MATCH. The scratch proof of the two callers used a cast struct, not
   the header change itself: re-score after the edit. Forms: build/agent_h2l/f_79590.py `local_prereg`, f_9a3a0.py
   `prereg`, f_1bcc0.py `member`.
B. CSoundtrackInfo::Load 0x155CB0 is a CMusicPlayer member with an unused `this`:
   `void CMusicPlayer::LoadSoundtrack(int index, CMusicPreset *out);` (index first; (out, index) leaves 0x84B10 at 1).
   include/audio/musicplayer.h or musicstream.h, src/audio/audio_021.cpp (body through `out`), src/audio/audio_020.cpp:772
   (`this->LoadSoundtrack(soundtrack - 1, &preset)`), harness/audio/audio_020.standins.cpp, audio_021.drv.cpp,
   harness/frontend/screens/C_vt_003ABED4.player.cpp, src/frontend/screens/C_vt_003ABED4.cpp:
   0x84B10 `player->LoadSoundtrack(index - 1, preset)` and `screen->m_9BC = screen->m_9B8 + 0x4E4;` (re-read): 4 -> 0;
   0x84BA0 `((CMusicPlayer *)screen->m_9B8)->LoadSoundtrack(index - 1, &preset)`: 25 -> 0.
   audio_020 43/45 and audio_021 11/11 unchanged. Forms: f_84b10.py `o2s`, f_aud20.py, f_aud21.py `member`.
C. OpenCarShow 0x717B0 returns true in AL in the game; the header says void, and flow_019.drv.cpp (the user's
   uncommitted file) defines a void stand-in. It cannot match until both change.
D. g_fe_57BD1E (0x57BD1E) is a new extern in screens_011.cpp; the port's link may need its symbols.csv row. The port was
   compiled, not linked.

SPLIT CORRECTIONS: none.

SYMBOLS.CSV ROWS
0x0057BD1E,g_fe_57BD1E,data,,low,h2l,bool tested once by Func_77DC0 (0x77F6F); both arms make the same Func_D4700 call; only reference in the XBE

BEHAVIOUR BUGS: none found.

CHANGED FILES
include/frontend/widgetmgr.h
include/frontend/online/screens_C_vt_003ABF04.h
src/frontend/online/C_vt_003ABF84.cpp
src/frontend/online/C_vt_003AC094.cpp
src/frontend/screens/C_vt_003ABED4.cpp
src/frontend/screens/C_vt_003ABEE4.cpp
src/frontend/screens/C_vt_003ABEEC.cpp
src/frontend/screens/C_vt_003ABF04.cpp
src/frontend/screens/C_vt_003ABFD4.cpp        (annotation only)
src/frontend/screens/C_vt_003AC0F8.cpp        (annotation only)
src/frontend/screens/headdu.cpp
src/frontend/screens/screens_008.cpp
src/frontend/screens/screens_010.cpp
src/frontend/screens/screens_011.cpp
src/frontend/screens/screens_017.cpp
src/frontend/screens/screens_021.cpp
src/frontend/screens/screens_026.cpp
src/frontend/screens/screens_030.cpp
src/frontend/widgets/widgets_007.cpp
harness/frontend/online/C_vt_003ABF84.refresh.cpp
harness/frontend/online/C_vt_003AC094.drv.cpp
harness/frontend/screens/C_vt_003ABED4.layout.cpp
harness/frontend/screens/C_vt_003ABEE4.drv.cpp
harness/frontend/screens/C_vt_003ABF04.drv.cpp
harness/frontend/screens/screens_008.layout.cpp
harness/frontend/screens/screens_011.drv.cpp
harness/frontend/screens/screens_021.drv.cpp
harness/frontend/screens/screens_026.a4slot2.cpp
harness/frontend/screens/screens_030.drv.cpp
harness/frontend/widgets/widgets_007.drv.cpp

CHECKS
progress.py --force --no-map on each of the 17 changed TUs, after the last edit: no DRIFT, no ERROR. C_vt_003ABF84 3/6,
C_vt_003AC094 1/5, C_vt_003ABED4 7/12, C_vt_003ABEE4 4/6, C_vt_003ABF04 20/21, screens_008 4/5, screens_021 8/10,
screens_026 22/24, screens_030 2/3, widgets_007 7/17, screens_011 1/1, headdu 4/5, screens_010 17/18, screens_017 8/8,
C_vt_003ABEEC 9/10, C_vt_003ABFD4 3/4, C_vt_003AC0F8 10/12.
tuscore baselines (build/agent_h2l/cmp.sh): 0 lost in every changed TU.
Port: portbuild.py --jobs 2 (no --link) after the last edit: 546 of 546 TUs compile, 0 errors (build/agent_h2l/port2.log).
Not run: full-tree progress, ltcgfull. The two shared headers were checked only through the TUs above and the port
compile; other TUs that include them were not re-scored.
