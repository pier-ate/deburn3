p113_score report (src/score/score.cpp; harness/score/score.drv.cpp). score.cpp now 35/45 (was 33/39, no regression).

va | size | status | attempts | note
0x001991F0 | 0xF3 | NONMATCHING | 6 | ScoreComboReset: history loop (orig: lea ebx,[ecx+8] per pass, c[5] stored after add/dec; ours strength-reduces 2 pointers). Moved from driver stand-in into src. Permuter candidate.
0x00197AD0 | 0x106 | NONMATCHING | 8 | ScoreShuntAward: only 2nd g_shuntPoints reload lands in EBX (orig ESI); rest identical.
0x00198E60 | 0x125 | NONMATCHING | 5 | Func_198E60: shape identical; level loop register roles (orig i=EAX lp=EBP tmp=EDX) + early load order. Permuter candidate.
0x00192D70 | 0x126 | NONMATCHING | 4 | CB3FinishedScore::Prepare(short): [0x84]/[0x88]=-1 stores hoisted by ours, const 4 in EDX (orig ESI). ret 4 / stack param OK with CONV_STACK.
0x00199080 | 0x126 | MATCH | 1 | ScoreComboUpdate (this=ECX)
0x00199AB0 | 0xFF | MATCH | 4 | ScoreCrashEscapeAward(combo=EAX, idx=ECX); includes the jump table

New rules
- Calling a header inline (Max, CScoreCombo::Post) out of line from src: wrap the function in #pragma inline_depth(0) placed BEFORE the "// FUNCTION" comment (tryfn otherwise reads the pragma as the symbol). Under inline_depth(0) RawAt/ProgressPointsA/SessionScoring and even __forceinline helpers are NOT inlined: write the field accesses as raw casts in that function.
- Two `+= n` on racer fields: `int *pa = ...; *pa += n; int *pb = ...; *pb += n;` gives the original `add [mem],eax` form; the direct `*(int*)(...) += n` twice hoists the second load (0x199AB0 matches this way).
- `t <= 5.0f` (not `5.0f < t`) with the lower tier as the then-arm reproduces `comiss xmm(5),[t]; jb` with fallthrough on the lower tier (0x199AB0).
- A mid-function `return false` placed as the shared tail: wrap the whole body in `if (!flag) { ... return true; } return false;` (0x198E60).

Split corrections: none. 0x199AB0 is 0xFF bytes (batch said 0x130); jump table at 0x199BB0 (12 dwords) follows.

Merge items
- None for include/. src/score/score.cpp: ISessionScoring got slots V17..V22 and Hit() (slot 23, 0x5C); CAwardTracker (0x1994D0 member) and CB3FinishedScore are defined locally in score.cpp (CB3FinishedScore should move to a header when 0x18D0E0's TU is decompiled).
- harness/score/score.drv.cpp: removed the ScoreComboReset stand-in (now real); added stand-ins ScoreComboExpire (0x1991B0), CAwardTracker::Credit (0x1994D0), globals g_frameTime, g_shuntBoost, g_shuntPoints, driver cases k=70..74.

Proposed symbols.csv rows
0x00197AD0,ScoreShuntAward,func,custom(edi=progress),low,p113_score,boost+points+pending shunt award
0x00198E60,Func_198E60,func,custom(edi=victim esi=progress),low,p113_score,register hit of progress racer on victim; returns false if already hit
0x00199080,ScoreComboUpdate,func,custom(ecx=combo),low,p113_score,per-frame combo timer upkeep; tail-calls 0x1991B0
0x00199AB0,ScoreCrashEscapeAward,func,custom(eax=combo ecx=idx),low,p113_score,crash-escape award tier by timer then kind; jump table 0x199BB0
0x001991B0,ScoreComboExpire,func,custom(eax=combo),low,p113_score,not decompiled; posts msg -1 and re-arms 0xD1 award
0x003F73F8,g_shuntBoost,data,float,low,p113_score,50.0
0x003F743C,g_shuntPoints,data,int,low,p113_score,50

Context pack gaps
- 0x1991B0 and 0x1994D0 appear as callees with no stand-in/decl; had to write them.
- Pack did not warn that Max/Post/IsShowingReplay out-of-line calls need inline_depth(0) in the src (it said only "or the copy inlines"), and that this disables RawAt helpers.
- 0x192D70's stack word param needed CONV_STACK; the pack's "regs[eax edx]" hint did not say the arg would go to ECX otherwise.
