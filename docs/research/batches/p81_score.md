p81_score report
va | size | status | attempts | note
0x001942F0 | 0x82 | NONMATCHING | 6 | RacerAhead(x=EDI,y=ESI): logic right; false-return block layout differs (orig: shared xor al,al;ret inline after 2nd frac compare, slot compare after it)
0x00197A20 | 0xa2 | NONMATCHING | 5 | ScoreTakedownEvent(progress=EDI): counters schedule/ESI use differs (orig ESI holds [588]+1); calls real CBoostBar::Add + ScoreFlags vcall OK
0x00199BE0 | 0xb1 | MATCH | 1 | ScoreComboPostB(combo=ESI) = combo->Post(0x35, g_awardValueB, 1, false) (Max out-of-line, as in Post)
0x00199CA0 | 0xb1 | MATCH | 1 | ScoreComboPostC(combo=ESI) = combo->Post(0x36, g_awardValueC, 1, false)
0x00197920 | 0xbe | NONMATCHING | 7 | Func_197920 (__fastcall progress=ECX,arg=EDX): only differs in float window test (addss xmm0,[g]; comiss time,xmm0; ja) vs ours (g in xmm1, comiss lim,[time]; jb)
0x00194490 | 0xbf | MATCH | 1 | ProgressStartLap(progress=ESI), inlines LapDistance, calls CrossedGate

New rules: Post(msg,value,mask,false) with constant msg and a global value reproduces fixed-award wrappers (0x199BE0/0x199CA0) with no pragma. A __fastcall free fn with arg reassigned (`if (o) arg = o`) gives cmovne edx,eax.
Split corrections: none.
Merge items: none (all new declarations are file-local externs in src/score/score.cpp: g_scoreWindow 0x3F7404 float 1.0, g_takedownBoost 0x3F7420 float 3.0, g_takedownPointMul 0x3F7430 int 10, g_awardValueC 0x3F7488 int 15, g_awardValueB 0x3F748C int 10; defined in harness/score/score.drv.cpp). harness/score/score.gate.cpp now also includes src/score/score_001.cpp (real CBoostBar::Add).
symbols.csv rows:
0x001942F0,RacerAhead,function,custom x=EDI y=ESI,likely,p81_score,true if x is ahead of y by split/frac/slot
0x00197A20,ScoreTakedownEvent,function,custom progress=EDI,likely,p81_score,counters + boost + points
0x00199BE0,ScoreComboPostB,function,custom this=ESI,likely,p81_score,Post(0x35)
0x00199CA0,ScoreComboPostC,function,custom this=ESI,likely,p81_score,Post(0x36)
0x00194490,ProgressStartLap,function,custom progress=ESI,likely,p81_score,sets lapStart etc
0x003F7404,g_scoreWindow,data,float,likely,p81_score,1.0
0x003F7420,g_takedownBoost,data,float,likely,p81_score,3.0
0x003F7430,g_takedownPointMul,data,int,likely,p81_score,10
0x003F7488,g_awardValueC,data,int,likely,p81_score,15
0x003F748C,g_awardValueB,data,int,likely,p81_score,10
Pack issues: harness --only is ignored by harness.py (tryfn prints whole TU diff); symbol annotation for fastcall free fn needed full mangled name.
