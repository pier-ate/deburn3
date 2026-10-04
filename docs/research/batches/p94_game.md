p94_game report

va | size | status | attempts | note
0x00027250 | 0x176 | NONMATCHING | 4 | C_vt_003A99A8::OnRacerResult (slot 18, ret 8). Logic ok; game reaches the bar via opponent+0x119C pointer only for first/level-0/tail stores, computes size*mult size-first, jb on 0<fill; ours folds offsets, swaps mulss operands, emits ja
0x0002AD10 | 0x183 | NONMATCHING | 8 | Func_2AD10 (mode=EBX). Control flow identical; register allocation differs (game: mode=EBX p=ESI id=EDI served=EBP lea per player, loop index spilled; ours mode=EDI, -1 hoisted to EBX). Best variant 101 diff lines (pointer-walk free-slot search)
0x00025AB0 | 0x19d | NONMATCHING | 7 | C_vt_003A99A8::ResetForRace (slot 27). Control flow identical; ours hoists constant 0 into EBX (extra push/pop ebx, cmp [mem],ebx)
0x00027AD0 | 0x1e8 | MATCH | 8 | SModeSlot::Func_27AD0. Needed: early exit as !(4.8f > time) but second compare as time < 4.8f (else the compiler CSEs the flag); SetModelOut stand-in (self=EAX,on=ECX) must use self first then store `on` (comparing `on` first swaps them)
0x0005E6C0 | 0x1fc | NONMATCHING | 4 | CEventRequest::Reset (this=ECX, pinned with PIN_METHOD). All stores and order match; only zero/one registers swapped (game zero=EDX one=EAX; ours zero=EAX one=EDX)

Counts: matched 1 / attempted 5 / assigned 5. gamemodes_007 progress 39->40 matching (45->48 annotated), gamemodes_013 60/72 unchanged, game_010 0/2.
Permuter candidates: 0x27250, 0x5E6C0 (register-only), 0x25AB0.

New matching rules
- Float compare folding: `if (!(4.8f > t)) exit;` followed later by `bool b = 4.8f > t;` gets CSE'd (b folds to constant true, flag stores vanish). Writing the second as `t < 4.8f` keeps the original's separate comiss (+ `mov [esp+x],1 / ja / mov [esp+x],0` shape) while the first stays `4.8f > t` (comiss xmm1,xmm0; ja). `t >= 4.8f` for the first gives comiss xmm0,xmm1; jb (wrong).
- Stand-in with (self=EAX, bool on=ECX): first statement `g_sink = (int)self;` then `g_sink2 = on;`. Comparing `on` against a global first makes `on` take EAX.
- Func_X(mode=EBX) over-hoisting: a constant -1 used by two compares plus a scan takes EBX if the mode param lands elsewhere; mode register choice was not controllable from source (8 variants).

Split corrections: none.

Merge items (include/ additions only)
- include/game/eventrequest.h: CEventRequest::Reset() declaration (0x5E6C0, this=ECX).
- include/gamemodes/modes007.h: C_vt_003A99A8::ResetForRace() (0x25AB0, virtual slot 27) and C_vt_003A99A8::OnRacerResult(CRacer*, const CRaceResult*) (0x27250, virtual slot 18) added before V19; extern int g_3C84B4[3] (0x3C84B4).
- src/gamemodes/gamemodes_007.cpp declares extern int g_463B28 locally (0x463B28) and a CRacerVtView (vtable view with Slot8(bool)); a shared header would be better.
- Defined in harness drivers: g_audio4AE1FC, g_3C84B4, g_463B28 (gamemodes_007.drv.cpp, escaped). gamemodes_007.drv.cpp: removed the Func_27AD0 stand-in (real body in src), added SetModelOut stand-in (0x18CB60). gamemodes_013.drv.cpp: removed #define NEED_V02_2AD10 (real Func_2AD10 in src now), added CNetPlayer::SendSnapshotStep stand-in (0x1024C0: snap=EAX this=ESI data on stack ret 4). game_010.drv.cpp: HarnessEntryReset + PIN_METHOD for CEventRequest::Reset.

Proposed symbols.csv rows (not already present)
0x00027250,C_vt_003A99A8::OnRacerResult,function,thiscall ret 8,likely,p94_game,slot 18 shared by 0x3A9770/0x3A99A8/0x3A9B18/0x3A9D50; result copy + boost bar level step
0x00025AB0,C_vt_003A99A8::ResetForRace,function,thiscall (virtual slot 27),likely,p94_game,shared by 0x3A99A8/0x3A9B18; activates racers and resets lap tuning
0x0005E6C0,CEventRequest::Reset,function,thiscall this=ecx,likely,p94_game,clears g_eventRequest (0x463AF0) to defaults; caller 0x14760
0x003C84B4,g_3C84B4,data,int[3],likely,p94_game,2/4/6 initially; overwritten by 0x25AB0 with truncated lap-source tuning
0x00463B28,g_463B28,data,int,low,p94_game,percent-ish handicap scale read by 0x25AB0 (x0.01)

Context pack gaps
- Pack said Func_2AD10 caller passes `mov ebx,ebp`: ebp is the mode (this) itself; fields +0x20/+0x24/+0x48 are of the mode, not at +0xF4 (modec.h's m_f4 is a different array).
- Pack had no callee row for 0x1024C0 stand-in or g_snapshotInHeader/g_audio4AE1FC harness definitions; had to add.
- Pack listed CHudPlayer/Release as callees without noting src/harness collisions (existing stand-in for Func_27AD0 had to be deleted when the src definition landed).
- 0x25AB0 pack did not identify 0x3C84B4 as a separate int array from g_3C84A8, nor the 0x16C8/numHumanRacers inline pattern (already in 0x24F10).
