p131_score report (src/score/score.cpp, harness/score/score.drv.cpp + new harness/score/score.p131.cpp)

TU result: score.cpp 35/51 -> 37/51 matched (progress.py score: no regressions; gamemodes_007 40/48 and gamemodes_013 60/72 unchanged after the Func_197D20 prototype change).

| va | size | status | attempts | note |
| 0x00197040 | 0x13c | NONMATCHING | 9 (over the 8 budget by one; the combined H+I variant was not tried) | CalculateScoreForTakedowns. 16 diff lines left: orig loads numRacers before the pushes, folds the racers base into ecx = 0x739cd0-p, victim kind in ECX not EAX. Pointer-walk form (fp/rp) + `*fp >= 0.0f` outer if gets branch shape, cmp byte [x+0x18fa],0 and the ecx+eax victim load. Untried: variant H (`!(stamp + W > p->time)`) combined with the committed form. |
| 0x00197260 | 0x1c1 | NONMATCHING | 7 | only `g_frameTime * rate`: orig movss ft; mulss [rate], ours movss rate; mulss [ft] (compiler commutes; tried ft*rate, rate*ft, locals, rate global below ft in the driver). Everything else identical (incl. the out-of-line CVec4::Dot, no pragma needed). |
| 0x00197be0 | 0x133 | NONMATCHING | 3 | only entry registers: orig flag=EAX a=ECX; build gives first-declared scratch param ECX. VERIFIED MATCH if declared (a, flag, b, d); kept (flag, a, b, d) because include/gamemodes/modec.h:257 and 4 callers (src/gamemodes/gamemodes_007.cpp:969,976; gamemodes_013.cpp:1230,1232) use that order. See merge items. |
| 0x00197d20 | 0x174 | MATCH | 6 | needs `bool flag` (see merge items; header and both gamemodes stand-ins updated by me) |
| 0x00197f90 | 0x1f7 | MATCH | 8 | |
| 0x00198250 | 0x13f | NONMATCHING | 7 | one instruction: orig `movzx eax,byte [edi+0x94]` in the f94 swap, ours `mov al,byte` (1 byte shorter, so the shared fail-branch displacement differs). Tried char/uchar/bool temps and field types, separate temps, int temp (B1 = 4 diff lines, same). |

Match counts: 2 matched / 6 attempted / 6 assigned.

New matching rules
- Scratch register params: the build gives the FIRST DECLARED scratch param ECX and the next EAX (opposite of RULES R3 text "EAX, ECX, EDX in declaration order") when both are copied to ESI/EBX. 0x197BE0 (a=ECX, flag=EAX) matches only with (a, flag, ...); 0x197F90 (a=EAX, b=ECX) matches with the declaration (b, a). Matches the older note on Func_197EA0. Try reordering the declaration first when two scratch params come out swapped (R18 already says registers params may be reordered; this says which way).
- A stack `bool` param forwarded to a `bool` callee param is pushed as the raw dword (`mov edx,[esp+x]; push edx`). Declared `int` it gives `test/setne`. 0x197D20's flag is `bool` (header said int).
- A param that is read twice or more after a call and is NOT cached in a local (re-read `RawAt(a,0x204)` at each use) stays a register param (EAX/ECX arrival, ESI/EDI copies). Caching `CVec4 *ma = a->m204` made a and b "used once after a call" and moved them to the stack (0x197F90).
- Inline `RacerOf(q)` helper that is expanded 3 times per expression (TimeSinceMarkB style) needs the progress pointer passed in and RacerOf repeated in each use; passing the racer pointer as a parameter of a __forceinline helper created a callee-saved temp (0x197D20: moved b out of EBX).
- Two float->sign operations through a union: a `volatile union { float f; unsigned u; } s` reused for both signs gives the orig's serial single-slot [esp+0x10] spill sequence (movss st; mov ecx,ld; and; or; mov st; movss ld); non-volatile union/helper/pointer forms get interleaved by the scheduler (0x197F90; same pattern as the 0x12F8E0 NONMATCHING note in physics_002).
- inline_depth(0) in src also stops the RawAt template and the maths asm helpers from inlining. Do not use it to force CVec4::Dot out of line when the harness already links it as a callee: here Dot/Normalise were called out of line with no pragma at all (0x197260, 0x197F90).
- Walking two same-stride arrays with explicit pointers (`float *fp; CRacer **rp; ... fp++, rp++`) makes the compiler keep `ecx = rp - fp` and use `[ecx+eax]` as in the original (0x197040); index form gives `[ebx*4+abs]`.
- `if (x >= 0.0f) {...}` (comiss x,[0]; jb) vs `if (x < 0.0f) continue;` (xorps + comiss swapped; ja): the original uses the first.
- A function with a failure `return false` that all later checks share (one `xor al,al; pop; ret` at the end) and an early distinct return at the top = early `if (...) return false;` then ONE nest of ifs ending in `return true;` and a final `return false;` (0x198250).

Split corrections
- None. All six functions lie inside 0x190220-0x199D60 (tu 495). 0x19A050 (called by 0x197260) is src/score/score_006.cpp per tu_split; it is declared here only as `ScoreComboStep` (stdcall, 5 stack args, ret 0x14) in score.cpp with a stand-in in score.p131.cpp; when it is decompiled give it a header declaration with the same signature (CScoreCombo *combo, int a, CRacer *victim, int value, int event) and delete the extern from score.cpp.

