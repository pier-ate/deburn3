p290_audi report: 0 matched / 4 attempted / 4 assigned. All four are NONMATCHING (structure and calls follow the game).

va | size | status | attempts | note
0x00142E70 | 0x315 | NONMATCHING | 4 | CAmbientLoop::UpdateSkid (new name). Matches to the state test (prologue, defaults, random step, level clamp). Game keeps only the x87 pitch chain + rate fild in each arm and shares one tail (volume lerp, jge/fadd 2^32, fmulp, fstp, vel copy); ours duplicates the tail (full per-arm expressions) or computes pitch in SSE (shared-tail version). Speed is loaded after the state compares in the game.
0x00145F60 | 0x31a | NONMATCHING | 2 | CAudioGame1A90::Func_145F60. Loops/callees/dead `found |= active` byte match in shape. Game keeps `this` in EDX (reloaded after calls), slot idx in EBX, rec ptr EDI, count ESI, d8 ptr EBP; ours homes this in EBX so everything shifts.
0x00155FD0 | 0x324 | NONMATCHING | 3 | CProximityAudio::Update. Logic, SSE ops, block layout right. Induction base differs: game bases on racer+0x40 (pos, the WorldSectionAt arg, [edi+0x2400] car); ours on the active byte (raw offsets) or the car field (struct view). Frame 0x104 vs 0x114.
0x001544C0 | 0x31d (batch said 0x334; disassembly ends 0x1547dd) | NONMATCHING | 7 | CMusicPlayerImpl::Func_1544C0. Structure, switch table (5 entries 0-2 / 3-4), calls match. Differences: game does `sete al; test al,al` for m_62c==0 (ours test/jne), loads PickTrackBank path lea before keeping track in ESI, and lays out the LoadBank arm slightly differently.

TU status (progress.py): audio_014 23/45 (was 23/43, +2 new NONMATCHING), audio_020 31/42 (was 31/41), audio_022 0/2 (was 0/1). No regressions.

New matching rules / observations
- Strength-reduction base is NOT the first read: with raw byte offsets the compiler based the racer pointer on the active byte (+0x11AE), with a struct view on the highest field (car +0x2440); the game used the position field that is also passed to WorldSectionAt. Next try: a named `const CVec4 *pos` local as the access path.
- CVec4 has no operator+(CVec4) (only operator+(float)): seg = _mm_add_ps(a.v, (b*20.0f).v) reproduces the game's addps/shufps pattern exactly.
- Float chains containing an unsigned->float (`(float)u32 * x`) go x87 (fld/fsub/fmul/fadd, fild, test, jge, fadd 2^32); to get the pitch lerp in x87 it must be in the same expression as the conversion. The game shares the tail after the arms, which per-arm expressions do not reproduce.

Split corrections
- 0x1544C0: size is 0x31d (ends 0x1547dd); 0x1547E0.. is the 5-entry jump table (0x1544E7 x3, 0x154548 x2).

Merge items for header owners (added only)
- include/audio/audio014.h: CAmbientLoop::Update() (0x142690, this=EAX), CAmbientLoop::UpdateSkid() (0x142E70, this=EAX), CAmbientSlot::UpdateSlot(float) (0x146FA0, this=EDI, ret 4), free AssignAmbientSlot(CTrafficDriver*, int, int, CAmbientSlot*) (0x147800, driver=EAX carId=ECX racer=EDX slot=ESI) with a forward declaration of CTrafficDriver.
- src/audio/audio_014.cpp now includes game/racers.h and traffic/trafficcar.h and redeclares g_aiNearCarIds/g_aiNearCarCount (identical to ai/aiavoidance.h).
- Harness changes: audio_020.standins.cpp: removed the Func_1544C0 stand-in (now real), added CAudioStream::IsNotPlaying stand-in. New files harness/audio/audio_014.p290.cpp and harness/audio/audio_022.p290.cpp (stand-ins + g_raceState, g_trafficDrivers, g_aiNear*, g_worldStreams, g_slotCars, g_worldTime, g_vehicleAudioMgr storage). Drivers audio_014.drv.cpp / audio_020.drv.cpp / audio_022.drv.cpp got the call sites.
- Not fixed: the 0x142690 stand-in (CAmbientLoop::Update) does not clobber EBP like the original; 0x147800 likewise.

Proposed config/symbols.csv rows
0x00142690,CAmbientLoop::Update,function,eax_this,low,p290_audi,per-frame step of an active loop (caller of UpdateSkid at 0x1427A4)
0x00142E70,CAmbientLoop::UpdateSkid,function,eax_this,medium,p290_audi,skid voice pitch/volume/position from owner state (curves g_soundMgr+0x4918..0x4944)
0x00146FA0,CAmbientSlot::UpdateSlot,function,edi_this_ret4,low,p290_audi,per-slot update called from Func_145F60 with m_d8[0]
0x00147800,AssignAmbientSlot,function,eax_ecx_edx_esi,low,p290_audi,gives a near traffic car a free ambient slot (driver=EAX carId=ECX racer=EDX slot=ESI)
0x0040FC28,g_skidCurves,data,,medium,p290_audi,12 floats (speed/volume/pitch ranges A then B) in g_soundMgr+0x4918

Pack corrections / missing
- 0x1544C0 size in the batch (0x334) is wrong; pack notes it.
- Pack gave no struct for the 0x142E70 `this` (it is CAmbientLoop; +0x18 is m_voice, +0xC/+0x14 are the two sounds); had to infer from audio014.h and the 0x142690 caller.
- For 0x155FD0 the pack had no field names for racer+0x11EE (active), +0x2440 (car), +0x30/+0x10 (CVec4s); the hit-result layout (+0x60 surface pointer, word at +4 flags) came from SLightHit in worldstream.cpp.
- tryfn prints a function's diff BEFORE its status line (hard to read when other functions differ); a --only filter for the diff would help.
