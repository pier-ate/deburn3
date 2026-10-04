p107_score report
va | size | status | attempts | note
0x00197180 | 0xd7 | MATCH | 2 | ScorePositionAwards (__stdcall, p on stack); session vcall slot 16 must return int and be tested `& 1` (gives `test al,1`)
0x00197840 | 0xda | MATCH | 2 | Func_197840 (p=ESI); needed a faithful ScoreComboReset stand-in (clobbers ECX/EDX/XMM0, not XMM1)
0x00195ce0 | 0xe6 | MATCH | 2 | ScoreWindowAwards (p=EDI); `int value = g_awardX;` loaded BEFORE the vcall (held in ESI across it)
0x00194200 | 0xec | MATCH | 3 | RaceProgressAhead (declared in vehicle/raceresults.h); `if(c)return true; return false;` for setl/setg al; declare rb (b racer) before ra
0x00197ea0 | 0xee | MATCH | 2 | Func_197EA0; re-read a->kind / b->kind in an if/else-if chain (no `ka` local) so the compiler doesn't thread the second test
0x001986a0 | 0xf3 | NONMATCHING | 5 | CRaceProgress::Func_1986A0: only the replay-medal compare block regs (orig src=ECX v=EAX gold=ECX; ours src=EAX v=ECX gold=EAX)
Matched 5/6.

New rules
- A virtual that the game tests with `test al,1` returns int in the interface (write `v() & 1`); bool gives `test al,al`.
- A global read into a local before a virtual call that is used after it (`int v=g; if (vcall()) use(v)`) is held in ESI across the call; reading it after gives a reload.
- Stand-in for a callee with ECX/EDX/XMM0 clobber and preserved XMM1: copy the real body's store loop; a trivial leaf leaves ECX/EDX alive and changes the caller's param home.

Split corrections: none.

Merge items
- include/game/racers.h: added `void Func_1986A0(int reason);` to CRaceProgress (this=ESI, ret 4). src/vehicle/vehiclemodel.cpp:163 has its own view `CProgressRetire::Func_1986A0` -> make that a one-line forwarder to CRaceProgress::Func_1986A0 (rule 149) so ltcgfull links.
- Func_197840 / Func_197EA0 (declared in gamemodes/modec.h) and RaceProgressAhead (vehicle/raceresults.h) now have definitions in src/score/score.cpp.
- New non-static in score.cpp: ScorePositionAwards (0x197180, __stdcall), ScoreWindowAwards (0x195CE0, p=EDI), plus externs ProgressReplayHook (0x198390, this=EAX, not decompiled), g_positionPoints (0x3F74F0), g_64B30C. Driver defines g_session, g_64B30C, g_positionPoints, g_735524, ProgressReplayHook stand-in; ScoreComboReset stand-in rewritten.

Proposed symbols.csv rows
0x00197180,ScorePositionAwards,function,stdcall,medium,p107_score,awards points per position gained; p on stack ret 4
0x00195CE0,ScoreWindowAwards,function,custom(edi=progress),medium,p107_score,pays takedown window awards B/C
0x00198390,ProgressReplayHook,function,custom(eax=progress),low,p107_score,not decompiled; called by Func_1986A0
0x003F74F0,g_positionPoints,data,,low,p107_score,int table indexed by position gained
0x003F7404,g_scoreWindow,data,,medium,p107_score,float 1.0

Pack gaps: 0x73A1C0 is g_raceState.numLocal (pack said no decl); 0x197180's callee-pop param was not mapped to a type (CRaceProgress*).
