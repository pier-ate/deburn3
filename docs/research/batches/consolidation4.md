consolidation4 (Opus): final-link blockers from PROGRESS.md "Open backlog"
(stub structs, the duplicate CVehicleSoundSlot type, the split audit, render2d_007's static)

## 1. Stub structs folded (placeholders deleted)
Deleted: include/game/vtstubs_p138.h, include/game/c_vt_003aae18.h, include/traffic/c_vt_003b11ec.h.
Owners were found with the new tools/vtref.py, which lists the config/vtables.csv vtables and slots that
hold an address. The rule: the owner is the nearest declared class common to every vtable holding the
slot. One body in many modes' slots goes on CGameMode (the base, or identical bodies folded by ICF).
The methods are non-virtual + PIN_METHOD because the base slots don't carry these signatures yet. Two
became real overrides, where that has no caller impact: CPlayerFlow::Init and C_vt_003AAE18::OnMessage.

va | size | status | attempts | note
0x15560 | 0x05 | MATCH | 1 | CStateMachineThunk::InitThunk -> CPlayerFlow::Init (virtual, slot 0 of 0x3AA0E0; reached only through the vtable; the direct calls name CStateMachine::Init)
0x15590 | small | MATCH | 1 | -> CGameMode::ScoreFlagsAll (slot 16, 11 modes)
0x155A0 | small | MATCH | 1 | -> CGameMode::BoostEarnScale1 (slot 43, 15 modes)
0x155B0 | small | MATCH | 1 | -> CModeCOnline::Slot56False (the 5 online group C modes)
0x155C0 | small | MATCH | 1 | -> CGameMode::Slot65True (9 modes)
0x155D0 | small | MATCH | 1 | -> CModeSlots::Is40Eq2 (slot 66, slot-pair modes)
0x155E0 | small | MATCH | 1 | -> CModeCOnline::Ret7 (slot 36; 0x3A99A8 slot 10 is ICF)
0x155F0 | small | MATCH | 1 | -> C_vt_003A9170::Is40Eq3 (slot 66, 0x3A9170 family)
0x15600 | small | MATCH | 1 | -> CGameMode::Ret6
0x15630 | small | MATCH | 1 | -> CGameMode::Ret13
0x15640 | small | MATCH | 1 | -> CGameMode::Ret15
0x15660 | small | MATCH | 1 | -> C_vt_003A9B18::Ret8
0x15670 | small | MATCH | 1 | -> CModeCOnline::Set49
0x15680 | small | MATCH | 1 | -> CModeCOnline::Set4A
0x15690 | small | MATCH | 1 | -> C_vt_003A9528::Ret16
0x156A0 | small | MATCH | 1 | -> C_vt_003AA240::Ret17
0x156B0 | small | MATCH | 1 | -> CGameMode::Ret18
0x156C0 | small | MATCH | 1 | -> CModeCStates::GetM68
0x156D0 | small | MATCH | 1 | -> C_vt_003A9280::Ret19
0x156E0 | small | MATCH | 1 | -> C_vt_003A9280::GetM64
0x15700 | small | MATCH | 1 | -> C_vt_003A98A0::Ret20
0x15710 | small | MATCH | 1 | -> C_vt_003A98A0::GetM6C
0x15720 | small | MATCH | 1 | -> C_vt_003A98A0::GetM70
0x15740 | small | MATCH | 1 | -> C_vt_003A98A0::GetM11E
0x17740 | small | MATCH | 1 | -> CGameMode::Ret3 (21 slots, incl. 0x3A9154 slot 6 by ICF)
0x247C0 | small | MATCH | 1 | -> CModeSlots::ClearState (slots 4/5)
0x249B0 | small | MATCH | 1 | -> CGameMode::NopArg (119 slots)
0x249C0 | small | MATCH | 1 | -> C_vt_003A9048::Slot25False
0x24B50 | small | MATCH | 1 | -> C_vt_003A9048::BoostEarnScale3
0x24B80 | small | MATCH | 1 | -> C_vt_003A93E8::Ret14
0x24B90 | small | MATCH | 1 | -> CGameMode::RetZero (76 slots)
0x24BA0 | small | MATCH | 1 | -> CGameMode::NopArgs2 (52 slots)
0x25040 | small | MATCH | 1 | -> C_vt_003A99A8::StartViaB18 (writes 0x3A9B18's +0x4C/+0x4D through a cast, then jmp 0x26CC0)
0x25FC0 | small | MATCH | 1 | -> C_vt_003A9170::ClearM51M40
0x26890 | small | MATCH | 1 | -> C_vt_003A9170::ClearM51M40M05
0x269C0 | small | MATCH | 1 | -> C_vt_003A9170::Ret10
0x26B40 | small | MATCH | 1 | -> C_vt_003A9170::GetM51
0x26BA0 | small | MATCH | 1 | -> C_vt_003A9170::Slot25True
0x26C10 | small | MATCH | 1 | -> C_vt_003A9170::Is40Eq4
0x271E0 | small | MATCH | 1 | -> CGameMode::Ret2
0x278A0 | small | MATCH | 1 | -> CGameMode::SlotActive (slot 56; reads m_slots[i].active as raw bytes; shared by CModeSlots and the 0x3A9170 family)
0x1AF30 | 0x07 | MATCH | 1 | CNetRaceLapView::GetLapCount -> CNetRaceTask::GetLapCount (the declared virtual slot 6). CNetRaceTask's pad1c4 is split into pad + m_lapCount (+0x1CC), offsets unchanged. Moved to worldtime.cpp (split fix below).
0x21D50 | small | MATCH | 1 | C_vt_003AAE18::V00 -> C_vt_003AAE18::OnMessage. The class is a CState (interface I01, 0x18 bytes; instance 0x3F9A48 = static owner 0x3F9A30 + 0x18, plus the flows' +0x1C8). Declared in cg1/statemachine.h.
0x1213A0, 0x1213B0 | small | MATCH | 1 | C_vt_003B11EC moved verbatim into traffic/c_vt_003b1188.h. It is the traffic car class itself. In the game it derives from C_vt_003B1188, but CVtCar declares no real vptr, so here it stays a standalone polymorphic class.

Harness/driver edits:
- gameobj.drv: pins on the owner classes; a CPlayerFlow instance keeps Init alive; stand-ins for CStateMachine Notify, OnLeave and OnEnter.
- gamemodes_007.drv, profiles.drv, traffic_001.drv: updated for the new owners.
- profile_001.drv: pin removed.
- worldtime.standins.cpp: GetLapCount stand-in removed (the real one is in the TU now).
- CPlayerFlow::Init stand-ins added in race_003.drv, score_002.drv and C_vt_003AD188.listener.cpp.

## 2. Duplicate type unified: CVehicleSoundSlot
There is one declaration now: include/audio/vehicleaudiomgr.h's class CVehicleSoundSlot : CVehicleSoundSet
(vtable 0x3AD190), with m_c8 at +0xC8 and a 0xD0 size check.
- audio014.h's struct is gone. CWaveBank stays as the data view of the first 0xC8 bytes (vptr included), and CVehicleSoundBanks::Init (0x14A490) casts each slot to it.
- The CVehicleSoundSlotData #define renames in audio_014.cpp and its two harness files are gone.
- audio_014 is 17/29 before and after, and 0x14A490 is a harness MATCH.
- 0x14A490 differs in ltcgfull. An A/B test with the old struct gives the same diff, so it doesn't come from this change.

## 3. Split audit (details: docs/research/file-split.md section 7)
- pad.cpp 0x1B57A0, 0x1B57E0: the split was wrong. tu_split now has pad.cpp 0x1B5000-0x1B5880 and timer.cpp 0x1B5880-0x1B5A80.
- C_vt_003AB528 0xEF060 (C_vt_003AB4C8::Init): the file was wrong. Moved to C_vt_003AB4C8.cpp with its driver call; it matches there (6/6).
- widgets_006 0xE2880, 0xE2A60 (C_vt_003AB5D8::Init/SetupArrow): the file was wrong. Moved to C_vt_003AB5D8.cpp, whose driver gained the Alloc, SetImage and Draw2DSprite stand-ins and an aligned InitCaller. Both are still NONMATCHING, as before.
- score_004 0x199350 and src/core/vec4.cpp: HEADER_INLINE markers (COMDAT copies of header inlines), not definitions. tools/integrate.py's range check now skips HEADER_INLINE annotations.
- src/core/random.cpp (CRandom::Float 0x48760): the file was wrong. Float reads seg 84's own H1 copy (0x54F46C), and seg 84 is tu 90's, so it moved into src/render/C_vt_003AB368.cpp. Its driver gained RandomHelper, taken from the deleted harness/core/random.drv.cpp. It matches there.
- Also found: 0x1AF30 (CNetRaceTask::GetLapCount) sat at the head of profile_001. worldtime.cpp now ends at 0x1AF40.

tu_split.csv rows changed (start/end/n_funcs/code_bytes, evidence notes "consolidation4: ..."):
  18 src/app/worldtime.cpp       0x019FB0-0x01AF40 (was -0x01AF30)
  19 src/profile/profile_001.cpp 0x01AF40-0x01E5F0 (was 0x01AF30-)
  528 src/cg1/input/pad.cpp      0x1B5000-0x1B5880 (was -0x1B57A0)
  529 src/cg1/timer/timer.cpp    0x1B5880-0x1B5A80 (was 0x1B57A0-)

## 4. render2d_007: s_2dState8F -> g_2dState8F (not static)
- Defined in render2d_007.cpp and declared once, in cg1/twod.h.
- render2d_006 and vehicle_012 dropped their own externs (vehicle_012 had used the name s_2dState8F).
- render2d_007 1/1, render2d_006 11/26 and vehicle_012 0/1 are unchanged.

## Also fixed (found by integrate's header re-check)
vehicle/crashprops.cpp was already failing to compile in the baseline (0/0, ERROR).
- Cause: p152_veh's include/vehicle/surfaces.h declared `CPairFlowCar *g_flowCars[]`, which clashed with race/flowrecord.h's `CFlowCar *g_flowCars[]`.
- Fix: surfaces.h now declares the real type, and surfaces.cpp casts at its one use.
- crashprops went from 0/0 ERROR to 8/9; surfaces is unchanged at 14/17.

## New rules
- RULES.md "Tiny vtable slot bodies (consolidation4)":
  - the owner is the nearest declared class common to every vtable holding the slot (tools/vtref.py);
  - never put them on a placeholder stubs struct;
  - keep them non-virtual + PIN_METHOD until the base slot's signature matches;
  - a function's file follows tu_split, and HEADER_INLINE markers are exempt.
- tools/integrate.py: HEADER_INLINE markers skip the tu_split range check.

## Merge items for header owners (also added to the PROGRESS.md backlog)
- Give CGameMode's placeholder slots (V22-V26, V36/V37, V56, V65...) their real signatures. The non-virtual slot bodies above then become the real overrides.
- The 0x3A9170 family (0x3A9170, 0x3A93E8, 0x3A9650, 0x3A9C40, 0x3AA130) shares slots 0/4/8/25/63/66, so it should be one hierarchy. Today C_vt_003A93E8 derives from CGameMode directly.
- C_vt_003A99A8 writes C_vt_003A9B18's +0x4C/+0x4D (0x25040), so one derives from the other.
- CWaveBank (audio014.h) should fold into CVehicleSoundSet's first 0xC8 bytes.
- C_vt_003B11EC should derive from C_vt_003B1188 once CVtCar has a real vptr.

## Before -> after
- Full progress.py: 2099 matched / 2876 attempted -> 2107 / 2885 (build/consolidation4_before.json, build/consolidation4_after.json). Per-function compare: 0 matches lost. +8 gained, all crashprops (the ERROR fix). 0 ERROR TUs.
- integrate.py consolidation4: all clean (it re-checked 68 includer TUs). Its only remaining WARNING is widgets_006.cpp "truncated?", which is expected: two functions moved out of it.
- ltcgfull: 1678/2885 annotated match in the whole-program link, 0 compile failures (1577/2728 this morning). Every folded or moved function matches there, except 0xE2880/0xE2A60 (NONMATCHING anyway) and 0x14A490 (a pre-existing ltcgfull-only diff; A/B tested).
- Tool calls: about 95.

## Left
- The merge items above. The slot bodies are non-virtual, so the vtables are not "complete" in source until the base slot signatures are fixed.
- 0x14A490 CVehicleSoundBanks::Init matches in its harness but not in ltcgfull (unrelated to this pass).
- Process note: I ran one read-only `git diff --stat` on config/tu_split.csv by mistake.

## Proposed config/symbols.csv rows
0x00015560,CPlayerFlow::Init,function,thiscall,medium,consolidation4,slot 0 of 0x3AA0E0; jmp CStateMachine::Init 0x1B4170
0x00015590,CGameMode::ScoreFlagsAll,function,thiscall,medium,consolidation4,slot 16 of 11 F01 modes; returns -1
0x000155A0,CGameMode::BoostEarnScale1,function,thiscall,medium,consolidation4,slot 43 of 15 modes; fld1
0x000155B0,CModeCOnline::Slot56False,function,thiscall,medium,consolidation4,slot 56 of the 5 online group C modes; ret 4
0x000155C0,CGameMode::Slot65True,function,thiscall,medium,consolidation4,slot 65 of 9 modes; ret 8
0x000155D0,CModeSlots::Is40Eq2,function,thiscall,medium,consolidation4,slot 66 of 0x3A9048/9770/99A8/9B18/9D50/9FB8
0x000155E0,CModeCOnline::Ret7,function,thiscall,medium,consolidation4,slot 36 of the online group C modes (0x3A99A8 slot 10 ICF)
0x000155F0,C_vt_003A9170::Is40Eq3,function,thiscall,medium,consolidation4,slot 66 of the 0x3A9170 family
0x00015600,CGameMode::Ret6,function,thiscall,medium,consolidation4,slots 36/37 (17 refs)
0x00015630,CGameMode::Ret13,function,thiscall,medium,consolidation4,0x3A9C40 slot 13; 0x3A9EA0 slot 10
0x00015640,CGameMode::Ret15,function,thiscall,medium,consolidation4,0x3A9280 slot 10; 0x3A93E8/0x3A9650 slot 13
0x00015660,C_vt_003A9B18::Ret8,function,thiscall,medium,consolidation4,slot 10
0x00015670,CModeCOnline::Set49,function,thiscall,medium,consolidation4,slot 54
0x00015680,CModeCOnline::Set4A,function,thiscall,medium,consolidation4,slot 55
0x00015690,C_vt_003A9528::Ret16,function,thiscall,medium,consolidation4,slot 13
0x000156A0,C_vt_003AA240::Ret17,function,thiscall,medium,consolidation4,slot 13
0x000156B0,CGameMode::Ret18,function,thiscall,medium,consolidation4,0x3A9048 slot 15; 0x3A9EA0 slot 13
0x000156C0,CModeCStates::GetM68,function,thiscall,medium,consolidation4,slot 58 of 0x3A9280/0x3A9EA0
0x000156D0,C_vt_003A9280::Ret19,function,thiscall,medium,consolidation4,slot 13
0x000156E0,C_vt_003A9280::GetM64,function,thiscall,medium,consolidation4,slot 62
0x00015700,C_vt_003A98A0::Ret20,function,thiscall,medium,consolidation4,slot 13
0x00015710,C_vt_003A98A0::GetM6C,function,thiscall,medium,consolidation4,slot 62
0x00015720,C_vt_003A98A0::GetM70,function,thiscall,medium,consolidation4,slot 58
0x00015740,C_vt_003A98A0::GetM11E,function,thiscall,medium,consolidation4,slot 61
0x00017740,CGameMode::Ret3,function,thiscall,medium,consolidation4,21 slots incl. 0x3A9154 slot 6 (ICF)
0x000247C0,CModeSlots::ClearState,function,thiscall,medium,consolidation4,slots 4/5 of the slot-pair modes
0x000249B0,CGameMode::NopArg,function,thiscall,medium,consolidation4,119 slots; ret 4
0x000249C0,C_vt_003A9048::Slot25False,function,thiscall,medium,consolidation4,slot 25; ret 0x10
0x00024B50,C_vt_003A9048::BoostEarnScale3,function,thiscall,medium,consolidation4,slot 43; returns 3.0
0x00024B80,C_vt_003A93E8::Ret14,function,thiscall,medium,consolidation4,slot 10 (also 0x3A9C40; 0x3AA130 slots 10/13)
0x00024B90,CGameMode::RetZero,function,thiscall,medium,consolidation4,76 slots
0x00024BA0,CGameMode::NopArgs2,function,thiscall,medium,consolidation4,52 slots; ret 8
0x00025040,C_vt_003A99A8::StartViaB18,function,thiscall,medium,consolidation4,slot 1; sets +0x4C/+0x4D then jmp 0x26CC0
0x00025FC0,C_vt_003A9170::ClearM51M40,function,thiscall,medium,consolidation4,slot 0 of the 0x3A9170 family
0x00026890,C_vt_003A9170::ClearM51M40M05,function,thiscall,medium,consolidation4,slot 4 of the 0x3A9170 family
0x000269C0,C_vt_003A9170::Ret10,function,thiscall,medium,consolidation4,slot 10 (also 0x3A9650)
0x00026B40,C_vt_003A9170::GetM51,function,thiscall,medium,consolidation4,slot 8 of the 0x3A9170 family
0x00026BA0,C_vt_003A9170::Slot25True,function,thiscall,medium,consolidation4,slot 25; ret 0x10
0x00026C10,C_vt_003A9170::Is40Eq4,function,thiscall,medium,consolidation4,slot 63 of the 0x3A9170 family
0x000271E0,CGameMode::Ret2,function,thiscall,medium,consolidation4,8 slots
0x000278A0,CGameMode::SlotActive,function,thiscall,medium,consolidation4,slot 56 of the slot-pair modes; ret 4
0x0001AF30,CNetRaceTask::GetLapCount,function,thiscall,medium,consolidation4,slot 6 of 0x3A9E5C; returns +0x1CC
