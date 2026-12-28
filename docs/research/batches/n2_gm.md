Report n2_gm: src/gamemodes/gamemodes_007.cpp 12/12 MATCH (harness, per-function evidence only)
Files: src/gamemodes/gamemodes_007.cpp, harness/gamemodes/gamemodes_007.drv.cpp, include/gamemodes/modes007.h (new)

va | size | status | attempts | note
0x000243d0 | 0x22 | MATCH | 3 | C_vt_003A9B18::V01; calls non-virtual Func_26CC0 (0x26CC0)
0x00024940 | 0x1d | MATCH | 1 | C_vt_003A9048::OnRacerResult (slot 18)
0x000247d0 | 0x25 | MATCH | 2 | Slot13; switch needs explicit `case 0: return 8`
0x00024b20 | 0x23 | MATCH | 2 | OnV53 (slot 53, bool); needs `cond ? true : false`
0x00024b60 | 0x20 | MATCH | 1 | V10
0x00024ee0 | 0x25 | MATCH | 1 | C_vt_003A9D50::V33
0x000268a0 | 0x2f | MATCH | 2 | Slot13 of 0x3A9170; explicit `case 0: return 10`
0x000269a0 | 0x1b | MATCH | 1 | V06
0x00026a30 | 0x31 | MATCH | 2 | V09; Notify via CStateMachine* local (else devirtualised to direct call)
0x00026b50 | 0x31 | MATCH | 2 | OnV20(CRacer*), needs PIN_METHOD in driver (else arg goes to EAX)
0x00026bd0 | 0x36 | MATCH | 1 | ResetForRace override; 0x73B570 = racerPool[i].progress.startTimer
0x000273d0 | 0x1c | MATCH | 2 | OnV21(racer,int); needs PIN_METHOD + PIN_FUNC(Func_197920 as __fastcall)

New rules:
- switch with all labels written, `case 0:` returning the default value, reproduces `sub eax,0 / je` (a `case 0: break;` is folded away).
- bool return `x > 0` after an early `return false` gives xor/ecx form; `x > 0 ? true : false` gives the original `mov eax,m / test / setg al`.
- A polymorphic raw-storage global (g_playerFlows) calls Notify directly; going through a `CStateMachine *p = &g_playerFlows[i]` local gives the original vcall (loaded vptr, call [eax+0xc]).
- Stand-in with `this` in ECX that returns a value: use `g_sink = g_sink << (int)this;` before g_fp(); `(int)this` alone put this in EAX.
- Non-virtual members with stack args (ret 4/8) need PIN_METHOD in the driver, a __fastcall callee stand-in needs PIN_FUNC for ECX/EDX.

Split corrections: none.

Merge items (header owners):
- include/gamemodes/modes007.h is new (C_vt_003A9048, C_vt_003A9170, C_vt_003A9B18, C_vt_003A9D50, CTaskView, Func_197920 __fastcall).
- CRaceProgress: +0x08 (0x73B2A8, compared ==2 by 0x24EE0) and CCarEntity +0x218 (signed char; compared with an id) are raw casts; name them.
- g_session (netsnapshot.h, CSnapSession*) at 0x4D5370 is the same address as g_race.current (CStageBase*); used g_race.current.
- g_raceState.numLocal == the symbol "g_numLocalRacers" (0x73A1C0).
- 0x197920 is a CRaceProgress member (ecx=this, edx=arg); 0x26CC0 is a bool member of C_vt_003A9B18 (this=ECX); neither decompiled.
- CGameMode slots V20 (racer arg, ret 4) and V21 (racer,int arg, ret 8) need signatures; here they are non-virtual OnV20/OnV21; slot 53 returns bool.

symbols.csv rows (new):
0x00197920,CRaceProgress::Func_197920,func,"this=ecx arg=edx",likely,harness/gamemodes/gamemodes_007.drv.cpp,called by 0x273D0
0x00026CC0,C_vt_003A9B18::Func_26CC0,func,"this=ecx ret al",likely,harness/gamemodes/gamemodes_007.drv.cpp,called by 0x243D0
(function rows for the 12 matched addresses: names as in the table, kind func, convention per class: virtual thiscall; OnV20 = racer in EAX ... pinned in harness)

Pack gaps: pack did not tie g_session (0x4D5370) to g_race.current / CStageBase::owner, nor 0x73B570/0x73B2A8/0x73B2B4 to racerPool[0].progress fields (startTimer / +8 / lap); had to compute by hand. Callee 0x197920 had "no decl"; vcall slot 3 on g_playerFlows = CStateMachine::Notify not noted.
