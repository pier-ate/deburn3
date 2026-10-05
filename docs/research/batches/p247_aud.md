Batch p247_aud report (0 of 4 matched; all four attempted, all NONMATCHING and compiling)

va         | size  | status      | attempts | note
0x0014E510 | 0x269 | NONMATCHING | 5 | pos arrives in EDX (game EAX) so ours pushes EBX as the zero register where the game uses EDX; record loads, clamp, x87 detune, FindSound/Play/SetMixLevels tail match in shape. tried: decl order, m_pos copy, px/py/pz locals, hoisted record fields, id as two dwords
0x0014EEA0 | 0x281 | NONMATCHING | 2 | ONLY diff: game keeps params.m_sound in its stack slot and reloads it after Jitter; ours also copies into EBP (same open problem as 0x14ECB0 / 0x14FC80). Everything else identical. Good permuter / escalation candidate
0x0013EF40 | 0x28C | NONMATCHING | 1 | structure/constants/call order match; dead `or bl,[racer+0x123A]` loop, easing tail through the lRoom stack slot (abs spilled to [esp+0x10/0x14], 300 step as branch not setle) and flag-in-stack-byte not reproduced
0x0014DB50 | 0x291 | NONMATCHING | 3 | game hoists EBX=0 at entry (cmp al,bl / cmp byte[..],bl / byte ctor stores from BL); ours EDI=0 created later and uses test/imm forms. Hidden-HUD loop (dec edx, ecx pointer) matches with `for (n = count; n > 0; n--, p += 0x27E0)`

Progress before/after: audio_015 11/30 -> 11/33 (3 new NONMATCHING functions), C_vt_003AD188 42/45 -> 42/46, corona 11/21 unchanged (rechecked after reverting a decl-order change).

NEW RULES / FINDINGS
- 0x13EF40 is the per-frame audio update; its stack block of constants is an XDK DSI3DL2LISTENER (lRoom -1000, lRoomHF -1000, rolloff 0, decay 10.05, decayHF 0.23, reflections -602, delay 0.02, reverb 198, delay 0.03, diffusion 100, density 100, HFref 5000), handed to cdecl 0x20A200(effects = g_soundMgr.m_effects, &block). lRoom is chosen from the HUD/car state: -10000 when the session has no players, else -2500 if a local car has flag 0x1161&2, else -5000, eased by +-300 steps (g_reverbRoom 0x3EC250 init -5000, last applied 0x3EC254 init -10001).
- 0x14E510 declaration order (idx, pos, ...) is the original's: corona's caller 0x186BB0 sets `lea eax(pos)` before `mov ecx,idx` (R9); the (pos, idx) order regressed 0x186BB0 (found by progress DRIFT; reverted).
- Counted-down pointer loop `for (int n = g_numLocalRacers; n > 0; n--, p += 0x27E0)` reproduces `dec edx; add ecx,0x27e0` where `for (i<n) base + i*0x27E0` gives an up-counter.
- 0x14DB50/0x14EEA0/0x14E510 are the same family as 0x150480/0x14ECB0 (CSoundParams inline ctor, replay cone loop with shared Play call, `if (!inCone) return;` skips Play).

SPLIT CORRECTIONS: none.

MERGE ITEMS (headers; only additions or type tweaks)
- include/audio/trackaudio.h: Func_14E510 param `int one` -> `bool one` (game reads a byte); Func_14DB50 param `int zero` -> `bool flag`. Both are signature changes of existing declarations: stand-ins updated (harness/physics/corona.drv.cpp, harness/audio/audio_015.callees.cpp entries removed because src now defines 14E510/14DB50/14EEA0). src/physics/corona.cpp caller still passes literal 1.
- include/audio/audiogame.h: added CAudioGame1A90::Func_145F60() (this on the stack, ret 4).
- src/audio/C_vt_003AD188.cpp now defines globals g_reverbRoom (0x3EC250) and g_reverbRoomApplied (0x3EC254) and SI3DL2Listener + extern "C" AudioSetI3DL2Listener (0x20A200) locally. src/audio/audio_015.cpp declares `extern float g_breakerRandScale`.
- Harness files added/changed: harness/audio/C_vt_003AD188.update.cpp (new stand-ins), C_vt_003AD188.drv.cpp, audio_015.drv.cpp (g_breakerRandScale, callers HudCueCaller/CueCaller, 14E510 call), audio_015.callees.cpp (removed 3 stand-ins, added CVoice::SetMixLevels).

SYMBOLS (proposed, not already in config/symbols.csv)
0x0013EF40,CVehicleAudioMgr::Func_13EF40,function,eax-this,medium,p247_aud,per-frame game audio update; builds DSI3DL2LISTENER reverb block
0x0014DB50,CTrackAudio::Func_14DB50,function,this=EAX+stack,medium,p247_aud,HUD-hidden cue one-shot (pos,t-bits,flag) ret 0xC
0x0014E510,CTrackAudio::Func_14E510,function,idx=ECX pos=EAX this stack,medium,p247_aud,cue-record one-shot with random detune and mix levels ret 0xC
0x0014EEA0,CTrackAudio::Func_14EEA0,function,this=ECX pos=EAX t=XMM0,medium,p247_aud,window one-shot with retrigger delay m_8C8
0x0020A200,AudioSetI3DL2Listener,function,cdecl,medium,p247_aud,XDK: (effects image, DSI3DL2LISTENER*)
0x003EC250,g_reverbRoom,data,int,medium,p247_aud,reverb lRoom easing target init -5000
0x003EC254,g_reverbRoomApplied,data,int,medium,p247_aud,last lRoom sent to DSP init -10001

PACK CORRECTIONS / MISSING
- Pack listed 14DB50's args as (pos, void *x, int zero); actually (pos, float t as bits, byte flag); 0x14D580 passes the float's bits through a void* so the type was kept.
- Pack gave no struct for the 0x13EF40 stack constants (DSI3DL2LISTENER) nor the callee at 0x20A200 (cdecl, 2 stack args); callee 0x145F60 had no declaration.
- tryfn prints diff lines BEFORE the function's header line; easy to misread as the following function's diff.
- ctxpack's CTrackAudio field list missed the cue record table (+0x190 stride 0x18: id, start, end, a, b) and state bytes +0x514.
- Stand-in CTrackAudio::Func_14E510 in corona.drv.cpp is in another TU's harness: any signature change must be done there too.
