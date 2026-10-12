p569_wrap report

Pair | outcome | TU count before -> after
0x1A2B20 SpawnOnLink (src/world/trafficmodels.cpp) | SOLVED: draft visible (status "differs"), ReleaseCar 0x1A3970 and AdvanceLink 0x1A5C70 still MATCH | trafficmodels 31/66 -> 31/66 (--force)
0x12E4D0 Func_12E4D0 (src/physics/physics_002.cpp) | SOLVED: draft visible (differs), 0x12AC70/0x12ACC0/0x12AD10 still MATCH | physics_002 15/58 -> 16/58 (--force)
0x0C3E90 Func_C3E90 (src/frontend/widgets/C_vt_003AB518.cpp) | NOT SOLVED, restored (draft stays B3_MVP) | C_vt_003AB518 4/9 -> 4/9

Runs: pair 1 used 3 compile runs (visible baseline, wrapper), pair 2 used 4 (two link/symbol fixes, wrapper), pair 3 used 4 of 5.

Pair 1 (SpawnOnLink): the draft's 8 ReleaseCar calls now go through
  static __forceinline void SpawnRelease(CTrafficWorld*, CTrafficDriver*, bool)
and the draft's `#pragma inline_depth(0)` became `inline_depth(1)` (the wrapper is not inlined under depth 0).
Baseline (visible, no wrapper): ReleaseCar diff = this=EDI/car=ESI vs game this=ESI/car=EBX. With the wrapper ReleaseCar MATCH.
Needed callee stand-ins (added to harness/world/trafficmodels.standins.cpp): CTrafficDriver::Setup 0x1A7210,
CRandomGen::Next 0x15510, CEntityTable::AddCrashedCar 0x111620 (from build/agent_p557_trafficmodels.spawn.cpp.txt);
the old SpawnOnLink stand-in is under #if 0. The src block is `#if 1` (the B3_MVP link still gets it).
Harness files that include src/world/trafficmodels.cpp: the trafficmodels.* set only (progress --force built clean).

Pair 2 (Func_12E4D0): neighbours' diff began at the call to Func_14ECB0 (pos=EBX) inside 0x12AC70..0x12AD10
(reached by Func_12BEB0 -> Func_12AD10 -> Func_14ECB0). The draft's call Func_12BEB0(...) now goes through
  static __forceinline void HitPartLoad(CPartDyn*, float, float)
which restored all three. Both #if defined(B3_MVP) blocks in the src are `#if 1`; the stand-in in
harness/physics/physics_002.standins.cpp is under #if 0. New stand-ins in harness/physics/physics_002.p569.cpp:
g_partSkinPoints, CVehicleTables::Init, CSkinData::Skin, AngleBetween, CopyTrailState.
The FUNCTION line had to carry the mangled name `?Func_12E4D0@CPartDyn@@QAEXXZ` (the undecorated "CPartDyn::Func_12E4D0"
gave "symbol not found" in tryfn/progress).
Harness grep: harness/audio/audio_015.callees.cpp only refers to it (audio_015 --force: 20/48, no drop).

Pair 3 (Func_C3E90): NOT a group-2 case. The neighbour FeCentreNodes 0xC40C0 is not below the draft; it is a sibling
callee of Func_C3D00 (0xC3D00, which calls both). Visible draft flips FeCentreNodes' frame: game `and esp,-8; sub esp,0xc`,
ours entry-aligned `sub esp,8` (alignscan: game FeCentreNodes realign8, C3D00 plain, C3E90 ebp8, C3D00 mode ALIGNED).
Tried: forceinline wrapper around C3D00's two Func_C3E90 calls (no change); plus a wrapper around its FeCentreNodes call (no change).
Not tried: ALIGN_PROVIDER-style driver caller changes, or making Func_C3D00 itself match first (its own diff exists). Needs
data stand-ins g_c518Colours/g_feFade/g_textBank/g_feIconUVs/g_fe_46465C/g_feCameraTarget + Draw2DSprite + fe_setimage.h (worked).
Everything restored (src guards, drv stand-in, no stand-in data left).

Files changed:
src/world/trafficmodels.cpp
harness/world/trafficmodels.standins.cpp
src/physics/physics_002.cpp
harness/physics/physics_002.standins.cpp
harness/physics/physics_002.p569.cpp (new)
(src/frontend/widgets/C_vt_003AB518.cpp and harness/frontend/widgets/C_vt_003AB518.drv.cpp edited then restored to original text)
Untracked-by-me change seen in git status: src/vehicle/playercarrumble.cpp (not touched).

New matching rule: esc58 group 2 confirmed twice (SpawnOnLink -> ReleaseCar, Func_12E4D0 -> 12AC70/12ACC0/12AD10): wrap the
draft's call into the register-param subtree root in `static __forceinline`; if the draft sits under inline_depth(0), switch it to 1.
A neighbour whose diff is a frame (`and esp`) flip and not below the draft (FeCentreNodes) is a different class (alignment mode of a sibling caller); wrapper did not fix it.

Merge items: none (no include/ changes).
symbols.csv rows: none.
ctxpack gaps: no hint that a FUNCTION annotation with an undecorated name is "symbol not found"; no listing of unresolved data/functions a
draft needs when made visible (found by linking).
