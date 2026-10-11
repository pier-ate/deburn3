Batch p523_mix report

Counts (python tools/progress.py <tu>, before -> after, last action):
  playercarrumble: 24/56 -> 24/57 matching (one new NONMATCHING function)
  radialblur:      16/27 -> 16/28 matching (one new NONMATCHING function)
  entitymgr (re-checked, includes a copy of a radialblur body): 23/38 unchanged

va | size | status | attempts | note
0x0011C7C0 | 0xc99 | NONMATCHING | 5 | CPlayerCar_TyreBicycle. Real source in src/vehicle/playercarrumble.cpp; the Mvp_TyreBicycle_11C7C0 draft is deleted and Func_11D460 (still B3_MVP) calls the real function. Harness score 1376 -> 1129. Prologue, Dot, TransformDirection set-up and the first ~20 lines agree. The game keeps sin/cos/steer values in 4-byte stack slots and copies them with integer moves, where ours holds them in XMM registers, so the whole 4-step loop allocates differently. Frame 0x104 vs the game's 0x124.
0x000303D0 | 0xc39 | NONMATCHING | 1 | DrawModelAtLod. The B3_MVP wrap is removed and the draft is now harness-visible (score 1931, not iterated). Missing: the detached-part pool walk at 0x71E690 (64 x 0x4E0, g_maskB bits). The fields are raw MvpF offsets (TODO(merge) in the source). MVP callers (vehiclemodel.cpp, trafficmodels.cpp) already call it by name.

Files changed
  src/vehicle/playercarrumble.cpp (new CPlayerCar_TyreBicycle before the B3_MVP block, draft deleted, Func_11D460 call updated)
  include/vehicle/vehiclesim.h (ADDED declaration `void __stdcall CPlayerCar_TyreBicycle(CVehicle *car, float dt);`)
  harness/vehicle/playercarrumble.drv.cpp (HarnessEntry65 + g_tyreDt + g_pinTyre)
  src/render/radialblur.cpp (DrawModelAtLod un-wrapped from B3_MVP, FUNCTION line moved to the definition, static __forceinline SkinnedDraw wrapper)
  harness/render/radialblur.drv.cpp (HarnessEntry2, g_worldTime, g_currentView, g_currentView2, g_modelBlurStateStorage, g_carBlock, g_pinModelBlur)

New matching rules
  - A FUNCTION annotation must sit directly above the definition: the tools take the first `identifier(` after the line, comments included. A comment containing "OFF (" made harness --score report "?OFF@@ symbol not found" (radialblur.cpp, DrawModelAtLod).
  - A PIN_FUNC'd target makes the map symbol ambiguous for `--score`/tryfn (harness_pin_<name> contains the name). Pin with a differently named volatile pointer (`void *volatile g_pinTyre = (void *)&Fn;`).
  - Enabling DrawModelAtLod as a caller of DrawBlurPartsSkinned 0x31E70 put 0x31E70's EAX matrix on the stack (ret 0x1C -> 0x20) and cost its match; a static __forceinline wrapper (esc44) at the three call sites restored 16/28.
  - Adding `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` to harness/vehicle/playercarrumble.drv.cpp (to keep TransformDirection 0x31330 out of line for 0x11C7C0) cost 0x1202A0 its match. It was removed. TransformDirection is therefore inlined in our 0x11C7C0 (the game calls 0x31330). A per-function fix is still open.
  - The game's 0x11C7C0 `backwards` flag shares one 4-byte stack slot with the Dot result; the source needs `int backwards = a.Dot(b) < 0.0f;` (a bool gave a byte store at another slot).
  - The 0x11C7C0 convention is all-stack __stdcall (ret 8) only when pinned: without the pin, LTCG made car=ECX/ret 4 because HarnessEntry65 was its only caller.

Split corrections
  none

Merge items for header owners
  - include/vehicle/vehiclesim.h: added CPlayerCar_TyreBicycle declaration (see above).
  - TODO(merge): the car fields at +0x24 +0x9FC +0xAB0 +0xABC +0xB7C +0xC3C +0xCC8[2] +0x1164 +0x1370 +0x138C +0x13B0..+0x13CC +0x1480 +0x149C +0x14A8 +0x14C8 +0x1520 are unnamed in CVehicle/CCarFields (CarAt used, in CPlayerCar_TyreBicycle). The wheel records are +0x820 + i*0xC0 with +0x50 radius, +0x5C spin, +0x74 rest height.
  - TODO(merge): DrawModelAtLod's placement (car+0x10: +0x40 model, +0x44..0x50 tilt, +0x58 pass, +0x59 palette, +0x5B in-frustum), block (car+0x90) and model records have no structs.

Proposed config/symbols.csv rows
  0x0011C7C0,CPlayerCar_TyreBicycle,function,stdcall(car;dt),medium,p523_mix,low-speed bicycle tyre model; called only from Func_11D460 0x11D460
  0x000303D0,DrawModelAtLod,function,custom(lod=EAX;ret 0xC),medium,p523_mix,draws a car model at an LOD; called from DrawModel 0x18DE00 and the traffic render
  (check first: 0x303D0 may already be in the file)

Context pack gaps
  - The pack listed callers of 0x11C7C0 as "none direct" although 0x11D460 calls it, and did not say the function needs a pin to keep the all-stack convention.
  - The pack did not mention that TransformDirection's out-of-line call needs the -inlT56/-inlfcsw20 link flag, which in turn costs another function in this TU.
  - Neither TU had a driver entry for the target; the pack could flag "no driver call site" for functions with B3_MVP drafts.
