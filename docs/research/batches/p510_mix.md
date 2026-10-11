p510_mix report

va | size | status | attempts | note
0x0018A170 | 0x9d7 | NONMATCHING | 4 | SFxCarRows::Func18A170 written in full (src/world/world_001.cpp). Convention (this=ECX, 3 stack dwords, ret 0xC, and esp,-16) and call targets agree; frame 0x1c4 vs the game's 0x214, ~490 diff lines (every vector temp sits in a different stack slot, so all esp offsets shift). Tried: single weight vector reused for the 0.5/1.0 y lane, SphereDir taking a by-value 16-byte trig struct (a CVec4 by value is rejected: C2719), hoisting the angle-range-1 constants and `up` out of the record loop, X/Y/Z axis locals separate from the CMatrix. Not tried: guarded function statics (game's 0x754B70/6C with flag bits in 0x754B74 are constants here), per-axis operator*= forms, separate hi/lo + base/scale objects for ranges 2 and 3.
0x00192320 | 0x9f1 | MATCH | 1 | UnregisterScoreTuning: 79 UnregisterValue(&var) calls (src/score/score.cpp, before 0x192d20). Harness case: score.drv.cpp k==40.

Counts: matched 1 / attempted 2 / assigned 2.
TU counts (progress.py): score\score.cpp 47/71 -> 48/72 (the 1 new matching function is 0x192320, no regression); world\world_001.cpp 0/1 -> 0/2 (Spawn 0x189D50 still NONMATCHING, plus Func18A170 NONMATCHING).

Files changed
- src/world/world_001.cpp: Func18A170, SFxCarFireRec table g_fxCarFireRecs (0x41A5C0, 5 x 0x38, values read from the XBE), SFxFireSlot (0x30), SFxCarBasis, SphereDir helpers; includes core/maths.h, core/matrix.h, audio/trackaudio.h.
- harness/world/world_001.drv.cpp: g_trackAudio, g_fxFlameTune, g_carVecs defs, CarFireAligned helper (ALIGN_PROVIDER, CVec4 rows/v locals), HarnessEntry gained a `mode` arg (existing Spawn path when mode == 0).
- harness/world/world_001.audio.cpp (new): CTrackAudio::Func_1516C0 stand-in (this and pos on the stack, ret 8).
- src/score/score.cpp: UnregisterScoreTuning (0x192320) plus the extern block; `#include "core/valuedb.h"`.
- harness/score/score.drv.cpp: declaration + `k == 40` call. harness/score/score.p510.cpp (new): g_valueDB, CValueRegistry::Find stand-in (copied from harness/camera/cameratuning.drv.cpp, this=EDI direct, stack var, ret 4), and definitions of 37 tuning variables.
- include/: none changed. The existing prototype `void UnregisterScoreTuning()` in src/assets/assets_001.cpp:27 already matched and src/assets/assets_001.cpp:73 calls it, so the MVP caller uses the real function. No B3_MVP draft or Mvp_ forwarder existed for either function.

New rules / observations
- A 16-byte-aligned CVec4 cannot be passed by value (C2719); pass a plain 4-float struct (SFxTrig) to get the game's integer-move copy into the argument slot.
- 0x192320: a run of `mov edi,[g_valueDB]; add edi,0x10; push var; call Find; test; je; push e; call [edx+4]` is a run of the inline UnregisterValue(); matched first try, array members passed by name (`g_slamPoints`), interior addresses as `(char *)arr + 0x10` or `&arr[1]`.
- Func18A170 structure (for the next attempt): P = pos + row0*cx + row1*cy + row2*cz (computed z, y, x), half = (a - centre) * (1/r, 1, r) * 0.5 with r = half.x/half.z*0.5+0.5, axes X/Y/Z = rows * half; five records at 0x41A5C0 (+0 streak, +4 count, ranges); per segment two PointInRange calls (range1 = angles (-pi..pi, 0..pi, 0..rec.maxZ), range2 = (rec.b2C..b30, rec.a24..1.0, -a20..a20)), eased ramp w = t*(2-t), segment time/radius from the record, direction (cos y sin x, k sin y, cos y cos x), position = TransformPoint(box, dir*rad), velocity = (X*o.x + (0,1,0)*o.y + Z*o.z) + v*q1.z where o = dir*rad*velScale; skip the segment when !g_fxFlameTune.m48 and interval > streak.time - seg.time. Then n = (rng.Int() & 3) + 1 sparks into the 5 SFxFireSlot at g_fxFireSys (first free life <= 0, else lowest life), finishing with g_trackAudio.Func_1516C0(&vecs->v30).

Split corrections: none. 0x41A5C0..0x41A6D8 (the 5 records) sits directly before g_fxFireSpawnKinds 0x41A6D8 and is defined in world_001.cpp.

Merge items: none (no shared header changed). Note include/physics/corona.h:334 comment "not yet decompiled" for 0x18A170 is now stale.

Proposed config/symbols.csv rows (addresses not yet confirmed absent; check before merging)
0x0041A5C0,g_fxCarFireRecs,data,,medium,p510_mix,5 x 0x38 records read by SFxCarRows::Func18A170 (streak,count,ramp/range floats)
0x00192320,UnregisterScoreTuning,function,cdecl,high,p510_mix,drops the ValueDB registrations of the score tuning block; MATCH
0x0018A170,SFxCarRows::Func18A170,function,thiscall,medium,p510_mix,car-fire burst; NONMATCHING
0x003F73E8,g_score3F73E8,data,,low,p510_mix,float 0.5 registered in the ValueDB (g_score3F73E4+4)
0x003F7418,g_score3F7418,data,,low,p510_mix,float 60.0 (g_takedownChainWindowB+4)
0x003F741C,g_score3F741C,data,,low,p510_mix,float 2.0
0x003F7434,g_score3F7434,data,,low,p510_mix,int 5 (g_takedownPointMul+4)
0x003F7440,g_score3F7440,data,,low,p510_mix,int 100 (g_shuntPoints+4)
0x003F75B8,g_score3F75B8,data,,low,p510_mix,float 7.0 (g_score3F75B4+4)
0x003F75C8,g_score3F75C8,data,,low,p510_mix,float 3.0
0x003F75D0,g_score3F75D0,data,,low,p510_mix,float 4.0
0x004A1E2C,g_score4A1E2C,data,,low,p510_mix,int registered with the score tuning (g_nextFlashPattern+8)

Context pack gaps
- The pack's header comment for world_001 said the function was in a "car fire effect" but gave no record table; the 5 x 0x38 record data (0x41A5C0) had to be dumped with xbedata. The pack's disassembly stopped at ~100 of 496 lines; I disassembled the rest myself.
- tryfn prints every function of the TU (Spawn first); the target's diff is the tail. A `--only` hint would help.
- The pack's score section listed no extern declarations vs. score.cpp's existing ones; I had to grep score.cpp to reuse names (g_nearTrafficMargin vs g_score3F73C0 are two names for 0x3F73C0).