Merge items (header owners)
1. include/gamemodes/modec.h:256 (changed by me, requested by task rule "update prototypes and stand-ins"): `bool Func_197D20(CCarEntity *a, CCarEntity *b, int d, int flag)` -> `int d, bool flag`. I also changed the two stand-ins (harness/gamemodes/gamemodes_007.drv.cpp:192, gamemodes_013.drv.cpp:107) and verified gamemodes_007 (40/48) and gamemodes_013 (60/72) did not change. Callers pass literals 0/1, no source change needed. ltcgfull: the mangled name is now ?Func_197D20@@YA_NPAUCCarEntity@@0H_N@Z.
2. include/gamemodes/modec.h:257 NOT changed: `bool Func_197BE0(bool flag, CCarEntity *a, CCarEntity *b, int d)` should become `(CCarEntity *a, bool flag, CCarEntity *b, int d)`; callers to reorder: src/gamemodes/gamemodes_007.cpp:969 `Func_197BE0(false, a, b, c)` -> `(a, false, b, c)`, :976 same with true; src/gamemodes/gamemodes_013.cpp:1230/1232; stand-ins harness/gamemodes/gamemodes_007.drv.cpp:205 and gamemodes_013.drv.cpp (their register tricks key on the declared order, so re-check them). Then flip src/score/score.cpp's 0x197BE0 definition and the driver (harness/score/score.drv.cpp:153,211) to the same order: that matched in the harness (attempt 4, MATCH). Note `false` converts to a null pointer in C++, so a half-done reorder compiles silently: do it in one change.
3. include/score/scoreprogress.h: added `struct CRacerEndBlock` (+Func_198250). Fields f94 (unsigned char) / f95 (bool) are placeholders.
4. Pre-existing: TradingPaintImpl's 4th param stays `bool flag` (changing it to int regressed RegisterNetworkTradingPaint 0x1976D0).

Harness notes
- harness/score/score.p131.cpp (new): stand-ins ScoreComboStep (0x19A050), Func_10DCA0, CSlotCar::Func_125100, AngleBetween, CSfxPlayer::Func_141700, globals g_takedownWindow/g_comboValues/g_parallelAngle/g_64ACE8/g_sfx. harness/score/score.drv.cpp: g_comboBoostRate (0x3F75CC) defined before g_frameTime, HarnessEntry cases k=80..85, prototypes. TradingPaintImpl stand-in unchanged.
- Func_197F90 is declared (b, a) in src and driver (first declared = ECX).
- The "differs" diff block printed by tools/harness.py precedes its `  0x... name: differs` label line (easy to read the wrong block).

Proposed config/symbols.csv rows (addresses not already in the file; 0x197040/0x197D20/0x197BE0 exist)
0x00197260,Func_197260,func,eax,guess,src/score/score.cpp,CB3Score near-miss streak step (progress=EAX; ThresholdUpdate+boost bar add, pays streak via 0x19A050); NONMATCHING only a float product order
0x00197F90,Func_197F90,func,eax ecx,matched,src/score/score.cpp,car pair meeting classifier from orientation matrices (+0x204): 1 head-on cue / 2-3 side on / 0 none; declared (b=ECX a=EAX)
0x00198250,CRacerEndBlock::Func_198250,func,this=edi + 2 stack ret 8,guess,src/score/score.cpp,swaps the racer+0x16D0 end block of the two local racers when the session links replays (g_session->mode slots 37/40); NONMATCHING one movzx
0x0019A050,ScoreComboStep,func,stdcall 5 stack ret 0x14,guess,src/score/score.cpp,combo update (combo,1,victim,g_3F74D8[streak],streak); not decompiled
0x003F7400,g_takedownWindow,data,float,guess,src/score/score.cpp,1.0 (takedown confirm window)
0x003F75CC,g_comboBoostRate,data,float,guess,src/score/score.cpp,15.0 (boost per second of near-miss streak)
0x003F74D8,g_comboValues,data,int[8],guess,src/score/score.cpp,streak payout table indexed by streak level (first dword 5)
0x0041A798,g_parallelAngle,data,float,guess,src/score/score.cpp,25.0 degrees tolerance of the side-on classifier

Context pack corrections / gaps
- ctxpack names 0x198250 as having no symbol; its `this` is EDI (block at racer+0x16D0 = racerPool[0] + 0x16D0 = 0x73B8A0 g_block73B8A0) and the callee-pop args are (bool force, CRacer *racer): the pack only said "regs[edi] stack[+4,+8]".
- ctxpack "already declared" lines for 0x197D20/0x197BE0 gave `int flag` / (flag, a, b, d); both parameter types/orders were wrong for matching (bool, and a before flag).
- The pack's field "g_breakerState+0x70" for 0x739CD0 is not a breakerState reference: it is g_raceState.racers (0x73A1A8) minus 0x4D8 folded by the compiler; do not map it to CBreakerState.
- The pack lists CVec4::Dot/Normalise as "HEADER INLINE: needs inline_depth(0)"; in this TU they were out of line with no pragma (budget), and the pragma is harmful (turns RawAt into calls).
- 0x197D20/0x197BE0 "a/b" are CRacer* (a->progress.opponent at racer+0x13F4), not car entities; callers keep the CCarEntity typedef.
