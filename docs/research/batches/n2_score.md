Report n2_score (src/score/score.cpp, harness/score/score.drv.cpp)
va | size | status | attempts | note
0x00197720 | 0x26 | MATCH | 1 | CRaceProgress::LinkRacer(CRacer *other) this=ECX other=EAX
0x00194400 | 0x27 | MATCH | 2 | out-of-line copy of inline CRaceProgress::LapProgress (racers.h); annotated with symbol ?LapProgress@CRaceProgress@@QAEMXZ; driver uses #pragma inline_depth(0) and a LOCAL LapDistance stand-in (shared lapdistance.standins.h version moves this to EDX)
0x00190270 | 0x2a | MATCH | 2 | NetFlag10_A(CNetSession*, int slot) ESI,EDI
0x001902A0 | 0x2a | MATCH | 2 | NetFlag10_B (+0x4D93)
0x001902D0 | 0x2a | MATCH | 2 | NetFlag08_A
0x00190300 | 0x2a | MATCH | 2 | NetFlag08_B
0x001903D0 | 0x2a | MATCH | 2 | NetFlag01_A
0x00190400 | 0x2a | MATCH | 2 | NetFlag01_B
0x001941C0 | 0x38 | MATCH | 1 | CRaceProgress::EitherMet(other) this=ECX other=EAX
0x00198190 | 0x39 | NONMATCHING | 8 | branch layout: orig `comiss 0,mark; ja false`, reload mark, `mov eax,ecx` rebase; ours jbe/jb layout
0x001981D0 | 0x39 | NONMATCHING | 8 | same as 0x198190 (mark +0x1690)
0x00198210 | 0x39 | NONMATCHING | 8 | same (mark +0x1410)
Counts: 9 matched / 12 attempted / 12 assigned. progress.py score: no regressions (score.cpp 9/12).

New rules
- Free function leaf taking (session ESI, slot EDI) matches when slot is `int` (caller already movsx'd the byte); `signed char` slot made the compiler push esi/ebx and put slot in DL.
- Out-of-line copy of a header inline: annotate `// FUNCTION: 0x.. <mangled symbol>` in src and force with #pragma inline_depth(0) in the driver.
- LapDistance stand-in (shared lapdistance.standins.h/hud_standins.h) loads the splits table into ECX so LTCG gives its `this` EDX; callers then differ from the original (this stays ECX). Use a local stand-in `g_lapSink <<= (int)this; return g_lapScale;` (this=ECX preserved, XMM0 return).
- The three TimeSinceMark functions: tried cached local, `>=`, `!(<)`, shared static inline helper, char* view; none gave `comiss 0,[mem]; ja` + `mov eax,ecx`.

Split corrections: none. (shared stand-in lapdistance.standins.h reads `lap` at +0x14 while orig LapDistance reads +0x350 (disasm 0x1943cd); header field `lap` offset likely wrong for this use, not verified.)

Merge items (additions only)
- include/game/racers.h: added CRaceProgress members LinkRacer, EitherMet, TimeSinceMarkA/B/C after LapDistance (placeholder names).
- include/score/scorenet.h: NEW header, six NetFlag* free function declarations (includes net/netsession_min.h; no edit to that file).

symbols.csv rows (confidence low, placeholder names)
0x00197720,CRaceProgress::LinkRacer,function,thiscall(ecx;eax=racer),low,n2_score,
0x001941C0,CRaceProgress::EitherMet,function,thiscall(ecx;eax=other),low,n2_score,
0x00198190,CRaceProgress::TimeSinceMarkA,function,thiscall(eax;stack float ret 4),low,n2_score,
0x001981D0,CRaceProgress::TimeSinceMarkB,function,thiscall(eax;stack float ret 4),low,n2_score,
0x00198210,CRaceProgress::TimeSinceMarkC,function,thiscall(eax;stack float ret 4),low,n2_score,
0x00190270,NetFlag10_A,function,custom(esi=session;edi=slot),low,n2_score,
0x001902A0,NetFlag10_B,function,custom(esi=session;edi=slot),low,n2_score,
0x001902D0,NetFlag08_A,function,custom(esi=session;edi=slot),low,n2_score,
0x00190300,NetFlag08_B,function,custom(esi=session;edi=slot),low,n2_score,
0x001903D0,NetFlag01_A,function,custom(esi=session;edi=slot),low,n2_score,
0x00190400,NetFlag01_B,function,custom(esi=session;edi=slot),low,n2_score,

Context pack gaps
- Pack said "decl ... netsession_min.h" for the net functions but none existed; no struct view for racer+0xC8 back pointer / racer fields (+0x16B0.. +0x1598 etc.).
- Pack's LapDistance stand-ins listed but their convention (this=EDX) differs from the original; a warning would help.
- 0x194400 is a header inline (LapProgress) - pack could flag "matches existing inline in header".
