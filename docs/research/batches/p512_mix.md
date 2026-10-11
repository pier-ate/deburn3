Batch p512_mix report

va | size | status | attempts | note
0x001A13F0 | 0x9f3 | NONMATCHING | 4 | CTrafficWorld::UpdateLoad, real member (bool, this=EAX), harness score 1144. The game receives this in EAX and copies it to ESI (frame push ecx, lock ptr EDI, held ptr EBX); ours receives this directly in EDI (sub esp,0x18). tried: named tw copy vs `#define tw this`, unrolled list/mask helpers, forceinline wrappers for the five same-TU callees. Wrappers keep ReleaseCar 0x1A3970 and StepLinks 0x1A5FE0 matching.
0x00041480 | 0xa32 | NONMATCHING (B3_MVP only) | 3 | FeViewPassA moved from the draft in render_023.cpp into src/render/water.cpp under #ifdef B3_MVP. Harness score 1075; the real body (rec in ECX, not EBX) costs FeViewDrawPasses 0x42AD0 its MATCH, so the harness keeps its stand-in. Not written: the one-quad variant of the +0x30 byte (0x41480-0x41855), same as the draft; the game fully unrolls both quads (frame 0x2d8) and inlines GetRenderTarget2/SetRenderTarget/Release.

TU counts (python tools/progress.py <tu>, then read from build/progress.json)
 trafficmodels: before 29/65, after 29/66 (UpdateLoad added, nothing lost)
 water: before 7/16, after 7/17 (nothing lost)
 entitymgr.cpp: 23/37 after (caller edit only; no baseline taken)

Files changed
 src/world/trafficmodels.cpp (draft B3_MVP block -> real CTrafficWorld::UpdateLoad plus wrappers; EntityMgr_LoadTraffic removed)
 include/world/trafficnet.h (added `bool UpdateLoad();` to CTrafficWorld)
 src/debug/entitymgr.cpp (removed EntityMgr_LoadTraffic prototype; the caller now calls ((CTrafficWorld *)(m + 0x4DE0))->UpdateLoad())
 harness/debug/entitymgr.prepare.cpp (stand-in renamed to CTrafficWorld::UpdateLoad, includes world/trafficnet.h)
 harness/world/trafficmodels.drv.cpp (calls UpdateLoad as 0x1AA355 does)
 harness/world/trafficmodels.uload.cpp (new: TryAcquire, CVehicleStats::Register stand-ins, g_race, g_crashSetup2P, g_vecX/Y/Z/Origin, g_trackTable73A164, g_trackVariants, g_trackVariantLanes via /alternatename)
 src/render/render_023.cpp (FeViewPassA draft removed; the declaration stays, FeViewPassB draft untouched)
 src/render/water.cpp (FeViewPassA under B3_MVP)
 harness/render/water.drv.cpp (stand-in A kept, unchanged in effect)
 harness/render/water.blur.cpp, harness/render/water.ftol2.nogl.cpp (new, currently unused when B3_MVP is off: stand-ins for SetPixelShaderConstant / RwXbDrawWithState / _ftol2)

New matching rules
 - A body that keeps `this` in a callee-saved register never written elsewhere makes LTCG receive it directly (EDI here); the game's copy `mov esi,eax` means it wrote all of ESI/EDI/EBX. Not solved by tw alias / `#define tw this`.
 - Wrapping the five direct same-TU callees of an aligned big body in static __forceinline wrappers (esc43 item 5) kept ReleaseCar/StepLinks matching on the first try.
 - An extern incomplete-bound array of const (`g_trackVariantLanes[][3]`) mangles as a pointer type (?3QAY02$$CBEA); in a harness define it as extern "C" data plus /alternatename.

Split corrections: none.

Merge items
 - include/world/trafficnet.h: added CTrafficWorld::UpdateLoad() (0x1A13F0, this=EAX, bool).
 - include/ nothing else.

symbols.csv rows: 0x001A13F0 is already present (CTrafficWorld::UpdateLoad); none new.

Pack gaps
 - The pack said FeViewPassA lives in water.cpp; the only source was an MVP draft in render_023.cpp (it also shows the draft globals), and the existing water.cpp header comment about a 0x7F-byte split extent is stale (the function is 0xA32 bytes).
 - The pack did not list that EntityMgr_LoadTraffic in src/world/trafficmodels.cpp (B3_MVP draft) and its prototype in entitymgr.cpp are the same function as UpdateLoad.
 - No per-function filter in the harness --show output: block order does not follow status lines; tools/tryfn.py prints all functions of the TU.
