Batch p256_aud report

va | size | status | attempts | note
0x00137AF0 | 0x293 | MATCH | 5 | VehicleAudioFunc137AF0 in src/audio/vehicleaudio.cpp (harness driver stand-in removed; real body now compiled; vehicleaudio.cpp 10/19 -> 11/20)
0x00149270 | 0x278 | NONMATCHING | 6 | VehicleSlotEngineStep (audio_014.cpp). Body/switch table/constants/x87+SSE schedule match. Ours: params on stack (copied to EBP), wheel counter in EBX; game: params=EBX direct, counter in EBP; record type load is `xor ecx,ecx; mov cl,[edx]; and ecx,0xff` in the game vs movzx
0x0014D8A0 | 0x2a2 | NONMATCHING | 5 | CTrackAudio::Func_14D8A0 (audio_015.cpp), twin of 0x14DB50: game hoists EBX=0 at entry (cmp al,bl everywhere), frame 0x5c; ours EDI=0 created after the first test, frame 0x50. Same unsolved cause as 0x14DB50
0x0014F3E0 | 0x2a9 | NONMATCHING | 5 | CTrackAudio::Func_14F3E0 (audio_015.cpp). Only difference: game reloads params.m_sound from its slot after the Jitter call, ours keeps it in EBP (also turns the cone-cos push into edx). Same as 0x14EEA0

Counts: 1 matched / 4 attempted / 4 assigned. progress.py: vehicleaudio 11/20, audio_014 23/41 (unchanged), audio_015 11/35 (unchanged); no regressions.

New rules / observations
- 0x137AF0: CSound3DParams + `CVec4 vel; vel = car->velocity;` gives the `and esp,-16` frame without any pragma; do NOT wrap in inline_depth(0) (it stops the params ctor/CVec4 copy being inlined). Put any #pragma ABOVE the `// FUNCTION:` line (tryfn parses the symbol after the comment: a pragma in between yields "?inline_depth@@: symbol not found").
- Zero-initialised value then conditionally overwritten (`float v = 0.0f; if (!(x < 0.125f)) { ... }`) puts the zero constant in the register the ctor zero-stores use (XMM0), matching the game; the if/else-if chain with `v = 0.0f` as first arm put zero in XMM1.
- x87 arms like `(x-0.25f)*2.0f*0.75f` get constant-folded (power-of-two pair); two statements (`float t = (x-0.25f)*2.0f; v = t*0.75f;`) keep both mulss as in the game. Same for 2.666*0.85.
- `float j = Jitter(0.1f) * freqScale; params.m_frequency = rate * j;` produces the game's `fmul st(1)` ... `fstp st(0)` x87 shape; the one-expression form gives fmulp.
- Unsolved (3 functions): constant-zero register hoisted at entry (0x14D8A0/0x14DB50), and a stack-param register home EBX direct + loop counter EBP (0x149270).
- A mixed ClampF/MinF/Sin function with a 4th callee-saved value (car ESI, slot EDI, params EBX, counter EBP): ours homes params on the stack when the loop counter outweighs it.

Split corrections
- 0x00149270: the real extent is 0x278 bytes (ends 0x1494E8, switch tables 0x1494E8-0x149503 follow); the task listed 0x294.
- 0x0014D8A0 pack lists 0x2a2 (ends 0x14DB42): OK.

