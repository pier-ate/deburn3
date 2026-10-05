Batch p278_audi report

va | size | status | attempts | note
0x0013FB30 | 0x2d2 | NONMATCHING | 7 | C_vt_003AD188::Update. Structure/calls/constants match; only register choice (flow kept in EDX and m_flow reloaded into EAX after the m_0c store in game; operator-=/+= operand pushes via EDX/ECX; g_session via ECX). Needs `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` (added to harness/audio/C_vt_003AD188.drv.cpp) so CVec4 operators / ToMatrix / GetPosition stay out of line while CMatrix= and CVec4*float inline; inline_depth(0) is worse (CMatrix= and *float then go out of line, __forceinline obeys the depth limit too).
0x0013FE10 | 0x2ff | NONMATCHING | 5 | CSfxPlayer::Init. Calls, constants, g_valueDB reloads match; game computes each gain address into EDX, spills it to a stack array ([esp+0..0x1c]) and stores through it, ours stores direct.
0x00149730 | 0x2db | NONMATCHING | 2 | CVehicleSoundBank::Set (the pack header said AccumulateVoiceJitter: wrong name, it is Bank::Set, slot 1 of 0x3AD148). Same shape as the slot version 0x14A0D0 plus the front-end rev block and group switch. Frame 0x3FC vs 0x400: our build puts the (NONMATCHING) callee VehicleSlotEngineStep params on the stack.
0x00152800 | 0x2f9 | NONMATCHING (body disabled with #if 0) | 3 | SDspFilterSlot::Create. Real body moves `effects` from EBX to the stack and so regresses the matching CEngineDsp::Init 0x1526A0 (matched against the harness stand-in); ToFixed's inline-asm temporaries also give another frame. Body kept in src under #if 0; the old stand-in is back in harness/audio/audio_019.drv.cpp.
Counts: 0 matched / 4 attempted / 4 assigned. TU totals after: C_vt_003AD188 42/48 (before 42/46), audio_014 23/43 (23/42), audio_019 3/6 (3/6), frontend/online/C_vt_003AC0F0 9/11 (includes C_vt_003AD188.cpp; compiles, baseline not recorded).

New rules
- A header-inline callee that the game leaves out of line while other inline helpers in the same function ARE inlined (0x13FB30: ToMatrix/GetPosition/CVec4 =, -=, += out of line, CMatrix= and CVec4*float inline): use the driver `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` (RULES inliner thresholds), not `#pragma inline_depth(0)`: depth 0 also outlines CMatrix assignment and operator*(float) and __forceinline does not escape it.
- An LTCG stand-in for a registry call (RegisterFloat) must write the global the real callee may modify (g_valueDB = volatile source) or the caller hoists the g_valueDB load once; with the write the per-call reload of the game appears.
- Replacing a stand-in by a real body can regress a matched caller when the real body's param homes differ (Create/Init 0x152800/0x1526A0): keep the body under #if 0 until it matches.

Split corrections: none.

Merge items (shared headers, nothing changed in include/):
- include/audio/sfxplayer.h CSfxPlayer: pad20 hides float gains +0x20..+0x44, +0x58, +0x5C (Init, 0x13FE10): popup/position/lap/touch/slam/slammed/takenDown/takenOut/crashEscape/crashBonus message volumes at +0x20,+0x24,+0x28,...,+0x44; 3d shunt vol +0x58, 3d slam vol +0x5C. Also +0x14 int, +0x54 int, +0x01 bool.
- include/race/playerflow.h CPlayerFlow: pose inside m_context: quaternion +0x270, position +0x280 (CVec4); CFlowState ids of the CState m_id (0xBA38E6DCF8C737FF, ...E82B9CC11F7F, ...E7C8878337FF, ...E5FB73BF9888, ...E5FB73BFF1FF) are camera-flow states.
- include/vehicle/netsnapshot.h CSnapSession is a stub: a polymorphic object at +0x1B8 whose slot 44 (+0xB0) returns bool (used by Update 0x13FB30; src has a local CSessionSlots view).
- include/camera/enginedsp.h SDspFilterSlot: fields +0x4C (0x100), +0x50 48000, +0x54 kind, +0x58 count, +0x5C period, +0x60 effects handle, +0x64 voice, +0x68, +0x6C, +0x70 (see disabled Create in src/audio/audio_019.cpp).
- CRacerSlotRec.car is CSlotCar* but 0x13FB30 uses it as CCarEntity (m_matrix +0x204, byte +0x210): unify.
- CVehicleSoundBank::Set signature is (int a,int b,int c,int d) = (src, float scale, float f18, float emitterScale); fields +0x48 float clock, +0x98 voice for kind-2 groups.
- CCurveGroup: byte +0x0D & 0xF is the group kind (0 emitter, 1 DSP, 2 3D voice).
- Added in src (not headers): data pointers g_hudCfg 0x3EC258, g_hudGroupAggr 0x3EC25C, g_hudGroupGeneral 0x3EC260 (src/audio/C_vt_003AD188.cpp); extern "C" Rw20BC60/Rw20BC40 decls in src/audio/audio_019.cpp (move to cg1/audioengine.h).

Files touched: src/audio/C_vt_003AD188.cpp, src/audio/audio_014.cpp, src/audio/audio_019.cpp (Create under #if 0); harness/audio/C_vt_003AD188.{drv,listener,audiogame}.cpp (Update/Init stand-ins removed, HARNESS-LINK line, Update call), new harness/audio/C_vt_003AD188.upd2.cpp, harness/audio/audio_014.drv.cpp (Bank::Set stand-in removed), new harness/audio/audio_014.bankset.cpp and audio_014.rand.nogl.cpp, harness/audio/audio_019.drv.cpp (extra RW stand-ins added, Create stand-in kept). Other harnesses defining C_vt_003AD188::Update (soundmgr.drv.cpp) or CSfxPlayer::Init-by-stand-in were not checked beyond C_vt_003AC0F0 progress.

Proposed symbols.csv rows
0x003EC258,g_hudCfg,data,,medium,p278_audi,const char * "../export/ValueDB/Sound/HUD.cfg"
0x003EC25C,g_hudGroupAggr,data,,medium,p278_audi,const char * "Sound/Hud/Aggressive Driving"
0x003EC260,g_hudGroupGeneral,data,,medium,p278_audi,const char * "Sound/Hud/General"
0x0020BC60,Rw20BC60,function,cdecl,medium,p278_audi,RW DSP voice set (handle float) called by SDspFilterSlot::Create with 50.0
0x0020BC40,Rw20BC40,function,cdecl,medium,p278_audi,RW DSP voice set (handle float) called by SDspFilterSlot::Create with 10.0

Context pack corrections
- 0x149730 is labelled AccumulateVoiceJitter; it is CVehicleSoundBank::Set (slot 1 of vtable 0x3AD148).
- Pack said 0x13FB30 convention virtual and listed callees as "HEADER INLINE needs inline_depth(0)": the working fix was HARNESS-LINK /d2 thresholds, not the pragma.
- g_fe_4D537C is g_race.feLocalPlayer; g_4D538C/g_752D80 stand-ins already existed in C_vt_003AD188.update.cpp.
- The pack's global tables didn't include the 0x3EC258/5C/60 string pointers as named data.
