p446_play report

va | size | status | attempts | note
0x00074940 | 0x304 | NONMATCHING | 3 | C_vt_003AC0D8::Func_74940 now real source (src/frontend/screens/C_vt_003AC0D8.cpp, not B3_MVP). Opcode sequence agrees (SetCurrentScreen inline, Play, SetMode(1) inline, 3-region loop, mode switch, D4700, Refresh); left: game keeps zero in EBX and this in EDI, ours this=EBX with immediates.
0x000EDDC0 | 0x6c1 | NONMATCHING | 2 | Func_EDDC0 (loading hint panel) real source in new src/frontend/widgets/widgets_011.cpp + new harness/frontend/widgets/widgets_011.drv.cpp. Same call sequence/layout table/clip block; game frame 0x100 (every CVec2 operator temp spilled through memory) vs ours 0x88, and tex/hud globals held in EBX/ESI.
0x00057040 | 0xf32 | not-attempted | 0 | ~960 instructions (minss clamp, lap-gap loops over g_raceState racers, 5 FormatInt/WStrNCpy message blocks, CScoreCombo::Post, virtual call slot 0x94 switch, per-racer loops). Not feasible in the 70-call budget; no draft written (a partial body would run wrong in the MVP). Still the harness stand-in only; no src definition.

Counts: matched 0 / attempted 2 / assigned 3.

Edits made (header owners please note)
- include/frontend/screenmgr.h: class C_vt_003AC0D8: `char m_0C[4]` -> `int m_0C`; `char m_13[0x30-0x13]` replaced by m_13, short m_14, short m_16 and SItem m_items[3] (text, locked, hasContent); CheckSize_C_vt_003AC0D8 (== 0x30) added. Layout unchanged.
- include/frontend/C_vt_003AB4D0.h: added `void Func_D8530(int kind, int sel, int b);` (0xD8530, this=EBX, ret 0xC).
- include/frontend/widgetmgr.h: C_vt_003AB530 gained `void Func_C5B20(int sel);` (0xC5B20, this=EBX, ret 4).
- include/frontend/C_vt_003AB548.h: declared `bool __stdcall Func_EDDC0(C_vt_003AB548 *w, int kind, int textId);`.
- SIGNATURE CHANGE: Func_EDDC0 return void -> bool (the game ends `mov al,1`). Updated src/frontend/screens/C_vt_003AC014.cpp (its local prototype) and the stand-in in harness/frontend/screens/C_vt_003AC014.drv.cpp (returns true). Caller ignores the result. progress C_vt_003AC014 still 1/3.
- New harness files: harness/frontend/screens/C_vt_003AC0D8.callees.cpp (includes ../flow/flow_013.music.cpp for the music-player stand-ins; stand-ins for IsRegionAvailable, Func_1E3D0, Func_C5B20, Func_D8530 with this=EBX; g_profile, g_fe_4A1D46 definitions), harness/frontend/widgets/widgets_011.drv.cpp. C_vt_003AC0D8.drv.cpp got SS_FADE/SS_PLAY/SS_OPEN/SS_REFRESH/SS_D4700 and a HarnessEntry74940.
- progress: C_vt_003AC0D8 1/3, widgets_011 0/1, C_vt_003AC014 1/3 (no regression seen; 0x74750 was already NONMATCHING).

New matching rules / observations
- A stand-in with this=EBX must not write `this` (`(int)this + k` compiled to `inc ebx` and sent this to EAX); two plain uses after the loop kept EBX direct (Func_C5B20, Func_D8530). With them right, the caller's own this moved from ESI/EBX... the diff lines before were mostly the stand-in's convention.
- 0x74940 contains an inlined CMusicPlayer::SetMode(1) (jump table 0x74C44 all entries -> one block, fade g_sfxScaleC, g_sfxMixFlagsB &= ~4 = m_paused 0) and SetCurrentScreen(this).
- Data identity: widgets_011's table 0x4087B0-0x40882F is 16 float pairs (text pos 556,107; image pos 0,107; row origin/step 120,140 / -30,33; image row 0,140 / 0,33; uv rows). Read via xbedata; 0x3B16E0 is a pooled 0.0 literal for the pivot.
- 0x571E20 (g_fe_571E20) is the right edge a hint line is shrunk to fit (initial 0 in the image; set at run time).

Split corrections
- 0x74940 real extent 0x74940-0x74C44 (0x304; the table at 0x74C44 follows); the queue's 0x318 is too large.
- 0x57040 real extent 0x57040-0x57F72 (0xF32), not 0xF60. 0x57FA0 follows (separate function).
- 0xEDDC0 real extent 0xEDDC0-0xEE481 (0x6C1) as queued.

Merge items
- screenmgr.h C_vt_003AC0D8 field changes above; C_vt_003AB4D0.h Func_D8530; widgetmgr.h Func_C5B20; C_vt_003AB548.h Func_EDDC0 (bool).
- g_fe_4A1D46 (0x4A1D46, bool) and g_fe_571E20 (0x571E20, float) are declared locally in src (extern with // 0x comment); promote to headers if more TUs use them.

Proposed config/symbols.csv rows
0x000D8530,C_vt_003AB4D0::Func_D8530,function,thiscall this=EBX 3 stack ret 0xC,medium,p446_play,opens the picker for a page (kind 0/1; sel; b); callers 0x74BBF/0x74C03
0x000C5B20,C_vt_003AB530::Func_C5B20,function,thiscall this=EBX 1 stack ret 4,medium,p446_play,page 0 region-list widget set-up (sel); caller 0x74B98
0x0004A1D46,g_fe_4A1D46,data,bool,medium,p446_play,cleared by C_vt_003AC0D8::Func_74940
0x00571E20,g_fe_571E20,data,float,medium,p446_play,right edge for the loading hint lines (clip in Func_EDDC0)

Context pack gaps
- 0xD8530 and 0xC5B20 had no decl/stand-in and no names; ctxpack listed 0xD8530 as "no ret (noreturn?)" though it is ret 0xC (callee-pop with this=EBX).
- ctxpack did not say the caller frame of 0x74940 reads g_profile into a stack slot at entry (kept as a local `profile`).
- The Func_EDDC0 prototype already existed (void, in C_vt_003AC014.cpp); pack said "no decl".
