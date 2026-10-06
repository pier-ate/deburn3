Batch p379_phys report (physics/corona.cpp, 0x17E490-0x188750)

va        | size  | status          | attempts | note
0x001807C0| 0x707 | NONMATCHING     | 6        | FxWheelEffect transcribed in full; frame (0x84), branch/call structure, jump table (case 1 -> doAdd=false; 2,3,5,6 -> scale=1; 4 -> test only) match. Differs: GPR homes (game kind=EDI, sk=ESI, w=EBX, fx reloaded into EDI late; ours kind in EAX), XMM numbering (game keeps zero in XMM1), CVec4 slots (game old=0x30 new=0x40 vel=0x50; ours vel=0x30 old=0x40 new=0x50; declaration order does not change it), first SpawnSparks call pushes raw bool in EAX (ours movzx; SpawnSparksAlongLine a/b are int in the header). Permuter candidate.
0x00184BE0| 0x77F | NONMATCHING     | 4        | DoVehicleSub184BE0 transcribed (flame placement via 0x18AB50, life/age fade, FxPoints180650 on the by-value pts param, two fractional emit accumulators 0x7547D0/D4, per-particle loop into the two streak rings at fx+0x990/0x9AC). Head matches (this=ECX with PIN_METHOD, minss/maxss, TransformPoint call). Differs: frame 0xD4 vs 0x134 (game spills the six box vectors), 0x18AB50 stand-in still takes this on the stack/ESI not EAX, loop body not compared.
0x00187E40| 0x799 | not-attempted   | 0        | out of tool budget (needs ~100 lines: VelocityAt, 6-plane nearest search with abs/switch, two TransformPoint + lerp 0.2, then FxBurst182CB0). Existing drv stand-in kept.
0x001871E0| 0x7FF | not-attempted   | 0        | out of tool budget (CBoostBar::GetFlame + CGlowPool::Add loop, nine floats). Existing drv stand-in (CCoronaFx::Func_1871E0) kept.

Counts: assigned 4, attempted 2, matched 0. progress.py corona: 12/43 before and after (no regression).

New matching rules / observations
- Frame slots of several same-size CVec4 locals are NOT set by declaration order or by use order alone (0x1807C0: three locals always came out vel=lowest); not solved.
- A stand-in member whose `this` must be EAX with three CONV_STACK pointer args did not get EAX with: single use first, single use last, use before+after (-> ESI), `g_s1 <<= g_s4` first. SFxFireSys::Spawn (0x189D50: this + pos + two floats) does get EAX with `g_s1 = (int)pos + (int)this`. Difference unresolved (floats vs pointer stack args?). Needed for 0x18AB50.
- (char) casts on an int param (`(char)flag`) reproduce `mov edx,[ebp+N]; test dl,dl` + `push edx` of the raw dword; a bool local passed to an int param is zero-extended (movzx) where the game pushes eax raw: the game's SpawnSparksAlongLine a/b are probably bool (header says int; changing it touches world_002.cpp and its stand-in).
- 0x1807C0 flag param is int-typed in the game (raw dword load), not bool.

Split corrections: none. (Sizes: 0x1807C0 ends at 0x180EC7 (0x707), 0x187E40 ends at 0x1885D9 (0x799), as the pack noted.)

Merge items (shared headers, additions only)
- include/physics/corona.h: FxWheelEffect last-but-one param changed bool -> int (`int flag`); callers at src/physics/corona.cpp:191,404 pass bool/int fine. This changes the mangled name (`_N` -> `H`); the only definition/stand-in was replaced (drv stand-in removed). Header owner please confirm.
- include/physics/corona.h additions: `struct SFxSurfaceKind` + `extern SFxSurfaceKind g_fxSurfaceKinds[]` (0x3A3BF8, stride 0x10: t0,t1,t2 floats, signed char sel at +0xC, byte at +0xD); `SFxFireSys::Func18AB50(const CVec4*, const CVec4*, const CVec4*)` (0x18AB50, this=EAX, ret 0xC); `extern float g_fxEmitFracA` (0x7547D0), `g_fxEmitFracB` (0x7547D4).
- New file harness/physics/corona.p379.cpp (stand-in for CSkidTrail::AddPoint 0x3B350, this=EDI, type=EDX, 4 stack dwords: uses a pinned __fastcall sink for EDX). New globals in harness/physics/corona.drv.cpp: g_fxSurfaceKinds[27], g_fxEmitFracA/B, SFxFireSys::Func18AB50 stand-in, PIN_METHOD for DoVehicleSub184BE0. Stand-ins for FxWheelEffect and DoVehicleSub184BE0 removed from the drv (real bodies are in src now). Other TUs that include src/physics/corona.cpp as a callee (grep harness for corona.cpp) need g_fxSurfaceKinds, g_fxEmitFracA/B, SFxFireSys::Func18AB50 and CSkidTrail::AddPoint definitions.
- src/physics/corona.cpp additions: SFxWheelRec, SFxWheelFx, SFxBurnDmg/SFxBurnCar/SFxStreakPart/SFxStreakList/SFxStreakPool/SFxBurnFx (local views; possible candidates for the header later).

Proposed config/symbols.csv rows (addresses not verified against the file)
0x003A3BF8,g_fxSurfaceKinds,data,,medium,p379_phys,16-byte entries: 3 colour-target floats + signed char sel at +0xC + byte at +0xD (flag)
0x007547D0,g_fxEmitFracA,data,,medium,p379_phys,fractional flame-emit count carried between frames (0x184BE0)
0x007547D4,g_fxEmitFracB,data,,medium,p379_phys,second fractional emit accumulator (weight 0.0 in 0x184BE0)
0x0018AB50,SFxFireSys::Func18AB50,function,this=EAX stack(p;up;vel) ret 0xC,medium,p379_phys,places the flame object at the damage point (called from 0x184BE0)

Context pack gaps
- ctxpack listed `bool flag` for 0x1807C0 (header) but the original takes a raw dword; the pack's convention line gave no per-param type hint.
- Pack gave no layout for the 0xC0-stride wheel record at car+0x820 or the streak rings at fx+0x990/+0x9AC (had to derive from disassembly).
- tryfn.py prints the diff of the whole TU (not only the requested function) when other functions differ; I used a small filter script (build/agent_p379_phys/show.py).
- Mangled-name FUNCTION annotations must use `PBUCMatrix` (struct) not `PBVCMatrix`; a wrong name gives "symbol not found" in tryfn.
