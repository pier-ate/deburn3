Batch p363_phys report

| va | size | status | attempts | note |
| 0x00181A80 | 0x64f | NONMATCHING | 8 | SpawnSparksAlongLine, now the real body in src/physics/corona.cpp (free __stdcall kind=EAX, 11 stack dwords, ret 0x2c). Prologue/x87 k/count split/frac byte/Min calls match; rng step stores a to stack before fild (game fild from [edi]); range-vector build order and frame 0x154 vs 0x194; AddSegment a/b passed as bool vs raw dwords |
| 0x0012A210 | 0x691 | NONMATCHING | 1 (budget of ~70 tool calls reached) | CPartFx::Func_12A210 real body in src/physics/physics_002.cpp; frame 0xa4 vs 0x114 (game: 3 separate CMatrix result slots), part-search loop shape, spills |
| 0x00183EF0 | 0x699 | NONMATCHING | 8 | FxHit183EF0 (src=EAX, carA=EBX, fx/carB stack, ret 8) in corona.cpp; calls/push sets and rumble tail logic in shape; frame 0x78 vs 0x68 (vel2/d slots), k/n block layout, m_27d0 loaded as dword in game, jolt tail const order |
| 0x0012E4D0 | 0x6c5 | not-attempted | 0 | out of tool budget; its harness stand-in (CPartDyn::Func_12E4D0 in harness/physics/physics_002.standins.cpp) is untouched |

Progress: corona 12/41 (was 12/39, no regression), physics_002 13/46 (was 13/45, no regression). Matched 0 / attempted 3 / assigned 4.

New matching rules / findings
- SpawnSparksAlongLine and its siblings (0x1820d0, 0x1824c0, 0x182cb0, 0x181a80) all use the generator step in the REASSOCIATED single-expression form (`a = (a<<16)+(a>>16)+b; b += a`, hi+b first), then `test eax,eax` on the register and `fild [edi]` straight from memory. Written as a helper with a local copy the fild goes through a stack spill; reading r->a back after the store reloads the register. Unsolved: how to get reg-test + fild [mem].
- The frac byte in 0x181A80 is `sum` (not sum - n1) when `second` is set, `sum - n0` otherwise (jump into the shared tail).
- x87 `k`: game evaluates `scaled = length*density*fade` FIRST (fld length at entry), then base byte (SSE), then the rng; write `float scaled = ...; float base = ...; k = scaled * (rnd*0.25f+0.875f)`: this reproduced the first third of the function.
- 0x183EF0 reads racer->m_27d0 as a DWORD into ECX then uses CL (movsx eax,cl); passing `int` through a forceinline wrapper and casting (char) inside did not reproduce that (still `mov cl, byte`).
- Open-coding FxJoltSmall/Large with global reads made CanRumble a call: keep the forceinline helpers.
- Func_12A210/129D00 family: the three 0x129640 results use three separate 0x40 result slots (esp+0x58/0xa8/0xe8) while the operator* results share the first; PF_ROWS directly from the call result reuses one slot (likely cause of the frame 0xa4 vs 0x114).

Split corrections: none.

Merge items (include/physics/corona.h, additions only, appended at the end under "added by p363_phys"): struct SFxHitSrcB; externs g_fxJoltMode0 (0x4A1CB0), g_fxJoltFade0 (0x4A1CB4), g_fxJoltScale0 (0x3C846C), g_fxJoltTime0 (0x3C8470), g_fxHitShift (CVec4 0x416190) are declared in src/physics/corona.cpp and defined in harness/physics/corona.drv.cpp; FxHit183EF0 declared in the header. g_fxSparkRange[4] (0x41A538) extern is local to corona.cpp, defined in the drv. include/physics/corona.h line ~202 still says SpawnSparksAlongLine is declared in src/world/world_002.cpp: the real body is now in corona.cpp (world_002.cpp keeps its own prototype and harness/world/world_002.drv.cpp its own stand-in; the two prototypes must stay identical: `int a, int b`).
- Removed stand-ins: SpawnSparksAlongLine from harness/physics/corona.drv.cpp, CPartFx::Func_12A210 from harness/physics/physics_002.standins.cpp. New: harness/physics/physics_002.p363.cpp (ACosDeg via src/net/net_018.cpp include; CTrackAudio::Func_14EAC0 copy of the real body). Driver calls added: CallHit183EF0 (corona.drv.cpp), CallIK (physics_002.drv.cpp).

Proposed config/symbols.csv rows
0x00183EF0,FxHit183EF0,function,__stdcall src=EAX carA=EBX fx/carB stack ret 8,medium,p363_phys,hit effects between two cars (steam/burst/188600 + jolt both racers)
0x0041A538,g_fxSparkRange,data,,medium,p363_phys,float[4] 0.5 0.75 0.1 0.9 spark colour ranges
0x004A1CB0,g_fxJoltMode0,data,,medium,p363_phys,rumble mode 0 small 1 large (0x183EF0 set)
0x004A1CB4,g_fxJoltFade0,data,,medium,p363_phys,rumble fade
0x003C846C,g_fxJoltScale0,data,,medium,p363_phys,rumble amount scale
0x003C8470,g_fxJoltTime0,data,,medium,p363_phys,rumble time
0x00416190,g_fxHitShift,data,,medium,p363_phys,CVec4 added to the hit position for type-2 contacts

Context pack gaps
- The pack contained no Ghidra pseudo-C for the targets (I read build/decomp/<tu>.c); the pack's disassembly was truncated at ~70 lines, I re-ran xbedis for the rest.
- tryfn prints every function of the TU; I used a small script to cut out the target's block (build/agent_p363_phys/blk.py).
- Pack lists 0x181A80 as CB3EffectsManager::SpawnSparksAlongLine, but the repo declares a free __stdcall with kind=EAX; stand-in existed in the corona drv (conflict if the real body is defined).
- SFxRumbleCar has no m_215 (use SFxCrashCarEx); SFxHitSrc lacks +0x24/+0x28/+0x2d (added SFxHitSrcB).
