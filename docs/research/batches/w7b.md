w7b report (audio_014, Opus escalation). 0 MATCH, 0 lost (tools/tuscore.py --cmp against the baseline taken at the start: 40/53 score 0, 2 changed, 0 gained, 0 lost).

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0x1434E0 CAudioGame1A90::Init | 10772 | NONMATCHING | 22 -> 6 | AssignRef on the m_0c/m_08 id stores |
| 0x149DB0 EngineListenerResponse | 554 | NONMATCHING | 12 -> 6 | listenerVel components copied x, z, y |
| 0x149510 CVehicleSoundBank::Play | | NONMATCHING | 2 (not edited) | see below |
| 0x142990 AmbientLoopStart | | NONMATCHING | 50 (not edited) | see below |

## New rules (no RULES.md / ltcg-matching.md edits made; for the coordinator)

1. (AssignRef also fixes a store placed AFTER the call set-up in the first block of a long registration chain.) 0x1434E0: the game stores `[esi+0xc]`, `[esi+8]` (immediates) right after the three global loads and BEFORE `push eax`; ours scheduled them after `push eax / mov [esp+14],eax / push ecx / mov eax,name`. `AssignRef(v->m_0c, 0x2B9D6F8); AssignRef(v->m_08, 0xFD462907);` (include/core/assign.h, the esc631/esc633 lever; the block is call-free up to the first ValueDBMakeKey call) 22 -> 6. Wrapping them in source order, moving them before the loop (81, the stores precede the loop) and after the 1.0f block (24) did not.
2. (a statement order inside one CVec3f -> CVec4 component copy changes the whole block's load schedule) 0x149DB0: the three listener vectors are copied through CVec3f temps (dword loads, `movss xmm0,[tmp]`, component stores). With the velocity written x, z, y (or y, x, z) instead of x, y, z, the pos/dir copies take the game's order (all three dwords loaded, then the first movss): the 4 `moved` rows disappear (12 -> 6). All 6 orders of vel, dir and pos were scored (build/agent_w7b/var_el.txt: vel xzy/yxz 6, yzx 9, zyx 18, zxy 21; dir best 18; pos best 15).

## Block map: 0x1434E0 (the structure was already right after w6b)

Entry (sub esp 0x4c, 4 pushes, `mov esi,eax`) -> loop of 16 { slots[i].InitTuning(); loops[i] clears + 1.0f/0.0f stores } -> id stores m_0c/m_08 + 8 x 1.0f (bus/lorry/van/car volume and pitch) -> 12 Sound/Traffic registrations -> Boost defaults + 14 Sound/Boost registrations -> crash/horn defaults + registrations -> pitch curve tables + 3 array registrations -> `g_trafficInit290` set.
Left (6): the first horn registration's `mov edi,[g_valueDB]` is hoisted above `movss [esi+0x8c],xmm4` (crashSmall[5] = 0.8f) in ours; the game puts it after. AssignRef on any single store of the crash/horn default block either does nothing (crashSmall[1]: 6) or moves one store too early (crashSmall[5]: 8, crashLarge[0]: 8, the load is right but a movss lands 4 rows early); 15 pairs (best 8-10); `crashSmall[5]` before `[4]` in source 20; a 400 s permuter run (416 variants, 6 -> 6). Next idea if someone continues: the load edi is an operand of the registration inline (`CValueDB *db = g_valueDB`), try reading `g_valueDB` through an AssignRef-wrapped local, or wrapping a store between 0x84 and 0x8c with a `CVec4`-free pointer; not tried.

## 0x149DB0

Block map is as in the old annotation (listener control `ctl->m_0c` early out, three CVec3f -> CVec4 copies, d = srcPos - listenerPos, Length, NormaliseFast, ClampedDotR, rel = vel*speed - listenerVel, curve EvalPitch/Eval). Left (6): the game stores the vel y dword temp ([esp+0x14]) before the z one ([esp+0x18]); ours has them swapped (the price of writing z before y). 420 s permuter: 12 -> 6 (swap_adjacent), no further.

## Not edited

- 0x149510 (2): game keeps 1.0f in XMM1 across the fa8 select, ours reloads; esc622/esc659 listed 17 forms, none below 2; not retried.
- 0x142990 (50): game pushes ebx/ebp inside the CSoundParams default store sequence (esc405 note), ours after all of them; AssignRef pulls stores earlier, which is the wrong direction for the pushes; not tried further.

## Behaviour fixes
None.

## Merge items
- None for headers. Proposed symbols rows from w6b (g_boostCfgPath 0x003EC284, g_boostGroup 0x003EC288) were already in w6b's report; the source already uses those names.

## Files changed
- src/audio/audio_014.cpp: `#include "core/assign.h"`; AssignRef on the two id stores in CAudioGame1A90::Init (moved to the top of the registration block); the listenerVel z/y order in EngineListenerResponse; annotations of both functions.
- Scratch: build/agent_w7b/ (h.sh = harness run for the TU, genvar.py/genvar2.py = variants generators, logs), build/variants/audio__audio_014 outputs.

## Follow-ups
- Other audio_014 near misses were not touched (0x149730 36, 0x147800 30, 0x148080 48, 0x149B30 52): all have notes that already list long tried-lists; the AssignRef lever on their constant stores was not tried.
- Tooling note: tools/variants.py with a TU of 1.5k+ lines takes ~13 s per variant; its stdout is empty until the end, read the .out files in build/variants/<tu>/ (the line `diff: score N` before the function's `0x... name: differs` row).
