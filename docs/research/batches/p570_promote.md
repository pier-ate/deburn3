p570_promote report

Draft | outcome | TU count before -> after (all --force)
0x05AC20 PromptDrawA (game_010) | harness-visible NONMATCHING (differs) | game_010 0/8 -> 0/8
0x04B4D0 DrawBoostGlow (C_vt_003AB368) | harness-visible NONMATCHING (differs) | C_vt_003AB368 10/27 -> 10/27
0x04C390 CBoostBarWidget::Animate (C_vt_003AB368) | harness-visible NONMATCHING (differs); FUNCTION name now ?Animate@CBoostBarWidget@@QAEXM@Z (the undecorated name gave "symbol not found") | same TU
0x15F5E0 C_vt_003A9AB8::V02 (cameratuning) | harness-visible NONMATCHING (differs); the whole guarded block (kShot* consts, RoadFind copy, ShotLanePoint, V02) is now unguarded | cameratuning 20/42 -> 20/42
0x0CE2B0 Func_CE2B0 (C_vt_003AB5A8) | harness-visible NONMATCHING (differs); caller 0xCE... at src line ~682 unchanged | C_vt_003AB5A8 14/30 -> 14/30
0x1121F0 Func_1121F0 (surfaces) | harness-visible NONMATCHING (differs) | surfaces 15/36 -> 15/36
0x185360 FxCarEffects185360 (corona) | harness-visible NONMATCHING (differs); 0x187E40 draft in the same old guard went back under its own #ifdef B3_MVP (p565 reason: costs HitSound 0x186BB0 etc.) | corona 13/54 -> 13/54
0x0E8BC0 Func_E8BC0 (C_vt_003AB500) | kept under B3_MVP (restored), comment records the neighbour diff | C_vt_003AB500 25/61 -> 25/61 (24/61 while visible)

Runs: PromptDrawA 1; Boost pair 2 (name fix); V02 5 (stand-ins AILaneRight0/1/2/3, CRoadSeg::Step; removed old V02 stand-in); CE2B0 1; 1121F0 1; 185360 3 (0x187E40 re-guard, data/callee stand-ins); E8BC0 4 of 5 (+1 restore).

0xE8BC0: made visible, SetItemsOfType 0xE8B70 drops to differs. Its diff starts at the entry: game has `push ebp; mov ebp,esp; and esp,-16; sub esp,0x18`, type in ECX (`sub ecx,0` switch);
ours is frameless, type in EAX (`dec eax`), this=ESI, because the draft calls it with constants (0xB / 9 / 10). Tried: CONV_ALIGN16_OBJ() in the draft; the driver's
ProviderE8B70 calling the real E8BC0 instead of SetItemsOfType; both no change. Not tried: calling SetItemsOfType through a noinline wrapper from the draft. Everything restored.

Harness grep: none of the drafts' src files is #included by another harness (grep of harness/ for `#include .*<src>.cpp` empty); other stand-ins of PromptDrawA (C_vt_003AB478.prompt,
C_vt_003AB480.show, C_vt_003AB500.stubs) are in other TUs and untouched. Rebuilt every touched TU with --force: no error, no drop (counts above).

New matching rule: when an MVP-only block holds several drafts, un-guard the block and re-guard only the one that costs a neighbour (corona: 0x187E40 stays B3_MVP, 0x185360 and its callee data became visible).
A draft that calls a matched function with constant args can change that callee's convention (0xE8B70: type EAX/frameless vs the game's ECX + `and esp,-16`).

Files changed:
src/game/game_010.cpp
harness/game/game_010.drv.cpp
src/render/C_vt_003AB368.cpp
harness/render/C_vt_003AB368.drv.cpp
src/camera/cameratuning.cpp
harness/camera/cameratuning.drv.cpp
src/frontend/widgets/C_vt_003AB5A8.cpp
harness/frontend/widgets/C_vt_003AB5A8.drv.cpp
src/vehicle/surfaces.cpp
harness/vehicle/surfaces.p406.cpp
src/physics/corona.cpp
harness/physics/corona.drv.cpp
harness/physics/corona.p570.cpp (new)
src/frontend/widgets/C_vt_003AB500.cpp (comment + B3_MVP guard kept; net effect only the comment)
(harness/frontend/widgets/C_vt_003AB500.stubs.cpp and C_vt_003AB500.drv.cpp edited then restored to original text)

Merge items: none (no include/ changes). symbols.csv rows: none.
ctxpack gaps: no note that FUNCTION names must be mangled when the symbol is a member/free function with overloads-free undecorated name (Animate, V02, Func_CE2B0, Func_1121F0 needed mangled names; FxCarEffects185360 worked as a substring).
No list of the data globals/callees a draft needs when it becomes visible (found by linking).
