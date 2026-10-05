p188_aud report: 0 MATCH / 5 attempted / 5 assigned. All five are NONMATCHING near-misses written and compiling. No TU regressed (audio_015 10/27, audio_014 22/36, vehicleaudio 10/19, same matched counts as before).

va | size | status | attempts | note
0x0013B270 | 0x20e | NONMATCHING | 6 | UpdateRacerSounds(CVehicleAudioSet*) __stdcall. First loop, stack slots, calls, compare shapes match. Left: ours hoists constant 1 into EBX (mov ebx,1 for numLocal>1 / slot==1 / loop inc = 3 uses), lo/hi in XMM3/XMM2 vs XMM2/XMM3.
0x00149510 | 0x211 | NONMATCHING | 6 | CVehicleSoundBank::Play. Calls/stores match; ours keeps this in EBP (game ESI, spilled to [esp+0x10] and reloaded after the stream loops), tuning-store scheduling differs.
0x00150040 | 0x212 | NONMATCHING | 2 | CTrackAudio::Func_150040. Body follows 0x150480; convention differs (game pos=EBX + char flag on stack, ret 4; ours pos on stack too, ret 8) + 0x150480-style XMM scheduling.
0x00150260 | 0x212 | NONMATCHING | 1 | Twin of 0x150040 (window +0x660, state +0x8CF=10, id 0x5950A10FD894A380). Same diff.
0x0014B3D0 | 0x223 | NONMATCHING | 1 | CAudioGame1150::Init (really the CTrackAudio block at 0x40F270). Store order/call match; this arrives EAX->ESI copy (game ESI direct), 0x514/0x518 zero via separate xor eax,eax, XMM rotation differs.

New matching rules
- Dead-store retention (0x149510): two stores to the same field kept in the game; a plain second pair is dead-store-eliminated. Writing the first group through a `float *t = &r->fb4; t[0]=..; t[1]=..; t[2]=..` pointer keeps them (variant B/P, harness audio_014).
- Address-taken locals passed to a virtual taking ints (Set(int a,int b,int c,int d) fed floats): stack-slot allocation follows the order the addresses are taken right-to-left, not declaration order; a local `struct { float layer, volume, load; } p;` fixes the slot order (0x13B270 matches the game's F+0/F+4/F+8).
- Constant-1 register (esc17) also counts the loop `i++`: with `numLocal > 1` and `byte == 1` that made 3 uses -> EBX (0x13B270). `>= 2` drops it but flips the branch; unsolved.
- Func_14E780's callees take `char flag` (the game passes CL via push ecx): changed in trackaudio.h; stand-ins removed.

Split corrections: none.

Merge items for header owners
- include/audio/vehicleaudiomgr.h: ADDED `void __stdcall UpdateRacerSounds(CVehicleAudioSet *set);` (0x13B270) and externs g_vehicleSoundTwoPlayerSelf/Other/CfgVolume/SpeedLow/SpeedHigh/LayerMin (0x3EC0C0/C4/CC/D0/D4/D8, defined in src/audio/vehicleaudio.cpp, not in the datadefs block).
- include/audio/audiogame.h: ADDED `void Func_14A710();` to CAudioGame1150 (0x14A710, this=EAX, not decompiled).
- include/audio/trackaudio.h: CHANGED (signature) Func_150040/Func_150260 third param bool -> char flag. Only users: src/audio/audio_015.cpp (Func_14E780). Their stand-ins in harness/audio/audio_015.callees.cpp were removed (real bodies now in src).
- Harness changes: harness/audio/audio_014.drv.cpp (removed the CVehicleSoundBank::Play stand-in, now calls the real one), audio_014.standins.cpp (+CVoiceSlotPool::AllocStream, +RwVoiceSetChannelLevel), vehicleaudio.drv.cpp (+g_raceState, +CVehicleAudioAI::Update stand-in, HarnessEntry gets a 4th param CVehicleAudioSet*), audio_015.callees.cpp (+CAudioGame1150::Func_14A710, -150040/150260), audio_015.drv.cpp (+g_audio3EC42C, +Init call).
- Note: 0x14A710 is a CTrackAudio member (this=EAX) called from Init; CAudioGame1150 is the CTrackAudio object at 0x40F270 (0x40E120+0x1150): the two views should be merged.
- src/audio/audio_015.cpp: new local struct CTrackAudioWindows (+0x640/+0x660 cue windows) and extern int g_audio3EC42C (0x3EC42C; define it with the rest of the 0x3EC4xx data when that TU's datadefs run).

Proposed config/symbols.csv rows (only addresses not already in the file; not checked against the file, drop duplicates)
0x0013B270,UpdateRacerSounds,function,stdcall,medium,p188_aud,per-racer engine voice Update then slot Set(racer; volume; load; layer scale); set=&g_vehicleAudioMgr.m_set
0x003EC0C0,g_vehicleSoundTwoPlayerSelf,data,,medium,p188_aud,float 0.65 split-screen volume scale (self)
0x003EC0C4,g_vehicleSoundTwoPlayerOther,data,,medium,p188_aud,float 1.0
0x003EC0CC,g_vehicleSoundCfgVolume,data,,medium,p188_aud,float 1.0 scales cfg+0x24 volume
0x003EC0D0,g_vehicleSoundSpeedLow,data,,medium,p188_aud,float 0.6 of top speed
0x003EC0D4,g_vehicleSoundSpeedHigh,data,,medium,p188_aud,float 0.85 of top speed
0x003EC0D8,g_vehicleSoundLayerMin,data,,medium,p188_aud,float 0.5 layer scale at full speed
0x003EC42C,g_audio3EC42C,data,,low,p188_aud,int reset to 0 when -1 by CAudioGame1150::Init
0x0014A710,CAudioGame1150::Func_14A710,function,thiscall(eax),low,p188_aud,called by Init 0x14B3D0 (not decompiled)

Context pack gaps / errors
- Pack for 0x13B270 gave no struct types for racer+0x1924 (it is CVehicleAudioAI*, slot 1 = Update(int racer)) nor for obj+8 (CVehicleSoundSlot*, slot 1 = Set); found by reading include/vehicle/vehiclemodel.h and vehicleaudiomgr.h. Ghidra pseudo-C located in build/decomp/audio/vehicleaudio.c was needed.
- Pack listed 0x3EC0CC etc. as ".data float" without saying whether they are initialised data owned by the TU; defined them in src (initialised) and escaped them in the driver.
- tools/variants.py replaces from the annotated function up to the NEXT `// FUNCTION:`, which also swallows static helpers and datadefs blocks between (had to append them to every variant block). A hint in ctxpack/variants.py would help.
- tryfn prints diffs for every function of the TU but only the targets' section is relevant; tryfn should filter to the requested VAs.
- CAudioGame1150 (0x14B3D0) is the CTrackAudio object; the pack did not say so.
