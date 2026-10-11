Batch p527_mix report

va | size | status | attempts | note
0x00057040 | 0xf32 | NONMATCHING | 1 | StepBarWidget: full transcription (all branches, 6 message kinds, sound switch) from disassembly + Ghidra pseudo-C; compiles and links in the harness; 957 differing lines, frame 0x114 vs 0x11c (game keeps `widget` on the stack, ours loads it into EBP). No MVP draft existed (it was a driver stand-in, now removed). Left out of tuning: retry budget not spent (one harness run only).
0x00132D10 | 0xffd | NONMATCHING | 4 | RegisterTuning (CVehicleTuning::Register, record=EAX, car=EBX): promoted from the B3_MVP draft to harness-visible source; only the first 6 prologue lines differ (record arrives in ECX here and is copied to ESI after the racer load; game has it in EAX and copies first). Body and the 64 registrations agree. Tried: id local, racer local (3 stack-reg variants), (car, record) declaration order, early pointer local for the cfg path.

Counts: vehiclephysics 3/3 before -> 3/4 after (new function counted, not matching); hud_012 5/7 before -> 5/8 after.
No previously matching function regressed (CBarWidget::Update 0x58380, SetBarSlot, PlaceBarGauge, FormatInt, FormatIntUnit still MATCH; vehicle_001 8/19 and playercarrumble 24/57 re-run after the stand-in change, both build).

Files changed
- src/physics/vehiclephysics.cpp: RegisterTuning(0x132D10) now real source (B3_MVP draft + MvpTuneFloat removed; TuneFloat forceinline helper + TG_* group macros); added include game/racers.h. Placed before Unregister (address order).
- src/hud/hud_012.cpp: StepBarWidget added (after FormatIntUnit, before Update); includes added; helper PField<T>(base, off) with TODO(merge) for CRaceProgress fields not yet in racers.h.
- harness/physics/vehiclephysics.drv.cpp: calls RegisterTuning(g_cars[i], g_carObj[i]).
- harness/hud/hud_012.drv.cpp: removed the StepBarWidget stand-in.
- harness/hud/hud_012.step.cpp (new): globals (g_race, g_raceState, g_sfx, g_crashSetup2P, g_language, g_frameTime, g_fe_5A3759, g_463C60, raw-storage g_netSession, g_multiRules0/2, g_teamRules1) and stand-ins for LapDistance, LapFraction, CSfxPlayer::Play/PlayTakedown/PlayTakedownHit, CRaceObj::IsShowingReplay; Max via src/core/vec4.cpp under inline_depth(0). The out-of-line CScoreCombo::Post is the header inline compiled in place (no stand-in needed). Conventions of these stand-ins were NOT checked with convprobe/--dump.
- harness/vehicle/unregister_standin.inc: also renames RegisterTuning to RegisterTuning_realBody when including src/physics/vehiclephysics.cpp (the including playercarrumble.standins.cpp keeps its own RegisterTuning stand-in; C2084 otherwise).
- (No signature change: RegisterTuning keeps (CVehicleTuning *record, CVehicle *car); MVP caller src/vehicle/playercarrumble.cpp:1031 now calls the real function.)

New matching rules / observations
- A function promoted out of B3_MVP and included by a harness through the shared unregister_standin.inc needs the same `#define X X_realBody` rename as CopyTuning, else the including TU (playercarrumble) fails with C2084.
- RegisterTuning: reading the racer id twice through car->m_racer (no id/racer local) is what reproduces the game's reloads; a local id made the compiler hold the two halves in EBX/EBP.
- CRaceProgress holds more than racers.h names: +0x2DC/+0x2E0/+0x2E8[8] (split-time ring, index (i%8), valid while end-i<=7), +0x68 +0x74 +0x80 (ordinal-lap table), +0x124 combo (CScoreCombo, Post(msg,0,-1,false)), +0x2CC, +0x500, +0x608, +0x7D4[6] on racerPool[0] (per-racer gap floats at g_raceState+0x18F0). boostBar fields +0x104/+0x110/+0x11E = boostBar.m_fill/m_minFill/m_boosting.

Split corrections
- Both sizes in the task are Ghidra's: StepBarWidget really ends at 0x57F72 (0xF32), Register at 0x133D0D (0xFFD).
- Ghidra lists 0x57040 as a 0xd-byte function and 0x57050 as a separate 0xbd3 one (false start inside the function; callers 0).

Merge items for header owners
- include/game/racers.h CRaceProgress: add the fields listed above (replace pad002..: pad2C8 area for +0x2CC, 0x2DC/0x2E0/0x2E8, +0x68/+0x74/+0x80, +0x124 CScoreCombo (needs care: score/combo.h includes), +0x500, +0x608); then drop PField uses in hud_012.cpp (marked TODO(merge)).
- include/gamemodes/gamemode.h: CGameMode+0x5C bool (m_5c currently only in C_vt_003A93E8); hud_012.cpp reads it with PField (TODO(merge)).
- Global objects g_multiRules0/2 and g_teamRules1 are re-declared extern in hud_012.cpp (also in game/eventrecords.cpp); a shared header would be better.
- include/hud/barwidget.h: m_11c[5] is 0x11C..0x120; the code uses m_11c[3] (+0x11F) and m_11c[4] (+0x120).

Proposed symbols.csv rows (only addresses not already known to me; names provisional)
0x00057040,StepBarWidget,function,stdcall,medium,p527_mix,per-frame message selection of the race bar widget (CBarWidget::Update calls it); widget+dt on the stack ret 8
0x00132D10,RegisterTuning,function,custom(eax=record;ebx=car),medium,p527_mix,CVehicleTuning::Register: 64 ValueDB floats under the car's .cfg

Pack corrections / missing information
- ctxpack listed 0x57040 callees with Ghidra's lost register args (FormatInt value=EAX, ShowBarEntry text=EAX/entry=EBX): the value expressions had to be read from the disassembly.
- The pack's "regs[eax ebx esi edi]" for 0x132D10 did not say that car=EBX is the second parameter and record=EAX the first (read from the MVP draft comment).
- Pack gave no hint that a harness already includes src/physics/vehiclephysics.cpp (unregister_standin.inc), which is why enabling the function broke playercarrumble.
- Globals at 0x73BA74 / 0x73B340 etc. are named as "g_raceState+0x18f0" but not as racerPool[0].progress fields; the arithmetic (progress = racer+0x10D0) had to be done by hand.