Merge items for header owners
- include/audio/trackaudio.h: CTrackAudio::Func_14D8A0(const CVec4 *pos, void *x, int zero) changed to `bool zero` (original does `cmp byte [esp+0x70],bl`; callers pass literal 0/false). Only in-tree caller src/audio/audio_015.cpp updated. Its second parameter `x` is really a float time (cast in the body); Func_14DB50/14D8A0 could take `float t`.
- include/audio/audio014.h: VehicleSlotEngineStep unchanged (declaration order (params, slot, src) kept; reordering to (src, slot, params) made no difference).
- src/audio/audio_014.cpp declares externs g_slotStepScale/Gain/LoFrac/HiFrac/Blend/PeriodMin/PeriodMax (0x3EC308/0x3EC310/0x3EC314/0x3EC318/0x3EC31C/0x3EC320/0x3EC324); their definitions are only in harness/audio/audio_014.drv.cpp (ltcgfull needs them defined in a data TU; they are .data floats 2, 250, 0.3, 0.8, 0.5, 10, 40).
- Local view structs added (TODO merge into real structs): CRacerBoostVol (vehicleaudio.cpp: pos +0x40, boost +0x11D4, slot +0x19BC), CVoiceJitterTail / CCarWheelRec / CCarStepView (audio_014.cpp: slot record +0x4C..+0x58; car +0xBC speed, +0x8D0 wheel records stride 0xC0 with type byte, +0x1169 count, +0x13D4 limit).
- Harness: removed stand-ins for 0x137AF0 (harness/audio/vehicleaudio.drv.cpp), 0x149270 (harness/audio/audio_014.standins.cpp), 0x14D8A0 and 0x14F3E0 (harness/audio/audio_015.callees.cpp: replaced by comments); added the g_slotStep* definitions to harness/audio/audio_014.drv.cpp.

Proposed config/symbols.csv rows
0x003EC308,g_slotStepScale,data,,medium,src/audio/audio_014.cpp,float 2.0 VehicleSlotEngineStep level cap and divisor
0x003EC310,g_slotStepGain,data,,medium,src/audio/audio_014.cpp,float 250 VehicleSlotEngineStep rpm wobble gain
0x003EC314,g_slotStepLoFrac,data,,medium,src/audio/audio_014.cpp,float 0.3 fraction of car limit (clamp low)
0x003EC318,g_slotStepHiFrac,data,,medium,src/audio/audio_014.cpp,float 0.8 fraction of car limit (clamp high)
0x003EC31C,g_slotStepBlend,data,,medium,src/audio/audio_014.cpp,float 0.5 blend time of the wobble period
0x003EC320,g_slotStepPeriodMin,data,,medium,src/audio/audio_014.cpp,float 10 random wobble period lower bound
0x003EC324,g_slotStepPeriodMax,data,,medium,src/audio/audio_014.cpp,float 40 random wobble period upper bound
(0x00137AF0, 0x00149270, 0x0014D8A0, 0x0014F3E0 are named in the source; add VehicleAudioFunc137AF0 / VehicleSlotEngineStep / CTrackAudio::Func_14D8A0 / Func_14F3E0 if absent from symbols.csv.)
0x0039CB90,kSoundId_14D8A0,data,,medium,src/audio/audio_015.cpp,CgsID 0x72231F97E86ADBC0 (HUD-hidden cue B, bank sound)
0x0039CB78,kSoundId_14F3E0,data,,medium,src/audio/audio_015.cpp,CgsID 0x7DFA266669AA26C0 (cue sound of window +0x6D0)

Context pack errors / gaps
- 0x14D8A0 pack: parameter 2 is a float time (xmm loads at [esp+0x6c]); the header declares it `void *x`. Arg 3 is a byte (`cmp byte [esp+0x70],bl`), not int. Pack lists callers 0x129fce in CPartFx::Func_129D00 (a different call, via 0x14D5F0-style pushes); the only caller of 0x14D8A0 is 0x14D5E5.
- 0x137AF0 pack says "stand-in harness/audio/audio_014.standins.cpp:173" for the SetParams callee; the vehicleaudio driver actually gets CVoice::SetParams from harness/audio/soundcore.standins.h:102. The pack did not mention that harness/audio/vehicleaudio.drv.cpp itself contained a stand-in for the target (it must be deleted).
- 0x149270 pack: the second table (byte index table 0x1494F0) and jump table were printed only as dwords; ctxpack could dump `.text` tables the harness window stops at.
- The pack gives pooled-literal values but not whether a .data float is a shared tuning constant (0x3EC308..0x3EC324 are .data, needing a definition in the driver).
