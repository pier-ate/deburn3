p80_score report
va | size | status | attempts | note
0x00199020 | 0x5b | MATCH | 1 | free fn ScoreComboAttach(combo=EAX, racer=ECX); calls 0x1991F0 (this=EAX, returns it; stand-in in score.drv.cpp)
0x00194430 | 0x5f | MATCH | 1 | CRaceProgress::LapFraction (new decl in include/game/racers.h) = LapProgress()/RaceLength(numLaps)
0x001992f0 | 0x5f | MATCH | 1 | ScoreAwardIsPlain(int msg)
0x00199460 | 0x61 | MATCH | 1 | ScoreTailgateAward(tracker=EAX, combo=ECX); Post out of line without pragma
0x00194380 | 0x74 | MATCH | 4 | CRaceProgress::LapDistance; real body now in src, driver stand-in removed
0x00198f90 | 0x8d | NONMATCHING | 8 | TruncateTimeToHundredths(float): ours takes arg in XMM0 and does not hoist constants to xmm3/xmm4; orig arg XMM1. Needs permuter.

New rules
- Open-coded LapDistance only matched when `CSplit *sp = g_raceState.splits;` is cached in a local (edx load before xorps xmm2); direct g_raceState.splits[] uses gave a swapped load order.
- tryfn maps target to symbol by the line directly below/after `// FUNCTION:`: keep extern decls out of the gap between the annotation and the definition, and above the first FUNCTION line (variants.py replaces everything to the next FUNCTION marker).

Split corrections: 0x198F90 real extent 0x198F90-0x19901D (start list false start 0x199010; config/function_starts_vtable_agent.csv).

Merge items: include/game/racers.h: added `float LapFraction();` to CRaceProgress. harness/score/score.drv.cpp: removed the LapDistance stand-in (real now in src); other harnesses with their own LapDistance stand-ins (race_001.drv, hud_standins.h) unaffected unless they include src/score/score.cpp.

symbols.csv rows
0x00199020,ScoreComboAttach,function,custom(eax=combo;ecx=racer),medium,p80_score,sets racer and resets award state
0x00194430,CRaceProgress::LapFraction,function,custom(this=ECX;ret xmm0),medium,p80_score,lap progress over race length
0x001992f0,ScoreAwardIsPlain,function,custom(eax=msg),medium,p80_score,false for special award ids
0x00199460,ScoreTailgateAward,function,custom(eax=tracker;ecx=combo),medium,p80_score,posts tailgate award from tables 0x3F74C0/0x3A4B0A
0x00198f90,TruncateTimeToHundredths,function,custom(xmm1=t;ret xmm0),medium,p80_score,truncate race time to 0.01s
0x001991f0,ScoreComboReset,function,custom(this=eax;returns this),low,p80_score,not decompiled (stand-in only)

Pack gaps: none significant; pack did not name tables 0x3F74C0 (int points) / 0x3A4B0A (byte message ids) or the +0x350 field of CRaceProgress.
