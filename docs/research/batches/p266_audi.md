Batch p266_audi report

va         | size  | status       | attempts | note
0x0014D5F0 | 0x2ad | NONMATCHING  | 3 | CTrackAudio::Func_14D5F0. Third twin of 0x14D8A0/0x14DB50: game hoists EBX=0 at entry (cmp al,bl, byte ctor stores from BL, 0x60 frame), ours EDI=0 with imm/test forms; game also copies pos through a CVec3f temp in int registers. Body/calls/constants line up. tried: zero as int/bool, CVec3f temp (2 variants).
0x0014F130 | 0x2af | NONMATCHING  | 2 | CTrackAudio::Func_14F130. Same EBX=0 cause; FindBankSound result reloaded from stack after Jitter in game. tried: zero int/bool.
0x0014D2C0 | 0x2b7 | NONMATCHING  | 2 | CTrackAudio::Func_14D2C0 (this=ECX, car=EAX, `and esp,-16`). Game calls CSoundParams ctor out of line (0x1CD180); ours inlines it. tried: driver -inlT70 (current), -inlT56 (regressed other targets: 11->10).
0x00148C10 | 0x2c7 | NONMATCHING  | 5 | CWaveBank::Init. Only the entry differs: game loads g_esmId1 into ECX right after xorps (before push ebx) and keeps -1 in EAX (or eax,-1) for both id compares; ours uses imm compares. 13 RegisterFloat calls match. tried: id1 local, both locals, unsigned compares, compares before stores.
Totals: 0 matched / 4 attempted / 4 assigned. Regression check: progress.py audio_015 11/38 (was 11), audio_014 23/42 (was 23), physics_002 13/27 (compiles; touched stand-ins).

Changes made
- include/audio/audio014.h: CWaveBank padding replaced with fields (m_08[7], m_30..m_3c, m_5d), CheckSize 0xC8 added.
- include/audio/trackaudio.h: Func_14D5F0 and Func_14F130 third param int -> bool (byte compare in the original: mov al,[esp+..]; cmp al,bl). Func_14D2C0(CCarEntity*) added.
- harness/audio/audio_014.standins.cpp: removed CWaveBank::Init stand-in (now real in src), added CValueRegistry::RegisterFloat stand-in. audio_014.drv.cpp: defines g_valueDB, g_esm* globals.
- harness/audio/audio_015.callees.cpp: removed Func_14D5F0/Func_14F130 stand-ins, added CVoice::Stop (this=ESI). physics_002.standins.cpp got its own Func_14D5F0 stand-in (bool zero).

New matching rules
- (observed, unsolved) the HUD-hidden cue family 0x14D5F0/0x14D8A0/0x14DB50/0x14F130 all share "EBX=0 at entry" in the game; four functions now, so a common cause (probably one inlined helper's use count) is worth a dedicated investigation.
- A function that calls the header-inline CSoundParams ctor out of line (0x1CD180) next to others that inline it: no src-side switch found; the shared driver -inlT is per-link, so one function needing a different threshold costs the others.

Split corrections: none.

Merge items (header owners)
- trackaudio.h: Func_14D5F0 / Func_14F130 zero param is bool now; audio014.h CWaveBank fields added (fold into CVehicleSoundSet later).

Proposed symbols.csv rows
0x003EC2DC,g_esmCfgPath,data,,medium,p266_audi,"../export/ValueDB/Sound/Esm.cfg" pointer used by CWaveBank::Init registration
0x003EC2E0,g_esmGroup,data,,medium,p266_audi,"Sound/Esm" pointer
0x003EC2E4,g_esmId1,data,,low,p266_audi,int reset from -1 to 0 by CWaveBank::Init
0x003EC2E8,g_esmId2,data,,low,p266_audi,int reset from -1 to 0 by CWaveBank::Init
0x004A1DCD,g_esmRegistered,data,,medium,p266_audi,bool: Esm ValueDB floats registered
0x003EC2FC,g_esmAirSatTime,data,,medium,p266_audi,float Time Till Full Air Saturation
0x003EC300,g_esmAirSatScalar,data,,medium,p266_audi,float Full Air Saturation Scalar
0x003EC304,g_esmLandModTime,data,,medium,p266_audi,float Time to modulate on landing
0x003EC30C,g_esmOffroadPeriod,data,,medium,p266_audi,float Offroad Oscillator period
0x0014D2C0,CTrackAudio::Func_14D2C0,function,thiscall(ecx;eax=car),medium,p266_audi,crash cue at car (this=ECX car=EAX)

Context pack gaps
- 0x14D2C0: pack gave no signature hint; car = EAX with +0x194 float and +0x204 matrix was found from the caller site only.
- --only in harness.py did not filter output; tryfn prints every TU function's diff (found targets by grepping the address).
- Pack did not say that CWaveBank::Init's stand-in lived in audio_014.standins.cpp (duplicate-symbol risk) nor that audio_015.callees.cpp is #included by physics_002.standins.cpp.
