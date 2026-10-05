p157_aud report

va        | size  | status       | attempts | note
0x00152F30| 0x185 | NONMATCHING  | 6 | CMusicPlayerImpl::Func_152F30. Structure, switch table, all calls match. Game has a dead `eax = (f0c|f10) ? g_numLocalRacers : f0c|f10` before Allocate (ours: volatile load into ECX) and a different register assignment for the Play args.
0x00150B90| 0x1a3 | NONMATCHING  | 8 | CTrackAudio::Func_150B90. Loops, params, inline CSoundParams ctor, calls match; ~40 diff lines of scheduling (game loads this->+0x880 after the pos copy, ours hoists it).
0x00148520| 0x1a4 | NONMATCHING  | 4 | AmbientPlayAt (new free __stdcall, sound=EAX). Game runs it in an `and esp,-16` frame (PlayVoice is realign16); ours stays unaligned (ALIGN_NEED in Play/Alloc/FindListener stand-ins + CONV_ALIGN_NEED did not make it realign). Body otherwise equivalent.
0x00151B70| 0x1b4 | NONMATCHING  | 7 | CTrackAudio::Func_151B70. Same as 0x151D30: game strength-reduces the racer pointer to racer+0x48 (ours +0x44); arg push order of the 0x3ec40c volume; stop-tail copy of the voice in EAX.
0x0014D0F0| 0x1c3 | NONMATCHING  | 3 | CTrackCar::Func_14D0F0 (this=ESI, ta+t on stack, ret 8). ret 8, aligned frame, calls match; game keeps `ta` in EBX (ours EDI) and schedules the pos copy differently.
0x00146DD0| 0x1d0 | MATCH        | 4 | CAmbientSlot::Reset; now returns bool (mov al,1). Needed: load of the +0xC8 voice before the three default stores (hand-unrolled ReleaseVoice for that one voice), others via ReleaseVoice.

Counts: 1 matched / 6 attempted / 6 assigned. TU progress after: audio_014 20/35 (was 19), audio_015 9/23 (was 9/20), audio_020 31/40 (was 31/39); no regressions.

New matching rules
- A bool-returning "reset" that ends `mov al,1; ret` must be declared bool even if the only caller ignores it (0x146DD0).
- When the original loads a pointer field, then stores constants, then tests the pointer (`mov edi,[m]; ...stores...; cmp edi,0`), copy the pointer into a local first and unroll the ReleaseVoice body for it; the header ReleaseVoice(ref) reads after the stores (0x146DD0).
- A function whose inline CSoundParams ctor stores are all dead-overwritten still keeps them (stores are emitted in the same permutation as 0x150480); the pos/volume/looped assignments should be written before the FindBankSound call to get the game's ordering (0x150B90: 50 -> 42 diff lines).
- CONV_STACK(ta) on a stack object param (accessed first on one branch) keeps it on the stack and restores `ret 8` (0x14D0F0).

Split corrections: none.

Merge items for header owners (all additions except the one marked CHANGED)
- include/audio/audio014.h: CAmbientSlot::Reset() CHANGED void -> bool (0x146DD0 returns AL=1; only caller ignores it; its stand-in in harness/audio/audio_014.standins.cpp was removed). Added decl `void __stdcall AmbientPlayAt(CSound *sound, const CAmbientSlot *car, float volume, float maxDistance, float minDistance, float rate, CVoice **out);`
- include/audio/trackaudio.h: added CTrackAudio::Func_14F130(const CVec4*, float, int) [this=EAX, ret 0xC], Func_14EEA0(const CVec4*, float) [this=ECX, pos=EAX, t=XMM0]; added struct CTrackCar (+ CTrackCarRacer) with Func_14D0F0(CTrackAudio *ta, float t) [this=ESI, ret 8]. CTrackCar is a raw view of the car record (same object as CCarEntity/CVehicle).
- Harness files touched: harness/audio/audio_014.{drv,standins}.cpp (FindListener stand-in, AmbientPlayAt call, Reset stand-in removed), audio_015.{drv,callees}.cpp (stand-ins for 0x14F130/0x14EEA0, removed Func_150B90/Func_151B70 stand-ins, new globals g_audio3EC40C/g_ambientFlag4A1DD0, calls to Func_151B70 and CTrackCar::Func_14D0F0), audio_020.standins.cpp (removed Func_152F30; added CAudioStream Play/SetMixVolumes/Resume, CAudioStreamPool::Allocate, CMusicStream::Update stand-ins; g_numLocalRacers definition).
- src/audio/audio_015.cpp declares `extern int g_ambientFlag4A1DD0; // 0x4A1DD0` and `extern float g_audio3EC40C; // 0x3EC40C`; src/audio/audio_020.cpp declares `extern int g_numLocalRacers`.

Proposed config/symbols.csv rows
0x00152F30,CMusicPlayerImpl::Func_152F30,function,custom(this=EAX),medium,p157_aud,EATrax stream step (states 0-5)
0x00150B90,CTrackAudio::Func_150B90,function,stdcall(this on stack),medium,p157_aud,plays flagged emitter slots of local racers' cars
0x00148520,AmbientPlayAt,function,custom(sound=EAX; stack args; ret 0x18),medium,p157_aud,looped 3D voice at slot position with listener velocity
0x00151B70,CTrackAudio::Func_151B70,function,custom(this=ESI),medium,p157_aud,second loop voice (+0x860) of the track audio
0x0014D0F0,CTrackCar::Func_14D0F0,function,custom(this=ESI; ret 8),medium,p157_aud,car audio step: layered loop slot + one-shots + fades
0x0014F130,CTrackAudio::Func_14F130,function,custom(this=EAX; ret 0xC),low,p157_aud,not decompiled (stand-in); fade/scrape sound with t
0x0014EEA0,CTrackAudio::Func_14EEA0,function,custom(this=ECX pos=EAX t=XMM0),low,p157_aud,not decompiled (stand-in)
0x004A1DD0,g_ambientFlag4A1DD0,data,,low,p157_aud,g_activeAmbientSlots+8: nonzero keeps the 0x151B70 loop alive
0x003EC40C,g_audio3EC40C,data,,low,p157_aud,float 0.4 volume of the alarm loop (0x151B70)

Context pack gaps
- 0x152F30: pack listed 0x1a0 bytes, real end 0x1530b5 (0x185); function falls next to 0x1530D0 which the harness window follows (the diff printed under the 152F30 header is the previous function's; tryfn prints each diff BEFORE its header line).
- 0x14D0F0 had no `this` type: esi is the car record (CCarEntity/CVehicle: +0xBC speed, +0x204 matrix, +0x13F4 racer); the pack gave no struct match. [esi+0x13F4]->+0x1920 is racer kind, +0x19BC slot.
- 0x148520 callers: pack gave only one call site fragment (5 of 6 pushes); the first stack param (car pos) and floats had to be read from disassembly. FindListener had no stand-in in audio_014 harness though the pack listed others.
- Pack did not say that harness/audio/audio_014.standins.cpp / audio_015.callees.cpp already stand in for the targets (Reset, Func_150B90, Func_151B70, Func_152F30): they must be removed or the link fails (LNK2005).
